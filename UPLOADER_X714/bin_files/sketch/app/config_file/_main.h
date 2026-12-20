#line 1 "/home/gabriel/Desktop/_SMARTX/projects/X714/app/config_file/_main.h"
#include "vars.h"
#include <stdlib.h>
#include <ArduinoJson.h>
#include <freertos/semphr.h>

// ==================== Classe de Configuração ====================
class CONFIG_FILE
{
private:
	SemaphoreHandle_t config_mutex = nullptr;

	class LockGuard
	{
	private:
		SemaphoreHandle_t mutex;

	public:
		explicit LockGuard(SemaphoreHandle_t handle) : mutex(handle)
		{
			if (mutex)
				xSemaphoreTake(mutex, portMAX_DELAY);
		}
		~LockGuard()
		{
			if (mutex)
				xSemaphoreGive(mutex);
		}
	};

	// Buffer reutilizado para montar a string de configuração (reduz fragmentação)
	String new_config;
	bool force_save = false;

	// Adler-32 checksum
	uint32_t adler32(const String &s)
	{
		const uint8_t *data = (const uint8_t *)s.c_str();
		size_t len = s.length();
		const uint32_t MOD_ADLER = 65521U;
		uint32_t a = 1, b = 0;
		for (size_t i = 0; i < len; ++i)
		{
			a = (a + data[i]) % MOD_ADLER;
			b = (b + a) % MOD_ADLER;
		}
		return (b << 16) | a;
	}

	// Escreve todo o conteúdo de forma atômica usando arquivo temporário
	bool writeAtomic(const String &content)
	{
		Serial.println("[config] Saving configuration...");
		const char *tmpPath = "/config.tmp";
		const char *mainPath = config_file.c_str();
		const char *bak1 = "/config.bak";
		const char *bak2 = "/config.bak2";

		// Prepara conteúdo com checksum (adler32)
		uint32_t chk = adler32(content);
		char chkbuf[12];
		sprintf(chkbuf, "%08X", (unsigned int)chk);
		String full = content;
		if (!full.endsWith("\n"))
			full += "\n";
		full += String("checksum:") + chkbuf + "\n";

		// Tenta abrir arquivo temporário para escrita
		File f = LittleFS.open(tmpPath, "w");
		if (!f)
		{
			Serial.println("[config] Falha ao abrir arquivo temporario para escrita");
			return false;
		}

		if (f.print(full) < 0)
		{
			Serial.println("[config] Falha ao gravar conteudo no temporario");
			f.close();
			LittleFS.remove(tmpPath);
			return false;
		}
		f.close();

		// Rotaciona backups (bak1 -> bak2, main -> bak1)
		if (LittleFS.exists(bak1))
		{
			if (LittleFS.exists(bak2))
				LittleFS.remove(bak2);
			LittleFS.rename(bak1, bak2);
		}

		if (LittleFS.exists(mainPath))
		{
			if (!LittleFS.rename(mainPath, bak1))
			{
				// Fallback: copia manualmente
				File fm = LittleFS.open(mainPath, "r");
				File fb = LittleFS.open(bak1, "w");
				if (fm && fb)
				{
					while (fm.available())
						fb.write(fm.read());
					fb.close();
					fm.close();
				}
				else
				{
					if (fb)
						fb.close();
					if (fm)
						fm.close();
					Serial.println("[config] Falha ao criar backup (copy fallback)");
				}
			}
		}

		// Substitui o arquivo antigo pelo temporario
		if (!LittleFS.rename(tmpPath, mainPath))
		{
			// Tentativa de fallback: escreve diretamente
			Serial.println("[config] Falha ao renomear tmp -> main, tentando fallback");
			File f2 = LittleFS.open(mainPath, "w");
			if (!f2)
			{
				Serial.println("[config] Fallback falhou: nao foi possivel abrir arquivo principal");
				// Tenta restaurar backup
				if (LittleFS.exists(bak1))
				{
					LittleFS.rename(bak1, mainPath);
				}
				LittleFS.remove(tmpPath);
				return false;
			}
			f2.print(content);
			f2.close();
			LittleFS.remove(tmpPath);
		}

		return true;
	}

	// Remove espaços apenas nas bordas (preserva espaços no valor)
	String trimStr(const String &s)
	{
		String t = s;
		while (t.length() && (t.charAt(0) == ' ' || t.charAt(0) == '\t'))
			t = t.substring(1);
		while (t.length() && (t.charAt(t.length() - 1) == ' ' || t.charAt(t.length() - 1) == '\t'))
			t = t.substring(0, t.length() - 1);
		return t;
	}

	bool is_bool_config_key(const String &key)
	{
		return key == "start_reading" || key == "gpi_start" || key == "always_send" ||
			   key == "simple_send" || key == "hotspot_on" || key == "keyboard" ||
			   key == "buzzer_on" || key == "buzzer_pwm" || key == "decode_gtin" ||
			   key == "dhcp_on" || key == "webhook_on" ||
			   key == "xgrid_on" ||
			   key == "protected_inventory_enabled" || key == "read_tid" || key == "ant_check";
	}

