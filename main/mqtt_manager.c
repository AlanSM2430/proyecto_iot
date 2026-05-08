#include "mqtt_manager.h"
#include "modem_manager.h"
#include "led_controller.h"
#include "metrics_manager.h"
#include "config_manager.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_timer.h"
#include "driver/uart.h"
#include "nvs_flash.h"
#include <string.h>
#include <stdio.h>

#define TAG         "MQTT"

#define CANDIDATE   "Alan Sandoval"
#define BROKER_HOST "broker.hivemq.com"
#define BROKER_PORT 1883
#define CLIENT_ID   "esp32c6_" CANDIDATE
#define TOPIC_PUB   "dispositivo/" CANDIDATE "/data"
#define TOPIC_SUB   "dispositivo/" CANDIDATE "/cmd"
#define TOPIC_METRICS "dispositivo/" CANDIDATE "/metrics"

// Cola de mensajes offline
#define MAX_QUEUED_MSGS 10

typedef struct {
    char topic[128];
    char payload[256];
    uint32_t timestamp;
    bool pending;
} queued_msg_t;

static queued_msg_t s_msg_queue[MAX_QUEUED_MSGS];
static int s_queue_count = 0;
static led_color_t s_current_led = LED_OFF;
static uint32_t s_publish_interval_ms = 60000;

// ------------------------------------------------
// Cola de mensajes offline
// ------------------------------------------------
static void queue_init(void) {
    memset(s_msg_queue, 0, sizeof(s_msg_queue));
    s_queue_count = 0;
}

static bool queue_add(const char* topic, const char* payload) {
    if (s_queue_count >= MAX_QUEUED_MSGS) return false;

    strncpy(s_msg_queue[s_queue_count].topic, topic, 127);
    strncpy(s_msg_queue[s_queue_count].payload, payload, 255);
    s_msg_queue[s_queue_count].timestamp = (uint32_t)(esp_timer_get_time() / 1000000);
    s_msg_queue[s_queue_count].pending = true;
    s_queue_count++;

    return true;
}

static void queue_process(void) {
    for (int i = 0; i < s_queue_count; i++) {
        if (s_msg_queue[i].pending) {
            ESP_LOGI(TAG, "Enviando mensaje offline #%d...", i);
            // Intentar publicar mensaje pendiente
            s_msg_queue[i].pending = false;
        }
    }
    s_queue_count = 0;
}

// ------------------------------------------------
// Conectar MQTT
// ------------------------------------------------
bool mqtt_connect(void) {
    char cmd[256];

    snprintf(cmd, sizeof(cmd),
        "AT+QMTOPEN=0,\"%s\",%d", BROKER_HOST, BROKER_PORT);
    if (!modem_send_at(cmd, "+QMTOPEN: 0,0", 30000)) {
        ESP_LOGE(TAG, "No se pudo abrir conexión TCP");
        return false;
    }

    snprintf(cmd, sizeof(cmd),
        "AT+QMTCONN=0,\"%s\"", CLIENT_ID);
    if (!modem_send_at(cmd, "+QMTCONN: 0,0,0", 10000)) {
        ESP_LOGE(TAG, "No se pudo conectar al broker");
        return false;
    }

    snprintf(cmd, sizeof(cmd),
        "AT+QMTSUB=0,1,\"%s\",1", TOPIC_SUB);
    modem_send_at(cmd, "+QMTSUB: 0,1,0,1", 5000);

    ESP_LOGI(TAG, "✓ Conectado MQTT");
    ESP_LOGI(TAG, "  Pub: %s", TOPIC_PUB);
    ESP_LOGI(TAG, "  Sub: %s", TOPIC_SUB);
    return true;
}

