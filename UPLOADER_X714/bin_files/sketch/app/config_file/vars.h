#line 1 "/home/gabriel/Desktop/_SMARTX/projects/X714/app/config_file/vars.h"
const String config_file = "/config.txt";
extern MySerial myserial;

extern ANTENA_COMMANDS antena_commands;
extern ANTENA antena[];

extern byte session;
extern byte max_session;

extern bool read_on;
extern bool start_reading;
extern bool gpi_start;
extern int gpi_stop_delay;
extern bool always_send;

extern const byte min_power;
extern const byte max_power;
extern const byte min_rssi;
extern bool simple_send;
extern String simple_send_format;
extern bool hotspot_on;
extern bool keyboard;
extern bool buzzer_on;
extern bool buzzer_pwm;
extern int buzzer_freq;
extern const int min_buzzer_freq;
extern const int max_buzzer_freq;
extern int indicator_time;
extern bool decode_gtin;

extern bool dhcp_on;
extern String static_ip;
extern String gateway_ip;
extern String subnet_mask;

extern bool webhook_on;
extern String webhook_url;
extern int webhook_interval;

extern bool xgrid_on;
extern String xgrid_url;
extern String xgrid_username;
extern String xgrid_password;
extern String xgrid_ca_cert;
extern int xgrid_keepalive_interval;
extern int xgrid_refresh_interval;

extern String prefix;

// ==================== Protected Inventory ====================
extern bool protected_inventory_enabled;
extern String protected_inventory_password;

// ==================== Wi-Fi ====================
extern String wifi_ssid;
extern String wifi_password;

extern bool fs_loaded;

extern String write_prefix;
extern int read_interval;

// ==================== Parametros do leitor ====================
extern uint16_t rf_mode;
extern bool read_tid;
extern byte q_value;
extern byte inv_target;
extern byte scan_time;
extern byte inv_mask_mem;
extern uint16_t inv_mask_addr;
extern String inv_mask_data;
extern byte write_retry;
extern byte write_power;
extern bool ant_check;

extern String hotspot_name;