	bool is_string_config_key(const String &key)
	{
		return key == "simple_send_format" || key == "hotspot_name" || key == "static_ip" ||
			   key == "gateway_ip" || key == "subnet_mask" || key == "webhook_url" ||
			   key == "prefix" || key == "protected_inventory_password" ||
			   key == "wifi_ssid" || key == "wifi_password" || key == "write_prefix" ||
			   key == "xgrid_url" || key == "xgrid_username" || key == "xgrid_password" || key == "xgrid_ca_cert" ||
			   key == "inv_target" || key == "inv_mask" || key == "write_power";
	}

	bool is_numeric_config_key(const String &key)
	{
		return key == "session" || key == "gpi_stop_delay" || key == "buzzer_freq" ||
			   key == "indicator_time" || key == "webhook_interval" || key == "read_interval" ||
			   key == "xgrid_keepalive_interval" || key == "xgrid_refresh_interval" ||
			   key == "rf_mode" || key == "q_value" || key == "scan_time" ||
			   key == "write_retry";
	}

	bool is_password_config_key(const String &key)
	{
		return key == "wifi_password" || key == "protected_inventory_password" || key == "xgrid_password";
	}

	bool validate_json_value(const String &key, JsonVariantConst value, String &text, String &error)
	{
		if (value.isNull())
		{
			error = "null is not allowed";
			return false;
		}

		if (is_bool_config_key(key))
		{
			if (!value.is<bool>())
			{
				error = "expected boolean";
				return false;
			}
			text = value.as<bool>() ? "on" : "off";
			return true;
		}

		if (is_numeric_config_key(key))
		{
			if (!value.is<int>() && !value.is<unsigned int>() && !value.is<long>() && !value.is<unsigned long>())
			{
				error = "expected integer";
				return false;
			}
			const long number = value.as<long>();
			if ((key == "session" && (number < 0 || number > max_session)) ||
				(key == "gpi_stop_delay" && number < 0) ||
				(key == "buzzer_freq" && (number < min_buzzer_freq || number > max_buzzer_freq)) ||
				(key == "indicator_time" && number < 0) ||
				(key == "webhook_interval" && number < 0) ||
				(key == "xgrid_keepalive_interval" && (number < 5 || number > 3600)) ||
				(key == "xgrid_refresh_interval" && (number < 1 || number > 1440)) ||
				(key == "read_interval" && number < 50) ||
				(key == "rf_mode" && !rf_mode_is_valid(number)) ||
				(key == "q_value" && (number < 0 || number > 15)) ||
				(key == "scan_time" && (number < 0 || number > 255)) ||
				(key == "write_retry" && (number < 0 || number > 7)))
			{
				error = "value is outside the allowed range";
				return false;
			}
			text = String(number);
			return true;
		}

		if (!is_string_config_key(key) || !value.is<const char *>())
		{
			error = "unknown key or invalid value type";
			return false;
		}

		text = value.as<String>();
		if (key == "xgrid_ca_cert")
		{
			text.replace("\r", "");
			text.replace("\n", "\\n");
			if (text.length() > 4096 || (text.length() && text.indexOf("-----BEGIN CERTIFICATE-----") < 0))
			{
				error = "xgrid_ca_cert must be a PEM certificate no longer than 4096 characters";
				return false;
			}
		}
		else if (text.length() > 512 || text.indexOf('\n') >= 0 || text.indexOf('\r') >= 0)
		{
			error = "string is too long or contains a line break";
			return false;
		}
		text = trimStr(text);

		if (key == "simple_send_format" && text.length() > 0)
		{
			text = normalize_simple_send_format(text);
			if (text.length() == 0)
			{
				error = "invalid simple_send_format";
				return false;
			}
		}
		else if (key == "inv_target")
		{
			text.toLowerCase();
			if (text != "a" && text != "b" && text != "0" && text != "1")
			{
				error = "inv_target must be a or b";
				return false;
			}
		}
		else if (key == "inv_mask")
		{
			byte mem;
			uint16_t addr;
			String data;
			if (!parse_inventory_mask(text, mem, addr, data))
			{
				error = "invalid inv_mask";
				return false;
			}
		}
		else if (key == "write_power")
		{
			text.toLowerCase();
			if (text != "auto" && (!is_decimal_string(text) || text.toInt() < 0 || text.toInt() > max_power))
			{
				error = "invalid write_power";
				return false;
			}
		}
		else if (key == "xgrid_url")
		{
			if (text.length() > 0 && !text.startsWith("http://") && !text.startsWith("https://"))
			{
				error = "xgrid_url must start with http:// or https://";
				return false;
			}
		}
		else if (key == "xgrid_username" && text.length() > 128)
		{
			error = "xgrid_username exceeds 128 characters";
			return false;
		}
		else if (key == "xgrid_password" && text.length() > 256)
		{
			error = "xgrid_password exceeds 256 characters";
			return false;
		}
		else if (key == "static_ip" || key == "gateway_ip" || key == "subnet_mask")
		{
			IPAddress parsed;
			if (text.length() > 0 && !parsed.fromString(text))
			{
				error = "invalid IPv4 address";
				return false;
			}
		}
		else if (key == "protected_inventory_password" && text.length() > 0 && !validateHex(text, 8))
		{
			error = "protected_inventory_password must contain 8 hex characters";
			return false;
		}
		else if ((key == "wifi_ssid" && text.length() > 32) ||
				 (key == "wifi_password" && text.length() > 64) ||
				 (key == "hotspot_name" && text.length() > 32))
		{
			error = "network value exceeds its maximum length";
			return false;
		}

		return true;
	}

