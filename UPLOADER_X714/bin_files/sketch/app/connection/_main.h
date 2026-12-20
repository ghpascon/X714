#line 1 "/home/gabriel/Desktop/_SMARTX/projects/X714/app/connection/_main.h"
#include "pins.h"
#include "vars.h"
#include "eth_callback.h"
#include "telnet.h"

class CONNECTION : public TELNET
{
private:
    bool event_registered = false;
    bool eth_initialized = false;
    bool mdns_started = false;
    unsigned long eth_disconnected_since_ms = 0;
    unsigned long last_eth_recovery_attempt_ms = 0;
    unsigned long last_wifi_retry_ms = 0;
    unsigned long wifi_retry_interval_ms = 10000;
    uint8_t wifi_retry_attempts = 0;
    bool station_attempt_started = false;
    String station_configured_ssid = "";
    String station_configured_password = "";

    static const uint32_t ETH_RECOVERY_GRACE_MS = 8000;
    static const uint32_t ETH_RECOVERY_INTERVAL_MS = 15000;

    static const char *wifi_status_name(wl_status_t status)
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

    void apply_eth_ip_config()
    {
        // Em DHCP, limpa IP estático e volta ao comportamento dinâmico.
        if (dhcp_on)
        {
            ETH.config(IPAddress(), IPAddress(), IPAddress());
            return;
        }

        if (static_ip.length() == 0 || gateway_ip.length() == 0 || subnet_mask.length() == 0)
            return;

        IPAddress ip;
        IPAddress gateway;
        IPAddress subnet;

        if (ip.fromString(static_ip) && gateway.fromString(gateway_ip) && subnet.fromString(subnet_mask))
        {
            ETH.config(ip, gateway, subnet);
        }
        else
        {
            Serial.println("ETH static config ignored: invalid IP settings");
        }
    }

public:
    uint8_t wifi_retry_count() const { return wifi_retry_attempts; }
    unsigned long wifi_retry_delay_ms() const { return wifi_retry_interval_ms; }

    void register_wifi_events()
    {
        // Registra callback uma única vez para evitar múltiplos handlers.
        if (!event_registered)
        {
            WiFi.onEvent(WiFiEvent);
            event_registered = true;
        }
    }

    void configure_wifi()
    {
        WiFi.persistent(false); // credenciais já são persistidas pelo config.txt

        if (wifi_ssid.length() > 0)
        {
            // O firmware controla retries manualmente com backoff. Não habilitar
            // auto-reconnect do core ao mesmo tempo, pois os dois podem competir.
            WiFi.setAutoReconnect(false);
            const bool same_station_config = station_attempt_started &&
                                             station_configured_ssid == wifi_ssid &&
                                             station_configured_password == wifi_password &&
                                             WiFi.getMode() == WIFI_STA;
            if (same_station_config)
            {
                wifi_log("STA configuration unchanged; keeping current attempt (status=" +
                         String(wifi_status_name(WiFi.status())) + ")");
                return;
            }

            const bool switching_existing_station = station_attempt_started && WiFi.getMode() == WIFI_STA;
            if (WiFi.getMode() != WIFI_STA)
            {
                const bool mode_set = WiFi.mode(WIFI_STA);
                wifi_log("STA mode request=" + String(mode_set ? "OK" : "FAILED") +
                         "; mode_now=" + String((int)WiFi.getMode()));
            }
            if (switching_existing_station)
            {
                wifi_log("reconfiguring station credentials; disconnect reason STA_LEAVING may be expected");
                WiFi.disconnect(false, false);
            }

            wifi_connected = false;
            wifi_retry_attempts = 0;
            wifi_retry_interval_ms = 10000;
            last_wifi_retry_ms = millis();
            station_configured_ssid = wifi_ssid;
            station_configured_password = wifi_password;
            station_attempt_started = true;
            const wl_status_t result = WiFi.begin(wifi_ssid.c_str(), wifi_password.c_str());
            wifi_log("STA begin requested; ssid='" + wifi_ssid + "', password_configured=" +
                     String(wifi_password.length() > 0 ? "yes" : "no") +
                     ", immediate_status=" + String(wifi_status_name(result)) +
                     " (connection is asynchronous)");
            return;
        }

        WiFi.setAutoReconnect(false);
        station_attempt_started = false;
        station_configured_ssid = "";
        station_configured_password = "";
        if (hotspot_on)
        {
            WiFi.disconnect(false, false);
            WiFi.mode(WIFI_AP);
            WiFi.setTxPower(WIFI_POWER_11dBm);
            const String ap_ssid = hotspot_name.length() > 0 ? hotspot_name : get_esp_name();
            const bool started = WiFi.softAP(ap_ssid.c_str(), "smartx12345", 6, false, 2);
            wifi_connected = false;
            wifi_log("AP start " + String(started ? "OK" : "FAILED") +
                     "; ssid='" + ap_ssid + "', ip=" + WiFi.softAPIP().toString());
            return;
        }

        WiFi.disconnect(true, false);
        WiFi.mode(WIFI_OFF);
        wifi_connected = false;
        wifi_log("Wi-Fi disabled: no station SSID and hotspot is OFF");
    }

