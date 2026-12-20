#include <Arduino.h>
#line 1 "/home/gabriel/Desktop/_SMARTX/projects/X714/X714.ino"
#pragma GCC diagnostic ignored "-Wreturn-type"
#pragma GCC diagnostic ignored "-Wnarrowing"
#pragma GCC diagnostic ignored "-Wdeprecated-declarations"

#define ant_qtd 4

#include "version.h"
#include "pins.h"
#include "helpers.h"
#include <freertos/semphr.h>
#include "libs.h"
#include "vars.h"
#include <esp_system.h>

static const size_t STACK_WARN_WATERMARK_BYTES = 1024;

#line 17 "/home/gabriel/Desktop/_SMARTX/projects/X714/X714.ino"
static const char * reset_reason_name(esp_reset_reason_t reason);
#line 46 "/home/gabriel/Desktop/_SMARTX/projects/X714/X714.ino"
static void warn_low_stack(const char *task_name, TaskHandle_t handle);
#line 57 "/home/gabriel/Desktop/_SMARTX/projects/X714/X714.ino"
void setup();
#line 123 "/home/gabriel/Desktop/_SMARTX/projects/X714/X714.ino"
void loop();
#line 17 "/home/gabriel/Desktop/_SMARTX/projects/X714/X714.ino"
static const char *reset_reason_name(esp_reset_reason_t reason)
{
    switch (reason)
    {
    case ESP_RST_POWERON:
        return "power_on";
    case ESP_RST_EXT:
        return "external_reset";
    case ESP_RST_SW:
        return "software_reset";
    case ESP_RST_PANIC:
        return "panic";
    case ESP_RST_INT_WDT:
        return "interrupt_watchdog";
    case ESP_RST_TASK_WDT:
        return "task_watchdog";
    case ESP_RST_WDT:
        return "watchdog";
    case ESP_RST_DEEPSLEEP:
        return "deep_sleep";
    case ESP_RST_BROWNOUT:
        return "brownout";
    case ESP_RST_SDIO:
        return "sdio";
    default:
        return "other";
    }
}

static void warn_low_stack(const char *task_name, TaskHandle_t handle)
{
    const UBaseType_t free_words = uxTaskGetStackHighWaterMark(handle);
    const size_t free_bytes = (size_t)free_words * sizeof(StackType_t);
    if (free_bytes < STACK_WARN_WATERMARK_BYTES)
    {
        Serial.printf("[stack] WARN %s low stack: %u bytes free\n", task_name, (unsigned int)free_bytes);
    }
}

// ==================== Setup ====================
void setup()
{
    Serial.begin(115200);
    const esp_reset_reason_t reset_reason = esp_reset_reason();
    Serial.printf("[boot] reset_reason=%s (%d), free_heap=%u\n",
                  reset_reason_name(reset_reason), (int)reset_reason,
                  (unsigned int)ESP.getFreeHeap());
    if (!config_file_commands.initialize())
        Serial.println("[config] Aviso: mutex de configuracao indisponivel");
    // Initialize the file system (tenta montar; se falhar, tenta formatar)
    Serial.println("[fs] Montando LittleFS...");
    if (LittleFS.begin(false))
    {
        Serial.println("[fs] LittleFS montado com sucesso");
        fs_loaded = true;
    }
    else
    {
        Serial.println("[fs] Falha ao montar LittleFS, tentando formatar e montar...");
        if (LittleFS.begin(true))
        {
            Serial.println("[fs] LittleFS formatado e montado com sucesso");
            fs_loaded = true;
        }
        else
        {
            Serial.println("[fs] Erro: LittleFS nao montado apos tentativas. Recursos de arquivo desabilitados.");
            fs_loaded = false;
        }
    }

    // Configure the Watchdog for both cores
    esp_task_wdt_config_t wdt_config = {
        .timeout_ms = WATCHDOG_TIMEOUT * 1000,
        .idle_core_mask = (1 << portNUM_PROCESSORS) - 1,
        .trigger_panic = true};
    esp_task_wdt_init(&wdt_config);
    esp_task_wdt_add(NULL);

    // Load configuration
    if (fs_loaded)
        config_file_commands.get_config();

    // Initialize modules
    myserial.setup();
    connection.register_wifi_events();
    if (hotspot_on || wifi_ssid.length() > 0 || xgrid_on)
        connection.setup();
    if (hotspot_on || wifi_ssid.length() > 0 || xgrid_on)
    {
        web_server.setup();
    }
    Serial.printf("[boot] network config: ethernet_state=%s, wifi_ssid=%s, hotspot=%s, wifi_status=%d\n",
                  eth_state.c_str(), wifi_ssid.length() ? "configured" : "missing",
                  hotspot_on ? "on" : "off", (int)WiFi.status());
    if (hotspot_on)
        webhook.setup();
    tag_commands.clear_tags();
    rgb.setup();
    pins.setup();
    reader_module.setup();

    xgrid.setup();
}

// ==================== Loop (Core 1 - Main) ====================
void loop()
{
    // Reset the Watchdog
    esp_task_wdt_reset();

    static unsigned long last_stack_check = 0;
    if (millis() - last_stack_check > 5000)
    {
        last_stack_check = millis();
        warn_low_stack("LoopTask", NULL);
    }

    // Process serial communication
    myserial.loop();

    rgb.state();
    pins.check_inputs();
    pins.set_outputs();
    config_file_commands.save_config();

    tag_commands.ensure_protect_mode_correct();

    // Process reader module (Core 1)
    reader_module.functions();
    myserialcheck.loop();

    if (hotspot_on || wifi_ssid.length() > 0 || xgrid_on)
    {
        // Handle web server requests (synchronous server)
        web_server.loop();

        if (hotspot_on)
            webhook.loop();
    }
    xgrid.loop();
    delay(10); // Small delay to prevent task from starving other processes
}

