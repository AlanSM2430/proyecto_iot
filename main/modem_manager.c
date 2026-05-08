#include "modem_manager.h"
#include "driver/uart.h"
#include "driver/gpio.h"
#include "driver/adc.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include <string.h>
#include <stdio.h>

#define TAG             "MODEM"
#define MODEM_UART      UART_NUM_1
#define MODEM_TX_PIN    7
#define MODEM_RX_PIN    10
#define MODEM_BAUD      115200        // ← FIJO: 115200
#define BUF_SIZE        1024

#define BG95_PWRKEY_PIN 15            // ← Cambiar a 27 si el equipo confirma

static modem_state_t s_state = MODEM_STATE_INIT;
static bool s_network_registered = false;

// ------------------------------------------------
// Enviar AT y esperar respuesta
// ------------------------------------------------
bool modem_send_at(const char *cmd, const char *expected, int timeout_ms) {
    uint8_t buf[BUF_SIZE];
    memset(buf, 0, sizeof(buf));

    uart_flush(MODEM_UART);
    uart_write_bytes(MODEM_UART, cmd, strlen(cmd));
    uart_write_bytes(MODEM_UART, "\r\n", 2);

    int elapsed = 0;
    int chunk = 500;
    char full_response[BUF_SIZE] = {0};
    int total_len = 0;

    while (elapsed < timeout_ms) {
        vTaskDelay(pdMS_TO_TICKS(chunk));
        int len = uart_read_bytes(MODEM_UART, buf, BUF_SIZE - 1, pdMS_TO_TICKS(100));
        if (len > 0) {
            buf[len] = '\0';

            if (total_len + len < BUF_SIZE - 1) {
                memcpy(full_response + total_len, buf, len);
                total_len += len;
                full_response[total_len] = '\0';
            }

            if (strstr(full_response, expected) != NULL) {
                ESP_LOGI(TAG, "✓ %s → %s", cmd, expected);
                return true;
            }
        }
        elapsed += chunk;
    }

    if (total_len > 0) {
        ESP_LOGW(TAG, "RX: %s (esperado: %s)", full_response, expected);
    } else {
        ESP_LOGW(TAG, "✗ Timeout: %s", cmd);
    }
    return false;
}

// ------------------------------------------------
// Verificar voltaje de alimentación del BG95
// ------------------------------------------------
static void check_bg95_voltage(void) {
    adc1_config_width(ADC_WIDTH_BIT_12);
    adc1_config_channel_atten(ADC1_CHANNEL_0, ADC_ATTEN_DB_11);

    int raw = adc1_get_raw(ADC1_CHANNEL_0);
    float voltage = (raw * 3.9) / 4095.0;

    ESP_LOGI(TAG, "Voltaje BG95: %dmV (raw:%d)", (int)(voltage*1000), raw);

    if (voltage < 3.3) {
        ESP_LOGW(TAG, "⚠️ Voltaje BAJO - BG95 necesita 3.3V-4.3V");
    } else if (voltage >= 3.3 && voltage <= 4.3) {
        ESP_LOGI(TAG, "✓ Voltaje dentro de rango");
    } else {
        ESP_LOGW(TAG, "⚠️ Voltaje ALTO");
    }
}

// ------------------------------------------------
// Encender BG95
// ------------------------------------------------
static void bg95_power_on(void) {
    gpio_config_t pwrkey_cfg = {
        .pin_bit_mask = (1ULL << BG95_PWRKEY_PIN),
        .mode         = GPIO_MODE_OUTPUT,
        .pull_up_en   = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type    = GPIO_INTR_DISABLE,
    };
    gpio_config(&pwrkey_cfg);

    ESP_LOGI(TAG, "Encendiendo BG95 (GPIO%d)...", BG95_PWRKEY_PIN);

    gpio_set_level(BG95_PWRKEY_PIN, 1);
    vTaskDelay(pdMS_TO_TICKS(200));
    gpio_set_level(BG95_PWRKEY_PIN, 0);
    vTaskDelay(pdMS_TO_TICKS(800));
    gpio_set_level(BG95_PWRKEY_PIN, 1);
    vTaskDelay(pdMS_TO_TICKS(3000));

    ESP_LOGI(TAG, "PWRKEY completado");
}

// ------------------------------------------------
// Verificar estado de red
// ------------------------------------------------
void modem_check_network_status(void) {
    uint8_t buf[256] = {0};

    uart_flush(MODEM_UART);
    uart_write_bytes(MODEM_UART, "AT+CREG?\r\n", 10);
    vTaskDelay(pdMS_TO_TICKS(3000));

    int len = uart_read_bytes(MODEM_UART, buf, 255, pdMS_TO_TICKS(1000));
    if (len > 0) {
        buf[len] = '\0';
        ESP_LOGI(TAG, "CREG: %s", buf);

        if (strstr((char*)buf, "0,1") || strstr((char*)buf, "0,5") ||
            strstr((char*)buf, "1,1") || strstr((char*)buf, "1,5")) {
            s_network_registered = true;
            ESP_LOGI(TAG, "✓ REGISTRADO EN RED CELULAR");
        } else {
            ESP_LOGW(TAG, "✗ No registrado aún");
        }
    }
}