	bool is_antenna_key(const String &key, int &antenna_id)
	{
		if (!key.startsWith("antenna_"))
			return false;
		const String suffix = key.substring(8);
		if (!is_decimal_string(suffix))
			return false;
		antenna_id = suffix.toInt();
		return antenna_id >= 1 && antenna_id <= ant_qtd;
	}

	bool config_value_changed(const String &key, JsonVariantConst current, const String &text)
	{
		if (key == "wifi_password")
			return wifi_password != text;
		if (key == "xgrid_password")
			return text.length() > 0 && xgrid_password != text;
		if (key == "xgrid_ca_cert")
		{
			String decoded = text;
			decoded.replace("\\n", "\n");
			return xgrid_ca_cert != decoded;
		}
		if (key == "protected_inventory_password")
			return protected_inventory_password != text;
		if (is_bool_config_key(key))
			return current.isNull() || current.as<bool>() != (text == "on");
		if (is_numeric_config_key(key))
			return current.isNull() || current.as<long>() != text.toInt();
		if (key == "write_power")
			return current.isNull() || current.as<String>() != text;
		return current.isNull() || current.as<String>() != text;
	}

	// Salva um parâmetro lido do arquivo
	// Retorna true se o parâmetro foi reconhecido e aplicado
	bool save_parameter(String parameter)
	{
		Serial.println("[config] Processing configuration parameter");
		bool handled = false;

		// ==================== Configuração da antena ====================
		if (parameter.startsWith("antena:"))
		{
			parameter.replace("antena:", "");
			// Esperado: "N,on,POWER,RSSI"
			int p1 = parameter.indexOf(',');
			if (p1 == -1)
				return false; // formato invalido
			int current_ant = parameter.substring(0, p1).toInt();
			if (current_ant < 1 || current_ant > ant_qtd)
				return false;

			String rest = parameter.substring(p1 + 1);
			int p2 = rest.indexOf(',');
			if (p2 == -1)
				return false;
			String current_active = rest.substring(0, p2);

			rest = rest.substring(p2 + 1);
			int p3 = rest.indexOf(',');
			if (p3 == -1)
				return false;
			int current_power = rest.substring(0, p3).toInt();
			rest = rest.substring(p3 + 1);
			int current_rssi = rest.toInt();

			current_power = constrain(current_power, min_power, max_power);
			current_rssi = max((int)current_rssi, (int)min_rssi);

			antena_commands.set_antena(
				current_ant,
				(current_active == "on"),
				current_power,
				current_rssi);

			handled = true;
			return true;
		}
		// ==================== Sessão ====================
		else if (parameter.startsWith("session:"))
		{
			parameter.replace("session:", "");
			session = parameter.toInt();
			if (session > max_session)
				session = 0x00;
			handled = true;
			return true;
		}
		// ==================== Modos gerais ====================
		else if (parameter.startsWith("start_reading:"))
		{
			start_reading = parameter.endsWith("on");
			read_on = start_reading;
			handled = true;
			return true;
		}
		else if (parameter.startsWith("gpi_start:"))
		{
			gpi_start = parameter.endsWith("on");
			handled = true;
			return true;
		}
		else if (parameter.startsWith("gpi_stop_delay:"))
		{
			parameter.replace("gpi_stop_delay:", "");
			gpi_stop_delay = parameter.toInt();
			handled = true;
			return true;
		}
		else if (parameter.startsWith("always_send:"))
		{
			always_send = parameter.endsWith("on");
			handled = true;
			return true;
		}
		else if (parameter.startsWith("simple_send:"))
		{
			simple_send = parameter.endsWith("on");
			handled = true;
			return true;
		}
		else if (parameter.startsWith("simple_send_format:"))
		{
			String requested_format = parameter.substring(parameter.indexOf(":") + 1);
			requested_format = trimStr(requested_format);
			if (requested_format.length() == 0)
				simple_send_format = "";
			else
			{
				String normalized_format = normalize_simple_send_format(requested_format);
				if (normalized_format.length() == 0)
					return false;
				simple_send_format = normalized_format;
			}
			handled = true;
			return true;
		}
		else if (parameter.startsWith("hotspot_on:"))
		{
			hotspot_on = parameter.endsWith("on");
			handled = true;
			return true;
		}
		else if (parameter.startsWith("hotspot_name:"))
		{
			hotspot_name = parameter.substring(parameter.indexOf(":") + 1);
			hotspot_name = trimStr(hotspot_name);
			handled = true;
			return true;
		}
		else if (parameter.startsWith("keyboard:"))
		{
			keyboard = parameter.endsWith("on");
			handled = true;
			return true;
		}
		else if (parameter.startsWith("buzzer_on:"))
		{
			buzzer_on = parameter.endsWith("on");
			handled = true;
			return true;
		}
		else if (parameter.startsWith("buzzer_pwm:"))
		{
			buzzer_pwm = parameter.endsWith("on");
			handled = true;
			return true;
		}
		else if (parameter.startsWith("buzzer_freq:"))
		{
			parameter.replace("buzzer_freq:", "");
			buzzer_freq = constrain(parameter.toInt(), min_buzzer_freq, max_buzzer_freq);
			handled = true;
			return true;
		}
		else if (parameter.startsWith("indicator_time:"))
		{
			parameter.replace("indicator_time:", "");
			indicator_time = parameter.toInt();
			handled = true;
			return true;
		}
		else if (parameter.startsWith("decode_gtin:"))
		{
			decode_gtin = parameter.endsWith("on");
			handled = true;
			return true;
		}
		else if (parameter.startsWith("dhcp_on:"))
		{
			dhcp_on = parameter.endsWith("on");
			handled = true;
			return true;
		}
		else if (parameter.startsWith("static_ip:"))
		{
			static_ip = parameter.substring(parameter.indexOf(":") + 1);
			static_ip = trimStr(static_ip);
			handled = true;
			return true;
		}
		else if (parameter.startsWith("gateway_ip:"))
		{
			gateway_ip = parameter.substring(parameter.indexOf(":") + 1);
			gateway_ip = trimStr(gateway_ip);
			handled = true;
			return true;
		}
		else if (parameter.startsWith("subnet_mask:"))
		{
			subnet_mask = parameter.substring(parameter.indexOf(":") + 1);
			subnet_mask = trimStr(subnet_mask);
			handled = true;
			return true;
		}
		else if (parameter.startsWith("read_interval:"))
		{
			parameter.replace("read_interval:", "");
			read_interval = parameter.toInt();
			if (read_interval < 50)
				read_interval = 50; // mínimo 50ms
			handled = true;
			return true;
		}
		// ==================== Webhook ====================
		else if (parameter.startsWith("webhook_on:"))
		{
			webhook_on = parameter.endsWith("on");
			handled = true;
			return true;
		}
		else if (parameter.startsWith("webhook_url:"))
		{
			webhook_url = parameter.substring(parameter.indexOf(":") + 1);
			webhook_url = trimStr(webhook_url);
			handled = true;
			return true;
		}
		else if (parameter.startsWith("webhook_interval:"))
		{
			parameter.replace("webhook_interval:", "");
			webhook_interval = parameter.toInt();
			handled = true;
			return true;
		}
		else if (parameter.startsWith("xgrid_on:"))
		{
			xgrid_on = parameter.endsWith("on");
			return true;
		}
		else if (parameter.startsWith("xgrid_url:"))
		{
			xgrid_url = trimStr(parameter.substring(parameter.indexOf(":") + 1));
			return true;
		}
		else if (parameter.startsWith("xgrid_username:"))
		{
			xgrid_username = trimStr(parameter.substring(parameter.indexOf(":") + 1));
			return true;
		}
		else if (parameter.startsWith("xgrid_password:"))
		{
			String value = trimStr(parameter.substring(parameter.indexOf(":") + 1));
			if (value.length() > 0)
				xgrid_password = value;
			return true;
		}
		else if (parameter.startsWith("xgrid_ca_cert:"))
		{
			xgrid_ca_cert = trimStr(parameter.substring(parameter.indexOf(":") + 1));
			xgrid_ca_cert.replace("\\n", "\n");
			return true;
		}
		else if (parameter.startsWith("xgrid_keepalive_interval:"))
		{
			xgrid_keepalive_interval = parameter.substring(parameter.indexOf(":") + 1).toInt();
			return true;
		}
		else if (parameter.startsWith("xgrid_refresh_interval:"))
		{
			xgrid_refresh_interval = parameter.substring(parameter.indexOf(":") + 1).toInt();
			return true;
		}
		else if (parameter.startsWith("prefix:"))
		{
			prefix = parameter.substring(parameter.indexOf(":") + 1);
			prefix = trimStr(prefix);
			handled = true;
			return true;
		}

		// Protected Inventory
		else if (parameter.startsWith("protected_inventory_enabled:"))
		{
			protected_inventory_enabled = parameter.endsWith("on");
			handled = true;
			return true;
		}
		else if (parameter.startsWith("protected_inventory_password:"))
		{
			String value = trimStr(parameter.substring(parameter.indexOf(":") + 1));
			if (value.length() > 0)
				protected_inventory_password = value;
			handled = true;
			return true;
		}

		// ==================== Wi-Fi ====================
		else if (parameter.startsWith("wifi_ssid:"))
		{
			wifi_ssid = parameter.substring(parameter.indexOf(":") + 1);
			wifi_ssid = trimStr(wifi_ssid);
			handled = true;
			return true;
		}
		else if (parameter.startsWith("wifi_password:"))
		{
			String value = trimStr(parameter.substring(parameter.indexOf(":") + 1));
			if (value.length() > 0)
				wifi_password = value;
			handled = true;
			return true;
		}

		// ==================== WRITE PREFIX ====================
		else if (parameter.startsWith("write_prefix:"))
		{
			write_prefix = parameter.substring(parameter.indexOf(":") + 1);
			write_prefix = trimStr(write_prefix);
			handled = true;
			return true;
		}

		// ==================== Parametros do leitor ====================
		else if (parameter.startsWith("rf_mode:"))
		{
			const String value = trimStr(parameter.substring(parameter.indexOf(":") + 1));
			if (!is_decimal_string(value) || !rf_mode_is_valid(value.toInt()))
				return false;
			rf_mode = (uint16_t)value.toInt();
			return true;
		}
		else if (parameter.startsWith("read_tid:"))
		{
			read_tid = parameter.endsWith("on");
			return true;
		}
		else if (parameter.startsWith("q_value:"))
		{
			const String value = trimStr(parameter.substring(parameter.indexOf(":") + 1));
			if (!is_decimal_string(value))
				return false;
			q_value = (byte)constrain(value.toInt(), 0, 15);
			return true;
		}
		else if (parameter.startsWith("inv_target:"))
		{
			inv_target = parameter.endsWith("b") || parameter.endsWith("1") ? 1 : 0;
			return true;
		}
		else if (parameter.startsWith("scan_time:"))
		{
			const String value = trimStr(parameter.substring(parameter.indexOf(":") + 1));
			if (!is_decimal_string(value))
				return false;
			scan_time = (byte)constrain(value.toInt(), 0, 255);
			return true;
		}
		else if (parameter.startsWith("inv_mask:"))
		{
			byte mask_mem;
			uint16_t mask_addr;
			String mask_data;
			if (!parse_inventory_mask(parameter.substring(parameter.indexOf(":") + 1), mask_mem, mask_addr, mask_data))
				return false;
			inv_mask_mem = mask_mem;
			inv_mask_addr = mask_addr;
			inv_mask_data = mask_data;
			return true;
		}
		else if (parameter.startsWith("write_retry:"))
		{
			const String value = trimStr(parameter.substring(parameter.indexOf(":") + 1));
			if (!is_decimal_string(value))
				return false;
			write_retry = (byte)constrain(value.toInt(), 0, 7);
			return true;
		}
		else if (parameter.startsWith("write_power:"))
		{
			const String value = trimStr(parameter.substring(parameter.indexOf(":") + 1));
			if (value == "auto")
			{
				write_power = 0;
				return true;
			}
			if (!is_decimal_string(value))
				return false;
			write_power = (byte)constrain(value.toInt(), 0, (int)max_power);
			return true;
		}
		else if (parameter.startsWith("ant_check:"))
		{
			ant_check = parameter.endsWith("on");
			return true;
		}

		return handled;
	}

public:
	void request_save()
	{
		LockGuard lock(config_mutex);
		force_save = true;
	}

