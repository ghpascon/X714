#line 1 "/home/gabriel/Desktop/_SMARTX/projects/X714/app/xgrid/_main.h"
#pragma once
#include <Arduino.h>
#include <ArduinoJson.h>
#include <HTTPClient.h>
#include <WiFi.h>
#include <NetworkClientSecure.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <freertos/semphr.h>

extern bool xgrid_on;
extern String xgrid_url, xgrid_username, xgrid_password, xgrid_ca_cert;
extern int xgrid_keepalive_interval, xgrid_refresh_interval;
extern TAG_COMMANDS tag_commands;
extern CONFIG_FILE config_file_commands;
extern WEB_SERVER web_server;
extern READER reader_module;
extern bool read_on, setup_done, wifi_connected, eth_connected;
extern byte temperatura;
extern String eth_state;
extern MySerial myserial;
extern const int max_tags;

// A única tarefa de rede do XGrid é produtora/consumidora de strings; todo acesso
// ao leitor, TagStore, configuração e myserial permanece no loop proprietário.
class XGRID
{
    static constexpr int TAG_BATCH_SIZE = TagStore::CAPACITY;
    // 300 tags + configuração completa (incluindo CA PEM) podem ultrapassar 14 KB.
    static constexpr size_t REQUEST_CAPACITY = 48000;
    static constexpr size_t RESPONSE_CAPACITY = 16000;

    SemaphoreHandle_t mutex = nullptr;
    QueueHandle_t log_queue = nullptr;
    TaskHandle_t task = nullptr;
    String configured_url, configured_user, configured_password, configured_ca_cert;
    String request_body, response_body;
    String status_state = "disabled", connected_user = "", role = "", last_error = "";
    TagRecord sent_records[TAG_BATCH_SIZE] = {};
    int sent_key_count = 0;
    int last_http_code = 0;
    uint32_t config_generation = 0;
    int configured_keepalive_interval = 30, configured_refresh_interval = 15;
    bool configured_enabled = false;
    bool xgrid_capacity_latched = false;
    unsigned long last_snapshot_ms = 0, last_success_ms = 0, last_login_ms = 0;
    unsigned long retry_after_ms = 0;
    bool request_ready = false, request_in_flight = false, response_ready = false, token_valid = false;
    bool network_was_connected = false;
    bool snapshot_reader_connected = false, snapshot_reading = false, snapshot_network_connected = false;
    int snapshot_tag_count = 0;

    static void task_entry(void *arg)
    {
        static_cast<XGRID *>(arg)->worker();
    }

    void lock() const
    {
        if (mutex)
            xSemaphoreTake(mutex, portMAX_DELAY);
    }
    void unlock() const
    {
        if (mutex)
            xSemaphoreGive(mutex);
    }

    void log_locked(const String &message)
    {
        if (!log_queue)
            return;
        char entry[224];
        snprintf(entry, sizeof(entry), "[xgrid] %s", message.c_str());
        xQueueSend(log_queue, entry, 0);
    }

    static String safe_endpoint(const String &url)
    {
        const int scheme_end = url.indexOf("://");
        if (scheme_end < 0)
            return "<invalid-url>";
        const String scheme = url.substring(0, scheme_end + 3);
        const int authority_start = scheme_end + 3;
        int authority_end = url.length();
        const int slash = url.indexOf('/', authority_start);
        const int query = url.indexOf('?', authority_start);
        const int fragment = url.indexOf('#', authority_start);
        if (slash >= 0)
            authority_end = min(authority_end, slash);
        if (query >= 0)
            authority_end = min(authority_end, query);
        if (fragment >= 0)
            authority_end = min(authority_end, fragment);
        String authority = url.substring(authority_start, authority_end);
        const int at = authority.lastIndexOf('@');
        if (at >= 0)
            authority = authority.substring(at + 1);
        String path = slash >= 0 ? url.substring(slash) : "";
        const int path_end = path.indexOf('?');
        if (path_end >= 0)
            path = path.substring(0, path_end);
        const int fragment_end = path.indexOf('#');
        if (fragment_end >= 0)
            path = path.substring(0, fragment_end);
        return scheme + authority + path;
    }

    static String normalized_base(String url)
    {
        url.trim();
        while (url.endsWith("/"))
            url.remove(url.length() - 1);
        return url;
    }

