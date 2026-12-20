#line 1 "/home/gabriel/Desktop/_SMARTX/projects/X714/app/tag/tag_commands.h"
#include "vars.h"
#include <unordered_map>

struct StringHash
{
	size_t operator()(const String &s) const noexcept
	{
		unsigned long hash = 5381;
		for (unsigned int i = 0; i < s.length(); ++i)
			hash = ((hash << 5) + hash) + s[i];
		return (size_t)hash;
	}
};

struct StringEqual
{
	bool operator()(const String &a, const String &b) const noexcept
	{
		return a == b;
	}
};

class TAG_COMMANDS
{
public:
	TagStore store;		  // fonte de verdade: todas as tags lidas
	TagStore xgrid_store; // outbox independente; webhook nao pode consumir tags pendentes do XGrid
	bool send_protect_mode = false;
	std::unordered_map<String, String, StringHash, StringEqual> target_map;
	uint32_t xgrid_dropped_total = 0;

	void ensure_protect_mode_correct()
	{
		static unsigned long current_time = 0;
		if (!reader_in_protected_inventory)
			current_time = millis();
		if (millis() - current_time > 500)
			send_protect_mode = true;
		else
			send_protect_mode = false;
	}

	// Acessores publicos para consumidores (web server, webhook)
	int tagCount() const { return store.size(); }
	const TagRecord *getTag(int i) const { return store.get(i); }
	int xgridTagCount() const { return xgrid_store.size(); }
	uint32_t xgridDroppedCount() const { return xgrid_dropped_total; }
	const TagRecord *getXgridTag(int i) const { return xgrid_store.get(i); }
	bool removeTagByKey(const char *key) { return store.removeByKey(key); }
	bool removeTagIfUnchanged(const TagRecord &snapshot)
	{
		const TagRecord *current = xgrid_store.findByKey(snapshot.key());
		if (!current || current->generation != snapshot.generation)
			return false;
		return xgrid_store.removeByKey(snapshot.key());
	}

	String add_tag(const String &current_epc, const String &current_tid, int current_ant, int current_rssi)
	{
		if (!read_on)
			return "";

		if (antena[current_ant - 1].rssi < current_rssi)
			return "";

		// VALIDATE PREFIX
		if (!validate_prefix(current_epc))
			return "";

		// Chave da tag: TID quando existe (FastID), senao o proprio EPC
		const String &tag_key = current_tid.length() > 0 ? current_tid : current_epc;

		// SET ANT LED
		pins.trigger_ant_led(current_ant);

		// TARGET MAP
		if (check_target_map_condition(current_epc))
		{
			String target = get_target_from_tid(tag_key);

			if (target != "")
				return target;

			target = write_prefix + current_epc.substring(write_prefix.length());
			add_new_target(tag_key, target);

			return target;
		}
		else
		{
			remove_from_target_map(tag_key);
		}

		// always_send: emite antes do check de duplicata
		if (always_send)
			display_current_tag(current_epc, current_tid, String(current_ant), String(current_rssi));

		// Se a chave ja existe, compara EPC: igual ignora; diferente substitui o registro.
		const TagRecord *existing = store.findByKey(tag_key.c_str());
		if (existing)
		{
			if (current_epc.equals(existing->epc))
				return "";
			store.removeByKey(tag_key.c_str());
			xgrid_store.removeByKey(tag_key.c_str());
		}

		// Se estiver cheio, remove o mais antigo para abrir espaco ao novo.
		if (store.isFull())
			store.removeOldest();
		if (xgrid_store.isFull() && xgrid_store.removeOldest())
			++xgrid_dropped_total;

		if (!store.upsert(current_epc.c_str(), current_tid.c_str(), current_ant, current_rssi))
			return "";
		xgrid_store.upsert(current_epc.c_str(), current_tid.c_str(), current_ant, current_rssi);

		if (buzzer_on)
			pins.turn_on_buzzer();

		if (!always_send)
		{
			const TagRecord *r = store.get(store.size() - 1);
			if (r)
				display_current_tag(String(r->epc), String(r->tid), String(r->ant_number), String(r->rssi));
		}
		return "";
	}

	void tag_data_display()
	{
		String tags_to_send = "#tags:";
		const int n = store.size();
		for (int i = 0; i < n; i++)
		{
			const TagRecord *r = store.get(i);
			if (r)
				tags_to_send += "@" + String(r->epc);
		}
		myserial.write(tags_to_send, true);
		clear_tags();
	}

	void tag_data_display_all()
	{
		String tags_to_send = "#tags:";
		const int n = store.size();
		for (int i = 0; i < n; i++)
		{
			const TagRecord *r = store.get(i);
			if (r)
				tags_to_send += "@" + String(r->epc) + "|" + String(r->tid) + "|" + String(r->ant_number) + "|" + String(r->rssi);
		}
		myserial.write(tags_to_send, true);
		clear_tags();
	}

	void clear_tags()
	{
		store.clear();
		xgrid_store.clear();
		myserial.write("#TAGS_CLEARED");
	}

	// Compatibilidade: sucesso do webhook limpa apenas sua propria fila.
	void clear_webhook_tags()
	{
		store.clear();
		myserial.write("#TAGS_CLEARED");
	}

private:
	void display_current_tag(const String &epc, const String &tid, const String &ant, const String &rssi)
	{
		if (simple_send)
		{
			String simple_epc = format_simple_send_epc(epc, simple_send_format);
			if (simple_epc.length() > 0)
				myserial.write(simple_epc, true);
			return;
		}

		String epc_out = epc;
		if (decode_gtin)
			epc_out = epcToGtin(epc);
		if (epc_out == "")
			return;
		myserial.write("#T+@" + epc_out + "|" + tid + "|" + ant + "|" + rssi + "|" + (send_protect_mode ? "on" : "off"));
	}

