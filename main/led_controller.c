#include "led_controller.h"
#include "driver/gpio.h"

#define PIN_RED   4
#define PIN_GREEN 5
#define PIN_BLUE  12

void led_init(void) {
    gpio_config_t cfg = {
        .pin_bit_mask = (1ULL<<PIN_RED) |
                        (1ULL<<PIN_GREEN) |
                        (1ULL<<PIN_BLUE),
        .mode         = GPIO_MODE_OUTPUT,
        .pull_up_en   = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type    = GPIO_INTR_DISABLE,
    };
    gpio_config(&cfg);
    led_set_color(LED_OFF);
}

void led_set_color(led_color_t color) {
    gpio_set_level(PIN_RED,
        color == LED_RED    ||
        color == LED_YELLOW ||
        color == LED_WHITE);

    gpio_set_level(PIN_GREEN,
        color == LED_GREEN  ||
        color == LED_YELLOW ||
        color == LED_WHITE);

    gpio_set_level(PIN_BLUE,
        color == LED_BLUE   ||
        color == LED_WHITE);
}
