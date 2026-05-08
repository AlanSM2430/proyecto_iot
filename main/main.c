#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "driver/gpio.h"
#include "driver/uart.h"
#include "led_controller.h"

#define TAG "TEST"

#define PWRKEY_PIN 15

void app_main(void) {
    ESP_LOGI(TAG, "=== TEST RAPIDO BG95 ===");

    led_init();
    led_set_color(LED_BLUE);
    uart_driver_install(UART_NUM_1, 2048, 0, 0, NULL, 0);

    // Encender BG95
    gpio_config_t pwrkey = {
        .pin_bit_mask = (1ULL << PWRKEY_PIN),
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    gpio_config(&pwrkey);

    ESP_LOGI(TAG, "Pulsando PWRKEY (GPIO15)...");
    gpio_set_level(PWRKEY_PIN, 0);
    vTaskDelay(pdMS_TO_TICKS(800));
    gpio_set_level(PWRKEY_PIN, 1);

    ESP_LOGI(TAG, "Esperando 25 segundos...");
    vTaskDelay(pdMS_TO_TICKS(25000));

    // Probar 115200 baud
    ESP_LOGI(TAG, "=== Probando 115200 baud (TX:7, RX:10) ===");
    uart_config_t cfg115200 = {
        .baud_rate = 115200,
        .data_bits = UART_DATA_8_BITS,
        .parity = UART_PARITY_DISABLE,
        .stop_bits = UART_STOP_BITS_1,
        .flow_ctrl = UART_HW_FLOWCTRL_DISABLE,
    };
    uart_param_config(UART_NUM_1, &cfg115200);
    uart_set_pin(UART_NUM_1, 7, 10, UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE);

    uart_flush(UART_NUM_1);
    uart_write_bytes(UART_NUM_1, "AT\r\n", 4);
    vTaskDelay(pdMS_TO_TICKS(3000));

    uint8_t buf[256] = {0};
    int len = uart_read_bytes(UART_NUM_1, buf, 255, pdMS_TO_TICKS(1000));
    if (len > 0) {
        buf[len] = '\0';
        ESP_LOGI(TAG, "115200 RX: %s", buf);
        if (strstr((char*)buf, "OK")) {
            ESP_LOGI(TAG, "✓ BAUD: 115200 FUNCIONA");
            led_set_color(LED_GREEN);
        }
    } else {
        ESP_LOGW(TAG, "115200: Sin respuesta");
    }

    // Probar 9600 baud
    ESP_LOGI(TAG, "=== Probando 9600 baud (TX:7, RX:10) ===");
    uart_config_t cfg9600 = {
        .baud_rate = 9600,
        .data_bits = UART_DATA_8_BITS,
        .parity = UART_PARITY_DISABLE,
        .stop_bits = UART_STOP_BITS_1,
        .flow_ctrl = UART_HW_FLOWCTRL_DISABLE,
    };
    uart_param_config(UART_NUM_1, &cfg9600);

    uart_flush(UART_NUM_1);
    uart_write_bytes(UART_NUM_1, "AT\r\n", 4);
    vTaskDelay(pdMS_TO_TICKS(3000));

    memset(buf, 0, sizeof(buf));
    len = uart_read_bytes(UART_NUM_1, buf, 255, pdMS_TO_TICKS(1000));
    if (len > 0) {
        buf[len] = '\0';
        ESP_LOGI(TAG, "9600 RX: %s", buf);
        if (strstr((char*)buf, "OK")) {
            ESP_LOGI(TAG, "✓ BAUD: 9600 FUNCIONA");
            led_set_color(LED_GREEN);
        }
    } else {
        ESP_LOGW(TAG, "9600: Sin respuesta");
    }

    // Probar 57600 baud
    ESP_LOGI(TAG, "=== Probando 57600 baud (TX:7, RX:10) ===");
    uart_config_t cfg57600 = {
        .baud_rate = 57600,
        .data_bits = UART_DATA_8_BITS,
        .parity = UART_PARITY_DISABLE,
        .stop_bits = UART_STOP_BITS_1,
        .flow_ctrl = UART_HW_FLOWCTRL_DISABLE,
    };
    uart_param_config(UART_NUM_1, &cfg57600);

    uart_flush(UART_NUM_1);
    uart_write_bytes(UART_NUM_1, "AT\r\n", 4);
    vTaskDelay(pdMS_TO_TICKS(3000));

    memset(buf, 0, sizeof(buf));
    len = uart_read_bytes(UART_NUM_1, buf, 255, pdMS_TO_TICKS(1000));
    if (len > 0) {
        buf[len] = '\0';
        ESP_LOGI(TAG, "57600 RX: %s", buf);
        if (strstr((char*)buf, "OK")) {
            ESP_LOGI(TAG, "✓ BAUD: 57600 FUNCIONA");
            led_set_color(LED_GREEN);
        }
    } else {
        ESP_LOGW(TAG, "57600: Sin respuesta");
    }

    ESP_LOGI(TAG, "=== FIN PRUEBA ===");
    ESP_LOGI(TAG, "Pines correctos: TX=7, RX=10, PWRKEY=15");

    while(1) {
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}