	// Calculate GTIN check digit (mod 10)
	int calcCheckDigit(const String &number)
	{
		int sum = 0;
		bool multiplyBy3 = true;
		for (int i = number.length() - 1; i >= 0; i--)
		{
			int n = number[i] - '0';
			sum += multiplyBy3 ? n * 3 : n;
			multiplyBy3 = !multiplyBy3;
		}
		return (10 - (sum % 10)) % 10;
	}

	// Convert EPC (SGTIN-96) → GTIN-14
	String epcToGtin(const String &epcHex)
	{
		if (epcHex.length() != 24)
			return "";

		// Convert hex string → 12 bytes
		uint8_t epc[12];
		for (int i = 0; i < 12; i++)
		{
			String byteStr = epcHex.substring(i * 2, i * 2 + 2);
			epc[i] = (uint8_t)strtoul(byteStr.c_str(), nullptr, 16);
		}

		// ✅ Check header for SGTIN-96 (0x30)
		if (epc[0] != 0x30)
			return "";

		// Build 96-bit string
		String bits = "";
		for (int i = 0; i < 12; i++)
		{
			for (int b = 7; b >= 0; b--)
			{
				bits += ((epc[i] >> b) & 1) ? '1' : '0';
			}
		}

		// Skip header(8) + filter(3) + partition(3) = 14 bits
		int pos = 14;

		// Partition 5 → Company Prefix = 7 digits (24 bits), Item Reference = 6 digits (20 bits)
		int cpBits = 24;
		int irBits = 20;
		int cpDigits = 7;
		int irDigits = 6;

		// Extract company prefix
		String cpBin = bits.substring(pos, pos + cpBits);
		pos += cpBits;
		uint64_t company = strtoull(cpBin.c_str(), nullptr, 2);

		// Extract item reference
		String irBin = bits.substring(pos, pos + irBits);
		uint64_t item = strtoull(irBin.c_str(), nullptr, 2);

		// Pad company + item
		char buf[32];
		snprintf(buf, sizeof(buf), "%0*llu%0*llu",
				 cpDigits, (unsigned long long)company,
				 irDigits, (unsigned long long)item);

		String full = String(buf);

		// Safety: must have correct length
		if (full.length() != (cpDigits + irDigits))
			return "";

		// Split item reference → indicator + remaining
		String indicator = full.substring(cpDigits, cpDigits + 1);
		String itemRest = full.substring(cpDigits + 1);
		String companyStr = full.substring(0, cpDigits);

		// Construct GTIN-13 without check digit
		String base = indicator + companyStr + itemRest;

		// Must be 13 digits
		if (base.length() != 13)
			return "";

		// Reject all zeros
		if (base == "0000000000000")
			return "";

		// Add check digit
		int check = calcCheckDigit(base);
		String gtin = base + String(check);

		// Final validation
		if (gtin.length() != 14)
			return "";
		if (gtin == "00000000000000")
			return "";

		if (gtin[0] == '0')
			gtin = gtin.substring(1);
		return gtin;
	}

	// VALIDATE PREFIX
	bool validate_prefix(const String &current_epc)
	{
		// Filtro de prefixo
		if (prefix.length() == 0)
			return true;
		bool prefix_match = false;

		if (prefix.indexOf(',') == -1)
		{
			String trimmed_prefix = prefix;
			trimmed_prefix.trim();
			trimmed_prefix.toLowerCase();
			if (trimmed_prefix.length() > 0 && current_epc.startsWith(trimmed_prefix))
				prefix_match = true;
		}
		else
		{
			int start = 0;
			int separator_pos = prefix.indexOf(',');

			while (start < prefix.length())
			{
				String current_prefix = (separator_pos != -1) ? prefix.substring(start, separator_pos) : prefix.substring(start);
				current_prefix.trim();
				current_prefix.toLowerCase();
				if (current_prefix.length() > 0 && current_epc.startsWith(current_prefix))
				{
					prefix_match = true;
					break;
				}
				if (separator_pos == -1)
					break;
				start = separator_pos + 1;
				separator_pos = prefix.indexOf(',', start);
			}
		}

		return prefix_match;
	}

	// TARGET MAP

	bool check_target_map_condition(const String &epc) const
	{
		if (write_prefix.length() == 0)
			return false;
		return !epc.startsWith(write_prefix);
	}

	String get_target_from_tid(const String &tid) const
	{
		auto it = target_map.find(tid);
		if (it == target_map.end())
			return "";
		return it->second;
	}

	bool add_new_target(const String &tid, const String &target)
	{
		auto result = target_map.emplace(tid, target);
		myserial.write("#ADDED_TO_TARGET_MAP:" + tid + "->" + target);
		return result.second;
	}

	bool remove_from_target_map(const String &tid)
	{
		if (target_map.erase(tid) > 0)
		{
			myserial.write("#REMOVED_FROM_TARGET_MAP:" + tid);
			return true;
		}
		return false;
	}

	String get_target_map()
	{
		String out;
		for (const auto &item : target_map)
		{
			if (out.length())
				out += ",";
			out += item.first;
			out += "->";
			out += item.second;
		}
		return out;
	}
};
