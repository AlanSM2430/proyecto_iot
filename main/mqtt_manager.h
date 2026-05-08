#pragma once
#include <stdbool.h>

bool mqtt_connect(void);
void mqtt_publish_telemetry(int uptime_s, int rssi);
void mqtt_task(void *pvParameters);
