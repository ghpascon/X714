#line 1 "/home/gabriel/Desktop/_SMARTX/projects/X714/app/reader/reader_commands.h"
// ============================================================================
// Camada de protocolo do leitor UHF (UART)
//
// Frame (host -> leitor):  Len Adr Cmd Data[] CRC_LSB CRC_MSB
//   Len = numero de bytes apos o Len (Adr + Cmd + Data + 2 de CRC)
// Frame (leitor -> host):  Len Adr reCmd Status Data[] CRC_LSB CRC_MSB
// CRC-16: preset 0xFFFF, polinomio 0x8408, calculado desde o Len ate o ultimo byte de Data.
// ============================================================================

// Quantidade de passos da sequencia de setup (ver setup_build_step).
const byte SETUP_STEP_COUNT = 16;
// Tempo maximo que uma operacao de tag pode ficar na fila antes de ser descartada.
const unsigned long TX_QUEUE_MAX_AGE_MS = 10000;
// Silencio (ms) que encerra uma rajada de frames de inventario (status 0x03).
const unsigned long INVENTORY_BURST_GAP_MS = 40;
// Inventarios consecutivos sem resposta ate considerar o leitor travado.
const byte INVENTORY_MAX_TIMEOUTS = 12;

static uint16_t reader_crc16(const byte *data, size_t size)
{
	uint16_t crc = PRESET_VALUE;
	for (size_t i = 0; i < size; i++)
	{
		crc ^= data[i];
		for (int j = 0; j < 8; j++)
		{
			if (crc & 0x0001)
				crc = (crc >> 1) ^ POLYNOMIAL;
			else
				crc = (crc >> 1);
		}
	}
	return crc;
}

static int reader_hex_nibble(char c)
{
	if (c >= '0' && c <= '9')
		return c - '0';
	if (c >= 'a' && c <= 'f')
		return c - 'a' + 10;
	if (c >= 'A' && c <= 'F')
		return c - 'A' + 10;
	return -1;
}

static String reader_hex2(byte value)
{
	const char *digits = "0123456789ABCDEF";
	String out;
	out += digits[(value >> 4) & 0x0F];
	out += digits[value & 0x0F];
	return out;
}

static String reader_hex_string(const byte *data, size_t size)
{
	String out;
	out.reserve(size * 2);
	for (size_t i = 0; i < size; i++)
		out += reader_hex2(data[i]);
	return out;
}

// Descricao do campo Status das respostas do leitor.
static const char *reader_status_name(byte status)
{
	switch (status)
	{
	case 0x00:
		return "OK";
	case 0x01:
		return "INVENTORY_DONE";
	case 0x02:
		return "INVENTORY_TIMEOUT";
	case 0x03:
		return "MORE_DATA";
	case 0x04:
		return "READER_MEMORY_FULL";
	case 0x05:
		return "ACCESS_PASSWORD_ERROR";
	case 0x09:
		return "KILL_FAILED";
	case 0x0A:
		return "KILL_PASSWORD_ZERO";
	case 0x0B:
		return "TAG_CMD_UNSUPPORTED";
	case 0x0C:
		return "ACCESS_PASSWORD_ZERO";
	case 0x0D:
		return "READ_PROTECT_FAILED";
	case 0x0E:
		return "UNLOCK_FAILED";
	case 0x13:
		return "PARAM_STORE_FAILED";
	case 0x14:
		return "MODIFY_FAILED";
	case 0x19:
		return "EAS_FAILED";
	case 0x1A:
		return "CUSTOM_CMD_FAILED";
	case 0x26:
		return "STATISTICS";
	case 0x28:
		return "HEARTBEAT";
	case 0xEF:
		return "TIMEOUT"; // pseudo-status local: leitor nao respondeu
	case 0xF8:
		return "ANTENNA_ERROR";
	case 0xF9:
		return "COMMAND_FAILED";
	case 0xFA:
		return "OPERATION_FAILED";
	case 0xFB:
		return "NO_TAG";
	case 0xFC:
		return "TAG_ERROR";
	case 0xFD:
		return "LENGTH_ERROR";
	case 0xFE:
		return "ILLEGAL_COMMAND";
	case 0xFF:
		return "PARAM_ERROR";
	default:
		return "UNKNOWN";
	}
}

