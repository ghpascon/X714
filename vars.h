const bool debug_mode = false;

// FreeRTOS semaphore type
#include <freertos/semphr.h>

// ==================== Antena ====================
ANTENA antena[ant_qtd];
ANTENA_COMMANDS antena_commands;
const byte min_power = 1;
const byte max_power = 33;
const byte min_rssi = 40;

// ==================== Tags ====================
const int max_tags = TagStore::CAPACITY; // alias de compatibilidade
TAG_COMMANDS tag_commands;

// ==================== Serial ====================
CONNECTION connection;
MySerial myserial;
MySerialCheck myserialcheck;
bool simple_send = false;
String simple_send_format = "";
bool keyboard = false;

// ==================== Pinos ====================
PINS pins;

// ==================== Leitor ====================
READER reader_module;
int read_interval = 100;

// ==================== Servidor Web ====================
WEB_SERVER web_server;
WEBHOOK webhook;

// ==================== Configurações ====================
CONFIG_FILE config_file_commands;

// ==================== LEDs RGB ====================
LED_RGB rgb;

// ==================== Leitura ====================
bool read_on = false;
byte session = 0x00;
byte max_session = 0x03;

// ==================== Modos ====================
bool start_reading = false;
bool gpi_start = false;
bool always_send = false;

// ==================== Globais gerais ====================
byte temperatura = 0;
int gpi_stop_delay = 0;
bool hotspot_on = true;
String hotspot_name = "";
bool buzzer_on = false;
bool buzzer_pwm = false; // false = buzzer ativo (nivel DC), true = buzzer passivo (PWM/tom)
int buzzer_freq = 2700;  // frequencia do tom (Hz) usada quando buzzer_pwm = true
const int min_buzzer_freq = 100;
const int max_buzzer_freq = 10000;
int indicator_time = 1000;
bool decode_gtin = true;
bool fs_loaded = true;

// ==================== Watchdog ====================
#define WATCHDOG_TIMEOUT 60

bool btConnected = false;
bool eth_connected = false;
String eth_state = "";

// ==================== Wi-Fi Configuration ====================
bool wifi_connected = false;
String wifi_ssid = "";
String wifi_password = "";

// ==================== Ethernet Configuration ====================
bool dhcp_on = false;
String static_ip = "192.168.1.101";
String gateway_ip = "192.168.1.1";
String subnet_mask = "255.255.255.0";

// WEBHOOK
bool webhook_on = false;
String webhook_url = "http://192.168.1.10:5001";
int webhook_interval = 10000;

// ======= prefix =======
String prefix = "";

// ==================== Protected Inventory ====================
bool protected_inventory_enabled = false;
String protected_inventory_password = "00000000";
bool reader_in_protected_inventory = false;

String write_prefix = "";