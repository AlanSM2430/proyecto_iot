#pragma once

typedef enum {
    LED_OFF,
    LED_RED,
    LED_GREEN,
    LED_BLUE,
    LED_YELLOW,
    LED_WHITE
} led_color_t;

void led_init(void);
void led_set_color(led_color_t color);