// Codigos de erro retornados pela propria tag (status 0xFC).
static const char *reader_tag_error_name(byte code)
{
	switch (code)
	{
	case 0x00:
		return "OTHER_ERROR";
	case 0x03:
		return "MEMORY_OVERRUN";
	case 0x04:
		return "MEMORY_LOCKED";
	case 0x0B:
		return "INSUFFICIENT_POWER";
	case 0x0F:
		return "UNDEFINED_ERROR";
	default:
		return "UNKNOWN";
	}
}

// Etiqueta (#LABEL:OK / #LABEL:ERROR) das operacoes sobre tags. NULL = comando sem etiqueta.
static const char *reader_op_label(byte cmd)
{
	switch (cmd)
	{
	case 0x02:
	case 0x15:
		return "READ_DATA";
	case 0x03:
	case 0x04:
	case 0x10:
	case 0x16:
		return "TAG_WRITE";
	case 0x05:
		return "KILL";
	case 0x06:
		return "LOCK";
	case 0x07:
		return "ERASE";
	case 0xE9:
		return "TAG_PROTECTED";
	default:
		return NULL;
	}
}

static const char *reader_mem_name(byte mem)
{
	switch (mem)
	{
	case 0:
		return "reserved";
	case 1:
		return "epc";
	case 2:
		return "tid";
	case 3:
		return "user";
	default:
		return "?";
	}
}

// ==================== Frame de comando ====================
// Monta o campo Data[] de um comando. Len e CRC sao calculados em encode().
class ReaderFrame
{
public:
	static const size_t MAX_DATA = 250;

	byte adr;
	byte cmd;
	byte data[MAX_DATA];
	size_t size;
	bool invalid; // true se algum campo nao coube/era invalido
	// Metadados opcionais da operacao (ex.: memoria/endereco lidos), repassados na resposta.
	byte op_mem;
	uint16_t op_addr;
	// Identificacao da operacao (impressa como #TAG_INFO:) e, se for parte de uma sequencia
	// (ex.: #write_lock), o id/passo/total da sequencia. job_id = 0 -> operacao avulsa.
	String op_info;
	byte job_id;
	byte job_step;
	byte job_total;

	ReaderFrame(byte command = 0x00, byte address = 0xFF)
		: adr(address), cmd(command), size(0), invalid(false), op_mem(0xFF), op_addr(0), job_id(0), job_step(0), job_total(0)
	{
	}

	ReaderFrame &u8(byte value)
	{
		if (size < MAX_DATA)
			data[size++] = value;
		else
			invalid = true;
		return *this;
	}

	// Inteiro de 16 bits, byte mais significativo primeiro.
	ReaderFrame &u16(uint16_t value)
	{
		u8((byte)(value >> 8));
		return u8((byte)(value & 0xFF));
	}

	ReaderFrame &bytes(const byte *src, size_t count)
	{
		for (size_t i = 0; i < count; i++)
			u8(src[i]);
		return *this;
	}

	// Acrescenta bytes a partir de uma string hexadecimal (tamanho par).
	ReaderFrame &hex(const String &text)
	{
		if ((text.length() % 2) != 0)
		{
			invalid = true;
			return *this;
		}
		for (unsigned int i = 0; i + 1 < text.length(); i += 2)
		{
			const int hi = reader_hex_nibble(text.charAt(i));
			const int lo = reader_hex_nibble(text.charAt(i + 1));
			if (hi < 0 || lo < 0)
			{
				invalid = true;
				return *this;
			}
			u8((byte)((hi << 4) | lo));
		}
		return *this;
	}

	bool same_as(const ReaderFrame &other) const
	{
		return adr == other.adr && cmd == other.cmd && size == other.size &&
			   memcmp(data, other.data, size) == 0;
	}

	// Serializa o frame completo (Len, Adr, Cmd, Data, CRC). Retorna o total de bytes.
	size_t encode(byte *out) const
	{
		out[0] = (byte)(size + 4);
		out[1] = adr;
		out[2] = cmd;
		if (size > 0)
			memcpy(out + 3, data, size);
		const size_t body = size + 3;
		const uint16_t crc = reader_crc16(out, body);
		out[body] = (byte)(crc & 0xFF);
		out[body + 1] = (byte)((crc >> 8) & 0xFF);
		return body + 2;
	}
};

// ==================== Fila de envio ====================
// Operacoes de tag (escrita, lock, kill...) entram na fila e so saem quando o link
// esta livre, evitando que colidam com um inventario em andamento.
class ReaderTxQueue
{
public:
	static const int DEPTH = 6;

