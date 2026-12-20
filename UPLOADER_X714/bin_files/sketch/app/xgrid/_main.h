#line 1 "/home/gabriel/Desktop/_SMARTX/projects/X714/app/xgrid/_main.h"
#pragma once
#include <Arduino.h>
#include <ArduinoJson.h>
#include <HTTPClient.h>
#include <asyncHTTPrequest.h>
#include <WiFi.h>
#include <NetworkClientSecure.h>
#include <esp_heap_caps.h>
#include <utility>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <freertos/semphr.h>
#include <esp_task_wdt.h>

extern bool xgrid_on;
extern TAG_COMMANDS tag_commands;
extern CONFIG_FILE config_file_commands;
extern WEB_SERVER web_server;
extern READER reader_module;
extern bool read_on, setup_done, wifi_connected, eth_connected;
extern volatile uint16_t wifi_disconnect_reason;
extern byte temperatura;
extern String eth_state;
extern MySerial myserial;
extern const int max_tags;

// Marcador de diagnóstico mantido em RTC (sobrevive a panic/WDT): indica a última etapa do XGrid
// antes de um reinício e é impresso no próximo boot.
struct XgridCrumb
{
    uint32_t magic;
    uint32_t stage;
    uint32_t detail;
    uint32_t free_heap;
    uint32_t largest_block;
};
static RTC_NOINIT_ATTR XgridCrumb xgrid_crumb;
static constexpr uint32_t XGRID_CRUMB_MAGIC = 0x58475244;
enum XgridStage : uint32_t
{
    XS_SNAPSHOT_BEGIN = 1,
    XS_SNAPSHOT_DONE,
    XS_POST_BEGIN,
    XS_POST_END,
    XS_RESPONSE_BEGIN,
    XS_RESPONSE_TAGS_REMOVED,
    XS_RESPONSE_PARSED,
    XS_JOB_APPLY_BEGIN,
    XS_JOB_APPLY_END,
    XS_IDLE
};
static inline void xgrid_mark(XgridStage stage, uint32_t detail = 0)
{
    xgrid_crumb.magic = XGRID_CRUMB_MAGIC;
    xgrid_crumb.stage = stage;
    xgrid_crumb.detail = detail;
    xgrid_crumb.free_heap = ESP.getFreeHeap();
    xgrid_crumb.largest_block = heap_caps_get_largest_free_block(MALLOC_CAP_8BIT);
}

// A única tarefa de rede do XGrid é produtora/consumidora de strings; todo acesso
// ao leitor, TagStore, configuração e myserial permanece no loop proprietário.
class XGRID
{
    static constexpr int TAG_BATCH_SIZE = 20;
    static constexpr int TAG_CAPACITY_TRIGGER = TagStore::CAPACITY - TAG_BATCH_SIZE;
    static constexpr unsigned long BATCH_RETRY_BACKOFF_MS = 5000UL;
    // Lotes limitados a TAG_BATCH_SIZE tags para reduzir o pico de memória durante o POST.
    static constexpr size_t REQUEST_CAPACITY = 32000;
    static constexpr size_t RESPONSE_CAPACITY = 16000;
    // O documento JSON é dimensionado pelo número real de tags (em vez de 48 KB fixos),
    // reduzindo o pico de heap e a fragmentação que antecedem o handshake TLS.
    static constexpr size_t SNAPSHOT_BASE_CAPACITY = 8192;
    static constexpr size_t SNAPSHOT_TAG_CAPACITY = 192;
    static constexpr size_t SNAPSHOT_HEAP_MARGIN = 8192;
    // Blocos contíguos mínimos antes de iniciar uma requisição; abaixo disso adia em vez de arriscar reset.
    static constexpr size_t TLS_MIN_LARGEST_BLOCK = 24576;
    static constexpr size_t HTTP_MIN_LARGEST_BLOCK = 8192;
    static constexpr unsigned long HEAP_DEFER_MS = 3000UL;
    static constexpr unsigned long NETWORK_QUIESCE_TIMEOUT_MS = 15000UL;
    static constexpr unsigned long ASYNC_HTTP_TOTAL_TIMEOUT_MS = 20000UL;
    static constexpr unsigned long ASYNC_HTTP_ABORT_GRACE_MS = 2000UL;
    static constexpr uint32_t WORKER_STACK_BYTES = 16384; // TLS + HTTPClient exigem pilha folgada

