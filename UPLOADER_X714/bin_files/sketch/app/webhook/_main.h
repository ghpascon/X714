#line 1 "/home/gabriel/Desktop/_SMARTX/projects/X714/app/webhook/_main.h"
#include <Arduino.h>
#include <WiFi.h>
#include <NetworkClientSecure.h>
#include <HTTPClient.h>

extern bool webhook_on;
extern String webhook_url;
extern int webhook_interval;
extern TAG_COMMANDS tag_commands;
extern MySerial myserial;

// Cliente HTTP global reutilizável (HTTPS não deve ser global)
WiFiClient client_http;

extern const int max_tags;
// Envia um payload JSON via HTTP ou HTTPS
int send_payload(const String &body)
{
    int httpCode = -1;

    if (webhook_url.length() == 0)
        return httpCode;

    bool is_https = webhook_url.startsWith("https://");
    myserial.write(String("Posting ") + (is_https ? "HTTPS" : "HTTP") + " to " + webhook_url);
    myserial.write("Free heap: " + String(ESP.getFreeHeap()) + " | Max block: " + String(ESP.getMaxAllocHeap()));

    HTTPClient http;

    if (is_https)
    {
        // Alocacao em heap reduz uso de stack em tasks pequenas
        NetworkClientSecure *client = new NetworkClientSecure();
        if (!client)
        {
            myserial.write("Failed to allocate HTTPS client");
            return -1;
        }

        client->setInsecure(); // ignora SSL (usa eth ou wifi)
        if (http.begin(*client, webhook_url))
        {
            http.addHeader("Content-Type", "application/json");
            http.setConnectTimeout(5000);
            http.setTimeout(5000);

            httpCode = http.POST(body);

            if (httpCode > 0)
                myserial.write("HTTP code: " + String(httpCode) + " | Response: " + http.getString());
            else
                myserial.write("HTTPS POST failed: " + http.errorToString(httpCode));

            http.end();
        }
        else
        {
            myserial.write("Failed to start HTTPS connection");
        }

        delete client;
    }
    else
    {
        if (http.begin(client_http, webhook_url))
        {
            http.addHeader("Content-Type", "application/json");
            http.addHeader("Connection", "close");
            http.setConnectTimeout(5000);
            http.setTimeout(5000);
            http.useHTTP10(true);
            http.setReuse(false);

            httpCode = http.POST(body);

            if (httpCode > 0)
                myserial.write("HTTP code: " + String(httpCode) + " | Response: " + http.getString());
            else
                myserial.write("HTTP POST failed: " + http.errorToString(httpCode));

            http.end();
        }
        else
        {
            myserial.write("Failed to start HTTP connection");
        }
    }

    return httpCode;
}

class WEBHOOK
{
public:
    void setup()
    {
        payload.reserve(256 + batch_size * 128);
    }

    void loop()
    {
        tick();
    }

private:
    String payload;              // buffer JSON reutilizável
    unsigned long last_post = 0; // timestamp da última postagem
    bool was_at_capacity = false;
    static constexpr int batch_size = 30;

    // Conta quantas tags estao preenchidas
    int count_tags() { return tag_commands.tagCount(); }

    // Loop principal da classe
    void tick()
    {
        const unsigned int period_ms = webhook_interval; // intervalo de envio
        if (!webhook_on || !is_connected() || webhook_url.length() == 0)
            return;
        const int current_count = count_tags();
        const bool at_capacity = current_count >= max_tags;
        const bool capacity_reached_now = at_capacity && !was_at_capacity;
        if (!at_capacity)
            was_at_capacity = false;
        if (millis() - last_post < period_ms && !capacity_reached_now)
            return;
        last_post = millis();
        was_at_capacity = at_capacity;

        int total = current_count;
        if (total <= 0)
        {
            // Keep-alive quando não há tags
            payload = "[{\"device\":\"" + get_esp_name() + "\",\"event_type\":\"keep_alive\",\"event_data\":{}}]";
            (void)send_payload(payload);
            return;
        }

        // Envia em batches
        bool all_ok = true;
        for (int offset = 0; offset < total; offset += batch_size)
        {
            esp_task_wdt_reset();
            int cnt = min(batch_size, total - offset);
            payload = "[";

            for (int i = 0; i < cnt; i++)
            {
                if (i > 0)
                    payload += ",";
                const TagRecord *t = tag_commands.getTag(offset + i);
                if (!t)
                    break;
                payload += "{\"device\":\"" + get_esp_name() + "\",";
                payload += "\"event_type\":\"tag\",";
                payload += "\"event_data\":{";
                payload += "\"epc\":\"" + String(t->epc) + "\",";
                payload += "\"tid\":\"" + String(t->tid) + "\",";
                payload += "\"ant\":" + String(t->ant_number) + ",";
                payload += "\"rssi\":" + String(t->rssi) + "}}";
            }

            payload += "]";
            myserial.write("Sending batch " + String(offset / batch_size + 1));
            int code = send_payload(payload);
            all_ok = all_ok && (code >= 200 && code < 300);
            delay(10); // evita sobrecarga da lwIP
        }

        if (all_ok)
            tag_commands.clear_webhook_tags();
    }
};