	// dedupe: ignora o frame se um identico ja estiver na fila (retorna true).
	bool push(const ReaderFrame &frame, bool dedupe = false)
	{
		if (dedupe)
		{
			for (int i = 0; i < _count; i++)
			{
				if (_items[(_head + i) % DEPTH].same_as(frame))
					return true;
			}
		}
		if (_count >= DEPTH)
			return false;
		const int slot = (_head + _count) % DEPTH;
		_items[slot] = frame;
		_queued_ms[slot] = millis();
		_count++;
		return true;
	}

	bool pop(ReaderFrame &out, unsigned long &queued_ms)
	{
		if (_count == 0)
			return false;
		out = _items[_head];
		queued_ms = _queued_ms[_head];
		_head = (_head + 1) % DEPTH;
		_count--;
		return true;
	}

	int size() const { return _count; }
	// Remove da fila os frames restantes de uma sequencia (quando um passo falha).
	void drop_job(byte id)
	{
		int kept = 0;
		for (int i = 0; i < _count; i++)
		{
			const int src = (_head + i) % DEPTH;
			if (_items[src].job_id == id)
				continue;
			const int dst = (_head + kept) % DEPTH;
			if (dst != src)
			{
				_items[dst] = _items[src];
				_queued_ms[dst] = _queued_ms[src];
			}
			kept++;
		}
		_count = kept;
	}
	void clear()
	{
		_head = 0;
		_count = 0;
	}

private:
	ReaderFrame _items[DEPTH];
	unsigned long _queued_ms[DEPTH];
	int _head = 0;
	int _count = 0;
};

static ReaderTxQueue reader_tx_queue;

// ==================== Base de comandos ====================
// Base virtual compartilhada por todas as classes do leitor: nao guarda estado
// proprio (todo estado fica em vars.h), entao pode ser herdada varias vezes.
class commands_reader
{
public:
	unsigned int uiCrc16Cal(unsigned char const *pucY, unsigned char ucX)
	{
		return reader_crc16(pucY, ucX);
	}

	static unsigned long reply_timeout_for(byte cmd)
	{
		switch (cmd)
		{
		case 0x01: // inventario: respeita o tempo maximo configurado (ScanTime)
			return 250UL + (unsigned long)scan_time * 100UL;
		case 0x02:
		case 0x03:
		case 0x04:
		case 0x05:
		case 0x06:
		case 0x07:
		case 0x10:
		case 0x15:
		case 0x16:
		case 0xE9: // operacoes de tag podem repetir varias vezes no leitor
			return 3000UL;
		default:
			return 500UL;
		}
	}

	// Envia o frame ao leitor. wait_answer=true trava o link ate a resposta (ou timeout).
	bool send_frame(const ReaderFrame &frame, bool wait_answer = true)
	{
		if (frame.invalid)
		{
			myserial.write("#ERROR:Invalid reader frame (cmd " + reader_hex2(frame.cmd) + ")");
			return false;
		}

		byte out[ReaderFrame::MAX_DATA + 5];
		const size_t total = frame.encode(out);

		if (debug_mode)
			myserial.write("[ DEBUG ] -> " + reader_hex_string(out, total));

		Serial2.write(out, total);

		if (wait_answer)
		{
			answer_rec = false;
			expected_reply_cmd = frame.cmd;
			last_wait_cmd_sent_ms = millis();
			reply_timeout_ms = reply_timeout_for(frame.cmd);
			last_valid_frame_ms = 0;
			current_op_mem = frame.op_mem;
			current_op_addr = frame.op_addr;
			current_op_info = frame.op_info;
			current_job_id = frame.job_id;
			current_job_step = frame.job_step;
			current_job_total = frame.job_total;
		}
		return true;
	}

	// Coloca o frame na fila; sera enviado quando o link estiver livre.
	bool enqueue_frame(const ReaderFrame &frame, bool dedupe = false, bool quiet = false)
	{
		if (frame.invalid)
		{
			if (!quiet)
				myserial.write("#ERROR:Invalid reader frame (cmd " + reader_hex2(frame.cmd) + ")");
			return false;
		}
		if (!reader_tx_queue.push(frame, dedupe))
		{
			if (!quiet)
				myserial.write("#ERROR:Reader busy (queue full)");
			return false;
		}
		return true;
	}

	// Envia o proximo frame da fila. Retorna true se enviou algum.
	bool process_tx_queue()
	{
		ReaderFrame frame;
		unsigned long queued_ms = 0;
		while (reader_tx_queue.pop(frame, queued_ms))
		{
			if (millis() - queued_ms > TX_QUEUE_MAX_AGE_MS)
			{
				current_op_info = frame.op_info;
				current_job_id = frame.job_id;
				current_job_step = frame.job_step;
				current_job_total = frame.job_total;
				report_op_failure(frame.cmd, 0xF9);
				continue;
			}
			return send_frame(frame, true);
		}
		return false;
	}