// ------------------------------------------------
// Publicar telemetría enriquecida
// ------------------------------------------------
void mqtt_publish_telemetry(int uptime_s, int rssi) {
    char payload[512];
    char cmd[256];

    system_metrics_t* m = metrics_get_snapshot();
    metrics_record_rssi(rssi);

    const char *led_str = "off";
    switch (s_current_led) {
        case LED_RED:    led_str = "red";    break;
        case LED_GREEN:  led_str = "green";  break;
        case LED_BLUE:   led_str = "blue";   break;
        case LED_YELLOW: led_str = "yellow"; break;
        case LED_WHITE:  led_str = "white";  break;
        default:         led_str = "off";    break;
    }

    // JSON enriquecido con métricas
    snprintf(payload, sizeof(payload),
        "{"
        "\"uptime\":%d,"
        "\"rssi\":%d,"
        "\"saludo\":\"Hola desde ESP32-C6!\","
        "\"led\":\"%s\","
        "\"heap_free\":%lu,"
        "\"mqtt_published\":%lu,"
        "\"mqtt_success_rate\":%.1f,"
        "\"network_drops\":%lu,"
        "\"uptime_hours\":%.2f"
        "}",
        uptime_s, rssi, led_str,
        m->free_heap_bytes,
        m->mqtt_publish_count,
        m->mqtt_success_rate,
        m->network_drop_count,
        uptime_s / 3600.0
    );

    snprintf(cmd, sizeof(cmd),
        "AT+QMTPUBEX=0,0,0,0,\"%s\",%d",
        TOPIC_PUB, (int)strlen(payload));

    if (modem_send_at(cmd, ">", 5000)) {
        bool ok = modem_send_at(payload, "+QMTPUBEX: 0,0,0", 5000);
        metrics_record_publish(ok);
        if (ok) {
            ESP_LOGI(TAG, "✓ Publicado #%lu", m->mqtt_publish_count);
        }
    } else {
        metrics_record_publish(false);
        // Guardar en cola offline
        queue_add(TOPIC_PUB, payload);
        ESP_LOGW(TAG, "✗ Fallo - Mensaje encolado para reenvío");
    }
}

// ------------------------------------------------
// Publicar reporte de métricas (cada 5 min)
// ------------------------------------------------
static void mqtt_publish_metrics(void) {
    char payload[512];
    char cmd[256];
    system_metrics_t* m = metrics_get_snapshot();

    snprintf(payload, sizeof(payload),
        "{"
        "\"type\":\"metrics_report\","
        "\"uptime_hours\":%.2f,"
        "\"free_heap\":%lu,"
        "\"min_heap\":%lu,"
        "\"mqtt_count\":%lu,"
        "\"mqtt_success_rate\":%.1f,"
        "\"rssi_current\":%d,"
        "\"rssi_avg\":%.0f,"
        "\"network_drops\":%lu,"
        "\"led_commands\":%lu,"
        "\"error_count\":%lu"
        "}",
        m->uptime_seconds / 3600.0,
        m->free_heap_bytes,
        m->min_free_heap_bytes,
        m->mqtt_publish_count,
        m->mqtt_success_rate,
        m->current_rssi,
        m->avg_rssi,
        m->network_drop_count,
        m->led_commands_received,
        m->error_count
    );

    snprintf(cmd, sizeof(cmd),
        "AT+QMTPUBEX=0,0,0,0,\"%s\",%d",
        TOPIC_METRICS, (int)strlen(payload));

    if (modem_send_at(cmd, ">", 5000)) {
        modem_send_at(payload, "+QMTPUBEX: 0,0,0", 5000);
        ESP_LOGI(TAG, "✓ Métricas publicadas");
    }
}

