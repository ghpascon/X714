#line 1 "/home/gabriel/Desktop/_SMARTX/projects/X714/app/pins/vars.h"
bool in_1 = false;
bool in_2 = false;
bool in_3 = false;

extern bool gpi_start;
extern bool read_on;

extern int gpi_stop_delay;

const int gpo_qtd = 3;
const int gpo_pin[gpo_qtd] = {out_1_pin, out_2_pin, out_3_pin};
bool gpo[gpo_qtd] = {false, false, false};

extern MySerial myserial;
extern bool buzzer_on;
extern bool buzzer_pwm;
extern int buzzer_freq;

extern bool setup_done;
extern String wifi_ssid;
extern String wifi_password;

extern int indicator_time;