	bool initialize()
	{
		if (!config_mutex)
			config_mutex = xSemaphoreCreateMutex();
		return config_mutex != nullptr;
	}

	enum ApplyFlags : uint16_t
	{
		APPLY_NONE = 0,
		APPLY_READER_SETUP = 1 << 0,
		APPLY_CLEAR_TAGS = 1 << 1,
		APPLY_ETHERNET = 1 << 2,
		APPLY_WIFI = 1 << 3,
		APPLY_RESTART_REQUIRED = 1 << 4
	};

	// Canonical configuration view. Secrets are opt-in so network APIs can keep redacting them.
	// remote_safe: usado pelo XGrid; omite o certificado CA (grande e sem utilidade remota)
	// e nunca exporta senhas (vazio em set_config significa "manter atual").
	void get_config(JsonObject data, bool remote_safe = false)
	{
		data["always_send"] = always_send;
		data["ant_check"] = ant_check;
		for (int i = 0; i < ant_qtd; ++i)
		{
			JsonObject item = data.createNestedObject("antenna_" + String(i + 1));
			item["active"] = antena[i].active == 1;
			item["power"] = antena[i].power;
			item["rssi"] = antena[i].rssi;
		}
		data["buzzer_freq"] = buzzer_freq;
		data["buzzer_on"] = buzzer_on;
		data["buzzer_pwm"] = buzzer_pwm;
		data["decode_gtin"] = decode_gtin;
		data["dhcp_on"] = dhcp_on;
		data["gateway_ip"] = gateway_ip;
		data["gpi_start"] = gpi_start;
		data["gpi_stop_delay"] = gpi_stop_delay;
		data["hotspot_name"] = hotspot_name;
		data["hotspot_on"] = hotspot_on;
		data["indicator_time"] = indicator_time;
		data["inv_mask"] = inventory_mask_to_string(inv_mask_mem, inv_mask_addr, inv_mask_data);
		data["inv_target"] = inv_target ? "b" : "a";
		data["keyboard"] = keyboard;
		data["prefix"] = prefix;
		data["protected_inventory_enabled"] = protected_inventory_enabled;
		data["protected_inventory_password"] = remote_safe ? String("") : protected_inventory_password;
		data["q_value"] = q_value;
		data["read_interval"] = read_interval;
		data["read_tid"] = read_tid;
		data["rf_mode"] = rf_mode;
		data["scan_time"] = scan_time;
		data["session"] = session;
		data["simple_send"] = simple_send;
		data["simple_send_format"] = simple_send_format;
		data["start_reading"] = start_reading;
		data["static_ip"] = static_ip;
		data["subnet_mask"] = subnet_mask;
		data["webhook_interval"] = webhook_interval;
		data["webhook_on"] = webhook_on;
		data["webhook_url"] = webhook_url;
		data["wifi_password"] = remote_safe ? String("") : wifi_password;
		data["wifi_ssid"] = wifi_ssid;
		data["write_power"] = write_power == 0 ? "auto" : String(write_power);
		data["write_prefix"] = write_prefix;
		data["write_retry"] = write_retry;
		if (!remote_safe)
			data["xgrid_ca_cert"] = xgrid_ca_cert;
		data["xgrid_keepalive_interval"] = xgrid_keepalive_interval;
		data["xgrid_on"] = xgrid_on;
		// A senha XGrid nunca é exportada; campo vazio em POST mantém a senha salva.
		data["xgrid_password"] = "";
		data["xgrid_refresh_interval"] = xgrid_refresh_interval;
		data["xgrid_url"] = xgrid_url;
		data["xgrid_username"] = xgrid_username;
	}

