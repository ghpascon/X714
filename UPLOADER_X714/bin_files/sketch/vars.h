#line 1 "/home/gabriel/Desktop/_SMARTX/projects/X714/vars.h"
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

// Parametros configuraveis do leitor (persistidos em config.txt)
uint16_t rf_mode = 5;       // perfil RF (comando 0x7F). Padrao: 5
bool read_tid = true;       // true: inventario EPC+TID (FastID); false: somente EPC
byte q_value = 4;           // Q inicial do inventario (0..15)
byte inv_target = 0;        // Target do inventario: 0 = A, 1 = B
byte scan_time = 0;         // tempo maximo do inventario (x100ms). 0 = padrao do leitor
byte inv_mask_mem = 0;      // mascara do inventario: 0 = off, 1 = EPC, 2 = TID, 3 = USER
uint16_t inv_mask_addr = 0; // endereco (bits) inicial da mascara
String inv_mask_data = "";  // dados da mascara em hexadecimal
byte write_retry = 3;       // tentativas de escrita do leitor (0..7)
byte write_power = 0;       // potencia de escrita (dBm). 0 = automatica
bool ant_check = false;     // verificacao de antena (comando 0x66)

// ==================== Servidor Web ====================
WEB_SERVER web_server;
WEBHOOK webhook;
XGRID xgrid;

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
volatile uint32_t wifi_event_sequence = 0;
volatile uint8_t wifi_event_kind = 0; // 1=start, 2=got IP, 3=disconnect, 4=stop
volatile uint16_t wifi_disconnect_reason = 0;

// ==================== Ethernet Configuration ====================
bool dhcp_on = false;
String static_ip = "192.168.1.101";
String gateway_ip = "192.168.1.1";
String subnet_mask = "255.255.255.0";

// WEBHOOK
bool webhook_on = false;
String webhook_url = "http://192.168.1.10:5001";
int webhook_interval = 10000;

// XGrid
bool xgrid_on = false;
String xgrid_url = "";
String xgrid_username = "";
String xgrid_password = "";
String xgrid_ca_cert = "";
int xgrid_keepalive_interval = 30; // seconds
int xgrid_refresh_interval = 15;   // minutes

// ======= prefix =======
String prefix = "";

// ==================== Protected Inventory ====================
bool protected_inventory_enabled = false;
String protected_inventory_password = "00000000";
bool reader_in_protected_inventory = false;

String write_prefix = "";
