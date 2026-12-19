#line 1 "/home/gabriel/Desktop/_SMARTX/projects/X714/app/myserial_check/serial_reader_commands.h"
// ============================================================================
// Comandos seriais de configuracao do leitor e de operacoes sobre tags.
// Todos chegam em minusculo (check_commands converte o comando inteiro).
// handle_reader_command() retorna true se reconheceu o comando.
// ============================================================================

class serial_port_reader_commands
{
public:
    bool handle_reader_command(const String &cmd)
    {
        // ---------------- Configuracao do leitor ----------------
        if (cmd.startsWith("#rf_mode:"))
        {
            const String value = payload_of(cmd);
            if (!is_decimal_string(value) || !rf_mode_is_valid(value.toInt()))
            {
                myserial.write("#ERROR:Invalid rf_mode (use #rf_modes to list valid values)");
                return true;
            }
            rf_mode = (uint16_t)value.toInt();
            myserial.write("#RF_MODE:" + String(rf_mode));
            reader_module.request_setup();
        }
        else if (cmd == "#get_rf_mode")
        {
            myserial.write("#RF_MODE:" + String(rf_mode));
            reader_module.request_rf_mode(); // resposta: #RF_MODE_READER:<n> (valor ativo no leitor)
        }
        else if (cmd == "#rf_modes")
        {
            String list = "#RF_MODES:";
            for (int i = 0; i < RF_MODE_COUNT; i++)
                list += String(i == 0 ? "" : ",") + String(RF_MODE_TABLE[i].id);
            myserial.write(list);
        }
        else if (cmd == "#rf_modes_info")
        {
            for (int i = 0; i < RF_MODE_COUNT; i++)
                myserial.write("#RF_MODE_INFO:" + String(RF_MODE_TABLE[i].id) + "=" + String(RF_MODE_TABLE[i].desc));
            myserial.write("#RF_MODE_INFO:END");
        }
        else if (cmd.startsWith("#read_tid:"))
        {
            bool value;
            if (!parse_on_off(payload_of(cmd), value))
            {
                myserial.write("#ERROR:Invalid read_tid (on/off)");
                return true;
            }
            if (value != read_tid)
            {
                read_tid = value;
                tag_commands.clear_tags(); // a chave das tags muda (TID <-> EPC)
            }
            myserial.write("#READ_TID:" + String(read_tid ? "on" : "off"));
        }
        else if (cmd.startsWith("#q_value:"))
        {
            const String value = payload_of(cmd);
            if (!is_decimal_string(value) || value.toInt() > 15)
            {
                myserial.write("#ERROR:Invalid q_value (0..15)");
                return true;
            }
            q_value = (byte)value.toInt();
            myserial.write("#Q_VALUE:" + String(q_value));
        }
        else if (cmd.startsWith("#inv_target:"))
        {
            const String value = payload_of(cmd);
            if (value == "a" || value == "0")
                inv_target = 0;
            else if (value == "b" || value == "1")
                inv_target = 1;
            else
            {
                myserial.write("#ERROR:Invalid inv_target (a/b)");
                return true;
            }
            myserial.write("#INV_TARGET:" + String(inv_target ? "B" : "A"));
        }
        else if (cmd.startsWith("#scan_time:"))
        {
            const String value = payload_of(cmd);
            if (!is_decimal_string(value) || value.toInt() > 255)
            {
                myserial.write("#ERROR:Invalid scan_time (0..255, x100ms)");
                return true;
            }
            scan_time = (byte)value.toInt();
            myserial.write("#SCAN_TIME:" + String(scan_time));
        }
        else if (cmd.startsWith("#inv_mask:"))
        {
            byte mask_mem;
            uint16_t mask_addr;
            String mask_data;
            if (!parse_inventory_mask(payload_of(cmd), mask_mem, mask_addr, mask_data))
            {
                myserial.write("#ERROR:Invalid inv_mask (use off, <epc|tid|user>;<hex> or <epc|tid|user>;<addr_bits>;<hex>)");
                return true;
            }
            inv_mask_mem = mask_mem;
            inv_mask_addr = mask_addr;
            inv_mask_data = mask_data;
            myserial.write("#INV_MASK:" + inventory_mask_to_string(inv_mask_mem, inv_mask_addr, inv_mask_data));
        }
        else if (cmd.startsWith("#write_retry:"))
        {
            const String value = payload_of(cmd);
            if (!is_decimal_string(value) || value.toInt() > 7)
            {
                myserial.write("#ERROR:Invalid write_retry (0..7)");
                return true;
            }
            write_retry = (byte)value.toInt();
            myserial.write("#WRITE_RETRY:" + String(write_retry));
            reader_module.request_setup();
        }
        else if (cmd.startsWith("#write_power:"))
        {
            const String value = payload_of(cmd);
            if (value == "auto")
                write_power = 0;
            else if (is_decimal_string(value) && value.toInt() <= (long)max_power)
                write_power = (byte)value.toInt();
            else
            {
                myserial.write("#ERROR:Invalid write_power (auto or dBm up to " + String(max_power) + ")");
                return true;
            }
            myserial.write("#WRITE_POWER:" + write_power_text());
            reader_module.request_setup();
        }
        else if (cmd.startsWith("#ant_check:"))
        {
            bool value;
            if (!parse_on_off(payload_of(cmd), value))
            {
                myserial.write("#ERROR:Invalid ant_check (on/off)");
                return true;
            }
            ant_check = value;
            myserial.write("#ANT_CHECK:" + String(ant_check ? "on" : "off"));
            reader_module.request_setup();
        }
        else if (cmd.startsWith("#read_interval:"))
        {
            const String value = payload_of(cmd);
            if (!is_decimal_string(value) || value.toInt() < 50)
            {
                myserial.write("#ERROR:Invalid read_interval (minimum 50 ms)");
                return true;
            }
            read_interval = (int)value.toInt();
            myserial.write("#READ_INTERVAL:" + String(read_interval));
        }
        else if (cmd == "#get_read_interval")
        {
            myserial.write("#READ_INTERVAL:" + String(read_interval));
        }
        else if (cmd == "#get_config")
        {
            // Todas as variaveis configuraveis (exceto senhas), uma por linha: #CFG:chave=valor
            for (int i = 0; i < ant_qtd; i++)
                myserial.write("#CFG:antena_" + String(i + 1) + "=" + String(antena[i].active ? "on" : "off") + "," + String(antena[i].power) + "," + String(antena[i].rssi));
            myserial.write("#CFG:session=" + String(session));
            myserial.write("#CFG:start_reading=" + onoff(start_reading));
            myserial.write("#CFG:gpi_start=" + onoff(gpi_start));
            myserial.write("#CFG:gpi_stop_delay=" + String(gpi_stop_delay));
            myserial.write("#CFG:always_send=" + onoff(always_send));
            myserial.write("#CFG:simple_send=" + onoff(simple_send));
            myserial.write("#CFG:simple_send_format=" + simple_send_format);
            myserial.write("#CFG:keyboard=" + onoff(keyboard));
            myserial.write("#CFG:decode_gtin=" + onoff(decode_gtin));
            myserial.write("#CFG:buzzer_on=" + onoff(buzzer_on));
            myserial.write("#CFG:buzzer_pwm=" + onoff(buzzer_pwm));
            myserial.write("#CFG:buzzer_freq=" + String(buzzer_freq));
            myserial.write("#CFG:indicator_time=" + String(indicator_time));
            myserial.write("#CFG:read_interval=" + String(read_interval));
            myserial.write("#CFG:hotspot_on=" + onoff(hotspot_on));
            myserial.write("#CFG:hotspot_name=" + hotspot_name);
            myserial.write("#CFG:dhcp_on=" + onoff(dhcp_on));
            myserial.write("#CFG:static_ip=" + static_ip);
            myserial.write("#CFG:gateway_ip=" + gateway_ip);
            myserial.write("#CFG:subnet_mask=" + subnet_mask);
            myserial.write("#CFG:wifi_ssid=" + wifi_ssid);
            myserial.write("#CFG:webhook_on=" + onoff(webhook_on));
            myserial.write("#CFG:webhook_url=" + webhook_url);
            myserial.write("#CFG:webhook_interval=" + String(webhook_interval));
            myserial.write("#CFG:prefix=" + prefix);
            myserial.write("#CFG:write_prefix=" + write_prefix);
            myserial.write("#CFG:protected_inventory=" + onoff(protected_inventory_enabled));
            myserial.write("#CFG:rf_mode=" + String(rf_mode));
            myserial.write("#CFG:read_tid=" + onoff(read_tid));
            myserial.write("#CFG:q_value=" + String(q_value));
            myserial.write("#CFG:inv_target=" + String(inv_target ? "b" : "a"));
            myserial.write("#CFG:scan_time=" + String(scan_time));
            myserial.write("#CFG:inv_mask=" + inventory_mask_to_string(inv_mask_mem, inv_mask_addr, inv_mask_data));
            myserial.write("#CFG:write_retry=" + String(write_retry));
            myserial.write("#CFG:write_power=" + write_power_text());
            myserial.write("#CFG:ant_check=" + onoff(ant_check));
            myserial.write("#CFG:END");
        }
        else if (cmd == "#get_inventory_config")
        {
            myserial.write("#INVENTORY_CONFIG:rf_mode=" + String(rf_mode) +
                           ";read_tid=" + String(read_tid ? "on" : "off") +
                           ";q_value=" + String(q_value) +
                           ";target=" + String(inv_target ? "b" : "a") +
                           ";scan_time=" + String(scan_time) +
                           ";mask=" + inventory_mask_to_string(inv_mask_mem, inv_mask_addr, inv_mask_data) +
                           ";session=" + String(session));
        }
        else if (cmd == "#get_reader_config")
        {
            myserial.write("#RF_MODE:" + String(rf_mode));
            myserial.write("#READ_TID:" + String(read_tid ? "on" : "off"));
            myserial.write("#Q_VALUE:" + String(q_value));
            myserial.write("#INV_TARGET:" + String(inv_target ? "B" : "A"));
            myserial.write("#SCAN_TIME:" + String(scan_time));
            myserial.write("#INV_MASK:" + inventory_mask_to_string(inv_mask_mem, inv_mask_addr, inv_mask_data));
            myserial.write("#SESSION:" + String(session));
            myserial.write("#WRITE_RETRY:" + String(write_retry));
            myserial.write("#WRITE_POWER:" + write_power_text());
            myserial.write("#ANT_CHECK:" + String(ant_check ? "on" : "off"));
        }
        else if (cmd == "#get_reader_info")
        {
            reader_module.request_reader_info();
        }
        else if (cmd == "#get_temp")
        {
            reader_module.get_temp();
        }

        // ---------------- Operacoes sobre tags ----------------
        else if (cmd.startsWith("#read_data:"))
        {
            String f[6];
            if (split_fields(payload_of(cmd), f, 6) != 6)
            {
                myserial.write("#ERROR:Usage #read_data:<mem>;<addr_words>;<words>;<pwd>;<epc|tid>;<value>");
                return true;
            }
            const int mem = reader_module.parse_mem_bank(f[0]);
            if (mem < 0)
            {
                myserial.write("#READ_DATA:ERROR:invalid memory bank (reserved, epc, tid, user)");
                return true;
            }
            reader_module.read_data((byte)mem, number_or_invalid(f[1]), number_or_invalid(f[2]), f[3], f[4], f[5]);
        }
        else if (cmd.startsWith("#write_block:"))
        {
            String f[6];
            if (split_fields(payload_of(cmd), f, 6) != 6)
            {
                myserial.write("#ERROR:Usage #write_block:<mem>;<addr_words>;<hexdata>;<pwd>;<epc|tid>;<value>");
                return true;
            }
            const int mem = reader_module.parse_mem_bank(f[0]);
            if (mem < 0)
            {
                myserial.write("#TAG_WRITE:ERROR:invalid memory bank (reserved, epc, user)");
                return true;
            }
            reader_module.write_block((byte)mem, number_or_invalid(f[1]), f[2], f[3], f[4], f[5]);
        }
        else if (cmd.startsWith("#lock:"))
        {
            String f[6];
            const int count = split_fields(payload_of(cmd), f, 6);
            const bool confirmed = (count == 6 && f[5] == "confirm");
            if (count != 5 && !confirmed)
            {
                myserial.write("#ERROR:Usage #lock:<area>;<protect>;<pwd>;<epc|tid>;<value>[;confirm]");
                return true;
            }
            const int area = reader_module.parse_lock_area(f[0]);
            const int protect = reader_module.parse_lock_protect(f[1]);
            reader_module.lock_tag(area, protect, f[2], f[3], f[4], confirmed);
        }
        else if (cmd.startsWith("#kill:"))
        {
            String f[5];
            const int count = split_fields(payload_of(cmd), f, 5);
            const bool confirmed = (count == 4 && f[3] == "confirm");
            if (count != 3 && !confirmed)
            {
                myserial.write("#ERROR:Usage #kill:<kill_pwd>;<epc|tid>;<value>;confirm");
                return true;
            }
            reader_module.kill_tag(f[0], f[1], f[2], confirmed);
        }
        else if (cmd.startsWith("#erase:"))
        {
            String f[6];
            if (split_fields(payload_of(cmd), f, 6) != 6)
            {
                myserial.write("#ERROR:Usage #erase:<mem>;<addr_words>;<words>;<pwd>;<epc|tid>;<value>");
                return true;
            }
            const int mem = reader_module.parse_mem_bank(f[0]);
            if (mem < 0)
            {
                myserial.write("#ERASE:ERROR:invalid memory bank (reserved, epc, user)");
                return true;
            }
            reader_module.erase_data((byte)mem, number_or_invalid(f[1]), number_or_invalid(f[2]), f[3], f[4], f[5]);
        }
        else if (cmd.startsWith("#write_lock:"))
        {
            // #write_lock:<new_epc>;<cur_pwd>;<epc|tid>;<value>;<new_pwd>[;<areas>]   areas: epc,access,user (padrao epc,access)
            String f[7];
            const int count = split_fields(payload_of(cmd), f, 7);
            if (count != 5 && count != 6)
            {
                myserial.write("#ERROR:Usage #write_lock:<new_epc>;<cur_pwd>;<epc|tid>;<value>;<new_pwd>[;<epc,access,user>]");
                return true;
            }
            const int areas = parse_write_lock_areas(count == 6 ? f[5] : String("epc,access"));
            reader_module.write_lock(f[0], f[1], f[2], f[3], f[4], areas);
        }
        else
        {
            return false;
        }
        return true;
    }

private:
    // "epc,access,user" (qualquer subconjunto, separado por virgula ou +) -> mascara de bits; 0 = invalido.
    static int parse_write_lock_areas(String text)
    {
        text.replace('+', ',');
        int mask = 0;
        int start = 0;
        while (start <= (int)text.length())
        {
            int comma = text.indexOf(',', start);
            if (comma < 0)
                comma = text.length();
            String item = text.substring(start, comma);
            item.trim();
            if (item == "epc")
                mask |= 1;
            else if (item == "access")
                mask |= 2;
            else if (item == "user")
                mask |= 4;
            else
                return 0;
            start = comma + 1;
        }
        return mask;
    }

    static String payload_of(const String &cmd)
    {
        String value = cmd.substring(cmd.indexOf(':') + 1);
        value.trim();
        return value;
    }

    static String onoff(bool value)
    {
        return value ? String("on") : String("off");
    }

    static String write_power_text()
    {
        return write_power == 0 ? String("auto") : String(write_power);
    }

    // Numero decimal ou -1 (invalido, rejeitado pela validacao da operacao).
    static int number_or_invalid(const String &text)
    {
        return is_decimal_string(text) ? (int)text.toInt() : -1;
    }

    // Separa por ';'. Retorna a quantidade de campos, ou -1 se exceder max_fields.
    static int split_fields(const String &payload, String *fields, int max_fields)
    {
        int count = 0;
        int start = 0;
        while (count < max_fields)
        {
            const int sep = payload.indexOf(';', start);
            if (sep < 0)
            {
                fields[count++] = payload.substring(start);
                return count;
            }
            fields[count++] = payload.substring(start, sep);
            start = sep + 1;
        }
        return -1;
    }
};