	// Libera o link: nenhuma resposta pendente.
	void link_release()
	{
		answer_rec = true;
		expected_reply_cmd = 0x00;
		last_wait_cmd_sent_ms = 0;
		last_valid_frame_ms = 0;
	}

	// Reinicia a sequencia de setup apos perda de comunicacao.
	void restart_setup_after_timeout()
	{
		myserial.write("#TIMEOUT");
		link_release();
		setup_done = false;
		step = 0;
		setup_fail_count = 0;
		setup_retry_after_ms = 0;
		inventory_timeouts = 0;
		setup_transition_until_ms = millis() + 120;
		// Descarta bytes antigos da UART para nao corromper o primeiro frame do setup.
		request_clear_serial_buffers = true;
	}

	// Passos que podem ser ignorados (com aviso) se o leitor rejeitar o comando.
	static bool setup_step_optional(byte s)
	{
		switch (s)
		{
		case 5:	 // tag focus
		case 6:	 // protected inventory
		case 7:	 // ant check
		case 8:	 // reader time
		case 9:	 // ant pulse
		case 10: // retry write
		case 11: // query parameters
		case 12: // write power
		case 13: // rf mode
			return true;
		default:
			return false;
		}
	}

	// Processa a resposta de um passo do setup (cmd ja confere com o esperado).
	// status 0xEF = o leitor nao respondeu (timeout local).
	//  - Passo opcional: pulado (com aviso) apos 2 falhas.
	//  - Passo obrigatorio: se o leitor RESPONDEU com erro, tambem e pulado apos 2 falhas (o leitor esta
	//    vivo; travar aqui impediria o equipamento de iniciar). Sem resposta nenhuma, continua tentando
	//    (a perda de link e tratada em check_reader_connection).
	void setup_on_ack(byte cmd, byte status)
	{
		if (status == 0x00)
		{
			step++;
			setup_fail_count = 0;
			return;
		}

		setup_fail_count++;
		const bool replied = (status != 0xEF);
		if (!replied && setup_fail_count == 1)
			myserial.write("#SETUP_NO_REPLY:step=" + String(step) + ":cmd=" + reader_hex2(cmd));

		if (setup_fail_count >= 2 && (replied || setup_step_optional(step)))
		{
			myserial.write("#SETUP_WARN:step=" + String(step) + ":cmd=" + reader_hex2(cmd) + ":" + reader_status_name(status) + " (skipped)");
			step++;
			setup_fail_count = 0;
			return;
		}
		// Evita laco apertado de comando/erro: espera um pouco antes de repetir o passo.
		setup_retry_after_ms = millis() + 300;
	}

	// ----- Relatorio de resultados -----
	void report_reader_error(byte cmd, byte status, int tag_error = -1)
	{
		String message = "#READER_ERROR:" + reader_hex2(cmd) + ":" + reader_hex2(status) + ":" + reader_status_name(status);
		if (tag_error >= 0)
			message += ":" + reader_hex2((byte)tag_error) + ":" + reader_tag_error_name((byte)tag_error);
		myserial.write(message);
	}

	// Falha de uma operacao: #LABEL:ERROR (se houver etiqueta) + detalhe #READER_ERROR.
	void report_op_failure(byte cmd, byte status, int tag_error = -1)
	{
		const char *label = reader_op_label(cmd);
		if (label)
			myserial.write("#" + String(label) + ":ERROR");
		report_reader_error(cmd, status, tag_error);
		if (label)
			report_op_context(false);
	}

	// Depois do resultado de uma operacao de tag: identifica a tag/operacao (#TAG_INFO) e
	// acompanha sequencias (#WRITE_LOCK:OK no ultimo passo; em falha cancela os passos restantes).
	void report_op_context(bool ok)
	{
		if (current_op_info.length() > 0)
			myserial.write("#TAG_INFO:" + current_op_info);
		if (current_job_id == 0)
			return;
		if (!ok)
		{
			myserial.write("#WRITE_LOCK:ERROR:step=" + String(current_job_step) + "/" + String(current_job_total));
			reader_tx_queue.drop_job(current_job_id);
			current_job_id = 0;
		}
		else if (current_job_step >= current_job_total)
		{
			myserial.write("#WRITE_LOCK:OK");
			current_job_id = 0;
		}
	}
};
