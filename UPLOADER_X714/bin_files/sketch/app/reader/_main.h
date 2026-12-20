#line 1 "/home/gabriel/Desktop/_SMARTX/projects/X714/app/reader/_main.h"
#include "vars.h"
#include "reader_commands.h"
#include "reader_periodic.h"
#include "reader_read_commands.h"
#include "reader_tag_ops.h"
#include "reader_write_commands.h"
#include "reader_serial.h"
#include "reader_setup.h"
#include "reader_verifications.h"
#include "protected_mode.h"

class READER : public serial_reader, public reader_read_on_commands, public periodic_commands_reader, public reader_verifications, public protected_mode
{
public:
	void setup()
	{
		Serial2.begin(115200, SERIAL_8N1, rx_reader_module, tx_reader_module);
		delay(300);
		// flush
		while (Serial2.available())
			Serial2.read();
	}

	void functions()
	{
		if (setup_pending && millis() - last_command_ms >= SETUP_IDLE_MS)
			setup_reader(); // zera setup_pending

		check_update_antena();
		check_serial();
		reader_verify();
		if (request_clear_serial_buffers)
		{
			clear_serial_buffers();
			request_clear_serial_buffers = false;
		}

		if (!setup_done && setup_transition_until_ms > 0)
		{
			if (millis() < setup_transition_until_ms)
				return;

			// End of transition window: discard trailing inventory frames so
			// the first setup command starts on a clean serial state.
			clear_serial_buffers();
			setup_transition_until_ms = 0;
		}

		// Aguardando resposta do leitor
		if (!answer_rec)
			return;

		if (!setup_done)
		{
			config_reader();
			return;
		}

		// Operacoes de tag pendentes (escrita, lock, kill...) tem prioridade sobre o inventario
		if (process_tx_queue())
			return;

		clear_tags_no_read();

		if (read_on)
			read_on_functions();
	}

	// Agenda o setup: roda quando ficar 1 s sem receber comandos (ou ao chegar #setup_reader)
	void request_setup()
	{
		setup_pending = true;
		last_command_ms = millis();
		myserial.write("[reader] setup scheduled; applying after 1s without commands");
	}

	void setup_reader()
	{
		setup_pending = false;
		setup_done = false;
		step = 0x00;
		setup_fail_count = 0;
		setup_retry_after_ms = 0;
		inventory_timeouts = 0;
		// Discard any bytes from the previous session so they
		// don't corrupt the first frame of the new setup sequence.
		// This also releases the link, so setup can start immediately even if
		// we were waiting for a response that is now irrelevant.
		clear_serial_buffers();
		// Brief guard window to let in-flight inventory frames settle before
		// issuing setup command step 0.
		setup_transition_until_ms = millis() + 120;
		Serial2.flush();
		Serial2.end();
		delay(100);
		setup();
	}

	// Envia o proximo passo da sequencia de setup. O avanco do passo acontece quando a
	// resposta chega (setup_on_ack, em reader_commands.h).
	void config_reader()
	{
		static byte last_step = 0;
		if (last_step != step)
		{
			last_step = step;
			myserial.write("#STEP:" + String(step));
		}

		// Passo que falhou: espera um pouco antes de repetir
		if (millis() < setup_retry_after_ms)
			return;

		ReaderFrame frame;
		if (!setup_build_step(step, frame))
		{
			finish_setup();
			return;
		}

		send_frame(frame, true);
	}

	void finish_setup()
	{
		myserial.write("#SETUP_DONE");
		myserial.write("#NAME:" + get_esp_name());
		myserial.write("#VERSION:" + String(VERSION));
		myserial.write("#POWER:" + pins.get_power_supply_state());
		setup_done = true;
		had_valid_frame = true; // confirmed reader speaks 115200: skip baud-change on reconnect
		reconnect_count = 0;
		setup_transition_until_ms = 0;
		setup_fail_count = 0;
		inventory_timeouts = 0;
		link_release();
	}

	void check_update_antena()
	{
		if (!antena_commands.need_update_antena)
			return;

		antena_commands.need_update_antena = false;

		if (setup_done)
		{
			// Restart setup so the new antenna settings are applied.
			setup_reader();
		}
		// If setup is already running, antena[].power was updated in-place;
		// the antenna power step will read the latest value when it runs.
		// Restarting now would only cause cascading restarts on rapid changes.
	}

	void periodic_reader_loop()
	{
		const int periodic_time = 120000;
		static unsigned long current_periodic_time = -periodic_time;
		if (millis() - current_periodic_time < periodic_time)
			return;
		current_periodic_time = millis();
		get_temp();
	}

	void clear_tags_no_read()
	{
		const unsigned long clear_time = 300000;
		static unsigned long current_clear_time = millis();
		static int last_tag_count = -1;
		const int current_count = tag_commands.tagCount();
		if (current_count != last_tag_count)
		{
			last_tag_count = current_count;
			current_clear_time = millis();
		}

		if (millis() - current_clear_time >= clear_time)
		{
			tag_commands.clear_tags();
			current_clear_time = millis();
		}
	}

	void read_on_functions()
	{
		static unsigned long last_read_on_time = 0;
		unsigned long now = millis();
		if (now - last_read_on_time >= read_interval)
		{
			last_read_on_time = now;
			band_hop_if_due();
			read_on_command();
		}
	}
};