    int post_json(const String &url, const String &body, const String &bearer, const String &ca_cert,
                  String &response, String &transport_error)
    {
        transport_error = "";
        HTTPClient http;
        http.setConnectTimeout(3500);
        http.setTimeout(4500);
        http.setReuse(false);
        int code = -1;
        if (url.startsWith("https://"))
        {
            if (!ca_cert.length())
            {
                transport_error = "HTTPS certificate validation unavailable: configure xgrid_ca_cert";
                return -2;
            }
            NetworkClientSecure *client = new (std::nothrow) NetworkClientSecure();
            if (!client)
            {
                transport_error = "out of memory allocating TLS client";
                return -1;
            }
            // Falha fechado: nunca envia bearer por HTTPS sem uma CA configurada.
            client->setCACert(ca_cert.c_str());
            if (http.begin(*client, url))
            {
                code = perform_post(http, body, bearer, response);
                if (code < 0)
                    transport_error = http.errorToString(code);
                http.end();
            }
            else
                transport_error = "HTTPClient.begin() failed for TLS URL";
            delete client;
        }
        else if (url.startsWith("http://"))
        {
            WiFiClient *client = new (std::nothrow) WiFiClient();
            if (!client)
            {
                transport_error = "out of memory allocating TCP client";
                return -1;
            }
            if (http.begin(*client, url))
            {
                code = perform_post(http, body, bearer, response);
                if (code < 0)
                    transport_error = http.errorToString(code);
                http.end();
            }
            else
                transport_error = "HTTPClient.begin() failed for HTTP URL";
            delete client;
        }
        else
            transport_error = "unsupported URL scheme (expected http or https)";
        return code;
    }

    static int perform_post(HTTPClient &http, const String &body, const String &bearer, String &response)
    {
        http.addHeader("Content-Type", "application/json");
        http.addHeader("Accept", "application/json");
        if (bearer.length())
            http.addHeader("Authorization", "Bearer " + bearer);
        const int code = http.POST((uint8_t *)body.c_str(), body.length());
        if (code > 0)
        {
            response = http.getString();
            if (response.length() > RESPONSE_CAPACITY)
                response = "";
        }
        return code;
    }

    bool authenticate(const String &base, const String &user, const String &password, const String &ca_cert,
                      String &token, String &new_role, String &error)
    {
        DynamicJsonDocument request(512);
        request["username"] = user;
        request["password"] = password;
        String body;
        serializeJson(request, body);
        String response;
        String transport_error;
        const int code = post_json(base + "/api/auth/login", body, "", ca_cert, response, transport_error);
        if (code < 200 || code >= 300)
        {
            error = code < 0 ? "login transport error " + String(code) + ": " + transport_error
                             : "login HTTP " + String(code);
            return false;
        }
        DynamicJsonDocument result(4096);
        if (deserializeJson(result, response) || !result["token"].is<const char *>())
        {
            error = "login response missing token or invalid JSON";
            return false;
        }
        new_role = result["role"] | "";
        if (new_role.equalsIgnoreCase("master"))
        {
            error = "login rejected: role master is not allowed";
            return false;
        }
        token = result["token"].as<String>();
        if (!token.length())
        {
            error = "login returned an empty token";
            return false;
        }
        return true;
    }

    bool wait_or_cancel(uint32_t generation, unsigned long delay_ms)
    {
        const unsigned long until = millis() + delay_ms;
        while ((long)(millis() - until) < 0)
        {
            lock();
            const uint32_t current = config_generation;
            unlock();
            if (current != generation)
                return true;
            vTaskDelay(pdMS_TO_TICKS(100));
        }
        return false;
    }