// ------------------------------------------------
// Inicialización
// ------------------------------------------------
bool modem_init(void) {
    ESP_LOGI(TAG, "=== INICIANDO MODEM BG95-M3 ===");

    // Configurar UART - FIJO 115200, TX=7, RX=10
    uart_config_t cfg = {
        .baud_rate  = MODEM_BAUD,
        .data_bits  = UART_DATA_8_BITS,
        .parity     = UART_PARITY_DISABLE,
        .stop_bits  = UART_STOP_BITS_1,
        .flow_ctrl  = UART_HW_FLOWCTRL_DISABLE,
    };

    if (uart_driver_install(MODEM_UART, BUF_SIZE * 2, 0, 0, NULL, 0) != ESP_OK) {
        ESP_LOGE(TAG, "Error instalando driver UART");
        return false;
    }

    uart_param_config(MODEM_UART, &cfg);
    uart_set_pin(MODEM_UART, MODEM_TX_PIN, MODEM_RX_PIN,
                 UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE);

    ESP_LOGI(TAG, "UART configurado: %d baud, TX=%d, RX=%d", MODEM_BAUD, MODEM_TX_PIN, MODEM_RX_PIN);

    // Verificar voltaje
    ESP_LOGI(TAG, "Verificando alimentación...");
    check_bg95_voltage();

    // Encender BG95
    bg95_power_on();

    ESP_LOGI(TAG, "Esperando 25 segundos para arranque...");
    vTaskDelay(pdMS_TO_TICKS(25000));

    // Probar comunicación AT
    ESP_LOGI(TAG, "Probando comunicación AT...");
    bool responded = false;
    for (int i = 0; i < 10; i++) {
        ESP_LOGI(TAG, "Intento AT %d/10", i + 1);
        if (modem_send_at("AT", "OK", 3000)) {
            responded = true;
            break;
        }
        vTaskDelay(pdMS_TO_TICKS(1000));
    }

    if (!responded) {
        ESP_LOGE(TAG, "❌ BG95 no responde a comandos AT");
        ESP_LOGE(TAG, "Verificar:");
        ESP_LOGE(TAG, "  1. Alimentación (debe ser 3.3V-4.3V)");
        ESP_LOGE(TAG, "  2. PWRKEY (¿LED STA encendió?)");
        ESP_LOGE(TAG, "  3. Level shifter TXB0106");
        ESP_LOGE(TAG, "  4. Conexiones TX/RX");
        s_state = MODEM_STATE_ERROR;
        return false;
    }

    ESP_LOGI(TAG, "✓ BG95 responde correctamente");

    // Configuración básica
    modem_send_at("ATE0", "OK", 2000);
    modem_send_at("AT+CMEE=2", "OK", 2000);

    // Verificar SIM
    ESP_LOGI(TAG, "Verificando SIM...");
    modem_send_at("AT+CPIN?", "READY", 3000);
    modem_send_at("AT+QCCID", "OK", 3000);

    // Configurar APN
    ESP_LOGI(TAG, "Configurando APN Itelcel...");
    modem_send_at(
        "AT+QICSGP=1,1,\"internet.itelcel.com\",\"webgprs\",\"webgprs2002\",1",
        "OK", 5000
    );

    // Activar contexto PDP
    ESP_LOGI(TAG, "Activando PDP...");
    modem_send_at("AT+QIACT=1", "OK", 15000);

    // Verificar registro
    modem_check_network_status();

    ESP_LOGI(TAG, "✓ Módem inicializado. Registrado: %s", s_network_registered ? "SI" : "NO");

    s_state = MODEM_STATE_CHECKING;
    return true;
}

bool modem_is_registered(void) {
    modem_check_network_status();
    return s_network_registered;
}

int modem_get_rssi(void) {
    uint8_t buf[256] = {0};
    int rssi_raw = 99;

    uart_flush(MODEM_UART);
    uart_write_bytes(MODEM_UART, "AT+CSQ\r\n", 8);
    vTaskDelay(pdMS_TO_TICKS(1000));

    int len = uart_read_bytes(MODEM_UART, buf, 255, pdMS_TO_TICKS(500));
    if (len > 0) {
        buf[len] = '\0';
        sscanf((char *)buf, "+CSQ: %d", &rssi_raw);
    }

    if (rssi_raw == 99) return -999;
    return -113 + (2 * rssi_raw);
}

modem_state_t modem_get_state(void) {
    return s_state;
}

void modem_task(void *pvParameters) {
    ESP_LOGI(TAG, "Watchdog iniciado");

    while (1) {
        if (modem_send_at("AT", "OK", 5000)) {
            modem_check_network_status();
            if (s_network_registered) {
                s_state = MODEM_STATE_CONNECTED;
            } else {
                s_state = MODEM_STATE_REGISTERING;
            }
        } else {
            ESP_LOGW(TAG, "⚠️ Módem no responde");
            s_state = MODEM_STATE_ERROR;
        }
        vTaskDelay(pdMS_TO_TICKS(30000));
    }
}
