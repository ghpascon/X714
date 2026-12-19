#line 1 "/home/gabriel/Desktop/_SMARTX/projects/X714/app/reader/reader_serial.h"
// ============================================================================
// Recepcao serial do leitor: montagem de frames, validacao de CRC, controle do
// link (qual resposta estamos aguardando) e tratamento de cada tipo de resposta.
// ============================================================================

class serial_reader : public reader_write_commands
{
public:
    void check_serial()
    {
        unsigned long now = millis();

        // Frame incompleto parado por mais de 100ms: descarta (sera detectado por timeout do link).
        if (rx_size > 0 && (now - last_byte_ms) > 100)
        {
            rx_size = 0;
            expected_size = 0;
        }

        int incoming;
        while ((incoming = next_rx_byte()) >= 0)
        {
            now = millis();
            const byte current = (byte)incoming;

            if (rx_size == 0)
            {
                // Len + 1 = tamanho total do frame (menor frame de resposta: 6 bytes)
                expected_size = ((int)current) + 1;
                if (expected_size < 6 || expected_size > (int)sizeof(rx_buffer))
                {
                    expected_size = 0;
                    continue;
                }
            }

            rx_buffer[rx_size++] = current;
            last_byte_ms = now;

            if (expected_size > 0 && rx_size == expected_size)
            {
                if (is_valid_frame(rx_buffer, rx_size))
                {
                    handle_frame(rx_buffer, rx_size);
                    rx_size = 0;
                    expected_size = 0;
                }
                else
                {
                    resync_after_bad_frame();
                }
            }
        }

        check_link_timeouts();
    }

    void clear_serial_buffers()
    {
        rx_size = 0;
        expected_size = 0;
        last_byte_ms = 0;
        replay_len = 0;
        replay_pos = 0;
        link_release();
        while (Serial2.available())
            Serial2.read();
    }

private:
    byte rx_buffer[256];
    int rx_size = 0;
    int expected_size = 0;
    unsigned long last_byte_ms = 0;
    // Bytes devolvidos para reprocessamento apos um frame com CRC invalido.
    byte replay_buf[512];
    int replay_len = 0;
    int replay_pos = 0;

    int next_rx_byte()
    {
        if (replay_pos < replay_len)
            return replay_buf[replay_pos++];
        replay_len = 0;
        replay_pos = 0;
        if (Serial2.available())
            return Serial2.read();
        return -1;
    }

    // CRC invalido: o primeiro byte provavelmente nao era um inicio de frame. Descarta-o e
    // reprocessa os demais, para recuperar um frame valido que tenha vindo logo depois.
    void resync_after_bad_frame()
    {
        const int keep = rx_size - 1;
        const int remaining = replay_len - replay_pos;
        if (remaining > 0)
            memmove(replay_buf + keep, replay_buf + replay_pos, remaining);
        if (keep > 0)
            memcpy(replay_buf, rx_buffer + 1, keep);
        replay_len = keep + remaining;
        replay_pos = 0;
        rx_size = 0;
        expected_size = 0;
    }

    bool is_valid_frame(const byte *frame, int frame_size)
    {
        if (frame == NULL || frame_size < 6)
            return false;

        const uint16_t crc = reader_crc16(frame, frame_size - 2);
        return frame[frame_size - 2] == (byte)(crc & 0xFF) && frame[frame_size - 1] == (byte)((crc >> 8) & 0xFF);
    }

    // ==================== Link ====================

    // Chamado a cada frame valido: decide se ele e a resposta aguardada.
    void link_on_frame(byte cmd, byte status)
    {
        if (answer_rec || expected_reply_cmd == 0x00)
            return; // nada aguardando (resposta de comando fire-and-forget ou atrasada)

        const bool protocol_error = (cmd == 0x00 && (status == 0xFD || status == 0xFE));
        if (cmd != expected_reply_cmd && !protocol_error)
            return; // resposta de outro comando: nao libera o link

        // Inventario com status 0x03: ainda vem mais frames. A rajada termina com outro status
        // ou com silencio (ver check_link_timeouts).
        if (expected_reply_cmd == 0x01 && status == 0x03 && setup_done)
        {
            last_valid_frame_ms = millis();
            return;
        }

        const byte replied_cmd = expected_reply_cmd;
        if (!setup_done)
            setup_on_ack(replied_cmd, status);
        if (replied_cmd == 0x01)
            inventory_timeouts = 0;
        link_release();
    }

