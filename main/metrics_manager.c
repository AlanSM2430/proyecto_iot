#include "metrics_manager.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include <string.h>

#define TAG "METRICS"

static system_metrics_t s_metrics = {0};

void metrics_init(void) {
    memset(&s_metrics, 0, sizeof(s_metrics));
    s_metrics.boot_timestamp = (uint32_t)(esp_timer_get_time() / 1000000);
    s_metrics.min_free_heap_bytes = UINT32_MAX;
    s_metrics.min_rssi = 0;
    s_metrics.max_rssi = -200;
    strcpy(s_metrics.current_led_state, "off");
    ESP_LOGI(TAG, "Métricas inicializadas");
}

void metrics_record_publish(bool success) {
    if (success) s_metrics.mqtt_publish_count++;
    else s_metrics.mqtt_publish_failures++;
    uint32_t total = s_metrics.mqtt_publish_count + s_metrics.mqtt_publish_failures;
    s_metrics.mqtt_success_rate = total > 0 ?
        (float)s_metrics.mqtt_publish_count / total * 100.0f : 0.0f;
    s_metrics.last_publish_timestamp = (uint32_t)(esp_timer_get_time() / 1000000);
}

void metrics_record_rssi(int16_t rssi) {
    s_metrics.current_rssi = rssi;
    if (rssi < s_metrics.min_rssi) s_metrics.min_rssi = rssi;
    if (rssi > s_metrics.max_rssi) s_metrics.max_rssi = rssi;
    s_metrics.avg_rssi = (s_metrics.avg_rssi * 0.9f) + (rssi * 0.1f);
}

void metrics_record_led_command(const char* command) {
    s_metrics.led_commands_received++;
    strncpy(s_metrics.last_led_command, command, 31);
    if (strstr(command, "red")) strcpy(s_metrics.current_led_state, "RED");
    else if (strstr(command, "green")) strcpy(s_metrics.current_led_state, "GREEN");
    else if (strstr(command, "blue")) strcpy(s_metrics.current_led_state, "BLUE");
    else if (strstr(command, "yellow")) strcpy(s_metrics.current_led_state, "YELLOW");
    else if (strstr(command, "white")) strcpy(s_metrics.current_led_state, "WHITE");
    else if (strstr(command, "off")) strcpy(s_metrics.current_led_state, "OFF");
}

void metrics_record_error(void) {
    s_metrics.error_count++;
    s_metrics.last_error_timestamp = (uint32_t)(esp_timer_get_time() / 1000000);
}

void metrics_record_reconnect(void) {
    s_metrics.modem_reconnect_count++;
    s_metrics.network_drop_count++;
}

system_metrics_t* metrics_get_snapshot(void) {
    s_metrics.uptime_seconds = (uint32_t)(esp_timer_get_time() / 1000000);
    s_metrics.free_heap_bytes = esp_get_free_heap_size();
    if (s_metrics.free_heap_bytes < s_metrics.min_free_heap_bytes) {
        s_metrics.min_free_heap_bytes = s_metrics.free_heap_bytes;
    }
    return &s_metrics;
}

void metrics_print_report(void) {
    system_metrics_t* m = metrics_get_snapshot();
    uint32_t h = m->uptime_seconds / 3600;
    uint32_t min = (m->uptime_seconds % 3600) / 60;
    uint32_t s = m->uptime_seconds % 60;

    ESP_LOGI(TAG, "╔══════════════════════════════════╗");
    ESP_LOGI(TAG, "║     SYSTEM METRICS REPORT        ║");
    ESP_LOGI(TAG, "╠══════════════════════════════════╣");
    ESP_LOGI(TAG, "║ Uptime:  %3luh %2lum %2lus          ║", h, min, s);
    ESP_LOGI(TAG, "║ Heap:    %6lu (min:%lu)      ║", m->free_heap_bytes, m->min_free_heap_bytes);
    ESP_LOGI(TAG, "║ MQTT:    %6lu pub (%.1f%%)     ║", m->mqtt_publish_count, m->mqtt_success_rate);
    ESP_LOGI(TAG, "║ RSSI:    %4d dBm (avg:%.0f)    ║", m->current_rssi, m->avg_rssi);
    ESP_LOGI(TAG, "║ Drops:   %6lu                  ║", m->network_drop_count);
    ESP_LOGI(TAG, "║ LED:     %s (cmds:%lu)         ║", m->current_led_state, m->led_commands_received);
    ESP_LOGI(TAG, "╚══════════════════════════════════╝");
}
