#line 1 "/home/gabriel/Desktop/_SMARTX/projects/X714/app/myserial_check/_main.h"
#include "vars.h"
#include "serial_write_commands.h"
#include "serial_reader_commands.h"

class MySerialCheck : private serial_port_write, private serial_port_reader_commands
{
public:
    void loop()
    {
        // Lê o input da serial
        String cmd = myserial.check_serial();
        cmd = sanitize_cmd_input(cmd);

        if (cmd.length() > 0)
        {
            // Se for um set_cmd, envia tudo de uma vez
            String command_prefix = cmd;
            command_prefix.toLowerCase();
            if (command_prefix.startsWith("#set_cmd:") || command_prefix.startsWith("#set_config:"))
            {
                check_commands(cmd);
                if (is_configuration_command(command_prefix))
                    config_file_commands.request_save();
                return; // não continua separando
            }

            int startIndex = 0;
            int separatorIndex = cmd.indexOf('#');
            bool last_cmd = false;
            // Loop para processar todos os comandos separados por '#'
            while (true)
            {
                separatorIndex = cmd.indexOf('#', startIndex + 1);
                if (separatorIndex == -1)
                {
                    separatorIndex = cmd.length();
                    last_cmd = true;
                }
                String current_command = cmd.substring(startIndex, separatorIndex);
                check_commands(current_command); // Processa o comando
                if (is_configuration_command(current_command))
                    config_file_commands.request_save();
                startIndex = separatorIndex;
                if (last_cmd)
                    break;
            }
        }
    }

private:
    bool is_configuration_command(String cmd)
    {
        cmd.toLowerCase();
        cmd.trim();
        return cmd.startsWith("#set_config:") || cmd.startsWith("#set_cmd:") ||
               cmd.startsWith("#prefix:") || cmd.startsWith("#set_ant:") ||
               cmd.startsWith("#session:") || cmd.startsWith("#read_power:") ||
               cmd.startsWith("#buzzer:") || cmd.startsWith("#buzzer_pwm:") ||
               cmd.startsWith("#set_buzzer_freq:") || cmd.startsWith("#set_indicator_time:") ||
               cmd.startsWith("#gpi_stop_delay:") || cmd.startsWith("#decode_gtin:") ||
               cmd.startsWith("#start_reading:") || cmd.startsWith("#gpi_start:") ||
               cmd.startsWith("#always_send:") || cmd.startsWith("#simple_send:") ||
               cmd.startsWith("#simple_send_format:") || cmd.startsWith("#keyboard:") ||
               cmd.startsWith("readmode") || cmd.startsWith("initreadtag:") ||
               cmd.startsWith("readpower:") || cmd.startsWith("gen2session:") ||
               cmd.startsWith("#protected_mode:") || cmd.startsWith("#protected_inventory:") ||
               cmd.startsWith("#hotspot_name:") || cmd.startsWith("#hotspot") ||
               cmd.startsWith("#dhcp:") || cmd.startsWith("#static_ip:") ||
               cmd.startsWith("#gateway_ip:") || cmd.startsWith("#subnet_mask:") ||
               cmd.startsWith("#wifi_ssid:") || cmd.startsWith("#wifi_password:") ||
               cmd.startsWith("#webhook:") || cmd.startsWith("#webhook_url:") ||
               cmd.startsWith("#webhook_interval:") || cmd.startsWith("#write_prefix:") ||
               cmd.startsWith("#rf_mode:") || cmd.startsWith("#read_tid:") ||
               cmd.startsWith("#q_value:") || cmd.startsWith("#inv_target:") ||
               cmd.startsWith("#scan_time:") || cmd.startsWith("#inv_mask:") ||
               cmd.startsWith("#write_retry:") || cmd.startsWith("#write_power:") ||
               cmd.startsWith("#xgrid_on:") || cmd.startsWith("#xgrid_url:") ||
               cmd.startsWith("#xgrid_username:") || cmd.startsWith("#xgrid_password:") ||
               cmd.startsWith("#xgrid_ca_cert:") || cmd.startsWith("#xgrid_keepalive_interval:") ||
               cmd.startsWith("#xgrid_refresh_interval:") ||
               cmd.startsWith("#ant_check:") || cmd.startsWith("#read_interval:");
    }