	JsonObject get_config(JsonDocument &document)
	{
		JsonObject data = document.to<JsonObject>();
		get_config(data);
		return data;
	}

	// Partial update: validates the complete patch before changing any runtime values.
	bool set_config(JsonObjectConst patch, uint16_t &effects, String &error)
	{
		LockGuard lock(config_mutex);
		effects = APPLY_NONE;
		error = "";
		if (patch.isNull() || patch.size() == 0)
		{
			error = "configuration map must not be empty";
			return false;
		}

		bool next_start_reading = start_reading;
		bool next_gpi_start = gpi_start;
		if (patch.containsKey("start_reading"))
		{
			if (!patch["start_reading"].is<bool>())
			{
				error = "start_reading: expected boolean";
				return false;
			}
			next_start_reading = patch["start_reading"].as<bool>();
		}
		if (patch.containsKey("gpi_start"))
		{
			if (!patch["gpi_start"].is<bool>())
			{
				error = "gpi_start: expected boolean";
				return false;
			}
			next_gpi_start = patch["gpi_start"].as<bool>();
		}
		if (next_start_reading && next_gpi_start)
		{
			if (patch.containsKey("start_reading") && !patch.containsKey("gpi_start"))
				next_gpi_start = false;
			else
			{
				error = "start_reading and gpi_start cannot both be enabled";
				return false;
			}
		}

		// First pass validates every key/value, including nested antenna objects.
		for (JsonPairConst pair : patch)
		{
			const String key = pair.key().c_str();
			int antenna_id = 0;
			if (is_antenna_key(key, antenna_id))
			{
				JsonObjectConst item = pair.value().as<JsonObjectConst>();
				if (item.isNull() || item.size() == 0)
				{
					error = key + ": expected object with active, power, and/or rssi";
					return false;
				}
				for (JsonPairConst field : item)
				{
					const String field_name = field.key().c_str();
					if (field_name == "active")
					{
						if (!field.value().is<bool>())
							goto invalid_antenna_value;
					}
					else if (field_name == "power" || field_name == "rssi")
					{
						if (!field.value().is<int>() && !field.value().is<unsigned int>())
							goto invalid_antenna_value;
						const int number = field.value().as<int>();
						if ((field_name == "power" && (number < min_power || number > max_power)) ||
							(field_name == "rssi" && (number < min_rssi || number > 255)))
							goto invalid_antenna_value;
					}
					else
					{
						error = key + ": unknown antenna property";
						return false;
					}
				}
				continue;

			invalid_antenna_value:
				error = key + ": invalid active, power, or rssi value";
				return false;
			}

			String value_text;
			String value_error;
			if (!validate_json_value(key, pair.value(), value_text, value_error))
			{
				error = key + ": " + value_error;
				return false;
			}
		}

		// Apply only after the whole patch passed validation.
		DynamicJsonDocument current_doc(8192 + xgrid_ca_cert.length());
		JsonObject current_config = current_doc.to<JsonObject>();
		get_config(current_config);
		if (patch.containsKey("start_reading") && next_start_reading && !patch.containsKey("gpi_start"))
			gpi_start = false;
		for (JsonPairConst pair : patch)
		{
			const String key = pair.key().c_str();
			int antenna_id = 0;
			if (is_antenna_key(key, antenna_id))
			{
				JsonObjectConst item = pair.value().as<JsonObjectConst>();
				const int index = antenna_id - 1;
				const bool active = item["active"].isNull() ? antena[index].active : item["active"].as<bool>();
				const int power = item["power"].isNull() ? antena[index].power : item["power"].as<int>();
				const int rssi = item["rssi"].isNull() ? antena[index].rssi : item["rssi"].as<int>();
				const JsonObjectConst old_item = current_config[key].as<JsonObjectConst>();
				const bool changed = (!item["active"].isNull() && active != old_item["active"].as<bool>()) ||
									 (!item["power"].isNull() && power != old_item["power"].as<int>()) ||
									 (!item["rssi"].isNull() && rssi != old_item["rssi"].as<int>());
				antena_commands.set_antena(antenna_id, active, power, rssi);
				if (changed)
					effects |= APPLY_READER_SETUP;
				continue;
			}

			String value_text;
			String value_error;
			validate_json_value(key, pair.value(), value_text, value_error); // guaranteed by validation pass
			if (is_password_config_key(key) && value_text.length() == 0)
				continue; // Senha vazia significa "manter atual"; não limpa nem dispara reconfiguração.
			const bool changed = config_value_changed(key, current_config[key], value_text);
			if (!save_parameter(key + ":" + value_text))
			{
				error = key + ": could not apply value";
				return false;
			}

			if (changed && (key == "rf_mode" || key == "q_value" || key == "scan_time" || key == "inv_mask" ||
							key == "write_retry" || key == "write_power" || key == "ant_check" ||
							key == "protected_inventory_enabled" || key == "protected_inventory_password"))
				effects |= APPLY_READER_SETUP;
			if (changed && key == "read_tid")
				effects |= APPLY_CLEAR_TAGS;
			if (changed && (key == "dhcp_on" || key == "static_ip" || key == "gateway_ip" || key == "subnet_mask"))
				effects |= APPLY_ETHERNET;
			if (changed && (key == "wifi_ssid" || key == "wifi_password" ||
							key == "hotspot_on" || key == "hotspot_name"))
				effects |= APPLY_WIFI;
		}
		force_save = true;
		myserial.write("[config] accepted; persistence queued");

		return true;
	}

