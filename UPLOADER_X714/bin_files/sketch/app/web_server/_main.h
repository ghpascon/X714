#line 1 "/home/gabriel/Desktop/_SMARTX/projects/X714/app/web_server/_main.h"
#include "vars.h"
#include <ArduinoJson.h>

static const char *WEB_AUTH_USER = "smartx";
static const char *WEB_AUTH_PASSWORD = "smartx12345";
static const unsigned long AUTH_TIMEOUT_MS = 5UL * 60UL * 1000UL; // 5 minutos
static unsigned long auth_granted_at = 0;

bool ensure_html_route_auth()
{
    if (auth_granted_at > 0 && (millis() - auth_granted_at) < AUTH_TIMEOUT_MS)
        return true;

    if (!server.authenticate(WEB_AUTH_USER, WEB_AUTH_PASSWORD))
    {
        server.requestAuthentication();
        return false;
    }

    auth_granted_at = millis();
    return true;
}

static void send_json_response(int http_code, const JsonDocument &doc)
{
    String body;
    serializeJson(doc, body);
    server.send(http_code, "application/json", body);
}

static void send_status_ok(int http_code = 200)
{
    StaticJsonDocument<64> doc;
    doc["status"] = "ok";
    send_json_response(http_code, doc);
}

static void send_status_error(int http_code, const char *message)
{
    StaticJsonDocument<160> doc;
    doc["status"] = "error";
    doc["message"] = message;
    send_json_response(http_code, doc);
}

static bool parse_json_body(JsonDocument &doc)
{
    if (!server.hasArg("plain"))
    {
        send_status_error(400, "missing json body");
        return false;
    }

    const String body = server.arg("plain");
    if (body.length() == 0)
    {
        send_status_error(400, "empty json body");
        return false;
    }

    const DeserializationError err = deserializeJson(doc, body);
    if (err)
    {
        send_status_error(400, "invalid json body");
        return false;
    }

    return true;
}

static bool serve_fs_file(const char *file_path, const char *content_type)
{
    if (!ensure_html_route_auth())
        return false;

    if (!fs_loaded)
    {
        server.send(503, "text/plain", "Filesystem not mounted");
        return false;
    }

    File f = LittleFS.open(file_path, "r");
    if (!f)
    {
        server.send(404, "text/plain", "Not found");
        return false;
    }

    server.streamFile(f, content_type);
    f.close();
    return true;
}