    String sanitize_cmd_input(const String &input)
    {
        String sanitized;
        sanitized.reserve(input.length());

        for (size_t i = 0; i < input.length(); i++)
        {
            uint8_t c = (uint8_t)input.charAt(i);

            if (c == '\r' || c == '\n' || c == '\0')
                continue;

            if (c == '\t')
                c = ' ';

            if (c < 32 || c == 127 || c > 126)
                continue;

            sanitized += (char)c;
        }

        sanitized.trim();
        return sanitized;
    }

    void apply_config_effects(uint16_t effects)
    {
        if (effects & CONFIG_FILE::APPLY_CLEAR_TAGS)
            tag_commands.clear_tags();
        if (effects & CONFIG_FILE::APPLY_READER_SETUP)
            reader_module.request_setup();
        if (effects & CONFIG_FILE::APPLY_ETHERNET)
            connection.setup();
        if (effects & CONFIG_FILE::APPLY_WIFI)
        {
            connection.configure_wifi();
            myserial.write("[config] Wi-Fi/AP runtime settings applied");
        }
    }

    void change_password_cmd(String cmd)
    {
        if (!cmd.startsWith("#change_password:"))
        {
            myserial.write("#ERROR:Invalid command prefix");
            return;
        }

        String payload = cmd.substring(17); // remove "#change_password:"

        const int p1 = payload.indexOf(';');
        if (p1 == -1)
        {
            myserial.write("#ERROR:Invalid parameters count");
            return;
        }
        const int p2 = payload.indexOf(';', p1 + 1);
        if (p2 != -1 && payload.indexOf(';', p2 + 1) != -1)
        {
            myserial.write("#ERROR:Invalid parameters count");
            return;
        }

        String epc = payload.substring(0, p1);
        String new_password = (p2 == -1) ? payload.substring(p1 + 1) : payload.substring(p1 + 1, p2);
        String old_password = (p2 == -1) ? "00000000" : payload.substring(p2 + 1);

        // Validate EPC (24 hex chars)
        if (epc.length() != 24 || !validateHex(epc, 24))
        {
            myserial.write("#ERROR:Invalid EPC");
            return;
        }

        // Validate new password (8 hex chars)
        if (new_password.length() != 8 || !validateHex(new_password, 8))
        {
            myserial.write("#ERROR:Invalid new password");
            return;
        }

        // Validate old password (8 hex chars)
        if (old_password.length() != 8 || !validateHex(old_password, 8))
        {
            myserial.write("#ERROR:Invalid old password");
            return;
        }

        reader_module.change_password(epc, new_password, old_password);
    }

    void protected_mode_cmd(String cmd)
    {
        if (!cmd.startsWith("#protected_mode:"))
        {
            myserial.write("#ERROR:Invalid command prefix");
            return;
        }

        String payload = cmd.substring(16); // remove "#protected_mode:"

        const int p1 = payload.indexOf(';');
        const int p2 = (p1 == -1) ? -1 : payload.indexOf(';', p1 + 1);
        if (p1 == -1 || p2 == -1 || payload.indexOf(';', p2 + 1) != -1)
        {
            myserial.write("#ERROR:Missing parameters");
            return;
        }

        String epc = payload.substring(0, p1);
        String password = payload.substring(p1 + 1, p2);
        String enable_str = payload.substring(p2 + 1);
        enable_str.toLowerCase();

        // Validate EPC (24 hex chars)
        if (epc.length() % 4 != 0 || !validateHex(epc, epc.length()))
        {
            myserial.write("#ERROR:Invalid EPC");
            return;
        }

        // Validate password (8 hex chars)
        if (password.length() != 8 || !validateHex(password, 8))
        {
            myserial.write("#ERROR:Invalid password");
            return;
        }

        // Validate enable parameter
        if (enable_str != "on" && enable_str != "off" && enable_str != "true" && enable_str != "false")
        {
            myserial.write("#ERROR:Invalid enable parameter");
            return;
        }

        bool enable = (enable_str == "on" || enable_str == "true");
        // mudar a senha antes (usando senha padrão como old_password)
        reader_module.change_password(epc, password);

        reader_module.protected_mode_tag(epc, password, enable);
    }

