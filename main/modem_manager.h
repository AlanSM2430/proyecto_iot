#pragma once
#include <stdbool.h>

typedef enum {
    MODEM_STATE_INIT,
    MODEM_STATE_CHECKING,
    MODEM_STATE_REGISTERING,
    MODEM_STATE_CONNECTED,
    MODEM_STATE_ERROR
} modem_state_t;

bool          modem_init(void);
bool          modem_is_registered(void);
int           modem_get_rssi(void);
modem_state_t modem_get_state(void);
bool          modem_send_at(const char *cmd,
                            const char *expected,
                            int timeout_ms);
void          modem_task(void *pvParameters);
void          modem_check_network_status(void);