    void worker()
    {
        String token, active_role;
        uint32_t generation = UINT32_MAX;
        bool enabled = false;
        String base, user, password, ca_cert;
        bool role_rejected = false;
        for (;;)
        {
            lock();
            uint32_t current_generation = config_generation;
            unlock();
            if (current_generation != generation)
            {
                lock();
                current_generation = config_generation;
                base = configured_url;
                user = configured_user;
                password = configured_password;
                ca_cert = configured_ca_cert;
                enabled = configured_enabled && base.length() && user.length() && password.length();
                unlock();
                generation = current_generation;
                token = "";
                active_role = "";
                role_rejected = false;
                lock();
                token_valid = false;
                connected_user = "";
                role = "";
                status_state = enabled ? "waiting_network" : "disabled";
                unlock();
            }
            if (!enabled)
            {
                wait_or_cancel(generation, 1000);
                continue;
            }
            if (role_rejected)
            {
                wait_or_cancel(generation, 1000);
                continue;
            }
            if (!is_connected())
            {
                lock();
                network_was_connected = false;
                const String network_state = String("waiting_network; ethernet=") + (eth_connected ? "up" : "down") +
                                             ", wifi=" + (wifi_connected ? "up" : "down") +
                                             ", wifi_status=" + String((int)WiFi.status());
                if (network_state != last_error)
                {
                    last_error = network_state;
                    log_locked(network_state);
                }
                status_state = "waiting_network";
                unlock();
                wait_or_cancel(generation, 2000);
                continue;
            }
            else
            {
                lock();
                if (!network_was_connected)
                {
                    network_was_connected = true;
                    last_error = "";
                    log_locked("network available; ethernet=" + String(eth_connected ? "up" : "down") +
                               ", wifi=" + String(wifi_connected ? "up" : "down"));
                }
                unlock();
            }
            base = normalized_base(base);
            if (!token.length())
            {
                if (millis() < retry_after_ms)
                {
                    wait_or_cancel(generation, 500);
                    continue;
                }
                lock();
                status_state = "logging_in";
                log_locked("POST " + safe_endpoint(base + "/api/auth/login") + " as username='" + user + "'");
                unlock();
                String error;
                const unsigned long login_started_ms = millis();
                if (!authenticate(base, user, password, ca_cert, token, active_role, error))
                {
                    lock();
                    token_valid = false;
                    status_state = error.indexOf("role master") >= 0 ? "rejected_role" : "login_error";
                    last_error = error;
                    log_locked(error + " (elapsed=" + String(millis() - login_started_ms) + "ms)");
                    unlock();
                    role_rejected = error.indexOf("role master") >= 0;
                    retry_after_ms = role_rejected ? 0 : millis() + 15000;
                    wait_or_cancel(generation, 1000);
                    continue;
                }
                role_rejected = false;
                last_login_ms = millis();
                lock();
                token_valid = true;
                connected_user = user;
                role = active_role;
                status_state = "authenticated";
                last_error = "";
                log_locked("login successful; connected_as='" + user + "', role='" + active_role +
                           "', elapsed=" + String(millis() - login_started_ms) + "ms");
                unlock();
            }
            String body;
            bool ready = false;
            bool reader_connected_for_request = false;
            bool reading_for_request = false;
            bool network_connected_for_request = false;
            int tags_for_request = 0;
            lock();
            if (request_ready && !response_ready)
            {
                body = request_body;
                request_ready = false;
                request_in_flight = true;
                reader_connected_for_request = snapshot_reader_connected;
                reading_for_request = snapshot_reading;
                network_connected_for_request = snapshot_network_connected;
                tags_for_request = snapshot_tag_count;
                ready = true;
                status_state = "sending_keepalive";
            }
            unlock();

            int code = 0;
            String response;
            if (ready)
            {
                String transport_error;
                lock();
                log_locked("POST " + safe_endpoint(base + "/api/x714/keepalive") +
                           " as username='" + user + "' (bearer redacted), payload_bytes=" + String(body.length()) +
                           ", tags=" + String(tags_for_request) +
                           ", connected=" + String(reader_connected_for_request ? "true" : "false") +
                           ", reading=" + String(reading_for_request ? "true" : "false") +
                           ", network_connected=" + String(network_connected_for_request ? "true" : "false"));
                unlock();
                const unsigned long keepalive_started_ms = millis();
                code = post_json(base + "/api/x714/keepalive", body, token, ca_cert, response, transport_error);
                lock();
                last_http_code = code;
                response_body = response;
                request_in_flight = false;
                response_ready = true;
                if (code >= 200 && code < 300)
                {
                    last_success_ms = millis();
                    status_state = "connected";
                    last_error = "";
                    log_locked("keepalive response HTTP " + String(code) + ", elapsed=" +
                               String(millis() - keepalive_started_ms) + "ms, response_bytes=" + String(response.length()));
                }
                else
                {
                    last_error = code < 0 ? "keepalive transport error " + String(code) + ": " + transport_error
                                          : "keepalive HTTP " + String(code);
                    log_locked(last_error + " (elapsed=" + String(millis() - keepalive_started_ms) + "ms)");
                    status_state = "keepalive_error";
                    if (code >= 400 && code < 500)
                    {
                        token = "";
                        token_valid = false;
                        status_state = "token_invalidated";
                        log_locked("4xx response; token invalidated, login will be repeated");
                        retry_after_ms = millis() + 1000;
                    }
                }
                unlock();
            }
            else
            {
                lock();
                const int refresh_minutes = max(1, configured_refresh_interval);
                unlock();
                if (millis() - last_login_ms >= (unsigned long)refresh_minutes * 60000UL)
                {
                    token = "";
                    lock();
                    token_valid = false;
                    status_state = "refreshing_login";
                    unlock();
                }
                vTaskDelay(pdMS_TO_TICKS(100));
            }
        }
    }

