#pragma once
#include <stdint.h>
#include <stdbool.h>

typedef struct {
    uint32_t publish_interval_ms;
    uint32_t watchdog_timeout_ms;
    char apn_name[64];
    char apn_user[64];
    char apn_pass[64];
    char broker_host[128];
    uint16_t broker_port;
    char device_id[64];
    bool led_enabled;
    uint8_t log_level;
} device_config_t;

void config_load_defaults(device_config_t* config);
bool config_load_from_nvs(device_config_t* config);
bool config_save_to_nvs(const device_config_t* config);
void config_print(const device_config_t* config);