class WEB_SERVER
{
private:
    bool server_started = false;

public:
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
            if (!server_started && (hotspot_on || wifi_ssid.length() > 0 || xgrid_on))
                setup(false);
            myserial.write("[config] Wi-Fi/AP runtime settings applied");
        }
    }

    void setup(bool configure_network = true)
    {
        if (server_started)
            return;
        if (!hotspot_on && wifi_ssid.length() == 0 && !xgrid_on)
            return;
        if (configure_network)
            config_web_server();
        api_routes();

        server.begin();
        server_started = true;
    }

    void config_web_server()
    {
        connection.configure_wifi();
    }

    void api_routes()
    {
        // Static assets
        server.on("/style.css", HTTP_GET, []()
                  { serve_fs_file("/html/style.css", "text/css"); });

        server.on("/FONT_SMARTX.woff", HTTP_GET, []()
                  { serve_fs_file("/html/FONT_SMARTX.woff", "font/woff"); });

        // HTML pages
        server.on("/", HTTP_GET, []()
                  { serve_fs_file("/html/home.html", "text/html"); });

        server.on("/reader", HTTP_GET, []()
                  { serve_fs_file("/html/reader.html", "text/html"); });

        server.on("/ant_config", HTTP_GET, []()
                  { serve_fs_file("/html/ant_config.html", "text/html"); });

        server.on("/reader_config", HTTP_GET, []()
                  { serve_fs_file("/html/reader_config.html", "text/html"); });

        server.on("/reader_modes", HTTP_GET, []()
                  { serve_fs_file("/html/reader_modes.html", "text/html"); });

        server.on("/gpo_test", HTTP_GET, []()
                  { serve_fs_file("/html/gpo_test.html", "text/html"); });

        server.on("/eth_config", HTTP_GET, []()
                  { serve_fs_file("/html/eth_config.html", "text/html"); });

        server.on("/webhook_config", HTTP_GET, []()
                  { serve_fs_file("/html/webhook_config.html", "text/html"); });

        server.on("/xgrid_config", HTTP_GET, []()
                  { serve_fs_file("/html/xgrid_config.html", "text/html"); });

        server.on("/prefix", HTTP_GET, []()
                  { serve_fs_file("/html/prefix.html", "text/html"); });

        server.on("/protected_inventory", HTTP_GET, []()
                  { serve_fs_file("/html/protected_inventory.html", "text/html"); });

        server.on("/wifi_config", HTTP_GET, []()
                  { serve_fs_file("/html/wifi_config.html", "text/html"); });

        server.on("/tag_tools", HTTP_GET, []()
                  { serve_fs_file("/html/tag_tools.html", "text/html"); });

        // API health
        server.on("/api/v1/config", HTTP_GET, []()
                  {
                      if (!ensure_html_route_auth())
                          return;

                      DynamicJsonDocument doc(8192);
                      doc["status"] = "ok";
                      JsonObject data = doc.createNestedObject("data");
                      config_file_commands.get_config(data);
                      JsonObject meta = doc.createNestedObject("meta");
                      meta["buzzer_freq_min"] = min_buzzer_freq;
                      meta["buzzer_freq_max"] = max_buzzer_freq;
                      meta["wifi_password_configured"] = wifi_password.length() > 0;
                      meta["protected_inventory_password_configured"] = protected_inventory_password.length() > 0;
                      send_json_response(200, doc); });

        server.on("/api/v1/config", HTTP_POST, [this]()
                  {
                      if (!ensure_html_route_auth())
                          return;

                      DynamicJsonDocument body(8192);
                      if (!parse_json_body(body))
                          return;

                      JsonObjectConst patch = body["data"].is<JsonObjectConst>()
                                                  ? body["data"].as<JsonObjectConst>()
                                                  : body.as<JsonObjectConst>();
                      if (patch.isNull())
                      {
                          send_status_error(400, "expected a JSON configuration object");
                          return;
                      }

                      uint16_t effects = CONFIG_FILE::APPLY_NONE;
                      String error;
                      if (!config_file_commands.set_config(patch, effects, error))
                      {
                          StaticJsonDocument<192> response;
                          response["status"] = "error";
                          response["message"] = error;
                          send_json_response(400, response);
                          return;
                      }

                      apply_config_effects(effects);
                      StaticJsonDocument<128> response;
                      response["status"] = "ok";
                      response["restart_required"] = (effects & CONFIG_FILE::APPLY_RESTART_REQUIRED) != 0;
                      send_json_response(200, response); });

        server.on("/api/v1/status", HTTP_GET, []()
                  {
                      if (!ensure_html_route_auth())
                          return;
                      send_status_ok(); });

        server.on("/api/v1/xgrid/status", HTTP_GET, []()
                  {
                      if (!ensure_html_route_auth())
                          return;
                      DynamicJsonDocument response(1024);
                      response["status"] = "ok";
                      JsonObject data = response.createNestedObject("data");
                      xgrid_add_status(data);
                      send_json_response(200, response); });

        // Device info
        server.on("/api/v1/device/info", HTTP_GET, []()
                  {
                      if (!ensure_html_route_auth())
                          return;

                      StaticJsonDocument<512> doc;
                      doc["status"] = "ok";
                      JsonObject data = doc.createNestedObject("data");
                      data["name"] = get_esp_name();
                      data["bt_mac"] = get_bt_mac();
                      data["eth_mac"] = String(ETH.macAddress());
                      data["ip"] = get_connected_ip();
                      data["version"] = String(VERSION);
                      data["power"] = pins.get_power_supply_state();
                      send_json_response(200, doc); });

        server.on("/api/v1/device/restart", HTTP_POST, []()
                  {
                      if (!ensure_html_route_auth())
                          return;
                      send_status_ok();
                      delay(150);
                      ESP.restart(); });

        // Reader data
        server.on("/api/v1/reader/state", HTTP_GET, []()
                  {
                      if (!ensure_html_route_auth())
                          return;

                      StaticJsonDocument<384> doc;
                      doc["status"] = "ok";
                      JsonObject data = doc.createNestedObject("data");
                      data["reading"] = read_on;
                      data["reading_label"] = read_on ? "ON" : "OFF";
                      data["temperature"] = temperatura;
                      data["total_tags"] = tag_commands.tagCount();
                      data["button_label"] = gpi_start ? "GPI" : (read_on ? "STOP" : "READ");
                      data["button_enabled"] = !gpi_start;
                      send_json_response(200, doc); });

        server.on("/api/v1/reader/toggle-reading", HTTP_POST, []()
                  {
                      if (!ensure_html_route_auth())
                          return;
                      if (!gpi_start)
                          read_on = !read_on;
                      send_status_ok(); });

        server.on("/api/v1/reader/clear-tags", HTTP_POST, []()
                  {
                      if (!ensure_html_route_auth())
                          return;
                      tag_commands.clear_tags();
                      send_status_ok(); });

        server.on("/api/v1/reader/tags", HTTP_GET, []()
                  {
                      if (!ensure_html_route_auth())
                          return;

                      const int snapshot_limit = 30;
                      const int total = tag_commands.tagCount();
                      const int count = total < snapshot_limit ? total : snapshot_limit;

                      DynamicJsonDocument doc(12288);
                      doc["status"] = "ok";
                      JsonArray data = doc.createNestedArray("data");

                      for (int i = 0; i < count; i++)
                      {
                          const TagRecord *record = tag_commands.getTag(i);
                          if (!record)
                              break;

                          JsonObject row = data.createNestedObject();
                          row["index"] = i + 1;
                          row["epc"] = String(record->epc);
                          row["tid"] = String(record->tid);
                          row["antenna"] = record->ant_number;
                          row["rssi"] = record->rssi;
                      }

                      send_json_response(200, doc); });

        // Reader modes
        server.on("/api/v1/reader/modes", HTTP_GET, []()
                  {
                      if (!ensure_html_route_auth())
                          return;

                      StaticJsonDocument<512> doc;
                      doc["status"] = "ok";
                      JsonObject data = doc.createNestedObject("data");
                      data["start_reading"] = start_reading;
                      data["gpi_start"] = gpi_start;
                      data["always_send"] = always_send;
                      data["simple_send"] = simple_send;
                      data["simple_send_format"] = simple_send_format;
                      data["keyboard"] = keyboard;
                      data["buzzer_on"] = buzzer_on;
                      data["buzzer_pwm"] = buzzer_pwm;
                      data["buzzer_freq"] = buzzer_freq;
                      data["buzzer_freq_min"] = min_buzzer_freq;
                      data["buzzer_freq_max"] = max_buzzer_freq;
                      data["decode_gtin"] = decode_gtin;
                      data["indicator_time"] = indicator_time;
                      send_json_response(200, doc); });

        server.on("/api/v1/reader/modes", HTTP_POST, []()
                  {
                      if (!ensure_html_route_auth())
                          return;

                      StaticJsonDocument<512> body;
                      if (!parse_json_body(body))
                          return;

                      if (!body["simple_send_format"].isNull())
                      {
                          String requested_format = body["simple_send_format"].as<String>();
                          requested_format.trim();
                          if (requested_format.length() == 0)
                              simple_send_format = "";
                          else
                          {
                              String normalized_format = normalize_simple_send_format(requested_format);
                              if (normalized_format.length() == 0)
                              {
                                  send_status_error(400, "invalid simple_send_format");
                                  return;
                              }
                              simple_send_format = normalized_format;
                          }
                      }

                      if (!body["start_reading"].isNull())
                      {
                          start_reading = body["start_reading"].as<bool>();
                          if (start_reading)
                              gpi_start = false;
                      }

                      if (!body["gpi_start"].isNull())
                      {
                          const bool requested_gpi_start = body["gpi_start"].as<bool>();
                          if (start_reading && requested_gpi_start)
                          {
                              send_status_error(409, "start_reading active");
                              return;
                          }
                          gpi_start = requested_gpi_start;
                      }

                      if (!body["always_send"].isNull())
                          always_send = body["always_send"].as<bool>();

                      if (!body["simple_send"].isNull())
                          simple_send = body["simple_send"].as<bool>();

                      if (!body["keyboard"].isNull())
                          keyboard = body["keyboard"].as<bool>();

                      if (!body["buzzer_on"].isNull())
                          buzzer_on = body["buzzer_on"].as<bool>();

                      if (!body["buzzer_pwm"].isNull())
                          buzzer_pwm = body["buzzer_pwm"].as<bool>();

                      if (!body["buzzer_freq"].isNull())
                      {
                          const int next_buzzer_freq = body["buzzer_freq"].as<int>();
                          if (next_buzzer_freq < min_buzzer_freq || next_buzzer_freq > max_buzzer_freq)
                          {
                              send_status_error(400, "invalid buzzer_freq");
                              return;
                          }
                          buzzer_freq = next_buzzer_freq;
                      }

                      if (!body["decode_gtin"].isNull())
                          decode_gtin = body["decode_gtin"].as<bool>();

                      if (!body["indicator_time"].isNull())
                      {
                          const int next_indicator_time = body["indicator_time"].as<int>();
                          if (next_indicator_time < 0)
                          {
                              send_status_error(400, "invalid indicator_time");
                              return;
                          }
                          indicator_time = next_indicator_time;
                      }

                      if (!body["start_reading"].isNull())
                          read_on = start_reading;
                      config_file_commands.request_save();
                      send_status_ok(); });

        // Lista de RF modes validos
        server.on("/api/v1/reader/rf-modes", HTTP_GET, []()
                  {
                      if (!ensure_html_route_auth())
                          return;

                      DynamicJsonDocument doc(3584);
                      doc["status"] = "ok";
                      doc["default"] = RF_MODE_DEFAULT;
                      JsonArray data = doc.createNestedArray("data");
                      JsonArray descriptions = doc.createNestedArray("descriptions"); // mesma ordem de data
                      for (int i = 0; i < RF_MODE_COUNT; i++)
                      {
                          data.add(RF_MODE_TABLE[i].id);
                          descriptions.add(RF_MODE_TABLE[i].desc);
                      }
                      send_json_response(200, doc); });

        // Informacoes do modulo leitor (preenchidas apos #get_reader_info)
        server.on("/api/v1/reader/info", HTTP_GET, []()
                  {
                      if (!ensure_html_route_auth())
                          return;

                      StaticJsonDocument<384> doc;
                      doc["status"] = "ok";
                      JsonObject data = doc.createNestedObject("data");
                      data["setup_done"] = setup_done;
                      data["valid"] = reader_info.valid;
                      data["fw"] = String(reader_info.fw_major) + "." + String(reader_info.fw_minor);
                      data["type"] = reader_info.type;
                      data["protocols"] = reader_info.protocols;
                      data["freq_max"] = reader_info.freq_max;
                      data["freq_min"] = reader_info.freq_min;
                      data["power"] = reader_info.power;
                      data["scan_time"] = reader_info.scan_time;
                      data["ant_mask"] = reader_info.ant_mask;
                      data["check_ant"] = reader_info.check_ant;
                      data["temperature"] = temperatura;
                      send_json_response(200, doc); });

        // Executa um comando do parser serial (mesmo formato de #comando). A resposta vem em /events.
        server.on("/api/v1/reader/command", HTTP_POST, []()
                  {
                      if (!ensure_html_route_auth())
                          return;

                      StaticJsonDocument<512> body;
                      if (!parse_json_body(body))
                          return;

                      String command = body["cmd"].as<String>();
                      command.trim();
                      if (command.length() < 2 || command.length() > 300 || command.charAt(0) != '#')
                      {
                          send_status_error(400, "invalid cmd (must start with #)");
                          return;
                      }

                      const uint32_t seq_before = myserial.event_seq();
                      myserialcheck.check_commands(command);

                      StaticJsonDocument<96> doc;
                      doc["status"] = "ok";
                      doc["since"] = seq_before;
                      send_json_response(200, doc); });

        // Ultimas respostas (#...) geradas pelo equipamento, exceto o fluxo de tags.
        server.on("/api/v1/reader/events", HTTP_GET, []()
                  {
                      if (!ensure_html_route_auth())
                          return;

                      const uint32_t last = myserial.event_seq();
                      uint32_t first = server.hasArg("since") ? (uint32_t)server.arg("since").toInt() + 1 : 1;
                      if (last >= MySerial::EVENT_CAPACITY && first <= last - MySerial::EVENT_CAPACITY)
                          first = last - MySerial::EVENT_CAPACITY + 1;

                      DynamicJsonDocument doc(6144);
                      doc["status"] = "ok";
                      doc["seq"] = last;
                      JsonArray events = doc.createNestedArray("events");
                      for (uint32_t n = first; n <= last; n++)
                          events.add(myserial.event_at(n));

                      send_json_response(200, doc); });

        // Reader config
        server.on("/api/v1/reader/config", HTTP_GET, []()
                  {
                      if (!ensure_html_route_auth())
                          return;

                      StaticJsonDocument<768> doc;
                      doc["status"] = "ok";
                      JsonObject data = doc.createNestedObject("data");
                      data["simple_send"] = simple_send;
                      data["simple_send_format"] = simple_send_format;
                      data["session"] = session;
                      data["gpi_stop_delay"] = gpi_stop_delay;
                      data["read_interval"] = read_interval;
                      data["rf_mode"] = rf_mode;
                      data["read_tid"] = read_tid;
                      data["q_value"] = q_value;
                      data["inv_target"] = inv_target ? "b" : "a";
                      data["scan_time"] = scan_time;
                      data["inv_mask"] = inventory_mask_to_string(inv_mask_mem, inv_mask_addr, inv_mask_data);
                      data["write_retry"] = write_retry;
                      data["write_power"] = write_power;
                      data["ant_check"] = ant_check;
                      send_json_response(200, doc); });

        server.on("/api/v1/reader/config", HTTP_POST, []()
                  {
                      if (!ensure_html_route_auth())
                          return;

                      StaticJsonDocument<768> body;
                      if (!parse_json_body(body))
                          return;

                      if (!body["simple_send_format"].isNull())
                      {
                          String requested_format = body["simple_send_format"].as<String>();
                          requested_format.trim();
                          if (requested_format.length() == 0)
                              simple_send_format = "";
                          else
                          {
                              String normalized_format = normalize_simple_send_format(requested_format);
                              if (normalized_format.length() == 0)
                              {
                                  send_status_error(400, "invalid simple_send_format");
                                  return;
                              }
                              simple_send_format = normalized_format;
                          }
                      }

                      if (!body["simple_send"].isNull())
                          simple_send = body["simple_send"].as<bool>();

                      if (!body["session"].isNull())
                      {
                          int parsed_session = body["session"].as<int>();
                          if (parsed_session < 0 || parsed_session > max_session)
                              parsed_session = 0;
                          session = parsed_session;
                      }

                      if (!body["gpi_stop_delay"].isNull())
                          gpi_stop_delay = body["gpi_stop_delay"].as<int>();

                      if (!body["read_interval"].isNull())
                      {
                          const int parsed_interval = body["read_interval"].as<int>();
                          if (parsed_interval < 50)
                          {
                              send_status_error(400, "invalid read_interval (min 50)");
                              return;
                          }
                          read_interval = parsed_interval;
                      }

                      // ---- Parametros do leitor (RF mode, inventario e escrita) ----
                      if (!body["rf_mode"].isNull())
                      {
                          const long parsed_rf_mode = body["rf_mode"].as<long>();
                          if (!rf_mode_is_valid(parsed_rf_mode))
                          {
                              send_status_error(400, "invalid rf_mode");
                              return;
                          }
                          rf_mode = (uint16_t)parsed_rf_mode;
                      }

                      if (!body["read_tid"].isNull())
                      {
                          const bool parsed_read_tid = body["read_tid"].as<bool>();
                          if (parsed_read_tid != read_tid)
                          {
                              read_tid = parsed_read_tid;
                              tag_commands.clear_tags();
                          }
                      }

                      if (!body["q_value"].isNull())
                      {
                          const int parsed_q = body["q_value"].as<int>();
                          if (parsed_q < 0 || parsed_q > 15)
                          {
                              send_status_error(400, "invalid q_value");
                              return;
                          }
                          q_value = (byte)parsed_q;
                      }

                      if (!body["inv_target"].isNull())
                      {
                          String parsed_target = body["inv_target"].as<String>();
                          parsed_target.toLowerCase();
                          if (parsed_target == "a" || parsed_target == "0")
                              inv_target = 0;
                          else if (parsed_target == "b" || parsed_target == "1")
                              inv_target = 1;
                          else
                          {
                              send_status_error(400, "invalid inv_target");
                              return;
                          }
                      }

                      if (!body["scan_time"].isNull())
                      {
                          const int parsed_scan_time = body["scan_time"].as<int>();
                          if (parsed_scan_time < 0 || parsed_scan_time > 255)
                          {
                              send_status_error(400, "invalid scan_time");
                              return;
                          }
                          scan_time = (byte)parsed_scan_time;
                      }

                      if (!body["inv_mask"].isNull())
                      {
                          byte mask_mem;
                          uint16_t mask_addr;
                          String mask_data;
                          if (!parse_inventory_mask(body["inv_mask"].as<String>(), mask_mem, mask_addr, mask_data))
                          {
                              send_status_error(400, "invalid inv_mask");
                              return;
                          }
                          inv_mask_mem = mask_mem;
                          inv_mask_addr = mask_addr;
                          inv_mask_data = mask_data;
                      }

                      if (!body["write_retry"].isNull())
                      {
                          const int parsed_retry = body["write_retry"].as<int>();
                          if (parsed_retry < 0 || parsed_retry > 7)
                          {
                              send_status_error(400, "invalid write_retry");
                              return;
                          }
                          write_retry = (byte)parsed_retry;
                      }

                      if (!body["write_power"].isNull())
                      {
                          const int parsed_power = body["write_power"].as<int>();
                          if (parsed_power < 0 || parsed_power > (int)max_power)
                          {
                              send_status_error(400, "invalid write_power");
                              return;
                          }
                          write_power = (byte)parsed_power;
                      }

                      if (!body["ant_check"].isNull())
                          ant_check = body["ant_check"].as<bool>();

                      reader_module.setup_reader();
                      config_file_commands.request_save();
                      send_status_ok(); });

        // Antenna config
        server.on("/api/v1/antenna/config", HTTP_GET, []()
                  {
                      if (!ensure_html_route_auth())
                          return;

                      DynamicJsonDocument doc(1024);
                      doc["status"] = "ok";
                      JsonArray data = doc.createNestedArray("data");

                      for (int i = 0; i < ant_qtd; i++)
                      {
                          JsonObject ant = data.createNestedObject();
                          ant["id"] = i + 1;
                          ant["active"] = antena[i].active == 1;
                          ant["power"] = antena[i].power;
                          ant["rssi"] = antena[i].rssi;
                      }

                      send_json_response(200, doc); });

        server.on("/api/v1/antenna/config", HTTP_POST, []()
                  {
                      if (!ensure_html_route_auth())
                          return;

                      DynamicJsonDocument body(2048);
                      if (!parse_json_body(body))
                          return;

                      JsonArray antennas = body["antennas"].as<JsonArray>();
                      if (antennas.isNull())
                      {
                          send_status_error(400, "missing antennas array");
                          return;
                      }

                      for (int i = 0; i < ant_qtd; i++)
                      {
                          antena[i].active = 0;
                      }

                      for (JsonObject item : antennas)
                      {
                          const int id = item["id"].as<int>();
                          if (id < 1 || id > ant_qtd)
                              continue;

                          const int index = id - 1;
                          if (!item["active"].isNull())
                              antena[index].active = item["active"].as<bool>() ? 1 : 0;
                          if (!item["power"].isNull())
                              antena[index].power = item["power"].as<int>();
                          if (!item["rssi"].isNull())
                              antena[index].rssi = item["rssi"].as<int>();
                      }

                      for (int i = 0; i < ant_qtd; i++)
                      {
                          antena[i].rssi = max(antena[i].rssi, min_rssi);
                          antena[i].power = constrain(antena[i].power, min_power, max_power);
                      }

                      reader_module.setup_reader();
                      config_file_commands.request_save();
                      send_status_ok(); });

        // GPO
        server.on("/api/v1/gpo", HTTP_GET, []()
                  {
                      if (!ensure_html_route_auth())
                          return;

                      StaticJsonDocument<256> doc;
                      doc["status"] = "ok";
                      JsonArray data = doc.createNestedArray("data");
                      for (int i = 0; i < gpo_qtd; i++)
                      {
                          data.add(gpo[i]);
                      }
                      send_json_response(200, doc); });

        server.on("/api/v1/gpo/toggle", HTTP_POST, []()
                  {
                      if (!ensure_html_route_auth())
                          return;

                      StaticJsonDocument<128> body;
                      if (!parse_json_body(body))
                          return;

                      const int index = body["index"].as<int>();
                      if (index < 1 || index > gpo_qtd)
                      {
                          send_status_error(400, "invalid gpo index");
                          return;
                      }

                      const int gpo_index = index - 1;
                      gpo[gpo_index] = !gpo[gpo_index];
                      send_status_ok(); });

        server.on("/api/v1/toggle_buzzer", HTTP_POST, []()
                  {
                      if (!ensure_html_route_auth())
                          return;
			          pins.turn_on_buzzer();
                      send_status_ok(); });
        // Ethernet
        server.on("/api/v1/network/ethernet", HTTP_GET, []()
                  {
                      if (!ensure_html_route_auth())
                          return;

                      StaticJsonDocument<384> doc;
                      doc["status"] = "ok";
                      JsonObject data = doc.createNestedObject("data");
                      data["dhcp_on"] = dhcp_on;
                      data["static_ip"] = static_ip;
                      data["gateway_ip"] = gateway_ip;
                      data["subnet_mask"] = subnet_mask;
                      data["connected"] = eth_connected;
                      data["current_ip"] = eth_connected ? ETH.localIP().toString() : "-";
                      send_json_response(200, doc); });

        server.on("/api/v1/network/ethernet", HTTP_POST, []()
                  {
                      if (!ensure_html_route_auth())
                          return;

                      StaticJsonDocument<512> body;
                      if (!parse_json_body(body))
                          return;

                      if (!body["dhcp_on"].isNull())
                          dhcp_on = body["dhcp_on"].as<bool>();

                      if (!dhcp_on)
                      {
                          if (!body["static_ip"].isNull())
                              static_ip = body["static_ip"].as<String>();
                          if (!body["gateway_ip"].isNull())
                              gateway_ip = body["gateway_ip"].as<String>();
                          if (!body["subnet_mask"].isNull())
                              subnet_mask = body["subnet_mask"].as<String>();
                      }

                      connection.setup();
                      config_file_commands.request_save();
                      send_status_ok(); });

        // Wi-Fi
        server.on("/api/v1/network/wifi", HTTP_GET, []()
                  {
                      if (!ensure_html_route_auth())
                          return;

                      StaticJsonDocument<384> doc;
                      doc["status"] = "ok";
                      JsonObject data = doc.createNestedObject("data");
                      data["wifi_ssid"] = wifi_ssid;
                      data["wifi_password"] = wifi_password;
                      data["wifi_password_configured"] = wifi_password.length() > 0;
                      data["hotspot_name"] = hotspot_name;
                      data["connected"] = wifi_connected;
                      data["current_ip"] = wifi_connected ? WiFi.localIP().toString() : "-";
                      const wl_status_t station_status = WiFi.status();
                      data["station_status"] = (int)station_status;
                      data["station_status_label"] = station_status == WL_CONNECTED ? "CONNECTED" :
                                                      station_status == WL_NO_SSID_AVAIL ? "SSID_NOT_FOUND" :
                                                      station_status == WL_CONNECT_FAILED ? "CONNECT_FAILED" :
                                                      station_status == WL_CONNECTION_LOST ? "CONNECTION_LOST" :
                                                      station_status == WL_DISCONNECTED ? "DISCONNECTED" : "CONNECTING";
                      data["wifi_mode"] = (int)WiFi.getMode();
                      data["auto_reconnect"] = WiFi.getAutoReconnect();
                      data["retry_attempts"] = connection.wifi_retry_count();
                      data["retry_interval_ms"] = connection.wifi_retry_delay_ms();
                      data["disconnect_reason"] = (int)wifi_disconnect_reason;
                      data["disconnect_reason_name"] = WiFi.disconnectReasonName((wifi_err_reason_t)wifi_disconnect_reason);
                      send_json_response(200, doc); });

        server.on("/api/v1/network/wifi", HTTP_POST, []()
                  {
                      if (!ensure_html_route_auth())
                          return;

                      StaticJsonDocument<384> body;
                      if (!parse_json_body(body))
                          return;

                      bool wifi_config_changed = false;
                      if (!body["wifi_ssid"].isNull())
                      {
                          const String next_ssid = body["wifi_ssid"].as<String>();
                          if (next_ssid != wifi_ssid)
                          {
                              wifi_ssid = next_ssid;
                              wifi_config_changed = true;
                          }
                      }
                      if (!body["wifi_password"].isNull())
                      {
                          const String next_password = body["wifi_password"].as<String>();
                          if (next_password.length() > 0 && next_password != wifi_password)
                          {
                              wifi_password = next_password;
                              wifi_config_changed = true;
                          }
                      }
                      if (!body["hotspot_name"].isNull())
                      {
                          String next_name = body["hotspot_name"].as<String>();
                          next_name.trim();
                          if (next_name != hotspot_name)
                          {
                              hotspot_name = next_name;
                              wifi_config_changed = true;
                          }
                      }

                      if (wifi_config_changed)
                      {
                          connection.configure_wifi();
                          config_file_commands.request_save();
                      }
                      send_status_ok(); });

        // Webhook
        server.on("/api/v1/webhook", HTTP_GET, []()
                  {
                      if (!ensure_html_route_auth())
                          return;

                      StaticJsonDocument<256> doc;
                      doc["status"] = "ok";
                      JsonObject data = doc.createNestedObject("data");
                      data["webhook_on"] = webhook_on;
                      data["webhook_url"] = webhook_url;
                      data["webhook_interval"] = webhook_interval;
                      send_json_response(200, doc); });

        server.on("/api/v1/webhook", HTTP_POST, []()
                  {
                      if (!ensure_html_route_auth())
                          return;

                      StaticJsonDocument<384> body;
                      if (!parse_json_body(body))
                          return;

                      if (!body["webhook_on"].isNull())
                          webhook_on = body["webhook_on"].as<bool>();
                      if (!body["webhook_url"].isNull())
                          webhook_url = body["webhook_url"].as<String>();
                      if (!body["webhook_interval"].isNull())
                          webhook_interval = body["webhook_interval"].as<int>();

                      config_file_commands.request_save();
                      send_status_ok(); });

        // Prefix
        server.on("/api/v1/prefix", HTTP_GET, []()
                  {
                      if (!ensure_html_route_auth())
                          return;

                      StaticJsonDocument<192> doc;
                      doc["status"] = "ok";
                      JsonObject data = doc.createNestedObject("data");
                      data["prefix"] = prefix;
                      send_json_response(200, doc); });

        server.on("/api/v1/prefix", HTTP_POST, []()
                  {
                      if (!ensure_html_route_auth())
                          return;

                      StaticJsonDocument<256> body;
                      if (!parse_json_body(body))
                          return;

                      if (!body["prefix"].isNull())
                          prefix = body["prefix"].as<String>();

                      config_file_commands.request_save();
                      send_status_ok(); });

        // Protected inventory
        server.on("/api/v1/protected-inventory", HTTP_GET, []()
                  {
                      if (!ensure_html_route_auth())
                          return;

                      StaticJsonDocument<224> doc;
                      doc["status"] = "ok";
                      JsonObject data = doc.createNestedObject("data");
                      data["enabled"] = protected_inventory_enabled;
                      data["password"] = protected_inventory_password;
                      data["password_configured"] = protected_inventory_password.length() > 0;
                      send_json_response(200, doc); });

        server.on("/api/v1/protected-inventory", HTTP_POST, []()
                  {
                      if (!ensure_html_route_auth())
                          return;

                      StaticJsonDocument<320> body;
                      if (!parse_json_body(body))
                          return;

                      bool protected_config_changed = false;
                      bool next_enabled = protected_inventory_enabled;
                      String next_password = protected_inventory_password;
                      if (!body["enabled"].isNull())
                      {
                          next_enabled = body["enabled"].as<bool>();
                      }

                      if (!body["password"].isNull())
                      {
                          String pwd = body["password"].as<String>();
                          pwd.toUpperCase();
                          if (pwd.length() == 0)
                          {
                              // Senha vazia ou omitida significa manter a configuração atual.
                          }
                          else if (validateHex(pwd, 8))
                          {
                              next_password = pwd;
                          }
                          else
                          {
                              send_status_error(400, "invalid password, expected 8 hex chars");
                              return;
                          }
                      }

                      protected_config_changed = next_enabled != protected_inventory_enabled ||
                                                 next_password != protected_inventory_password;
                      protected_inventory_enabled = next_enabled;
                      protected_inventory_password = next_password;
                      if (protected_config_changed)
                      {
                          reader_module.setup_reader();
                          config_file_commands.request_save();
                      }
                      send_status_ok(); });

        // Firmware update
        server.on("/api/v1/system/update/firmware", HTTP_POST, []()
                  {
                      if (!ensure_html_route_auth())
                          return;

                      if (!Update.hasError())
                      {
                          Serial.println("Atualizacao de firmware concluida com sucesso.");
                          send_status_ok();
                      }
                      else
                      {
                          Serial.println("Erro na atualizacao de firmware");
                          Update.printError(Serial);
                          send_status_error(500, "firmware update failed");
                      } }, []()
                  {
                      HTTPUpload &upload = server.upload();

                      if (upload.status == UPLOAD_FILE_START)
                      {
                          Serial.printf("Iniciando upload de firmware: %s\n", upload.filename.c_str());
                          esp_task_wdt_reset();
                          const size_t expected_size = (upload.totalSize > 0) ? upload.totalSize : UPDATE_SIZE_UNKNOWN;
                          if (!Update.begin(expected_size))
                          {
                              Serial.println("Falha ao iniciar Update.begin() para firmware");
                              Update.printError(Serial);
                          }
                      }
                      else if (upload.status == UPLOAD_FILE_WRITE)
                      {
                          esp_task_wdt_reset();
                          yield();
                          if (upload.currentSize && Update.write(upload.buf, upload.currentSize) != upload.currentSize)
                          {
                              Serial.println("Erro ao gravar chunk de firmware");
                              Update.printError(Serial);
                          }
                      }
                      else if (upload.status == UPLOAD_FILE_END)
                      {
                          esp_task_wdt_reset();
                          if (Update.end(true))
                          {
                              Serial.printf("Firmware atualizado: %u bytes\n", upload.totalSize);
                          }
                          else
                          {
                              Serial.println("Erro ao finalizar Update.end() para firmware");
                              Update.printError(Serial);
                          }
                      }
                      else
                      {
                          esp_task_wdt_reset();
                          yield();
                      } });

        // Filesystem update
        server.on("/api/v1/system/update/filesystem", HTTP_POST, []()
                  {
                      if (!ensure_html_route_auth())
                          return;

                      if (!Update.hasError())
                      {
                          send_status_ok();
                      }
                      else
                      {
                          send_status_error(500, "filesystem update failed");
                      } }, []()
                  {
                      HTTPUpload &upload = server.upload();

                      if (upload.status == UPLOAD_FILE_START)
                      {
                          Serial.printf("Recebendo FS: %s\n", upload.filename.c_str());
                          esp_task_wdt_reset();

                          if (fs_loaded)
                          {
                              Serial.println("[update_fs] Desmontando LittleFS antes da escrita");
                              LittleFS.end();
                              fs_loaded = false;
                              delay(10);
                          }

                          const size_t expected_size = (upload.totalSize > 0) ? upload.totalSize : UPDATE_SIZE_UNKNOWN;
                          if (!Update.begin(expected_size, U_SPIFFS, 0x290000))
                          {
                              Serial.println("Falha ao iniciar Update.begin() para FS");
                              Update.printError(Serial);
                              if (!fs_loaded && LittleFS.begin(false))
                              {
                                  fs_loaded = true;
                                  Serial.println("[update_fs] LittleFS remontado apos falha em Update.begin()");
                              }
                          }
                      }
                      else if (upload.status == UPLOAD_FILE_WRITE)
                      {
                          esp_task_wdt_reset();
                          yield();
                          if (upload.currentSize && Update.write(upload.buf, upload.currentSize) != upload.currentSize)
                          {
                              Serial.println("Erro ao gravar chunk do FS");
                              Update.printError(Serial);
                          }
                      }
                      else if (upload.status == UPLOAD_FILE_END)
                      {
                          esp_task_wdt_reset();
                          if (Update.end(true))
                          {
                              Serial.println("Atualizacao do FS concluida");
                          }
                          else
                          {
                              Serial.println("Erro ao finalizar Update.end() para FS");
                              Update.printError(Serial);
                              if (!fs_loaded && LittleFS.begin(false))
                              {
                                  fs_loaded = true;
                                  Serial.println("[update_fs] LittleFS remontado apos falha no Update.end()");
                              }
                          }
                      }
                      else
                      {
                          esp_task_wdt_reset();
                          yield();
                      } });
    }

    void loop()
    {
        if (!server_started)
        {
            setup(false);
            if (!server_started)
                return;
        }
        server.handleClient();
    }
};