    void build_snapshot()
    {
        DynamicJsonDocument doc(REQUEST_CAPACITY);
        JsonObject config = doc.createNestedObject("config");
        config_file_commands.get_config(config, true);
        config["xgrid_password"] = "";

        doc["serial_number"] = get_esp_name();
        const bool reader_connected = setup_done;
        const bool reading = read_on;
        const bool network_connected = is_connected();
        const int pending_tag_count = tag_commands.xgridTagCount();
        JsonObject status = doc.createNestedObject("status");
        status["connected"] = reader_connected;
        status["network"] = eth_connected ? "ethernet" : (wifi_connected ? "wifi" : "offline");
        status["network_connected"] = network_connected;
        status["reading"] = reading;
        status["reader_ready"] = reader_connected;
        status["tag_count"] = pending_tag_count;
        status["tags_in_payload"] = sent_key_count;
        status["temperature"] = temperatura;
        status["uptime_seconds"] = millis() / 1000UL;

        JsonArray tags = doc.createNestedArray("tags");
        sent_key_count = 0;
        const int count = min(TAG_BATCH_SIZE, pending_tag_count);
        for (int i = 0; i < count; ++i)
        {
            const TagRecord *record = tag_commands.getXgridTag(i);
            if (!record)
                continue;
            JsonObject tag = tags.createNestedObject();
            tag["antenna"] = record->ant_number;
            tag["epc"] = record->epc;
            tag["rssi"] = record->rssi;
            tag["tid"] = record->tid;
            sent_records[sent_key_count] = *record;
            ++sent_key_count;
        }
        status["tags_in_payload"] = sent_key_count;

        if (doc.overflowed())
        {
            sent_key_count = 0;
            lock();
            last_error = "keepalive snapshot exceeded JSON capacity";
            status_state = "payload_error";
            log_locked(last_error);
            unlock();
            return;
        }
        String body;
        body.reserve(36000);
        serializeJson(doc, body);
        lock();
        if (body.length() >= REQUEST_CAPACITY)
        {
            sent_key_count = 0;
            last_error = "keepalive payload too large";
            status_state = "payload_error";
            log_locked(last_error);
        }
        else
        {
            request_body = body;
            snapshot_reader_connected = reader_connected;
            snapshot_reading = reading;
            snapshot_network_connected = network_connected;
            snapshot_tag_count = sent_key_count;
            request_ready = true;
            last_snapshot_ms = millis();
        }
        unlock();
    }

