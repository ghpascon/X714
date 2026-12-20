#line 1 "/home/gabriel/Desktop/_SMARTX/projects/X714/app/reader/reader_verifications.h"
class reader_verifications : public virtual setup_commands_reader
{
public:
	void reader_verify()
	{
		check_read();
		check_reader_connection();
		reset_no_read();
	}

	void check_read()
	{
		static bool last_read = false;
		if (last_read == read_on)
			return;

		last_read = read_on;

		myserial.write("#READ:" + String(read_on ? "ON" : "OFF"));

		if (read_on)
		{
			tag_commands.clear_tags();
		}
		else
		{
			clear_buffer();
		}
	}

	void try_change_baudrate()
	{
		const int max_reconnect_attempts = 3;
		// If the reader has already exchanged valid frames at 115200, the
		// disconnection is transient — not a baudrate mismatch.
		// Reinitialise Serial2 at the current baud and let normal setup retry.
		// After several failed reconnects, restart the ESP32 as a last resort.
		if (had_valid_frame)
		{
			if (reconnect_count > max_reconnect_attempts)
			{
				myserial.write("#RECONNECT_FAILED: restart");
				delay(100);
				ESP.restart();
			}

			reconnect_count++;
			myserial.write("#RECONNECT_115200 (" + String(reconnect_count) + "/" + String(max_reconnect_attempts) + ")");
			Serial2.end();
			delay(50);
			Serial2.begin(115200, SERIAL_8N1, rx_reader_module, tx_reader_module);
			delay(100);
			while (Serial2.available())
				Serial2.read();
			return;
		}

		// Sends baud-change command at the old baud, waits for response and reports result.
		myserial.write("#TRY_CHANGE_BAUDRATE");

		const int BAUD_OLD = 57600;					   // current baud
		const int BAUD_NEW = 115200;				   // desired baud
		const int BAUD_PARAM = 0x06;				   // per docs: 6 => 115200
		const unsigned long RESPONSE_TIMEOUT_MS = 800; // wait for response at old baud
		const unsigned long BETWEEN_BYTE_TIMEOUT_MS = 100;
		const int MAX_ATTEMPTS = 2;

		ReaderFrame baud_frame(0x28);
		baud_frame.u8((byte)BAUD_PARAM);

		// Try a couple times to be more robust
		for (int attempt = 0; attempt < MAX_ATTEMPTS; ++attempt)
		{
			// Ensure serial is at the old baud to send command and receive reply
			Serial2.end();
			delay(100);
			Serial2.begin(BAUD_OLD, SERIAL_8N1, rx_reader_module, tx_reader_module);
			delay(200);

			// Drain any stray bytes
			while (Serial2.available())
				Serial2.read();

			// Envia o comando sem armar espera de resposta (a resposta e lida aqui mesmo)
			send_frame(baud_frame, false);
			Serial2.flush();

			// Wait and parse incoming frame (simple one-shot parser similar to check_serial())
			byte rx_buffer[64];
			int rx_size = 0;
			int expected_size = 0;
			unsigned long start_ms = millis();
			unsigned long last_byte_ms = 0;
			bool got_valid_response = false;

			while (millis() - start_ms < RESPONSE_TIMEOUT_MS)
			{
				if (Serial2.available())
				{
					byte cur = Serial2.read();
					unsigned long now = millis();
					if (rx_size == 0)
					{
						expected_size = ((int)cur) + 1; // frames use len + 1 convention
						if (expected_size < 5 || expected_size > (int)sizeof(rx_buffer))
						{
							expected_size = 0; // invalid start, discard
							continue;
						}
						// store first byte
					}

					rx_buffer[rx_size++] = cur;
					last_byte_ms = now;

					if (expected_size > 0 && rx_size == expected_size)
					{
						// validate CRC
						uint16_t crc = reader_crc16(rx_buffer, rx_size - 2);
						byte rcrc1 = crc & 0xFF;
						byte rcrc2 = (crc >> 8) & 0xFF;
						if (rx_buffer[rx_size - 2] == rcrc1 && rx_buffer[rx_size - 1] == rcrc2)
						{
							// Resposta do comando 0x28 (Len Adr reCmd Status ...) com Status = 0x00
							if (rx_size >= 6 && rx_buffer[2] == 0x28 && rx_buffer[3] == 0x00)
							{
								got_valid_response = true;
							}
						}

						break; // stop waiting once a frame is complete (valid or not)
					}
				}
				else
				{
					delay(5);
					// optional: break if a long gap between bytes
					if (rx_size > 0 && (millis() - last_byte_ms) > BETWEEN_BYTE_TIMEOUT_MS)
						break;
				}
			}

			if (got_valid_response)
			{
				// Switch host to new baud so next communications use it
				Serial2.end();
				delay(100);
				Serial2.begin(BAUD_NEW, SERIAL_8N1, rx_reader_module, tx_reader_module);
				delay(200);
				// drain any garbage after switching
				while (Serial2.available())
					Serial2.read();

				myserial.write("change_baudrate_ok");
				return;
			}
			else
			{
				// try again unless this was the last attempt
				if (attempt + 1 < MAX_ATTEMPTS)
				{
					myserial.write("change_baudrate_retry");
					delay(200);
					continue;
				}
				else
				{
					myserial.write("change_baudrate_nok");
					// Sem resposta a 57600: volta para 115200 e deixa o setup tentar de novo.
					// (O ciclo 115200 -> 57600 se repete enquanto o leitor nao responder.)
					Serial2.end();
					delay(50);
					Serial2.begin(BAUD_NEW, SERIAL_8N1, rx_reader_module, tx_reader_module);
					delay(100);
					while (Serial2.available())
						Serial2.read();
					return;
				}
			}
		}
	}

	void check_reader_connection()
	{
		const unsigned long timeout_reader_connection = 4000;
		// Ultimo instante em que o leitor foi visto vivo (setup concluido ou qualquer frame valido).
		// Comeca no primeiro uso, para dar 4 s a 115200 antes de tentar trocar o baudrate.
		static unsigned long last_alive_ms = 0;
		const unsigned long now = millis();

		if (last_alive_ms == 0)
			last_alive_ms = now;

		if (setup_done)
		{
			last_alive_ms = now;
			reconnect_count = 0; // reset on healthy setup
			return;
		}

		// Leitor respondendo (mesmo com erro em algum passo do setup): link vivo, nao e problema de baudrate.
		if (last_rx_valid_ms > last_alive_ms)
			last_alive_ms = last_rx_valid_ms;

		// Janela de transicao do setup: ainda nao ha o que avaliar.
		if (setup_transition_until_ms > 0)
			return;

		if (now - last_alive_ms > timeout_reader_connection)
		{
			try_change_baudrate();
			restart_setup_after_timeout();
			last_alive_ms = millis();
		}
	}

	void reset_no_read()
	{
		const int timeout_no_read = 1800000;
		// Se o equipamento inicializar com leitura desligada, conte a inatividade
		// desde a primeira verificação, não desde millis()==0 (boot).
		static unsigned long current_timeout_no_read = millis();
		if (read_on)
			current_timeout_no_read = millis();
		if (millis() - current_timeout_no_read > timeout_no_read)
		{
			myserial.write("[reader] idle for 30 minutes; restarting ESP32");
			delay(100);
			ESP.restart();
		}
	}
};