    class LimitedResponseStream : public Stream
    {
        String buffer_;
        size_t limit_;
        bool too_large_ = false;
        bool allocation_failed_ = false;

    public:
        LimitedResponseStream(size_t limit, size_t expected_size) : limit_(limit)
        {
            const size_t initial = expected_size > 0 ? min(expected_size, limit_) : 1024;
            if (initial && !buffer_.reserve(initial))
                allocation_failed_ = true;
        }

        int available() override { return 0; }
        int read() override { return -1; }
        int peek() override { return -1; }
        void flush() override {}

        size_t write(uint8_t value) override
        {
            return write(&value, 1);
        }

        size_t write(const uint8_t *data, size_t length) override
        {
            if (allocation_failed_)
                return length; // Drena a rede sem tentar alocar mais memória.

            const size_t remaining = buffer_.length() < limit_ ? limit_ - buffer_.length() : 0;
            const size_t accepted = min(length, remaining);
            if (accepted && !buffer_.concat(reinterpret_cast<const char *>(data), accepted))
                allocation_failed_ = true;
            if (accepted < length)
                too_large_ = true;
            return length; // Conta bytes descartados para HTTPClient continuar drenando chunks.
        }

        bool too_large() const { return too_large_; }
        bool allocation_failed() const { return allocation_failed_; }
        String take() { return std::move(buffer_); }
    };

    SemaphoreHandle_t mutex = nullptr;
    QueueHandle_t log_queue = nullptr;
    TaskHandle_t task = nullptr;
    asyncHTTPrequest async_http_request;
    volatile bool async_http_response_too_large = false;
    String configured_url, configured_user, configured_password;
    String request_body, response_body;
    String status_state = "disabled", connected_user = "", role = "", last_error = "";
    TagRecord sent_records[TAG_BATCH_SIZE] = {};
    int sent_key_count = 0;
    int last_http_code = 0;
    uint32_t config_generation = 0;
    uint32_t snapshot_generation = 0, response_generation = 0;
    int configured_keepalive_interval = 30, configured_refresh_interval = 15;
    bool configured_enabled = false;
    bool periodic_keepalive_due = false;
    bool periodic_timer_started = false;
    uint32_t last_reported_tag_drops = 0;
    unsigned long last_success_ms = 0, last_login_ms = 0;
    unsigned long last_periodic_keepalive_ms = 0;
    unsigned long retry_after_ms = 0, batch_retry_after_ms = 0;
    bool request_ready = false, request_in_flight = false, response_ready = false, token_valid = false;
    bool network_was_connected = false;
    bool snapshot_reader_connected = false, snapshot_reading = false, snapshot_network_connected = false;
    int snapshot_tag_count = 0;
    // net_busy: o worker está usando a rede (login/keepalive). net_paused: o loop pediu quiescência
    // para aplicar um job que pode reconfigurar Ethernet/Wi-Fi sem derrubar sockets em uso.
    bool net_busy = false, net_paused = false;
    unsigned long snapshot_defer_until_ms = 0, last_net_publish_ms = 0;
    // Cópia do estado Ethernet publicada pelo loop; o worker nunca lê a String global compartilhada.
    char net_eth_state[24] = "";

    static void task_entry(void *arg)
    {
        static_cast<XGRID *>(arg)->worker();
    }

    static void async_http_ready_state_changed(void *arg, asyncHTTPrequest *request, int ready_state)
    {
        XGRID *self = static_cast<XGRID *>(arg);
        if (ready_state == 2) // readyStateHdrsRecvd
        {
            char *declared_length = request->respHeaderValue("Content-Length");
            if (declared_length && strtoull(declared_length, nullptr, 10) > RESPONSE_CAPACITY)
            {
                self->async_http_response_too_large = true;
                request->abort();
            }
        }
        if (ready_state == 4 && self->task) // readyStateDone
            xTaskNotifyGive(self->task);
    }

    static void async_http_on_data(void *arg, asyncHTTPrequest *request, size_t available)
    {
        XGRID *self = static_cast<XGRID *>(arg);
        if (request->responseLength() > RESPONSE_CAPACITY || available > RESPONSE_CAPACITY)
        {
            self->async_http_response_too_large = true;
            request->abort();
        }
    }