    bool make_config_patch(JsonObjectConst data, DynamicJsonDocument &patch, String &error, String &ignored_fields)
    {
        if (data.isNull())
        {
            error = "config_reader job has no object data";
            return false;
        }
        if (!data.containsKey("reader") && !data.containsKey("app") && !data.containsKey("api"))
        {
            // O schema autoritativo é o mesmo do #set_config; não manter uma
            // segunda allowlist incompleta aqui (ela rejeitou, por exemplo, dhcp_on).
            patch.set(data);
            if (patch.overflowed())
            {
                error = "flat config patch exceeds XGrid job buffer";
                return false;
            }
            if (patch.size() == 0)
            {
                error = "config_reader job data is empty";
                return false;
            }
            return true;
        }

        // Aceita payload híbrido: propriedades canônicas no topo e subobjetos
        // reader/app/api. As propriedades planas também serão validadas por set_config.
        for (JsonPairConst pair : data)
        {
            const String key = pair.key().c_str();
            if (key != "reader" && key != "app" && key != "api")
                patch[key] = pair.value();
        }

        if (data.containsKey("reader") && !data["reader"].is<JsonObjectConst>())
        {
            error = "config_reader.data.reader must be an object";
            return false;
        }
        if (data.containsKey("app") && !data["app"].is<JsonObjectConst>())
        {
            error = "config_reader.data.app must be an object";
            return false;
        }
        if (data.containsKey("api") && !data["api"].is<JsonObjectConst>())
        {
            error = "config_reader.data.api must be an object";
            return false;
        }

        JsonObjectConst reader = data["reader"].as<JsonObjectConst>();
        JsonObjectConst app = data["app"].as<JsonObjectConst>();
        if (!reader.isNull())
        {
            for (JsonPairConst pair : reader)
            {
                const String key = pair.key().c_str();
                if (key != "session" && key != "txPower" && key != "inventoryMode")
                {
                    if (ignored_fields.length())
                        ignored_fields += ",";
                    ignored_fields += "reader." + key;
                }
            }
            if (!reader["session"].isNull())
            {
                if (patch.containsKey("session"))
                {
                    error = "conflicting flat and nested values for session";
                    return false;
                }
                patch["session"] = reader["session"];
            }
            if (!reader["txPower"].isNull())
            {
                if (!reader["txPower"].is<int>() && !reader["txPower"].is<unsigned int>())
                {
                    error = "config_reader.data.reader.txPower must be an integer";
                    return false;
                }
                for (int i = 1; i <= ant_qtd; ++i)
                {
                    String key = "antenna_" + String(i);
                    if (patch.containsKey(key))
                    {
                        error = "conflicting flat and nested values for " + key;
                        return false;
                    }
                    patch[key]["power"] = reader["txPower"];
                }
            }
            if (!reader["inventoryMode"].isNull())
            {
                if (!reader["inventoryMode"].is<const char *>())
                {
                    error = "config_reader.data.reader.inventoryMode must be a string";
                    return false;
                }
                String mode = reader["inventoryMode"].as<String>();
                mode.toUpperCase();
                if (mode == "EPC_TID")
                {
                    if (patch.containsKey("read_tid"))
                    {
                        error = "conflicting flat and nested values for read_tid";
                        return false;
                    }
                    patch["read_tid"] = true;
                }
                else if (mode == "EPC" || mode == "EPC_ONLY")
                {
                    if (patch.containsKey("read_tid"))
                    {
                        error = "conflicting flat and nested values for read_tid";
                        return false;
                    }
                    patch["read_tid"] = false;
                }
                else
                {
                    error = "unsupported reader.inventoryMode";
                    return false;
                }
            }
        }
        if (!app.isNull())
        {
            for (JsonPairConst pair : app)
            {
                const String key = pair.key().c_str();
                if (key != "buzzerEnabled" && key != "readTid" && key != "prefixes")
                {
                    if (ignored_fields.length())
                        ignored_fields += ",";
                    ignored_fields += "app." + key;
                }
            }
            if (!app["buzzerEnabled"].isNull())
            {
                if (!app["buzzerEnabled"].is<bool>())
                {
                    error = "config_reader.data.app.buzzerEnabled must be boolean";
                    return false;
                }
                if (patch.containsKey("buzzer_on"))
                {
                    error = "conflicting flat and nested values for buzzer_on";
                    return false;
                }
                patch["buzzer_on"] = app["buzzerEnabled"];
            }
            if (!app["readTid"].isNull())
            {
                if (!app["readTid"].is<bool>())
                {
                    error = "config_reader.data.app.readTid must be boolean";
                    return false;
                }
                if (patch.containsKey("read_tid"))
                {
                    error = "conflicting flat and nested values for read_tid";
                    return false;
                }
                patch["read_tid"] = app["readTid"];
            }
            JsonArrayConst prefixes = app["prefixes"].as<JsonArrayConst>();
            if (!app["prefixes"].isNull())
            {
                if (prefixes.isNull())
                {
                    error = "config_reader.data.app.prefixes must be an array";
                    return false;
                }
                if (prefixes.size() > 1)
                {
                    error = "multiple app.prefixes are not supported by the local single-prefix setting";
                    return false;
                }
                if (prefixes.size() == 1 && !prefixes[0].is<const char *>())
                {
                    error = "config_reader.data.app.prefixes[0] must be a string";
                    return false;
                }
                if (patch.containsKey("prefix"))
                {
                    error = "conflicting flat and nested values for prefix";
                    return false;
                }
                patch["prefix"] = prefixes.size() ? prefixes[0].as<String>() : "";
            }
        }
        JsonObjectConst api = data["api"].as<JsonObjectConst>();
        if (!api.isNull())
        {
            for (JsonPairConst pair : api)
            {
                if (ignored_fields.length())
                    ignored_fields += ",";
                ignored_fields += "api." + String(pair.key().c_str());
            }
        }
        if (patch.overflowed())
        {
            error = "mapped config_reader patch exceeds buffer";
            return false;
        }
        if (patch.isNull() || patch.size() == 0)
        {
            error = "config_reader job contains no local settings supported by set_config";
            return false;
        }
        return true;
    }