    void check_link_timeouts()
    {
        if (answer_rec || expected_reply_cmd == 0x00)
            return;

        const unsigned long now = millis();

        // Rajada de inventario (status 0x03) sem frame final: fecha apos um curto silencio.
        if (last_valid_frame_ms > 0)
        {
            if (now - last_valid_frame_ms > INVENTORY_BURST_GAP_MS)
            {
                inventory_timeouts = 0;
                link_release();
            }
            return;
        }

        if (now - last_wait_cmd_sent_ms <= reply_timeout_ms)
            return;

        const byte cmd = expected_reply_cmd;

        if (!setup_done)
        {
            // Passo do setup sem resposta: tenta de novo (opcionais sao pulados apos 2 falhas).
            setup_on_ack(cmd, 0xEF);
            link_release();
            return;
        }

        if (cmd == 0x01)
        {
            link_release();
            inventory_timeouts++;
            if (inventory_timeouts >= INVENTORY_MAX_TIMEOUTS)
                restart_setup_after_timeout();
            return;
        }

        report_op_failure(cmd, 0xEF);
        restart_setup_after_timeout();
    }

    // ==================== Tratamento de frames ====================

    void handle_frame(const byte *frame, int size)
    {
        const byte cmd = frame[2];
        const byte status = frame[3];
        const byte *data = frame + 4;
        const int data_len = size - 6; // Len, Adr, reCmd, Status, CRC(2)

        last_rx_valid_ms = millis();

        if (debug_mode)
            myserial.write("[ DEBUG ] <- " + reader_hex_string(frame, size));

        handle_reply(cmd, status, data, data_len);
        link_on_frame(cmd, status);
    }

    void handle_reply(byte cmd, byte status, const byte *data, int data_len)
    {
        // Inventario: sempre processado (inclui frames atrasados de um inventario anterior).
        if (cmd == 0x01)
        {
            handle_inventory(status, data, data_len);
            return;
        }

        const bool pending_match = (!answer_rec && cmd == expected_reply_cmd);

        // ---- Setup: so precisamos dos dados do comando 0x21 ----
        if (!setup_done)
        {
            if (cmd == 0x21 && status == 0x00 && pending_match && step == 0)
                parse_reader_info(data, data_len, false);
            return;
        }

        // ---- Erro de protocolo (comprimento invalido / comando ilegal) ----
        if (cmd == 0x00 && (status == 0xFD || status == 0xFE))
        {
            if (!answer_rec && expected_reply_cmd != 0x00)
                report_op_failure(expected_reply_cmd, status);
            return;
        }

        // ---- Falha reportada pelo leitor ----
        if (status != 0x00)
        {
            if (status == 0x26 || status == 0x28)
                return; // estatistica / heartbeat: nao sao erros
            if (pending_match || reader_op_label(cmd) != NULL)
            {
                const int tag_error = (status == 0xFC && data_len >= 1) ? (int)data[0] : -1;
                report_op_failure(cmd, status, tag_error);
            }
            return;
        }

        // ---- Sucesso ----
        switch (cmd)
        {
        case 0x02:
        case 0x15:
        {
            String read_hex = reader_hex_string(data, data_len);
            read_hex.toLowerCase();
            myserial.write("#READ_DATA:OK:" + String(reader_mem_name(current_op_mem)) + ";" + String(current_op_addr) + ";" + read_hex);
            break;
        }
        case 0x03:
        case 0x04:
        case 0x10:
        case 0x16:
            myserial.write("#TAG_WRITE:OK");
            break;
        case 0x05:
            myserial.write("#KILL:OK");
            break;
        case 0x06:
            myserial.write("#LOCK:OK");
            break;
        case 0x07:
            myserial.write("#ERASE:OK");
            break;
        case 0xE9:
            myserial.write("#TAG_PROTECTED:OK");
            break;
        case 0x92:
            handle_temperature(data, data_len);
            break;
        case 0x91:
            if (data_len >= 1)
                myserial.write("#RETURN_LOSS:" + String(current_op_addr) + ":" + String(data[0]));
            break;
        case 0x7F:
            if (data_len >= 2)
                myserial.write("#RF_MODE_READER:" + String(((uint16_t)data[0] << 8) | data[1]));
            else if (data_len == 1)
                myserial.write("#RF_MODE_READER:" + String(data[0]));
            break;
        case 0x21:
            parse_reader_info(data, data_len, true);
            break;
        default:
            break;
        }
        if (reader_op_label(cmd) != NULL)
            report_op_context(true);
    }