    void protected_inventory_cmd(String cmd)
    {
        if (!cmd.startsWith("#protected_inventory:"))
        {
            myserial.write("#ERROR:Invalid command prefix");
            return;
        }

        String payload = cmd.substring(21); // remove "#protected_inventory:"

        const int p1 = payload.indexOf(';');
        if (p1 != -1 && payload.indexOf(';', p1 + 1) != -1)
        {
            myserial.write("#ERROR:Invalid parameters count");
            return;
        }

        String enable_str = (p1 == -1) ? payload : payload.substring(0, p1);
        enable_str.toLowerCase();
        String password = (p1 == -1) ? protected_inventory_password : payload.substring(p1 + 1);
        password.trim();
        if (password.length() == 0)
            password = protected_inventory_password;

        // Validate enable parameter
        if (enable_str != "on" && enable_str != "off" && enable_str != "true" && enable_str != "false")
        {
            myserial.write("#ERROR:Invalid enable parameter");
            return;
        }

        // Password will be validated inside protected_inventory function
        bool enable = (enable_str == "on" || enable_str == "true");

        if (password.length() > 0)
        {
            if (!validateHex(password, 8))
            {
                myserial.write("#ERROR:Invalid protected inventory password");
                return;
            }
            protected_inventory_password = password;
        }
        // Senha omitida/vazia mantém o valor salvo; enabled continua atualizável.
        protected_inventory_enabled = enable;

        // enable + password
        myserial.write(String(enable) + " " + password);

        reader_module.protected_inventory(enable, password);
    }