	// Salva toda a configuração no arquivo
	void save_config()
	{
		const int save_time = 10000; // intervalo mínimo entre salvamentos (ms)
		static unsigned long last_save_time = 0;
		static String old_config = "";
		static bool reserved_capacity = false; // reserva apenas uma vez

		if ((millis() - last_save_time) < save_time && !force_save)
			return;

		LockGuard lock(config_mutex);

		last_save_time = millis();
		force_save = false; // falhas serão tentadas novamente pelo intervalo periódico, sem loop de gravação

		// Na primeira chamada, reservar uma capacidade aproximada para reduzir realocações
		if (!reserved_capacity)
		{
			// Estimativa: ~32 chars por antena + ~512 chars para demais parâmetros
			size_t approx = (size_t)ant_qtd * 32u + 512u;
			new_config.reserve(approx);
			reserved_capacity = true;
		}

		// Limpa o conteúdo mantendo a capacidade reservada
		new_config = "";

		// Monta a configuração atual em uma única string

		// Antenas
		for (int i = 0; i < ant_qtd; i++)
		{
			new_config += "antena:" +
						  String(i + 1) + "," +
						  (antena[i].active ? "on" : "off") + "," +
						  String(antena[i].power) + "," +
						  String(antena[i].rssi) + "\n";
		}

		// Demais parâmetros
		new_config += "session:" + String(session) + "\n";
		new_config += "start_reading:" + String(start_reading ? "on" : "off") + "\n";
		new_config += "gpi_start:" + String(gpi_start ? "on" : "off") + "\n";
		new_config += "gpi_stop_delay:" + String(gpi_stop_delay) + "\n";
		new_config += "always_send:" + String(always_send ? "on" : "off") + "\n";
		new_config += "simple_send:" + String(simple_send ? "on" : "off") + "\n";
		new_config += "simple_send_format:" + simple_send_format + "\n";
		new_config += "hotspot_on:" + String(hotspot_on ? "on" : "off") + "\n";
		new_config += "hotspot_name:" + hotspot_name + "\n";
		new_config += "keyboard:" + String(keyboard ? "on" : "off") + "\n";
		new_config += "buzzer_on:" + String(buzzer_on ? "on" : "off") + "\n";
		new_config += "buzzer_pwm:" + String(buzzer_pwm ? "on" : "off") + "\n";
		new_config += "buzzer_freq:" + String(buzzer_freq) + "\n";
		new_config += "indicator_time:" + String(indicator_time) + "\n";
		new_config += "decode_gtin:" + String(decode_gtin ? "on" : "off") + "\n";
		new_config += "dhcp_on:" + String(dhcp_on ? "on" : "off") + "\n";
		new_config += "static_ip:" + static_ip + "\n";
		new_config += "gateway_ip:" + gateway_ip + "\n";
		new_config += "subnet_mask:" + subnet_mask + "\n";
		new_config += "read_interval:" + String(read_interval) + "\n";
		// Webhook
		new_config += "webhook_on:" + String(webhook_on ? "on" : "off") + "\n";
		new_config += "webhook_url:" + webhook_url + "\n";
		new_config += "webhook_interval:" + String(webhook_interval) + "\n";
		new_config += "xgrid_on:" + String(xgrid_on ? "on" : "off") + "\n";
		new_config += "xgrid_url:" + xgrid_url + "\n";
		new_config += "xgrid_username:" + xgrid_username + "\n";
		new_config += "xgrid_password:" + xgrid_password + "\n";
		String saved_xgrid_ca = xgrid_ca_cert;
		saved_xgrid_ca.replace("\n", "\\n");
		new_config += "xgrid_ca_cert:" + saved_xgrid_ca + "\n";
		new_config += "xgrid_keepalive_interval:" + String(xgrid_keepalive_interval) + "\n";
		new_config += "xgrid_refresh_interval:" + String(xgrid_refresh_interval) + "\n";
		new_config += "prefix:" + prefix + "\n";
		// Protected Inventory
		new_config += "protected_inventory_enabled:" + String(protected_inventory_enabled ? "on" : "off") + "\n";
		new_config += "protected_inventory_password:" + protected_inventory_password + "\n";
		// Wi-Fi
		new_config += "wifi_ssid:" + wifi_ssid + "\n";
		new_config += "wifi_password:" + wifi_password + "\n";

		// write_prefix
		new_config += "write_prefix:" + write_prefix + "\n";

		// Parametros do leitor
		new_config += "rf_mode:" + String(rf_mode) + "\n";
		new_config += "read_tid:" + String(read_tid ? "on" : "off") + "\n";
		new_config += "q_value:" + String(q_value) + "\n";
		new_config += "inv_target:" + String(inv_target ? "b" : "a") + "\n";
		new_config += "scan_time:" + String(scan_time) + "\n";
		new_config += "inv_mask:" + inventory_mask_to_string(inv_mask_mem, inv_mask_addr, inv_mask_data) + "\n";
		new_config += "write_retry:" + String(write_retry) + "\n";
		new_config += "write_power:" + (write_power == 0 ? String("auto") : String(write_power)) + "\n";
		new_config += "ant_check:" + String(ant_check ? "on" : "off") + "\n";

		// Se não mudou, nao precisa gravar; limpa a solicitacao pendente.
		if (new_config == old_config)
		{
			force_save = false;
			return;
		}

		// Reescreve o arquivo de forma atômica
		if (!fs_loaded)
		{
			Serial.println("[config] Filesystem nao montado; ignorando tentativa de salvar configuracao");
			return;
		}
		if (!writeAtomic(new_config))
		{
			Serial.println("[config] Falha ao salvar configuracao");
			return;
		}
		old_config = new_config;
		force_save = false;
	}

