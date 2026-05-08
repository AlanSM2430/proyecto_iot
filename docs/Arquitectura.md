┌─────────────────────────────────────────┐
│ app_main() │
│ Prioridad: 1 (tarea principal) │
├─────────────────────────────────────────┤
│ 1. led_init() Configurar GPIO │
│ 2. modem_init() Iniciar UART+BG95 │
│ 3. Verificar red Chequeo CREG │
│ 4. xTaskCreate() Lanzar tareas RTOS │
└─────────────────────────────────────────┘
│
┌─────────┼─────────┐
▼ ▼ ▼
┌────────┐ ┌────────┐ ┌────────┐
│ LED │ │ Módem │ │ MQTT │
│ Tarea │ │ Tarea │ │ Tarea │
│ Prio 1 │ │ Prio 5 │ │ Prio 4 │
│ 2KB │ │ 4KB │ │ 8KB │
└────────┘ └────────┘ └────────┘


### Máquina de Estados

MODEM_STATE_INIT ──→ MODEM_STATE_CHECKING
▲ │
│ ▼
│ MODEM_STATE_REGISTERING
│ │
│ ▼
│ MODEM_STATE_CONNECTED ──→ MQTT activo
│ │
└──── MODEM_STATE_ERROR ←─────────┘
│
└──→ Auto-recuperación (modem_init)


### Flujo de Datos

[Sensores/Lógica] → [ESP32-C6]
│
├──→ [UART1 TX:7] → [TXB0106] → [BG95 RX]
│ │
│ ▼
│ [Red LTE-M]
│ │
│ ▼
│ [Internet/Nube]
│ │
│ ▼
│ [Broker MQTT]
│ │
├── [Publica: tópico data] ────────────→│
└── [Suscribe: tópico cmd] ←───────────┘
│
▼
[Control LED]


### Mapa de Memoria


Tarea	Pila	Prioridad	Núcleo	Propósito
main	~4KB	1	0	Inicialización
modem_task	4KB	5	0	Watchdog + salud
mqtt_task	8KB	4	0	Publicar + suscribir
system_led_task	2KB	1	0	Indicador de estado
IDLE	1KB	0	0	Inactivo RTOS


### Comunicación Entre Tareas
- **Estado compartido:** `modem_state_t` (leído por tarea LED, escrito por tarea módem)
- **Métricas:** Patrón singleton seguro para hilos
- **Control LED:** GPIO directo (seguro a nivel de controlador)
- **Acceso UART:** Escritor único (tarea módem), lector único (tarea MQTT para entrantes)