    void process_response()
    {
        String response;
        int code;
        lock();
        response = response_body;
        code = last_http_code;
        response_body = "";
        response_ready = false;
        unlock();

        if (code >= 200 && code < 300)
        {
            for (int i = 0; i < sent_key_count; ++i)
                tag_commands.removeTagIfUnchanged(sent_records[i]);
            sent_key_count = 0;
        }
        else
            sent_key_count = 0;

        if (!response.length())
            return;
        DynamicJsonDocument result(RESPONSE_CAPACITY);
        if (deserializeJson(result, response))
        {
            lock();
            last_error = "keepalive returned invalid JSON";
            log_locked(last_error);
            unlock();
            return;
        }
        JsonVariantConst jobs_value = result["jobs"];
        if (jobs_value.isNull())
        {
            lock();
            log_locked("keepalive response has no 'jobs' field; no config job to process");
            unlock();
            return;
        }
        JsonArrayConst jobs = jobs_value.as<JsonArrayConst>();
        if (jobs.isNull())
        {
            lock();
            last_error = "keepalive response field 'jobs' is not an array";
            log_locked(last_error);
            unlock();
            return;
        }

        const String local_serial = get_esp_name();
        size_t config_reader_count = 0;
        size_t matched_count = 0;
        size_t applied_count = 0;
        size_t rejected_count = 0;
        size_t skipped_count = 0;
        for (JsonObjectConst job : jobs)
        {
            const String target = job["serial_number"] | "";
            const String type = job["type"] | "";
            if (type != "config_reader")
            {
                ++skipped_count;
                continue;
            }
            ++config_reader_count;
            if (target != local_serial)
            {
                ++skipped_count;
                continue;
            }
            ++matched_count;

            JsonObjectConst job_data = job["data"].as<JsonObjectConst>();
            // Compatibilidade com envelopamento opcional {"data":{"config":{...}}}
            // ou {"data":{"data":{...}}}; não desembrulhar objetos mistos.
            if (job_data.size() == 1 && job_data["config"].is<JsonObjectConst>())
                job_data = job_data["config"].as<JsonObjectConst>();
            else if (job_data.size() == 1 && job_data["data"].is<JsonObjectConst>())
                job_data = job_data["data"].as<JsonObjectConst>();

            DynamicJsonDocument patch_doc(8192);
            String error;
            String ignored_fields;
            if (!make_config_patch(job_data, patch_doc, error, ignored_fields))
            {
                ++rejected_count;
                lock();
                last_error = "config_reader job rejected for " + local_serial + ": " + error;
                log_locked(last_error);
                unlock();
                continue;
            }
            uint16_t effects = CONFIG_FILE::APPLY_NONE;
            if (!config_file_commands.set_config(patch_doc.as<JsonObjectConst>(), effects, error))
            {
                ++rejected_count;
                lock();
                last_error = "config_reader job rejected by set_config for " + local_serial + ": " + error;
                log_locked(last_error);
                unlock();
                continue;
            }
            web_server.apply_config_effects(effects);
            ++applied_count;
            if (ignored_fields.length() > 80)
                ignored_fields = ignored_fields.substring(0, 77) + "...";
            lock();
            log_locked("config_reader job applied for " + local_serial + ", keys=" + String(patch_doc.size()) +
                       ", effects=" + String(effects) +
                       (ignored_fields.length() ? ", unsupported fields ignored=" + ignored_fields : ""));
            unlock();
        }
        lock();
        log_locked("jobs summary: total=" + String(jobs.size()) + ", config_reader=" + String(config_reader_count) +
                   ", matched=" + String(matched_count) + ", applied=" + String(applied_count) +
                   ", rejected=" + String(rejected_count) + ", skipped=" + String(skipped_count));
        unlock();
    }

public:
    void setup()
    {
        if (!mutex)
            mutex = xSemaphoreCreateMutex();
        if (!log_queue)
            log_queue = xQueueCreate(12, 224);
        if (!mutex || !log_queue)
        {
            Serial.println("[xgrid] failed to create state mutex or log queue");
            return;
        }
        if (!task && xTaskCreate(task_entry, "XGridNet", 12288, this, 1, &task) != pdPASS)
        {
            task = nullptr;
            myserial.write("[xgrid] failed to start network worker");
        }
    }

