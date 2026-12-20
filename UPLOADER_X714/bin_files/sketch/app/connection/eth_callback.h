#line 1 "/home/gabriel/Desktop/_SMARTX/projects/X714/app/connection/eth_callback.h"
void WiFiEvent(arduino_event_id_t event, arduino_event_info_t info)
{
    switch (event)
    {
    case ARDUINO_EVENT_ETH_START:
        Serial.println("ETH Started");
        eth_state = "started";
        eth_connected = false;
        eth_ip = "";
        break;
    case ARDUINO_EVENT_ETH_CONNECTED:
        Serial.println("ETH Connected");
        eth_state = "connected";
        eth_connected = false;
        break;
    case ARDUINO_EVENT_ETH_GOT_IP:
        eth_ip = ETH.localIP().toString();
        Serial.print("ETH MAC: ");
        Serial.print(ETH.macAddress());
        Serial.print(", IPv4: ");
        Serial.print(eth_ip);
        if (ETH.fullDuplex())
        {
            Serial.print(", FULL_DUPLEX");
        }
        Serial.print(", ");
        Serial.print(ETH.linkSpeed());
        Serial.println("Mbps");

        eth_state = "got_ip";
        eth_connected = true;
        break;
    case ARDUINO_EVENT_ETH_DISCONNECTED:
        Serial.println("ETH Disconnected");
        eth_state = "disconnected";
        eth_connected = false;
        eth_ip = "";
        break;
    case ARDUINO_EVENT_ETH_STOP:
        Serial.println("ETH Stopped");
        eth_state = "stopped";
        eth_connected = false;
        eth_ip = "";
        break;
    case ARDUINO_EVENT_WIFI_STA_GOT_IP:
        wifi_connected = true;
        wifi_event_kind = 2;
        ++wifi_event_sequence;
        break;
    case ARDUINO_EVENT_WIFI_STA_DISCONNECTED:
        wifi_connected = false;
        wifi_disconnect_reason = info.wifi_sta_disconnected.reason;
        wifi_event_kind = 3;
        ++wifi_event_sequence;
        break;
    case ARDUINO_EVENT_WIFI_STA_START:
        wifi_event_kind = 1;
        ++wifi_event_sequence;
        break;
    case ARDUINO_EVENT_WIFI_STA_STOP:
        wifi_connected = false;
        wifi_event_kind = 4;
        ++wifi_event_sequence;
        break;
    default:
        break;
    }
}