    // Resposta do comando 0x21 (12 bytes):
    // Version(2) Type Tr_Type dmaxfre dminfre Power Scntm Ant Res Res CheckAnt
    void parse_reader_info(const byte *data, int data_len, bool print)
    {
        if (data_len < 3)
            return;

        reader_info.valid = true;
        reader_info.fw_major = data[0];
        reader_info.fw_minor = data[1];
        reader_info.type = data[2];
        reader_info.protocols = data_len > 3 ? data[3] : 0;
        reader_info.freq_max = data_len > 4 ? data[4] : 0;
        reader_info.freq_min = data_len > 5 ? data[5] : 0;
        reader_info.power = data_len > 6 ? data[6] : 0;
        reader_info.scan_time = data_len > 7 ? data[7] : 0;
        reader_info.ant_mask = data_len > 8 ? data[8] : 0;
        reader_info.check_ant = data_len > 11 ? data[11] : 0;

        if (!print)
        {
            // Mantem a regra original: o nibble baixo do Type indica leitor de 1 antena.
            one_ant = (reader_info.type & 0x0F) == 1;
            myserial.write("#ONE_ANT:" + String(one_ant));
            return;
        }

        myserial.write("#READER_INFO:fw=" + String(reader_info.fw_major) + "." + String(reader_info.fw_minor) +
                       ";type=" + reader_hex2(reader_info.type) +
                       ";protocols=" + reader_hex2(reader_info.protocols) +
                       ";freq_max=" + reader_hex2(reader_info.freq_max) +
                       ";freq_min=" + reader_hex2(reader_info.freq_min) +
                       ";power=" + String(reader_info.power) +
                       ";scan_time=" + String(reader_info.scan_time) +
                       ";ant=" + reader_hex2(reader_info.ant_mask) +
                       ";check_ant=" + String(reader_info.check_ant));
    }

    // Resposta 0x92: PlusMinus(1 = positiva) Temp
    void handle_temperature(const byte *data, int data_len)
    {
        if (data_len < 1)
            return;
        const byte value = data[data_len - 1];
        const bool negative = (data_len >= 2 && data[0] == 0x00);
        temperatura = value;
        myserial.write("#TEMPERATURA:" + String(negative ? "-" : "") + String(value, DEC));
    }

    // ==================== Inventario ====================

    // Dados: Ant(mascara) Num { lenbyte, tag[n], RSSI [, fase+freq(7) se bit6] } ...
    void handle_inventory(byte status, const byte *data, int data_len)
    {
        if (!setup_done)
            return; // descarta frames de inventario durante o setup

        if (status == 0xF8)
        {
            myserial.write("#ANT_ERROR: ");
            return;
        }
        if (status < 0x01 || status > 0x04 || data_len < 2)
            return;

        byte ant = last_inventory_ant;
        switch (data[0])
        {
        case 0x01:
            ant = 1;
            break;
        case 0x02:
            ant = 2;
            break;
        case 0x04:
            ant = 3;
            break;
        case 0x08:
            ant = 4;
            break;
        default:
            break;
        }

        const int tag_count = data[1];
        int pos = 2;
        for (int i = 0; i < tag_count; i++)
        {
            if (pos >= data_len)
                break;
            const byte len_byte = data[pos++];
            const bool has_fast_id = (len_byte & 0x80) != 0;
            const bool has_phase = (len_byte & 0x40) != 0;
            const int tag_len = len_byte & 0x3F;
            const int block_end = pos + tag_len + 1 + (has_phase ? 7 : 0);
            if (block_end > data_len)
                break;

            handle_inventory_tag(data + pos, tag_len, has_fast_id, data[pos + tag_len], ant);
            pos = block_end;
        }
    }

    void handle_inventory_tag(const byte *tag, int tag_len, bool has_fast_id, byte raw_rssi, byte ant)
    {
        String epc;
        String tid;

        if (has_fast_id)
        {
            // EPC + TID (12 bytes). EPC vazio -> tag sem EPC util (zeros).
            if (tag_len < 12)
                return;
            const int epc_len = tag_len - 12;
            if (epc_len > 0 && (epc_len < 2 || epc_len > 12 || (epc_len % 2) != 0))
                return;
            if (tag[epc_len] != 0xE2)
                return; // TID de tag Gen2 sempre comeca com 0xE2
            tid = reader_hex_string(tag + epc_len, 12);
            epc = (epc_len == 0) ? String("000000000000000000000000") : reader_hex_string(tag, epc_len);
        }
        else
        {
            if (read_tid)
                return; // esperava TID (FastID): frame sem TID nao serve
            if (tag_len < 2 || tag_len > 12 || (tag_len % 2) != 0)
                return;
            epc = reader_hex_string(tag, tag_len);
        }

        const int rssi = abs(128 - (int)raw_rssi);
        epc.toLowerCase();
        tid.toLowerCase();

        const String target = tag_commands.add_tag(epc, tid, ant, rssi);
        if (target.length() > 0)
        {
            // Escrita automatica por prefixo: seleciona pela TID (ou pelo EPC se nao houver TID).
            if (tid.length() > 0)
                write_tag(target, "00000000", "tid", tid, true);
            else
                write_tag(target, "00000000", "epc", epc, true);
        }
    }
};
