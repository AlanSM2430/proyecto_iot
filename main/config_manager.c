#include "config_manager.h"
#include "esp_log.h"
#include "nvs_flash.h"
#include "nvs.h"
#include <string.h>

#define TAG "CONFIG"
#define NVS_NAMESPACE "device_cfg"

void config_load_defaults(device_config_t* config) {
    memset(config, 0, sizeof(device_config_t));
    config->publish_interval_ms = 60000;
    config->watchdog_timeout_ms = 30000;
    strcpy(config->apn_name, "internet.itelcel.com");
    strcpy(config->apn_user, "webgprs");
    strcpy(config->apn_pass, "webgprs2002");
    strcpy(config->broker_host, "broker.hivemq.com");
    config->broker_port = 1883;
    strcpy(config->device_id, "ESP32C6-BG95-001");
    config->led_enabled = true;
    config->log_level = 3;
}

bool config_load_from_nvs(device_config_t* config) {
    nvs_handle_t handle;
    esp_err_t err = nvs_open(NVS_NAMESPACE, NVS_READONLY, &handle);
    if (err != ESP_OK) {
        config_load_defaults(config);
        return false;
    }
    size_t size = sizeof(device_config_t);
    err = nvs_get_blob(handle, "config", config, &size);
    nvs_close(handle);
    if (err != ESP_OK) {
        config_load_defaults(config);
        return false;
    }
    return true;
}

bool config_save_to_nvs(const device_config_t* config) {
    nvs_handle_t handle;
    esp_err_t err = nvs_open(NVS_NAMESPACE, NVS_READWRITE, &handle);
    if (err != ESP_OK) return false;
    err = nvs_set_blob(handle, "config", config, sizeof(device_config_t));
    nvs_commit(handle);
    nvs_close(handle);
    return (err == ESP_OK);
}

void config_print(const device_config_t* config) {
    ESP_LOGI(TAG, "Device: %s | APN: %s | Broker: %s:%d | Pub: %lums",
             config->device_id, config->apn_name,
             config->broker_host, config->broker_port,
             config->publish_interval_ms);
}
