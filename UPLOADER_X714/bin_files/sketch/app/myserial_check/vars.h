#line 1 "/home/gabriel/Desktop/_SMARTX/projects/X714/app/myserial_check/vars.h"
extern READER reader_module;
extern CONFIG_FILE config_file_commands;

extern bool read_on;

extern TAG_COMMANDS tag_commands;

extern bool answer_rec;

extern ANTENA_COMMANDS antena_commands;

extern bool start_reading;
extern bool gpi_start;
extern int gpi_stop_delay;
extern bool always_send;

extern const byte min_power;
extern const byte max_power;
extern const byte min_rssi;
extern byte session;
extern byte max_session;

extern READER reader_module;

extern bool simple_send;
extern String simple_send_format;

extern ANTENA antena[];
extern bool hotspot_on;
extern MySerial myserial;
extern bool keyboard;
extern bool buzzer_on;
extern bool buzzer_pwm;
extern int buzzer_freq;
extern const int min_buzzer_freq;
extern const int max_buzzer_freq;
extern int indicator_time;
extern bool decode_gtin;

// Prefix config (extern only)
extern String prefix;

extern PINS pins;

extern CONNECTION connection;
extern bool dhcp_on;
extern String static_ip;
extern String gateway_ip;
extern String subnet_mask;

extern bool webhook_on;
extern String webhook_url;
extern int webhook_interval;

extern String write_prefix;
extern int read_interval;
extern String hotspot_name;
extern String wifi_ssid;
extern bool protected_inventory_enabled;
extern byte temperatura;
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

void xgrid_emit_serial_status();
