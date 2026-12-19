#line 1 "/home/gabriel/Desktop/_SMARTX/projects/X714/app/reader/vars.h"
#define PRESET_VALUE 0xFFFF
#define POLYNOMIAL 0x8408

byte step = 0;
bool setup_done = false;

// variaveis externas
extern ANTENA antena[];
extern ANTENA_COMMANDS antena_commands;
extern bool read_on;
extern byte temperatura;
extern byte session;

// config
extern CONFIG_FILE config_file_commands;

// tags
extern TAG_COMMANDS tag_commands;

extern MySerial myserial;

// ==================== Protected Inventory ====================
extern bool protected_inventory_enabled;
extern String protected_inventory_password;
extern bool reader_in_protected_inventory;

// ==================== Parametros configuraveis do leitor ====================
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
extern int read_interval;

// ==================== Estado do link serial com o leitor ====================
// answer_rec: true quando o link esta livre (nenhuma resposta pendente).
bool answer_rec = true;
// Comando cuja resposta esta sendo aguardada (0x00 = nenhum).
byte expected_reply_cmd = 0x00;
// Instante do envio e prazo maximo da resposta pendente.
unsigned long last_wait_cmd_sent_ms = 0;
unsigned long reply_timeout_ms = 500;
// Instante do ultimo frame de inventario com status 0x03 (mais frames a caminho).
unsigned long last_valid_frame_ms = 0;
// Inventarios consecutivos sem resposta (detecta leitor travado).
byte inventory_timeouts = 0;
// Antena (1..4) usada no ultimo inventario enviado.
byte last_inventory_ant = 1;
// Instante do ultimo frame valido recebido do leitor (qualquer comando).
unsigned long last_rx_valid_ms = 0;
// Metadados da operacao de tag pendente (usados para formatar #READ_DATA).
byte current_op_mem = 0xFF;
uint16_t current_op_addr = 0;
String current_op_info = ""; // identificacao da operacao em andamento (#TAG_INFO)
byte current_job_id = 0;     // sequencia em andamento (#write_lock); 0 = nenhuma
byte current_job_step = 0;
byte current_job_total = 0;

// ==================== Estado do setup ====================
bool one_ant = true;
bool request_clear_serial_buffers = false;
bool had_valid_frame = false; // set once setup completes at 115200; prevents unnecessary baud change
byte reconnect_count = 0;     // counts reconnect attempts when had_valid_frame; reset on successful setup
unsigned long setup_transition_until_ms = 0;
// Setup adiado: comandos de configuracao so reaplicam o setup apos 1 s sem receber comandos
bool setup_pending = false;
unsigned long last_command_ms = 0;
const unsigned long SETUP_IDLE_MS = 1000;
byte setup_fail_count = 0;              // falhas consecutivas do passo atual do setup
unsigned long setup_retry_after_ms = 0; // impede reenvio imediato de um passo que falhou

// ==================== Informacoes do leitor (comando 0x21) ====================
struct ReaderInfo
{
    bool valid = false;
    byte fw_major = 0;
    byte fw_minor = 0;
    byte type = 0;
    byte protocols = 0;
    byte freq_max = 0;
    byte freq_min = 0;
    byte power = 0;
    byte scan_time = 0;
    byte ant_mask = 0;
    byte check_ant = 0;
};
ReaderInfo reader_info;

extern const bool debug_mode;

extern PINS pins;