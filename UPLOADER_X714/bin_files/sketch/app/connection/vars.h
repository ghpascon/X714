#line 1 "/home/gabriel/Desktop/_SMARTX/projects/X714/app/connection/vars.h"
#if ESP_ARDUINO_VERSION < ESP_ARDUINO_VERSION_VAL(3, 0, 0)
#include <ETHClass2.h> //Is to use the modified ETHClass
#define ETH ETH2
#else
#include <ETH.h>
#endif
#include <SPI.h>
#include <WiFi.h>

#include <HTTPClient.h>
String ssid = "";
uint64_t chipid;
extern bool eth_connected;
String eth_ip = "";
#include <ESPmDNS.h>

#include <ArduinoJson.h>

#include <Update.h>

extern bool dhcp_on;
extern String static_ip;
extern String gateway_ip;
extern String subnet_mask;

extern bool wifi_connected;
extern String wifi_ssid;
extern String wifi_password;
extern bool hotspot_on;
extern String hotspot_name;
extern volatile uint32_t wifi_event_sequence;
extern volatile uint8_t wifi_event_kind;
extern volatile uint16_t wifi_disconnect_reason;

extern String eth_state;

void wifi_log(const String &message);