    bool handle_xgrid_config_command(const String &original_cmd, const String &normalized_cmd)
    {
        const char *keys[] = {
            "xgrid_on", "xgrid_url", "xgrid_username", "xgrid_password", "xgrid_ca_cert",
            "xgrid_keepalive_interval", "xgrid_refresh_interval"};
        const bool boolean_key = normalized_cmd.startsWith("#xgrid_on:");
        const bool numeric_key = normalized_cmd.startsWith("#xgrid_keepalive_interval:") ||
                                 normalized_cmd.startsWith("#xgrid_refresh_interval:");

        const char *matched_key = nullptr;
        for (const char *key : keys)
        {
            const String prefix = String("#") + key + ":";
            if (normalized_cmd.startsWith(prefix))
            {
                matched_key = key;
                break;
            }
        }
        if (!matched_key)
            return false;

        const int colon = original_cmd.indexOf(':');
        String value = colon >= 0 ? original_cmd.substring(colon + 1) : "";
        value.trim();

        DynamicJsonDocument patch(4608);
        if (boolean_key)
        {
            value.toLowerCase();
            if (value == "on" || value == "true" || value == "1")
                patch[matched_key] = true;
            else if (value == "off" || value == "false" || value == "0")
                patch[matched_key] = false;
            else
            {
                myserial.write("#XGRID:ERROR:xgrid_on expects on/off");
                return true;
            }
        }
        else if (numeric_key)
        {
            if (!is_decimal_string(value))
            {
                myserial.write("#XGRID:ERROR:interval expects an integer");
                return true;
            }
            patch[matched_key] = value.toInt();
        }
        else
        {
            patch[matched_key] = value;
        }

        uint16_t effects = CONFIG_FILE::APPLY_NONE;
        String error;
        if (!config_file_commands.set_config(patch.as<JsonObjectConst>(), effects, error))
        {
            myserial.write("#XGRID:ERROR:" + error);
            return true;
        }
        apply_config_effects(effects);

        if (String(matched_key) == "xgrid_password")
            myserial.write(String("#XGRID:OK:xgrid_password=") + (value.length() ? "CONFIGURED" : "UNCHANGED"));
        else if (String(matched_key) == "xgrid_ca_cert")
            myserial.write(String("#XGRID:OK:xgrid_ca_cert=") + (xgrid_ca_cert.length() ? "CONFIGURED" : "EMPTY"));
        else
            myserial.write(String("#XGRID:OK:") + matched_key + "=" + value);
        return true;
    }

public:
    void check_commands(String cmd)
    {
        cmd = sanitize_cmd_input(cmd);
        String original_cmd = cmd; // Keep the original command
        cmd.toLowerCase();
        cmd.trim();
        if (cmd.length() == 0)
            return;
        last_command_ms = millis();

        if (handle_xgrid_config_command(original_cmd, cmd))
            return;

        if (cmd.startsWith("#set_config:"))
        {
            String json = original_cmd.substring(original_cmd.indexOf(':') + 1);
            json.trim();
            DynamicJsonDocument doc(8192);
            const DeserializationError parse_error = deserializeJson(doc, json);
            if (parse_error || !doc.is<JsonObject>())
            {
                myserial.write("#SET_CONFIG:ERROR:invalid JSON object");
                return;
            }

            uint16_t effects = CONFIG_FILE::APPLY_NONE;
            String error;
            if (!config_file_commands.set_config(doc.as<JsonObjectConst>(), effects, error))
            {
                myserial.write("#SET_CONFIG:ERROR:" + error);
                return;
            }

            apply_config_effects(effects);
            myserial.write(String("#SET_CONFIG:OK") + ((effects & CONFIG_FILE::APPLY_RESTART_REQUIRED) ? ":RESTART_REQUIRED" : ""));
            return;
        }

        // ================= Comandos Gerais =================
        if (cmd == "#ping" || cmd == "ping")
        {
            myserial.write("#PONG");
        }
        else if (cmd == "#read:on" || cmd == "readtag on")
        {
            read_on = true;
        }
        else if (cmd == "#read:off" || cmd == "readtag off")
        {
            read_on = false;
        }
        else if (cmd == "#get_tags")
        {
            tag_commands.tag_data_display();
        }
        else if (cmd == "#get_tags_all")
        {
            tag_commands.tag_data_display_all();
        }
        else if (cmd == "#clear")
        {
            tag_commands.clear_tags();
        }
        else if (cmd.startsWith("#write:"))
        {
            write_tag_cmd(cmd);
        }
        else if (cmd.startsWith("#change_password:"))
        {
            change_password_cmd(cmd);
        }
        else if (cmd == "#get_state")
        {
            myserial.write(read_on ? "#READING" : "#IDLE");
        }
        else if (cmd == "#get_xgrid_status")
        {
            xgrid_emit_serial_status();
        }
        else if (cmd == "#get_power")
        {
            myserial.write("#ANT_POWER:" + String(antena[0].power));
        }
        else if (cmd == "#get_session")
        {
            myserial.write("#SESSION:" + String(session));
        }
        else if (cmd == "#restart")
        {
            ESP.restart();
        }
        else if (cmd == "#get_serial")
        {
            myserial.write("#SERIAL:" + get_esp_name());
        }
        else if (cmd == "#get_info")
        {
            myserial.write("#NAME:" + get_esp_name());
            myserial.write("#BT_MAC:" + get_bt_mac());
            myserial.write("#ETH_MAC:" + String(ETH.macAddress()));
            myserial.write("#IP:" + get_connected_ip());
            myserial.write("#VERSION:" + String(VERSION));
            myserial.write("#POWER:" + pins.get_power_supply_state());
        }

        // ================= Comandos de Configuração =================
        else if (cmd.startsWith("#prefix:"))
        {
            String v = cmd.substring(String("#prefix:").length());
            v.trim();
            prefix = v;
            myserial.write("#PREFIX:" + prefix);
        }
        else if (cmd == "#get_prefix")
        {
            myserial.write("#PREFIX:" + prefix);
        }

        // ================= Comandos do Set_cmd migrados =================
        else if (cmd.startsWith("#set_ant:"))
        {
            // Formato: #set_ant:n,active,power,rssi
            String ant_cmd = cmd.substring(9);
            const String sep = ",";
            int idx = ant_cmd.indexOf(sep);
            if (idx == -1)
            {
                myserial.write("#ERROR:Invalid command format (use #set_ant:n,on/off,power,rssi)");
                return;
            }
            int current_ant = ant_cmd.substring(0, idx).toInt();
            ant_cmd = ant_cmd.substring(idx + 1);
            idx = ant_cmd.indexOf(sep);
            if (idx == -1)
            {
                myserial.write("#ERROR:Invalid command format (use #set_ant:n,on/off,power,rssi)");
                return;
            }
            String current_active = ant_cmd.substring(0, idx);
            ant_cmd = ant_cmd.substring(idx + 1);
            idx = ant_cmd.indexOf(sep);
            if (idx == -1)
            {
                myserial.write("#ERROR:Invalid command format (use #set_ant:n,on/off,power,rssi)");
                return;
            }
            byte current_power = ant_cmd.substring(0, idx).toInt();
            ant_cmd = ant_cmd.substring(idx + 1);
            byte current_rssi = ant_cmd.toInt();
            current_power = constrain(current_power, min_power, max_power);
            current_rssi = max(current_rssi, min_rssi);
            antena_commands.set_antena(current_ant, current_active == "on", current_power, current_rssi);
            myserial.write("#ANT_CONFIGURED:" + String(current_ant) + "," + String(current_active == "on" ? "on" : "off") + "," + String(current_power) + "," + String(current_rssi));
        }
        else if (cmd.startsWith("#session:"))
        {
            String val = cmd.substring(9);
            session = val.toInt();
            if (session > max_session)
                session = 0x00;
            myserial.write("#SESSION:" + String(session));
        }
        else if (cmd.startsWith("#read_power:"))
        {
            String val = cmd.substring(12);
            antena_commands.set_power_all(val.toInt());
            myserial.write("#POWER:" + String(val.toInt()));
        }
        else if (cmd.startsWith("#buzzer:"))
        {
            buzzer_on = cmd.endsWith("on");
            myserial.write("#BUZZER:" + String(buzzer_on ? "on" : "off"));
        }
        else if (cmd.startsWith("#buzzer_pwm:"))
        {
            buzzer_pwm = cmd.endsWith("on");
            myserial.write("#BUZZER_PWM:" + String(buzzer_pwm ? "on" : "off"));
        }
        else if (cmd.startsWith("#set_buzzer_freq:"))
        {
            String val = cmd.substring(17);
            buzzer_freq = constrain(val.toInt(), min_buzzer_freq, max_buzzer_freq);
            myserial.write("#BUZZER_FREQ:" + String(buzzer_freq));
        }
        else if (cmd == "#get_buzzer_freq")
        {
            myserial.write("#BUZZER_FREQ:" + String(buzzer_freq));
        }
        else if (cmd.startsWith("#set_indicator_time:"))
        {
            String val = cmd.substring(20);
            indicator_time = val.toInt();
            myserial.write("#INDICATOR_TIME:" + String(indicator_time));
        }
        else if (cmd == "#get_indicator_time")
        {
            myserial.write("#INDICATOR_TIME:" + String(indicator_time));
        }
        else if (cmd.startsWith("#gpi_stop_delay:"))
        {
            String val = cmd.substring(16);
            gpi_stop_delay = val.toInt();
            myserial.write("#GPI_STOP_DELAY:" + String(gpi_stop_delay));
        }
        else if (cmd.startsWith("#decode_gtin:"))
        {
            decode_gtin = cmd.endsWith("on");
            myserial.write("#DECODE_GTIN:" + String(decode_gtin ? "on" : "off"));
        }
        else if (cmd.startsWith("#start_reading:"))
        {
            start_reading = cmd.endsWith("on");
            read_on = start_reading;
            myserial.write("#START_READING:" + String(read_on ? "on" : "off"));
        }
        else if (cmd.startsWith("#gpi_start:"))
        {
            gpi_start = cmd.endsWith("on");
            myserial.write("#GPI_START:" + String(gpi_start ? "on" : "off"));
        }
        else if (cmd.startsWith("#always_send:"))
        {
            always_send = cmd.endsWith("on");
            myserial.write("#ALWAYS_SEND:" + String(always_send ? "on" : "off"));
        }
        else if (cmd.startsWith("#simple_send:"))
        {
            simple_send = cmd.endsWith("on");
            myserial.write("#SIMPLE_SEND:" + String(simple_send ? "on" : "off"));
        }
        else if (cmd.startsWith("#simple_send_format:"))
        {
            String requested_format = cmd.substring(20);
            requested_format.trim();
            if (requested_format.length() == 0)
            {
                simple_send_format = "";
                myserial.write("#SIMPLE_SEND_FORMAT:");
            }
            else
            {
                String normalized_format = normalize_simple_send_format(requested_format);
                if (normalized_format.length() == 0)
                {
                    myserial.write("#ERROR:Invalid simple_send_format");
                    return;
                }
                simple_send_format = normalized_format;
                myserial.write("#SIMPLE_SEND_FORMAT:" + simple_send_format);
            }
        }
        else if (cmd == "#get_simple_send_format")
        {
            myserial.write("#SIMPLE_SEND_FORMAT:" + simple_send_format);
        }
        else if (cmd.startsWith("#keyboard:"))
        {
            keyboard = cmd.endsWith("on");
            myserial.write("#KEYBOARD:" + String(keyboard ? "on" : "off"));
        }

        // ================= Comandos de Modo =================
        else if (cmd.startsWith("readmode"))
        {
            keyboard = cmd.endsWith("hid");
            myserial.write("#READ_MODE:" + String(keyboard ? "HID" : "USB"));
        }
        else if (cmd.startsWith("initreadtag:"))

        {
            start_reading = cmd.endsWith("on");
            read_on = start_reading;
            myserial.write("#INIT_READ_TAG:" + String(read_on ? "on" : "off"));
        }
        else if (cmd.startsWith("readpower:"))
        {
            String val = cmd.substring(10);
            antena_commands.set_power_all(val.toInt());
            myserial.write("#READ_POWER:" + String(val.toInt()));
        }
        else if (cmd.startsWith("gen2session:"))
        {
            String lastCharStr = cmd.substring(cmd.length() - 1);
            session = lastCharStr.toInt();
            if (session > max_session)
                session = 0x00;
            myserial.write("#GEN2_SESSION:" + String(session));
        }

        // ================= Comandos Protegidos =================
        else if (cmd.startsWith("#protected_mode:"))
        {
            protected_mode_cmd(cmd);
        }
        else if (cmd.startsWith("#protected_inventory:"))
        {
            protected_inventory_cmd(cmd);
            myserial.write("#PROTECTED_INVENTORY:" + String(protected_inventory_enabled ? "ENABLED" : "DISABLED"));
        }
        else if (cmd == "#get_protected_inventory")
        {
            myserial.write("#PROTECTED_INVENTORY:" + String(protected_inventory_enabled ? "ENABLED" : "DISABLED"));
            myserial.write("#PROTECTED_INVENTORY_PASSWORD:" + protected_inventory_password);
        }

        // ================= Comando set_cmd =================
        else if (cmd.startsWith("#set_cmd:"))
        {
            String cmds = cmd.substring(9);
            const String sep = "|";
            while (cmds.length() > 0)
            {
                int idx = cmds.indexOf(sep);
                String current_cmd = (idx == -1) ? cmds : cmds.substring(0, idx);
                current_cmd.trim();
                if (current_cmd.length() > 0)
                {
                    String hash_cmd = "#" + current_cmd;
                    check_commands(hash_cmd);
                }
                if (idx == -1)
                    break;
                cmds = cmds.substring(idx + 1);
            }
        }

        // ================= Setup =================
        else if (cmd == "#setup_reader")
        {
            reader_module.setup_reader();
            myserial.write("#SETUP_STARTED");
        }

        else if (cmd.startsWith("#hotspot_name:"))
        {
            hotspot_name = original_cmd.substring(original_cmd.indexOf(':') + 1);
            hotspot_name.trim();
            connection.configure_wifi();
            config_file_commands.request_save();
            myserial.write("#HOTSPOT_NAME:" + hotspot_name);
        }
        else if (cmd.startsWith("#hotspot"))
        {
            hotspot_on = cmd.endsWith("on");
            connection.configure_wifi();
            config_file_commands.request_save();
            myserial.write("#HOTSPOT:" + String(hotspot_on ? "ON" : "OFF"));
        }

        // ================= GPO Commands =================
        else if (cmd.startsWith("#gpo:"))
        {
            // Formato: #gpo:n,state
            String gpo_cmd = cmd.substring(5);
            const String sep = ",";
            int idx = gpo_cmd.indexOf(sep);
            if (idx == -1)
            {
                myserial.write("#ERROR:Invalid command format (use #gpo:n,on/off)");
                return;
            }
            int gpo_index = gpo_cmd.substring(0, idx).toInt();
            String state_str = gpo_cmd.substring(idx + 1);
            state_str.toLowerCase();
            bool state = (state_str == "on" || state_str == "true");
            pins.write_gpo(gpo_index, state);
            myserial.write("#GPO:" + String(gpo_index) + "," + (state ? "ON" : "OFF"));
        }

        // ================= Network Commands =================

        else if (cmd.startsWith("#dhcp:"))
        {
            dhcp_on = (cmd.endsWith("on") || cmd.endsWith("true"));
            connection.setup();
            myserial.write("#DHCP:" + String(dhcp_on ? "ENABLED" : "DISABLED"));
        }

        else if (cmd.startsWith("#static_ip:"))
        {
            static_ip = cmd.substring(11);
            connection.setup();
            myserial.write("#STATIC_IP:" + static_ip);
        }
        else if (cmd.startsWith("#gateway_ip:"))
        {
            gateway_ip = cmd.substring(13);
            connection.setup();
            myserial.write("#GATEWAY_IP:" + gateway_ip);
        }
        else if (cmd.startsWith("#subnet_mask:"))
        {
            subnet_mask = cmd.substring(13);
            connection.setup();
            myserial.write("#SUBNET_MASK:" + subnet_mask);
        }
        // ================= WiFi Commands =================
        else if (cmd.startsWith("#wifi_ssid:"))
        {
            wifi_ssid = original_cmd.substring(original_cmd.indexOf(':') + 1);
            connection.configure_wifi();
            myserial.write("#WIFI_SSID:" + wifi_ssid);
        }
        else if (cmd.startsWith("#wifi_password:"))
        {
            String value = original_cmd.substring(original_cmd.indexOf(':') + 1);
            value.trim();
            if (value.length() == 0)
            {
                myserial.write("#WIFI_PASSWORD:UNCHANGED");
                return;
            }

            DynamicJsonDocument patch(256);
            patch["wifi_password"] = value;
            uint16_t effects = CONFIG_FILE::APPLY_NONE;
            String error;
            if (!config_file_commands.set_config(patch.as<JsonObjectConst>(), effects, error))
            {
                myserial.write("#WIFI_PASSWORD:ERROR:" + error);
                return;
            }
            apply_config_effects(effects);
            myserial.write("#WIFI_PASSWORD:CONFIGURED");
        }

        // ================= Webhook Commands =================
        else if (cmd.startsWith("#webhook:"))
        {
            webhook_on = (cmd.endsWith("on") || cmd.endsWith("true"));
            myserial.write("#WEBHOOK:" + String(webhook_on ? "ENABLED" : "DISABLED"));
        }
        else if (cmd.startsWith("#webhook_url:"))
        {
            webhook_url = original_cmd.substring(original_cmd.indexOf(':') + 1);
            myserial.write("#WEBHOOK_URL:" + webhook_url);
        }
        else if (cmd.startsWith("#webhook_interval:"))
        {
            webhook_interval = original_cmd.substring(original_cmd.indexOf(':') + 1).toInt();
            myserial.write("#WEBHOOK_INTERVAL:" + String(webhook_interval));
        }
        // ================= write prefix =================
        else if (cmd.startsWith("#write_prefix:"))
        {
            write_prefix = cmd.substring(cmd.indexOf(':') + 1);
            myserial.write("#WRITE_PREFIX:" + write_prefix);
        }
        else if (cmd == "#get_write_prefix")
            myserial.write("#WRITE_PREFIX:" + write_prefix);

        else if (cmd.startsWith("#measure_rl:"))
        {
            int idx = cmd.indexOf(':');
            if (idx == -1)
            {
                myserial.write("#ERROR:Invalid command format");
                return;
            }
            int idx_sep = cmd.indexOf(',', idx + 1);
            if (idx_sep == -1)
            {
                reader_module.measure_rl(cmd.substring(idx + 1).toInt());
                return;
            }
            reader_module.measure_rl(cmd.substring(idx + 1, idx_sep).toInt(), cmd.substring(idx_sep + 1).toInt());
        }
        // ================= Fallback =================
        else if (handle_reader_command(cmd))
        {
            // comando de configuracao/operacao do leitor tratado em serial_reader_commands.h
        }
        else
        {
            myserial.write("#INVALID_CMD: " + cmd);
        }
    }
};