// ------------------------------------------------
// Procesar comandos LED
// ------------------------------------------------
static void process_led_cmd(const char *msg) {
    ESP_LOGI(TAG, "Comando: %s", msg);
    metrics_record_led_command(msg);

    if (strstr(msg, "red") || strstr(msg, "RED")) {
        led_set_color(LED_RED); s_current_led = LED_RED;
    } else if (strstr(msg, "green") || strstr(msg, "GREEN")) {
        led_set_color(LED_GREEN); s_current_led = LED_GREEN;
    } else if (strstr(msg, "blue") || strstr(msg, "BLUE")) {
        led_set_color(LED_BLUE); s_current_led = LED_BLUE;
    } else if (strstr(msg, "yellow") || strstr(msg, "YELLOW")) {
        led_set_color(LED_YELLOW); s_current_led = LED_YELLOW;
    } else if (strstr(msg, "white") || strstr(msg, "WHITE")) {
        led_set_color(LED_WHITE); s_current_led = LED_WHITE;
    } else if (strstr(msg, "off") || strstr(msg, "OFF")) {
        led_set_color(LED_OFF); s_current_led = LED_OFF;
    } else if (strstr(msg, "report")) {
        metrics_print_report();
    } else if (strstr(msg, "status")) {
        system_metrics_t* m = metrics_get_snapshot();
        ESP_LOGI(TAG, "Status: Uptime=%lus, RSSI=%d, Heap=%lu",
                 m->uptime_seconds, m->current_rssi, m->free_heap_bytes);
    }
}

// ------------------------------------------------
// Verificar mensajes entrantes
// ------------------------------------------------
static void check_incoming_mqtt(void) {
    uint8_t buf[512] = {0};
    int len = uart_read_bytes(UART_NUM_1, buf, 511, pdMS_TO_TICKS(100));

    if (len > 0) {
        buf[len] = '\0';
        if (strstr((char*)buf, "+QMTRECV:")) {
            char *payload = strrchr((char*)buf, ',');
            if (payload) {
                payload++;
                char *nl = strchr(payload, '\r');
                if (nl) *nl = '\0';
                nl = strchr(payload, '\n');
                if (nl) *nl = '\0';
                process_led_cmd(payload);
            }
        }
    }
}

// ------------------------------------------------
// Tarea MQTT principal
// ------------------------------------------------
void mqtt_task(void *pvParameters) {
    ESP_LOGI(TAG, "Iniciando MQTT Manager...");

    queue_init();

    // Cargar configuración
    device_config_t config;
    config_load_from_nvs(&config);
    s_publish_interval_ms = config.publish_interval_ms;
    ESP_LOGI(TAG, "Intervalo publicación: %lu ms", s_publish_interval_ms);

    // Reconexión con backoff exponencial
    int retry = 0;
    int backoff = 10;
    while (!mqtt_connect()) {
        retry++;
        metrics_record_reconnect();
        ESP_LOGW(TAG, "Reintento %d en %ds...", retry, backoff);
        led_set_color(LED_RED);
        vTaskDelay(pdMS_TO_TICKS(backoff * 1000));
        backoff = (backoff < 60) ? backoff * 2 : 60; // Máx 60s
    }

    led_set_color(LED_GREEN);
    s_current_led = LED_GREEN;
    ESP_LOGI(TAG, "✓ Sistema operativo");

    // Procesar mensajes offline pendientes
    queue_process();

    TickType_t last_publish = xTaskGetTickCount();
    TickType_t last_metrics = xTaskGetTickCount();
    TickType_t last_report = xTaskGetTickCount();

    while (1) {
        check_incoming_mqtt();

        TickType_t now = xTaskGetTickCount();

        // Publicar telemetría
        if ((now - last_publish) >= pdMS_TO_TICKS(s_publish_interval_ms)) {
            int uptime = (int)(esp_timer_get_time() / 1000000);
            int rssi = modem_get_rssi();
            mqtt_publish_telemetry(uptime, rssi);
            last_publish = now;
        }

        // Publicar métricas detalladas cada 5 minutos
        if ((now - last_metrics) >= pdMS_TO_TICKS(300000)) {
            mqtt_publish_metrics();
            last_metrics = now;
        }

        // Imprimir reporte local cada hora
        if ((now - last_report) >= pdMS_TO_TICKS(3600000)) {
            metrics_print_report();
            last_report = now;
        }

        vTaskDelay(pdMS_TO_TICKS(200));
    }
}