    void loop()
    {
        if (!mutex)
            return;
        const bool config_changed = xgrid_on != configured_enabled || xgrid_url != configured_url ||
                                    xgrid_username != configured_user || xgrid_password != configured_password ||
                                    xgrid_ca_cert != configured_ca_cert ||
                                    xgrid_keepalive_interval != configured_keepalive_interval ||
                                    xgrid_refresh_interval != configured_refresh_interval;
        lock();
        if (config_changed)
        {
            configured_url = xgrid_url;
            configured_user = xgrid_username;
            configured_password = xgrid_password;
            configured_ca_cert = xgrid_ca_cert;
            configured_enabled = xgrid_on;
            configured_keepalive_interval = xgrid_keepalive_interval;
            configured_refresh_interval = xgrid_refresh_interval;
            ++config_generation;
            if (!request_in_flight && !response_ready)
            {
                request_ready = false;
                sent_key_count = 0;
            }
            const bool credentials_ready = xgrid_url.length() && xgrid_username.length() && xgrid_password.length();
            const String next_action = !xgrid_on ? "disabled" : !credentials_ready ? "configure URL, username, and password"
                                                            : is_connected()       ? "login"
                                                                                   : "wait for network";
            log_locked("config accepted; enabled=" + String(xgrid_on ? "yes" : "no") +
                       ", endpoint='" + safe_endpoint(xgrid_url) + "', username='" + xgrid_username +
                       "', password=" + String(xgrid_password.length() ? "configured" : "missing") +
                       ", ca=" + String(xgrid_ca_cert.length() ? "configured" : "missing") +
                       ", keepalive=" + String(xgrid_keepalive_interval) + "s, relogin=" +
                       String(xgrid_refresh_interval) + "min; next action=" + next_action);
        }
        bool has_response = response_ready;
        const bool enabled = configured_enabled && configured_url.length() && configured_user.length() && configured_password.length();
        const unsigned long snapshot_interval = (unsigned long)max(5, configured_keepalive_interval) * 1000UL;
        const bool xgrid_at_capacity = tag_commands.xgridTagCount() >= TagStore::CAPACITY;
        const bool interval_elapsed = !last_snapshot_ms || millis() - last_snapshot_ms >= snapshot_interval;
        const bool worker_idle = !request_ready && !request_in_flight && !response_ready;
        const bool capacity_reached_now = enabled && worker_idle && xgrid_at_capacity && !xgrid_capacity_latched;
        if (!xgrid_at_capacity)
            xgrid_capacity_latched = false;
        else if (capacity_reached_now)
            xgrid_capacity_latched = true;
        const bool can_snapshot = enabled && !request_ready && !request_in_flight && !response_ready &&
                                  (capacity_reached_now || interval_elapsed);
        unlock();

        char entry[224];
        for (int i = 0; i < 4 && xQueueReceive(log_queue, entry, 0) == pdTRUE; ++i)
            myserial.write(String(entry));
        if (has_response)
            process_response();
        if (can_snapshot)
            build_snapshot();
    }

    void add_status(JsonObject status)
    {
        lock();
        status["enabled"] = xgrid_on;
        status["state"] = status_state;
        status["connected_as"] = connected_user;
        status["role"] = role;
        status["authenticated"] = token_valid;
        status["last_error"] = last_error;
        status["last_http_code"] = last_http_code;
        status["last_success_ms_ago"] = last_success_ms ? millis() - last_success_ms : 0;
        status["last_login_ms_ago"] = last_login_ms ? millis() - last_login_ms : 0;
        status["pending_tags"] = tag_commands.tagCount();
        status["keepalive_interval_seconds"] = xgrid_keepalive_interval;
        status["refresh_interval_minutes"] = xgrid_refresh_interval;
        unlock();
    }
};

extern XGRID xgrid;
inline void xgrid_add_status(JsonObject status) { xgrid.add_status(status); }
inline void xgrid_emit_serial_status()
{
    DynamicJsonDocument doc(1024);
    xgrid.add_status(doc.to<JsonObject>());
    String output;
    serializeJson(doc, output);
    myserial.write("#XGRID_STATUS:" + output);
}
