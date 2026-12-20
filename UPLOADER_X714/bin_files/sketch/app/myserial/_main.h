#line 1 "/home/gabriel/Desktop/_SMARTX/projects/X714/app/myserial/_main.h"
#include "vars.h"
#include "ble.h"

class MySerial
{
private:
    static const char *wifi_status_label(wl_status_t status)
    {
        switch (status)
        {
        case WL_IDLE_STATUS:
            return "IDLE";
        case WL_NO_SSID_AVAIL:
            return "NO_SSID_AVAILABLE";
        case WL_SCAN_COMPLETED:
            return "SCAN_COMPLETED";
        case WL_CONNECTED:
            return "CONNECTED";
        case WL_CONNECT_FAILED:
            return "CONNECT_FAILED";
        case WL_CONNECTION_LOST:
            return "CONNECTION_LOST";
        case WL_DISCONNECTED:
            return "DISCONNECTED";
        default:
            return "UNKNOWN";
        }
    }

public:
    void setup()
    {
        Serial.begin(115200);

        if (hotspot_on)
            setup_bt();

        my_keyboard.begin();
        USB.VID(0x0001);
        USB.PID(0x0001);
        USB.manufacturerName("Smartx");
        USB.productName("X714");
        USB.usbAttributes(0x80);
        USB.begin();
        my_usb.begin(115200);
    }

    void loop()
    {
        connection.loop();
        loop_bt();
        connection_state_changed();
        usb_health_check();
    }

    void stop_bt_for_network(const String &label)
    {
        const bool was_bt_enabled = bt_enabled;
        if (!was_bt_enabled)
            return;

        stop_bt();
        write("BLE stopped due to " + label + " connection");
    }

    void connection_state_changed()
    {
        static String last_eth_state = "";
        static uint32_t last_wifi_event_sequence = 0;

        if (eth_state != last_eth_state)
        {
            write("Ethernet state: " + eth_state);
            if (eth_state == "got_ip")
                stop_bt_for_network("Ethernet");
            last_eth_state = eth_state;
        }

        const uint32_t event_sequence = wifi_event_sequence;
        if (event_sequence != last_wifi_event_sequence)
        {
            last_wifi_event_sequence = event_sequence;
            const uint8_t event_kind = wifi_event_kind;
            if (event_kind == 1)
                write("[wifi] station interface started");
            else if (event_kind == 2)
            {
                write("[wifi] connected; ssid='" + WiFi.SSID() + "', ip=" + WiFi.localIP().toString() +
                      ", gateway=" + WiFi.gatewayIP().toString() + ", rssi=" + String(WiFi.RSSI()) + " dBm");
                stop_bt_for_network("WiFi");
            }
            else if (event_kind == 3)
            {
                const uint16_t reason = wifi_disconnect_reason;
                write("[wifi] disconnected; reason=" + String(reason) + " (" +
                      String(WiFi.disconnectReasonName((wifi_err_reason_t)reason)) + "), status=" +
                      String(wifi_status_label(WiFi.status())) + "(" + String((int)WiFi.status()) + ")" +
                      (reason == 36
                           ? "; note=STA_LEAVING usually means local station stop/reconfigure, not AP authentication rejection"
                           : ""));
            }
            else if (event_kind == 4)
                write("[wifi] station interface stopped");
        }
    }

    // ----- Historico das ultimas respostas (#...) para a interface web -----
    // Guarda as ultimas EVENT_CAPACITY linhas de resposta; o fluxo de tags (#T+) fica de fora.
    static const uint32_t EVENT_CAPACITY = 16;

    uint32_t event_seq() const { return events_seq; }

    // Linha de numero n (1..event_seq). Vazio se ja foi sobrescrita ou nao existe.
    String event_at(uint32_t n) const
    {
        if (n == 0 || n > events_seq || events_seq - n >= EVENT_CAPACITY)
            return "";
        return events[(n - 1) % EVENT_CAPACITY];
    }

    void write(const String &data, bool all = false)
    {
        Serial.println(data);
        record_event(data);

        if (!all && simple_send)
            return;

        if (is_connected(false))
            connection.telnet_write(data);
        if (btConnected)
            write_bt(data);

        if (keyboard)
        {
            if (btConnected)
                return;
            int interval = 10;
            for (size_t i = 0; i < data.length(); i++)
            {
                my_keyboard.write(data[i]);
                delay(interval);
                yield();
            }
            my_keyboard.write('\n');
            delay(interval);
            esp_task_wdt_reset();
        }
        else
            my_usb.println(data);
    }

    String readLine(Stream &stream)
    {
        String cmd = "";
        char c;
        while (stream.available())
        {
            c = stream.read();
            if (c == '\r' || c == '\n')
                break;
            cmd += c;
        }
        return cmd;
    }

    String check_serial()
    {
        String cmd = "";

        if (Serial.available())
        {
            cmd = readLine(Serial);
        }
        else if (my_usb.available())
        {
            cmd = readLine(my_usb);
        }
        else if (bt_cmd != "")
        {
            cmd = bt_cmd;
            bt_cmd = "";
        }
        else
        {
            cmd = connection.check_telnet();
        }

        return cmd;
    }

private:
    String events[EVENT_CAPACITY];
    uint32_t events_seq = 0;

    void record_event(const String &data)
    {
        if (data.length() == 0 || data.charAt(0) != '#' || data.startsWith("#T+"))
            return;
        events[events_seq % EVENT_CAPACITY] = data.length() > 220 ? data.substring(0, 220) : data;
        events_seq++;
    }

    static constexpr unsigned long USB_HEALTH_INTERVAL_MS = 1000;
    static constexpr uint8_t USB_MAX_RESET_ATTEMPTS = 3;
    static constexpr unsigned long USB_RESET_DELAY_MS = 80;

    unsigned long usb_last_health_check_ms = 0;
    uint8_t usb_reset_attempts = 0;

    void reset_usb_cdc()
    {
        usb_reset_attempts++;
        Serial.println("[USB] CDC reset attempt #" + String(usb_reset_attempts));

        my_usb.end();
        delay(USB_RESET_DELAY_MS);
        my_usb.begin(115200);

        const int status_after_reset = my_usb.available();
        if (status_after_reset >= 0)
        {
            usb_reset_attempts = 0;
            Serial.println("[USB] CDC reset successful");
            return;
        }

        if (usb_reset_attempts >= USB_MAX_RESET_ATTEMPTS)
        {
            Serial.println("[USB] CDC unrecoverable, rebooting ESP");
            delay(200);
            ESP.restart();
        }
    }

    void usb_health_check()
    {
        const unsigned long now = millis();
        if (now - usb_last_health_check_ms < USB_HEALTH_INTERVAL_MS)
            return;
        usb_last_health_check_ms = now;

        const int usb_status = my_usb.available();
        if (usb_status >= 0)
        {
            if (usb_reset_attempts > 0)
            {
                Serial.println("[USB] Health check OK");
                usb_reset_attempts = 0;
            }
            return;
        }

        Serial.println("[USB] Health check error (available < 0)");
        reset_usb_cdc();
    }
};

extern MySerial myserial;

void wifi_log(const String &message)
{
    myserial.write(message);
}