    void setup()
    {
        register_wifi_events();

#ifdef ETH_POWER_PIN
        pinMode(ETH_POWER_PIN, OUTPUT);
        digitalWrite(ETH_POWER_PIN, HIGH);
#endif

        // Inicializa o W5500 via SPI apenas na primeira execução.
        if (!eth_initialized)
        {
            if (!ETH.begin(
                    ETH_PHY_W5500, // Tipo do PHY
                    1,             // Endereço PHY (1 é padrão para W5500)
                    ETH_CS_PIN,    // Chip Select
                    ETH_INT_PIN,   // Interrupção
                    ETH_RST_PIN,   // Reset
                    SPI2_HOST,     // Host SPI (ESP32-S3 → SPI3_HOST)
                    ETH_SCLK_PIN,  // Clock (SCK)
                    ETH_MISO_PIN,  // MISO
                    ETH_MOSI_PIN)) // MOSI
            {
                Serial.println("ETH start Failed!");
                config_telnet();
                return;
            }

            eth_initialized = true;
            Serial.println("ETH init OK");
        }

        // Define o hostname e aplica a config de IP sem reinicializar o driver.
        ETH.setHostname(get_esp_name().c_str());
        apply_eth_ip_config();

        if (!mdns_started && MDNS.begin(get_esp_name().c_str()))
        {
            mdns_started = true;
            Serial.println("mDNS responder started");
        }

        // Inicia o servidor Telnet
        config_telnet();
    }

    void loop()
    {
        telnet_loop();
        service_wifi_reconnect();

        if (eth_connected)
        {
            eth_disconnected_since_ms = 0;
            return;
        }

        if (!eth_initialized)
            return;

        if (eth_state != "disconnected" && eth_state != "stopped")
            return;

        const unsigned long now = millis();
        if (eth_disconnected_since_ms == 0)
            eth_disconnected_since_ms = now;

        if (now - eth_disconnected_since_ms < ETH_RECOVERY_GRACE_MS)
            return;

        if (now - last_eth_recovery_attempt_ms < ETH_RECOVERY_INTERVAL_MS)
            return;

        last_eth_recovery_attempt_ms = now;
        Serial.println("ETH recovery: reinitializing interface");
        eth_initialized = false;
        setup();
    }

private:
    void service_wifi_reconnect()
    {
        if (wifi_connected)
        {
            wifi_retry_attempts = 0;
            wifi_retry_interval_ms = 10000;
            return;
        }
        if (wifi_ssid.length() == 0)
            return;

        const unsigned long now = millis();
        const wl_status_t before = WiFi.status();
        if (before == WL_CONNECTED)
        {
            // Recupera o estado caso o evento GOT_IP tenha sido perdido durante uma troca de modo.
            wifi_connected = true;
            wifi_log("STA status recovered as CONNECTED; ip=" + WiFi.localIP().toString());
            return;
        }

        const bool association_stalled = (before == WL_IDLE_STATUS || before == WL_SCAN_COMPLETED) &&
                                         now - last_wifi_retry_ms >= 30000;
        if (!association_stalled && now - last_wifi_retry_ms < wifi_retry_interval_ms)
            return;

        last_wifi_retry_ms = now;
        ++wifi_retry_attempts;
        bool requested = false;
        if (association_stalled)
        {
            wifi_log("STA association stalled for 30s; restarting begin() (attempt #" + String(wifi_retry_attempts) + ")");
            WiFi.disconnect(false, false);
            const wl_status_t begin_status = WiFi.begin(wifi_ssid.c_str(), wifi_password.c_str());
            requested = begin_status != WL_CONNECT_FAILED;
            wifi_log("STA begin retry status=" + String((int)begin_status));
        }
        else
        {
            requested = WiFi.reconnect();
            if (!requested)
            {
                // recover when the core has lost the STA configuration entirely
                const wl_status_t begin_status = WiFi.begin(station_configured_ssid.c_str(),
                                                            station_configured_password.c_str());
                wifi_log("STA reconnect returned false; fallback begin status=" +
                         String(wifi_status_name(begin_status)));
            }
            wifi_log("STA retry #" + String(wifi_retry_attempts) +
                     "; status_before=" + String(wifi_status_name(before)) +
                     ", reconnect_requested=" + String(requested ? "yes" : "no"));
        }

        // Back off up to one minute; the retry service continues even if the web server is unavailable.
        wifi_retry_interval_ms = min((unsigned long)60000, wifi_retry_interval_ms * 2);
    }
};