    int post_http_json_async(const String &url, const String &body, const String &bearer,
                             String &response, String &transport_error,
                             size_t &response_declared_bytes, bool &response_too_large)
    {
        response_declared_bytes = 0;
        response_too_large = false;
        transport_error = "";
        response = "";
        if (!task)
        {
            transport_error = "XGrid network worker is unavailable";
            return -1;
        }
        if (async_http_request.readyState() != 0 && async_http_request.readyState() != 4)
        {
            transport_error = "previous asynchronous HTTP request is still active";
            return -1;
        }

        while (ulTaskNotifyTake(pdTRUE, 0) > 0)
        {
        }
        async_http_response_too_large = false;
        async_http_request.setDebug(false);
        async_http_request.setTimeout(15);
        async_http_request.onReadyStateChange(async_http_ready_state_changed, this);
        async_http_request.onData(async_http_on_data, this);
        if (!async_http_request.open("POST", url.c_str()))
        {
            transport_error = "asyncHTTPrequest.open() failed";
            return -1;
        }

        async_http_request.setReqHeader("Content-Type", "application/json");
        async_http_request.setReqHeader("Accept", "application/json");
        async_http_request.setReqHeader("Connection", "close");
        if (bearer.length())
        {
            const String authorization = "Bearer " + bearer;
            async_http_request.setReqHeader("Authorization", authorization.c_str());
        }
        if (!async_http_request.send(body.c_str()))
        {
            transport_error = "asyncHTTPrequest.send() failed";
            return -1;
        }

        const unsigned long started_ms = millis();
        while (async_http_request.readyState() != 4 &&
               millis() - started_ms < ASYNC_HTTP_TOTAL_TIMEOUT_MS)
        {
            ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(100));
        }
        if (async_http_request.readyState() != 4)
        {
            async_http_request.abort();
            const unsigned long abort_started_ms = millis();
            while (async_http_request.readyState() != 4 &&
                   millis() - abort_started_ms < ASYNC_HTTP_ABORT_GRACE_MS)
                ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(50));
            if (async_http_request.readyState() != 4)
            {
                transport_error = "asyncHTTPrequest timed out and did not finish aborting";
                return -11;
            }
            transport_error = "asynchronous HTTP request timed out";
            return -11;
        }

        const int code = async_http_request.responseHTTPcode();
        response_declared_bytes = async_http_request.responseLength();
        response_too_large = async_http_response_too_large || response_declared_bytes > RESPONSE_CAPACITY;
        if (code > 0 && !response_too_large)
        {
            response = async_http_request.responseText();
            if (response.length() > RESPONSE_CAPACITY)
            {
                response = "";
                response_too_large = true;
            }
        }
        if (code < 0)
            transport_error = "asyncHTTPrequest error code " + String(code);
        return code;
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

    void log_resources_locked(const char *stage)
    {
        const uint32_t heap_free = ESP.getFreeHeap();
        const uint32_t heap_min = ESP.getMinFreeHeap();
        const uint32_t largest_block = heap_caps_get_largest_free_block(MALLOC_CAP_8BIT);
        const UBaseType_t stack_hwm = uxTaskGetStackHighWaterMark(nullptr);
        char message[176];
        snprintf(message, sizeof(message),
                 "resources %s: heap_free=%u, heap_min=%u, largest_8bit=%u, task_stack_hwm_raw=%u",
                 stage, (unsigned int)heap_free, (unsigned int)heap_min,
                 (unsigned int)largest_block, (unsigned int)stack_hwm);
        log_locked(message);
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

    int post_json(const String &url, const String &body, const String &bearer,
                  String &response, String &transport_error, size_t &response_declared_bytes,
                  bool &response_too_large)
    {
        if (url.startsWith("http://"))
            return post_http_json_async(url, body, bearer, response, transport_error,
                                        response_declared_bytes, response_too_large);

        transport_error = "";
        response_declared_bytes = 0;
        response_too_large = false;
        HTTPClient http;
        http.setConnectTimeout(3500);
        http.setTimeout(4500);
        http.setReuse(false);
        int code = -1;
        if (url.startsWith("https://"))
        {
            NetworkClientSecure *client = new (std::nothrow) NetworkClientSecure();
            if (!client)
            {
                transport_error = "out of memory allocating TLS client";
                return -1;
            }
            // Mantém a criptografia TLS, mas não valida a cadeia/certificado do servidor.
            client->setInsecure();
            client->setHandshakeTimeout(8); // padrão do core é 120 s
            if (http.begin(*client, url))
            {
                code = perform_post(http, body, bearer, response, response_declared_bytes, response_too_large);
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
                code = perform_post(http, body, bearer, response, response_declared_bytes, response_too_large);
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

    static int perform_post(HTTPClient &http, const String &body, const String &bearer, String &response,
                            size_t &response_declared_bytes, bool &response_too_large)
    {
        http.addHeader("Content-Type", "application/json");
        http.addHeader("Accept", "application/json");
        if (bearer.length())
            http.addHeader("Authorization", "Bearer " + bearer);
        const int code = http.POST((uint8_t *)body.c_str(), body.length());
        if (code > 0)
        {
            const int declared_size = http.getSize();
            if (declared_size > 0)
            {
                response_declared_bytes = (size_t)declared_size;
                if (response_declared_bytes > RESPONSE_CAPACITY)
                {
                    response_too_large = true;
                    return code;
                }
            }
            LimitedResponseStream sink(RESPONSE_CAPACITY, declared_size > 0 ? (size_t)declared_size : 0);
            const int received = http.writeToStream(&sink);
            if (received < 0)
                return received;
            response = sink.take();
            response_too_large = sink.too_large() || sink.allocation_failed();
            const int final_size = http.getSize();
            if (!response_declared_bytes && final_size > 0)
                response_declared_bytes = (size_t)final_size;
            if (!response_declared_bytes)
                response_declared_bytes = (size_t)received;
        }
        return code;
    }

    bool authenticate(const String &base, const String &user, const String &password,
                      String &token, String &new_role, String &error)
    {
        DynamicJsonDocument request(1024);
        request["username"] = user;
        request["password"] = password;
        String body;
        serializeJson(request, body);
        String response;
        String transport_error;
        size_t response_declared_bytes = 0;
        bool response_too_large = false;
        const int code = post_json(base + "/api/auth/login", body, "", response, transport_error,
                                   response_declared_bytes, response_too_large);
        if (code < 200 || code >= 300)
        {
            error = code < 0 ? "login transport error " + String(code) + ": " + transport_error
                             : "login HTTP " + String(code);
            return false;
        }
        if (response_too_large)
        {
            error = "login response exceeds configured limit (declared_bytes=" + String(response_declared_bytes) + ")";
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
        String base, user, password;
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
                                             ", eth_state=" + net_eth_state +
                                             ", wifi_status=" + String((int)WiFi.status()) +
                                             ", wifi_disconnect_reason=" + String((unsigned int)wifi_disconnect_reason);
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
                if (net_paused)
                {
                    unlock();
                    vTaskDelay(pdMS_TO_TICKS(50));
                    continue;
                }
                net_busy = true;
                status_state = "logging_in";
                log_locked("POST " + safe_endpoint(base + "/api/auth/login") + " as username='" + user + "'");
                unlock();
                String error;
                const unsigned long login_started_ms = millis();
                if (!authenticate(base, user, password, token, active_role, error))
                {
                    lock();
                    net_busy = false;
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
                net_busy = false;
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
            if (request_ready && !response_ready && !net_paused)
            {
                const size_t required_block = base.startsWith("https://") ? TLS_MIN_LARGEST_BLOCK : HTTP_MIN_LARGEST_BLOCK;
                const size_t largest_block = heap_caps_get_largest_free_block(MALLOC_CAP_8BIT);
                if (largest_block < required_block)
                {
                    // Libera o corpo, mas devolve o lote pelo caminho comum de rollback.
                    String discarded(std::move(request_body));
                    request_ready = false;
                    request_in_flight = false;
                    last_http_code = -12;
                    response_generation = snapshot_generation;
                    response_body = "";
                    response_ready = true;
                    snapshot_defer_until_ms = millis() + HEAP_DEFER_MS;
                    batch_retry_after_ms = millis() + BATCH_RETRY_BACKOFF_MS;
                    status_state = "low_memory";
                    last_error = "keepalive deferred: largest free block " + String((unsigned int)largest_block) +
                                 " < required " + String((unsigned int)required_block);
                    log_locked(last_error);
                }
                else
                {
                    body = std::move(request_body);
                    request_ready = false;
                    request_in_flight = true;
                    net_busy = true;
                    reader_connected_for_request = snapshot_reader_connected;
                    reading_for_request = snapshot_reading;
                    network_connected_for_request = snapshot_network_connected;
                    tags_for_request = snapshot_tag_count;
                    ready = true;
                    status_state = "sending_keepalive";
                }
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
                log_resources_locked("before_keepalive_post");
                unlock();
                const unsigned long keepalive_started_ms = millis();
                size_t response_declared_bytes = 0;
                bool response_too_large = false;
                xgrid_mark(XS_POST_BEGIN, body.length());
                code = post_json(base + "/api/x714/keepalive", body, token, response, transport_error,
                                 response_declared_bytes, response_too_large);
                xgrid_mark(XS_POST_END, (uint32_t)code);
                lock();
                net_busy = false;
                log_resources_locked("after_keepalive_post");
                last_http_code = code;
                response_generation = snapshot_generation;
                if (response_too_large)
                    response = "";
                const size_t response_bytes = response.length();
                response_body = std::move(response);
                request_in_flight = false;
                response_ready = true;
                if (code >= 200 && code < 300)
                {
                    batch_retry_after_ms = 0;
                    last_success_ms = millis();
                    status_state = "connected";
                    last_error = response_too_large
                                     ? "keepalive response omitted (over limit or allocation failure); jobs were not processed"
                                     : "";
                    log_locked("keepalive response HTTP " + String(code) + ", elapsed=" +
                               String(millis() - keepalive_started_ms) + "ms, response_bytes=" + String(response_bytes) +
                               ", declared_bytes=" + String(response_declared_bytes) +
                               (response_too_large ? ", response_omitted=over_limit_or_memory" : ""));
                }
                else
                {
                    batch_retry_after_ms = millis() + BATCH_RETRY_BACKOFF_MS;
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

    void defer_snapshot(const String &reason)
    {
        lock();
        snapshot_defer_until_ms = millis() + HEAP_DEFER_MS;
        status_state = "low_memory";
        last_error = reason;
        log_locked(reason);
        log_resources_locked("snapshot_deferred");
        unlock();
    }

    // Chamado pelo loop: impede o worker de iniciar novas operações de rede e espera a atual terminar.
    bool quiesce_network()
    {
        lock();
        net_paused = true;
        unlock();
        const unsigned long started = millis();
        for (;;)
        {
            lock();
            const bool busy = net_busy;
            unlock();
            if (!busy)
                return true;
            if (millis() - started >= NETWORK_QUIESCE_TIMEOUT_MS)
                return false;
            esp_task_wdt_reset();
            vTaskDelay(pdMS_TO_TICKS(20));
        }
    }

    void resume_network()
    {
        lock();
        net_paused = false;
        unlock();
    }

    void build_snapshot()
    {
        if (!task)
        {
            defer_snapshot("keepalive snapshot deferred: network worker is unavailable");
            return;
        }
        const int pending_tag_count = tag_commands.xgridTagCount();
        const int count = min(TAG_BATCH_SIZE, pending_tag_count);
        xgrid_mark(XS_SNAPSHOT_BEGIN, count);
        const size_t doc_capacity = SNAPSHOT_BASE_CAPACITY + (size_t)count * SNAPSHOT_TAG_CAPACITY;
        const size_t largest_block = heap_caps_get_largest_free_block(MALLOC_CAP_8BIT);
        if (largest_block < doc_capacity + SNAPSHOT_HEAP_MARGIN)
        {
            defer_snapshot("keepalive snapshot deferred: largest free block " + String((unsigned int)largest_block) +
                           " < required " + String((unsigned int)(doc_capacity + SNAPSHOT_HEAP_MARGIN)));
            return;
        }
        String body;
        const bool reader_connected = setup_done;
        const bool reading = read_on;
        const bool network_connected = is_connected();
        {
            DynamicJsonDocument doc(doc_capacity);
            if (doc.capacity() == 0)
            {
                defer_snapshot("keepalive snapshot deferred: JSON document allocation failed");
                return;
            }
            JsonObject config = doc.createNestedObject("config");
            config_file_commands.get_config(config, true);
            doc["serial_number"] = get_esp_name();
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
                snapshot_defer_until_ms = millis() + HEAP_DEFER_MS;
                last_error = "keepalive snapshot exceeded JSON capacity";
                status_state = "payload_error";
                log_locked(last_error);
                unlock();
                return;
            }
            const size_t serialized_size = measureJson(doc);
            if (serialized_size >= REQUEST_CAPACITY)
            {
                sent_key_count = 0;
                lock();
                snapshot_defer_until_ms = millis() + HEAP_DEFER_MS;
                last_error = "keepalive payload exceeds request capacity";
                status_state = "payload_error";
                log_locked(last_error + ": measured_bytes=" + String(serialized_size));
                log_resources_locked("snapshot_oversize");
                unlock();
                return;
            }
            if (!body.reserve(serialized_size) || serializeJson(doc, body) != serialized_size ||
                body.length() != serialized_size)
            {
                sent_key_count = 0;
                lock();
                snapshot_defer_until_ms = millis() + HEAP_DEFER_MS;
                last_error = "keepalive payload serialization failed (out of memory)";
                status_state = "payload_error";
                log_locked(last_error + ": expected_bytes=" + String(serialized_size) +
                           ", actual_bytes=" + String(body.length()));
                log_resources_locked("snapshot_serialize_failed");
                unlock();
                return;
            }
        }
        lock();
        log_resources_locked("snapshot_serialized");
        unlock();
        lock();
        if (body.length() >= REQUEST_CAPACITY)
        {
            sent_key_count = 0;
            snapshot_defer_until_ms = millis() + HEAP_DEFER_MS;
            last_error = "keepalive payload too large";
            status_state = "payload_error";
            log_locked(last_error);
        }
        else
        {
            int claimed_count = 0;
            while (claimed_count < sent_key_count && tag_commands.claimXgridTag(sent_records[claimed_count]))
                ++claimed_count;
            if (claimed_count != sent_key_count)
            {
                tag_commands.restoreXgridBatch(sent_records, claimed_count);
                sent_key_count = 0;
                snapshot_defer_until_ms = millis() + HEAP_DEFER_MS;
                last_error = "keepalive snapshot changed while claiming tags; retry deferred";
                status_state = "payload_error";
                log_locked(last_error);
            }
            else
            {
                request_body = std::move(body);
                snapshot_reader_connected = reader_connected;
                snapshot_reading = reading;
                snapshot_network_connected = network_connected;
                snapshot_tag_count = sent_key_count;
                request_ready = true;
                snapshot_generation = config_generation;
            }
        }
        unlock();
        xgrid_mark(XS_SNAPSHOT_DONE, sent_key_count);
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
        uint32_t received_generation;
        uint32_t current_generation;
        lock();
        response = std::move(response_body);
        code = last_http_code;
        received_generation = response_generation;
        current_generation = config_generation;
        response_ready = false;
        unlock();

        const bool accepted = code >= 200 && code < 300;
        const bool same_generation = received_generation == current_generation;
        xgrid_mark(XS_RESPONSE_BEGIN, (uint32_t)code);
        int restored_to_outbox = 0;
        bool more_batches_pending = false;
        if (accepted)
        {
            tag_commands.finishXgridBatch(sent_key_count);
            sent_key_count = 0;
            more_batches_pending = same_generation && tag_commands.xgridTagCount() > 0;
            if (!more_batches_pending)
            {
                if (same_generation)
                {
                    // The dispatched batch was removed when claimed. Do not clear the
                    // shared tag stores here: they may now contain reads made in flight.
                    tag_commands.clearXgridSentCycle();
                    periodic_keepalive_due = false;
                    last_periodic_keepalive_ms = millis();
                    periodic_timer_started = true;
                }
                else
                    tag_commands.clearXgridSentCycle();
            }
            lock();
            log_locked("keepalive batch acknowledged; pending_tags=" + String(tag_commands.xgridTagCount()));
            if (more_batches_pending)
                log_locked("keepalive batch acknowledged; sending next batch, pending_tags=" +
                           String(tag_commands.xgridTagCount()));
            else if (same_generation)
                log_locked("keepalive cycle complete; claimed tags cleared, new reads preserved");
            else
                log_locked("XGrid configuration changed; remaining tags kept for the next keepalive cycle");
            unlock();
        }
        else
        {
            restored_to_outbox = sent_key_count;
            tag_commands.restoreXgridBatch(sent_records, sent_key_count);
            sent_key_count = 0;
            if (restored_to_outbox)
            {
                lock();
                log_locked("keepalive batch rolled back; restored_tags=" + String(restored_to_outbox) +
                           ", pending_tags=" + String(tag_commands.xgridTagCount()));
                unlock();
            }
        }
        xgrid_mark(XS_RESPONSE_TAGS_REMOVED, tag_commands.xgridTagCount());
        if (!accepted || !response.length())
            return;
        if (received_generation != current_generation)
        {
            lock();
            log_locked("stale keepalive response ignored after XGrid configuration change");
            unlock();
            return;
        }
        // Dimensiona o documento pela resposta real: o caso comum ({"jobs":[]}) não precisa de 16 KB.
        const size_t result_capacity = min(RESPONSE_CAPACITY, response.length() * 4 + 512);
        DynamicJsonDocument result(result_capacity);
        if (result.capacity() == 0)
        {
            lock();
            last_error = "keepalive response not parsed: JSON allocation failed";
            log_locked(last_error);
            log_resources_locked("response_alloc_failed");
            unlock();
            return;
        }
        const DeserializationError parse_error = deserializeJson(result, response);
        if (parse_error)
        {
            lock();
            last_error = "keepalive JSON parse failed: " + String(parse_error.c_str()) +
                         ", response_bytes=" + String(response.length());
            log_locked(last_error);
            log_resources_locked("response_parse_failed");
            unlock();
            return;
        }
        JsonVariantConst jobs_value = result["jobs"];
        xgrid_mark(XS_RESPONSE_PARSED, response.length());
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
        if (jobs.size() > 0)
        {
            lock();
            log_resources_locked("before_job_processing");
            unlock();
        }
        size_t config_reader_count = 0;
        size_t matched_count = 0;
        size_t applied_count = 0;
        size_t rejected_count = 0;
        size_t skipped_count = 0;
        bool network_quiesced = false;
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

            // set_config pode reconfigurar Ethernet/Wi-Fi: garante que o worker não está com sockets abertos.
            if (!network_quiesced)
            {
                network_quiesced = quiesce_network();
                if (!network_quiesced)
                {
                    resume_network();
                    ++rejected_count;
                    lock();
                    last_error = "config_reader job skipped: network worker did not become idle";
                    log_locked(last_error);
                    unlock();
                    break;
                }
            }

            JsonObjectConst job_data = job["data"].as<JsonObjectConst>();
            // Compatibilidade com envelopamento opcional {"data":{"config":{...}}}
            // ou {"data":{"data":{...}}}; não desembrulhar objetos mistos.
            if (job_data.size() == 1 && job_data["config"].is<JsonObjectConst>())
                job_data = job_data["config"].as<JsonObjectConst>();
            else if (job_data.size() == 1 && job_data["data"].is<JsonObjectConst>())
                job_data = job_data["data"].as<JsonObjectConst>();

            DynamicJsonDocument patch_doc(min((size_t)8192, max((size_t)1024, measureJson(job_data) * 4 + 512)));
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
            xgrid_mark(XS_JOB_APPLY_BEGIN, patch_doc.size());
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
            xgrid_mark(XS_JOB_APPLY_END, effects);
            ++applied_count;
            if (ignored_fields.length() > 80)
                ignored_fields = ignored_fields.substring(0, 77) + "...";
            lock();
            log_locked("config_reader job applied for " + local_serial + ", keys=" + String(patch_doc.size()) +
                       ", effects=" + String(effects) +
                       (ignored_fields.length() ? ", unsupported fields ignored=" + ignored_fields : ""));
            log_resources_locked("after_job_apply");
            unlock();
        }
        if (network_quiesced)
            resume_network();
        lock();
        log_locked("jobs summary: total=" + String(jobs.size()) + ", config_reader=" + String(config_reader_count) +
                   ", matched=" + String(matched_count) + ", applied=" + String(applied_count) +
                   ", rejected=" + String(rejected_count) + ", skipped=" + String(skipped_count));
        unlock();
    }

public:
    void setup()
    {
        if (xgrid_crumb.magic == XGRID_CRUMB_MAGIC && esp_reset_reason() != ESP_RST_POWERON)
            Serial.printf("[xgrid] previous run last stage=%u detail=%u free_heap=%u largest_block=%u reset_reason=%d\n",
                          (unsigned)xgrid_crumb.stage, (unsigned)xgrid_crumb.detail,
                          (unsigned)xgrid_crumb.free_heap, (unsigned)xgrid_crumb.largest_block,
                          (int)esp_reset_reason());
        xgrid_crumb.magic = 0;
        if (!mutex)
            mutex = xSemaphoreCreateMutex();
        if (!log_queue)
            log_queue = xQueueCreate(12, 224);
        if (!mutex || !log_queue)
        {
            Serial.println("[xgrid] failed to create state mutex or log queue");
            return;
        }
        if (!task && xTaskCreate(task_entry, "XGridNet", WORKER_STACK_BYTES, this, 1, &task) != pdPASS)
        {
            task = nullptr;
            myserial.write("[xgrid] failed to start network worker");
        }
    }

    void loop()
    {
        if (!mutex)
            return;
        if (millis() - last_net_publish_ms >= 1000UL)
        {
            last_net_publish_ms = millis();
            lock();
            strlcpy(net_eth_state, eth_state.c_str(), sizeof(net_eth_state));
            unlock();
        }
        const bool config_changed = xgrid_on != configured_enabled || xgrid_url != configured_url ||
                                    xgrid_username != configured_user || xgrid_password != configured_password ||
                                    xgrid_keepalive_interval != configured_keepalive_interval ||
                                    xgrid_refresh_interval != configured_refresh_interval;
        lock();
        if (config_changed)
        {
            configured_url = xgrid_url;
            configured_user = xgrid_username;
            configured_password = xgrid_password;
            configured_enabled = xgrid_on;
            configured_keepalive_interval = xgrid_keepalive_interval;
            configured_refresh_interval = xgrid_refresh_interval;
            last_periodic_keepalive_ms = configured_enabled ? millis() : 0;
            periodic_timer_started = configured_enabled;
            periodic_keepalive_due = false;
            ++config_generation;
            if (!request_in_flight && !response_ready)
            {
                if (request_ready && sent_key_count > 0)
                    tag_commands.restoreXgridBatch(sent_records, sent_key_count);
                String discarded(std::move(request_body));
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
                       ", keepalive=" + String(xgrid_keepalive_interval) + "s, relogin=" +
                       String(xgrid_refresh_interval) + "min; next action=" + next_action);
        }
        bool has_response = response_ready;
        const bool enabled = configured_enabled && configured_url.length() && configured_user.length() && configured_password.length();
        const unsigned long snapshot_interval = (unsigned long)max(5, configured_keepalive_interval) * 1000UL;
        if (enabled && periodic_timer_started &&
            millis() - last_periodic_keepalive_ms >= snapshot_interval)
            periodic_keepalive_due = true;
        const int buffered_tags = tag_commands.xgridTagCount() + tag_commands.xgrid_inflight_count;
        if (enabled && buffered_tags >= TAG_CAPACITY_TRIGGER)
            periodic_keepalive_due = true;
        const bool interval_elapsed = periodic_keepalive_due;
        const bool worker_idle = !request_ready && !request_in_flight && !response_ready;
        if (snapshot_defer_until_ms && (long)(millis() - snapshot_defer_until_ms) >= 0)
            snapshot_defer_until_ms = 0;
        const bool snapshot_deferred = snapshot_defer_until_ms != 0;
        const bool batch_retry_ready = !batch_retry_after_ms ||
                                       (long)(millis() - batch_retry_after_ms) >= 0;
        // Only the natural deadline starts a keepalive cycle. The cycle drains the
        // outbox in TAG_BATCH_SIZE chunks before the interval timer is restarted.
        const bool can_snapshot = enabled && !snapshot_deferred && worker_idle && interval_elapsed && batch_retry_ready;
        unlock();

        const uint32_t dropped_tags = tag_commands.xgridDroppedCount();
        if (dropped_tags != last_reported_tag_drops)
        {
            lock();
            log_locked("XGrid outbox overflow: dropped_total=" + String(dropped_tags) +
                       ", pending=" + String(tag_commands.xgridTagCount()));
            unlock();
            last_reported_tag_drops = dropped_tags;
        }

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
        status["pending_tags"] = tag_commands.xgridTagCount();
        status["dropped_tags_total"] = tag_commands.xgridDroppedCount();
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