	// Carrega a configuração do arquivo
	void get_config()
	{
		// Se filesystem nao estiver montado, nao tenta ler
		if (!fs_loaded)
		{
			Serial.println("[config] Filesystem nao montado; carregamento de configuracao ignorado");
			return;
		}

		bool triedRestore = false;
		int successes = 0;

		// Tenta abrir o arquivo; se nao existir, tenta restaurar de backup
		if (!LittleFS.exists(config_file.c_str()))
		{
			Serial.println("[config] Arquivo de configuracao nao encontrado");
			if (LittleFS.exists("/config.bak"))
			{
				Serial.println("[config] Tentando restaurar de /config.bak");
				if (LittleFS.rename("/config.bak", config_file.c_str()))
				{
					triedRestore = true;
				}
				else
				{
					Serial.println("[config] Falha ao restaurar backup");
				}
			}
			if (!LittleFS.exists(config_file.c_str()))
			{
				// Se nao existe nenhum arquivo de configuracao, cria um padrao
				Serial.println("[config] Nenhuma configuracao encontrada; criando configuracao padrao");
				String defaults = "session:0\nstart_reading:off\n";
				if (!writeAtomic(defaults))
				{
					Serial.println("[config] Falha ao criar arquivo de configuracao padrao");
				}
				return;
			}
		}

		File file_config = LittleFS.open(config_file, "r");
		if (!file_config)
		{
			Serial.println("[config] Falha ao abrir arquivo de configuracao");
			return;
		}

		// Lê todo o conteúdo para validar checksum (se presente)
		String full = file_config.readString();
		file_config.close();

		full.replace("\r", "");
		// Remove quebras finais
		while (full.length() && full.charAt(full.length() - 1) == '\n')
			full.remove(full.length() - 1);

		int lastNl = full.lastIndexOf('\n');
		String lastLine = (lastNl >= 0) ? full.substring(lastNl + 1) : full;
		bool checksumPresent = false;
		uint32_t expectedChk = 0;
		String dataPart = full;
		if (lastLine.startsWith("checksum:"))
		{
			checksumPresent = true;
			String hex = lastLine.substring(9);
			hex = trimStr(hex);
			unsigned long parsed = strtoul(hex.c_str(), NULL, 16);
			expectedChk = (uint32_t)parsed;
			// dataPart inclui a parte anterior com a quebra final
			if (lastNl >= 0)
				dataPart = full.substring(0, lastNl + 1);
			else
				dataPart = String();

			uint32_t calc = adler32(dataPart);
			if (calc != expectedChk)
			{
				Serial.println("[config] Checksum invalido, tentando restaurar backup");
				// tenta restaurar bak se existir
				if (LittleFS.exists("/config.bak"))
				{
					if (LittleFS.rename("/config.bak", config_file.c_str()))
					{
						// abre novo arquivo e substitui full/dataPart
						File f2 = LittleFS.open(config_file, "r");
						if (f2)
						{
							full = f2.readString();
							f2.close();
							full.replace("\r", "");
							while (full.length() && full.charAt(full.length() - 1) == '\n')
								full.remove(full.length() - 1);
							lastNl = full.lastIndexOf('\n');
							lastLine = (lastNl >= 0) ? full.substring(lastNl + 1) : full;
							if (lastLine.startsWith("checksum:"))
							{
								if (lastNl >= 0)
									dataPart = full.substring(0, lastNl + 1);
								else
									dataPart = String();
							}
						}
					}
					else
					{
						Serial.println("[config] Falha ao renomear backup para restauracao");
					}
				}
				else
				{
					// No backup available
				}
			}
		}

		// Agora processa as linhas da parte de dados (sem a linha checksum)
		int start = 0, idx;
		while ((idx = dataPart.indexOf('\n', start)) != -1)
		{
			String line = dataPart.substring(start, idx);
			if (line.length() == 0)
			{
				start = idx + 1;
				continue;
			}

			int colon = line.indexOf(':');
			if (colon <= 0)
			{
				start = idx + 1;
				continue;
			}

			String key = line.substring(0, colon);
			String value = line.substring(colon + 1);
			key.replace(" ", "");
			key.toLowerCase();
			value = trimStr(value);
			String processed = key + ":" + value;
			if (save_parameter(processed))
				successes++;

			start = idx + 1;
		}

		// Resta possivel linha final sem \n
		if (start < dataPart.length())
		{
			String line = dataPart.substring(start);
			int colon = line.indexOf(':');
			if (colon > 0)
			{
				String key = line.substring(0, colon);
				String value = line.substring(colon + 1);
				key.replace(" ", "");
				key.toLowerCase();
				value = trimStr(value);
				String processed = key + ":" + value;
				if (save_parameter(processed))
					successes++;
			}
		}
	}
};
