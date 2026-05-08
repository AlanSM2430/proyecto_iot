#pragma once
#include <stdint.h>
#include <stdbool.h>

typedef struct {
    // Uptime & Rendimiento
    uint32_t uptime_seconds;
    uint32_t free_heap_bytes;
    uint32_t min_free_heap_bytes;

    // MQTT Stats
    uint32_t mqtt_publish_count;
    uint32_t mqtt_publish_failures;
    uint32_t mqtt_reconnect_count;
    float    mqtt_success_rate;

    // Modem Stats
    int16_t  current_rssi;
    int16_t  min_rssi;
    int16_t  max_rssi;
    float    avg_rssi;
    uint32_t modem_reconnect_count;
    uint32_t network_drop_count;

    // Sistema
    uint32_t watchdog_resets;
    uint32_t error_count;
    uint32_t led_commands_received;
    char     last_led_command[32];
    char     current_led_state[16];

    // Timestamps
    uint32_t boot_timestamp;
    uint32_t last_publish_timestamp;
    uint32_t last_error_timestamp;
} system_metrics_t;

void metrics_init(void);
void metrics_record_publish(bool success);
void metrics_record_rssi(int16_t rssi);
void metrics_record_led_command(const char* command);
void metrics_record_error(void);
void metrics_record_reconnect(void);
system_metrics_t* metrics_get_snapshot(void);
void metrics_print_report(void);
