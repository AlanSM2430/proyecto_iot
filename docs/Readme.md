# 🛰️ Sistema de Telemetría IoT - ESP32-C6 + Quectel BG95-M3

[![ESP-IDF v5.5.4](https://img.shields.io/badge/ESP--IDF-v5.5.4-blue.svg)](https://docs.espressif.com/projects/esp-idf/en/v5.5.4/)
[![FreeRTOS](https://img.shields.io/badge/RTOS-FreeRTOS-brightgreen.svg)](https://www.freertos.org/)
[![MQTT 3.1.1](https://img.shields.io/badge/Protocolo-MQTT%203.1.1-orange.svg)](https://mqtt.org/)
[![Licencia MIT](https://img.shields.io/badge/Licencia-MIT-yellow.svg)](LICENSE)
[![ESP32-C6](https://img.shields.io/badge/MCU-ESP32--C6-red.svg)](https://www.espressif.com/en/products/socs/esp32-c6)
[![BG95-M3](https://img.shields.io/badge/Módem-Quectel%20BG95--M3-purple.svg)](https://www.quectel.com/product/lte-bg95-m3)

---

## 📋 Resumen Ejecutivo

Sistema embebido de telemetría IoT diseñado para comunicación celular **LTE-M (Cat-M1)** utilizando el módem **Quectel BG95-M3** y el microcontrolador **ESP32-C6-WROOM-1U**. El firmware implementa una arquitectura basada en **FreeRTOS** con tareas no bloqueantes, garantizando alta disponibilidad y recuperación automática ante fallos de conectividad.

### 🎯 Características Principales

- ✅ **Conectividad LTE-M** sobre red celular Itelcel (México)
- ✅ **Publicación MQTT** de telemetría cada 60 segundos (JSON enriquecido)
- ✅ **Control remoto** de LED RGB mediante comandos MQTT
- ✅ **Watchdog automático** del módem con reconexión (cada 30s)
- ✅ **Sistema de métricas** con KPIs en tiempo real
- ✅ **Store & Forward** para mensajes sin conexión
- ✅ **Configuración persistente** en NVS (Almacenamiento No Volátil)
- ✅ **Arquitectura No Bloqueante** basada en FreeRTOS
- ✅ **Detección automática** de velocidad UART
- ✅ **Diagnóstico** de voltaje y estado de red
- ✅ **Backoff exponencial** en reconexiones
- ✅ **Reportes automáticos** de salud del sistema

==================================================================================================================================

## 🏗️ Arquitectura del Sistema

┌─────────────────────────────────────────────────────────────────┐
│ ESP32-C6 (FreeRTOS) │
│ │
│ ┌──────────────────┐ ┌──────────────────┐ ┌───────────────┐ │
│ │ Tarea LED │ │ Tarea Módem │ │ Tarea MQTT │ │
│ │ (Prioridad 1) │ │ (Prioridad 5) │ │ (Prioridad 4)│ │
│ │ │ │ │ │ │ │
│ │ • Estado sistema │ │ • Watchdog 30s │ │ • Publica 60s │ │
│ │ • Control RGB LED │ │ • Comandos AT │ │ • Suscripción │ │
│ │ • GPIO 4,5,12 │ │ • Verifica CREG │ │ • Comandos LED│ │
│ └──────────────────┘ │ • Monitorea RSSI │ │ • Publica mét. │ │
│ └────────┬─────────┘ └───────┬───────┘ │
│ │ │ │
│ ┌──────────────────┐ ┌────────┴─────────┐ │ │
│ │ Gestor de Métricas│ │ UART1 │ │ │
│ │ │ │ TX: GPIO7 │ │ │
│ │ • KPIs en vivo │ │ RX: GPIO10 │ │ │
│ │ • Tasa de éxito │ │ Baudios: 115200 │ │ │
│ │ • Seguimiento RSSI│ └────────┬─────────┘ │ │
│ │ • Monitor heap │ │ │ │
│ └──────────────────┘ │ │ │
│ │ │ │
│ ┌──────────────────┐ │ │ │
│ │ Gestor Config. │ │ │ │
│ │ (Almacen. NVS) │ │ │ │
│ │ │ │ │ │
│ │ • Config. APN │ │ │ │
│ │ • Config. Broker │ │ │ │
│ │ • ID Dispositivo │ │ │ │
│ └──────────────────┘ │ │ │
└─────────────────────────────────┼─────────────────────┼──────────┘
│ │
┌──────┴──────┐ │
│ ADAPTADOR │ │
│ DE NIVEL │ │
│ 3.3V → 1.8V │ │
│ TXB0106 │ │
└──────┬──────┘ │
│ │
┌─────────────────────────────────┼─────────────────────┼──────────┐
│ Quectel BG95-M3 │ │
│ ┌──────────┐ ┌──────────┴───────┐ │ │
│ │ SIM │ │ UART (1.8V) │ │ │
│ │ Itelcel │ │ │ │ │
│ └──────────┘ └──────────────────┘ │ │
│ ┌─────────────────────────────────┐ │ │
│ │ Radio LTE-M │ │ │
│ │ Bandas: B2,B4,B5,B12,B13,B28 │ │ │
│ └───────────────┬─────────────────┘ │ │
└──────────────────┼───────────────────────────────────┼──────────┘
│ │
┌──────┴──────┐ ┌─────┴──────┐
│ ANTENA │ │ BROKER │
│ LTE │ │ MQTT │
└─────────────┘ │ (HiveMQ) │
└────────────┘


==================================================================================================================================

## 📡 Estructura de Tópicos MQTT

| Tópico | Dirección | QoS | Retención | Descripción |
|--------|-----------|-----|-----------|-------------|

| `dispositivo/{Alan Sandoval}/data` | Publica ↑ | 0 | No | Telemetría JSON cada 60s |
| `dispositivo/{Alan Sandoval}/cmd` | Suscribe ↓ | 1 | No | Comandos de control LED |
| `dispositivo/{Alan Sandoval}/metrics` | Publica ↑ | 0 | No | Reporte de métricas cada 5min |

==================================================================================================================================

### 📊 Carga Útil de Telemetría (JSON)
```json
{
  "uptime": 3600,
  "rssi": -78,
  "saludo": "Hola desde ESP32-C6!",
  "led": "green",
  "heap_free": 345678,
  "mqtt_published": 60,
  "mqtt_success_rate": 98.3,
  "network_drops": 2,
  "uptime_hours": 1.00
}


==================================================================================================================================

{
  "type": "metrics_report",
  "uptime_hours": 1.00,
  "free_heap": 345678,
  "min_heap": 320000,
  "mqtt_count": 60,
  "mqtt_success_rate": 98.3,
  "rssi_current": -78,
  "rssi_avg": -75,
  "network_drops": 2,
  "led_commands": 15,
  "error_count": 1
}

==================================================================================================================================

Comandos LED

Comando	Estado LED	Descripción
red / RED	🔴 Rojo	Enciende LED rojo
green / GREEN	🟢 Verde	Enciende LED verde
blue / BLUE	🔵 Azul	Enciende LED azul
yellow / YELLOW	🟡 Amarillo	Enciende LED amarillo
white / WHITE	⚪ Blanco	Enciende LED blanco
off / OFF	⚫ Apagado	Apaga todos los LEDs
report	-	Imprime reporte en consola
status	-	Muestra estado actual

==================================================================================================================================

Especificaciones de Hardware
Mapeo de Pines
GPIO ESP32-C6	Función	Pin BG95-M3	Notas
GPIO7	UART TX	RX	Requiere adaptador de nivel 1.8V (TXB0106)
GPIO10	UART RX	TX	Requiere adaptador de nivel 1.8V (TXB0106)
GPIO15	PWRKEY	PWRKEY	Activo en BAJO, pulso de 500-800ms
GPIO4	LED Rojo	-	Control LED RGB (activo en ALTO)
GPIO5	LED Verde	-	Control LED RGB (activo en ALTO)
GPIO12	LED Azul	-	Control LED RGB (activo en ALTO)

==================================================================================================================================

Configuración Celular

Operador:    Itelcel (México)
APN:         internet.itelcel.com
Usuario:     webgprs
Contraseña:  webgprs2002
Tecnología:  LTE-M (Cat-M1)
SIM ICCID:   8952020025497388626

==================================================================================================================================

Indicadores LED de Estado
Color LED	Estado del Sistema	Significado
🔵 Azul	MODEM_STATE_INIT	Sistema arrancando
🟡 Amarillo	MODEM_STATE_CHECKING / REGISTERING	Conectando a red
🟢 Verde	MODEM_STATE_CONNECTED	Conectado y operativo
🔴 Rojo	MODEM_STATE_ERROR	Error - Revisar registros
🔴⚫ Parpadeo	Error	Módem no responde

==================================================================================================================================

Guía de Inicio Rápido

Requisitos Previos
ESP-IDF v5.5.4

Placa de desarrollo ESP32-C6-WROOM-1U

Módulo Quectel BG95-M3 con adaptador de nivel (TXB0106)

Tarjeta SIM Itelcel (con plan de datos LTE-M activo)

Cable USB (se recomienda fuente de 5V/2A mínimo)

==================================================================================================================================

Compilar y Flashear

# 1. Clonar repositorio
git clone https://github.com/tuusuario/sistema-telemetria-iot.git
cd sistema-telemetria-iot

# 2. Establecer chip objetivo
idf.py set-target esp32c6

# 3. Configurar proyecto (opcional)
idf.py menuconfig

# 4. Compilar firmware
idf.py build

# 5. Flashear al dispositivo
idf.py -p COM11 flash

# 6. Monitorear salida serial
idf.py -p COM11 monitor

==================================================================================================================================

# Suscribirse a telemetría (en otra terminal)
mosquitto_sub -h broker.hivemq.com -t "dispositivo/TuNombre/data" -v

# Enviar comando LED
mosquitto_pub -h broker.hivemq.com -t "dispositivo/TuNombre/cmd" -m "red"

# Verificar métricas
mosquitto_sub -h broker.hivemq.com -t "dispositivo/TuNombre/metrics" -v

==================================================================================================================================

proyecto_iot/
├── main/
│   ├── CMakeLists.txt          # Configuración de compilación
│   ├── main.c                  # Punto de entrada de la aplicación
│   ├── led_controller.c        # Controlador LED RGB
│   ├── led_controller.h
│   ├── modem_manager.c         # Controlador módem BG95-M3
│   ├── modem_manager.h
│   ├── mqtt_manager.c          # Gestor cliente MQTT
│   ├── mqtt_manager.h
│   ├── metrics_manager.c       # Métricas del sistema y KPIs
│   ├── metrics_manager.h
│   ├── config_manager.c        # Almacenamiento de configuración NVS
│   └── config_manager.h
├── docs/
│   ├── README.md               # Este archivo
├── CMakeLists.txt              # CMake del proyecto
├── sdkconfig                   # Configuración ESP-IDF

==================================================================================================================================

 Decisiones Técnicas
 
 
¿Por qué FreeRTOS?
Característica	Beneficio
Multitarea	Tareas separadas para watchdog del módem (30s) y MQTT (60s)
No bloqueante	Sin llamadas delay() que detengan la ejecución
Prioridades	Watchdog del módem tiene mayor prioridad (5) que MQTT (4)
Optimización de pila	módem: 4KB, MQTT: 8KB, LED: 2KB

¿Por qué ESP-IDF (no Arduino)?

Característica	Beneficio
Listo para producción	Soporte nativo ESP32-C6
Gestión de energía	API de sueño profundo y sueño del módem
Seguridad	Soporte TLS/SSL integrado
Rendimiento	Optimizaciones del compilador, cero sobrecarga

¿Por qué el Broker Público HiveMQ?

Característica	Beneficio
Sin configuración	No requiere registro
Comodidad de prueba	Cliente WebSocket integrado
Confiabilidad	Infraestructura de grado empresarial
Escalabilidad	Soporta miles de conexiones

Estrategia de Recuperación de Errores

Nivel	Mecanismo	Activador
1	Reintento UART	Sin respuesta AT (3 intentos)
2	Reinicio módem	3 fallos AT consecutivos
3	Backoff progresivo	Desconexión MQTT (10s → 20s → 60s)
4	Store & Forward	Fallo de publicación MQTT
5	Métricas del sistema	Seguimiento de errores y recuperación
==================================================================================================================================

Métricas de Rendimiento

Métrica	Valor	Notas
-Tiempo de arranque	~3 segundos	Inicialización ESP32-C6
-Inicio del módem	~25 segundos	Encendido BG95 + config. AT
-Registro en red	5-30 segundos	Depende de cobertura
-Conexión MQTT	2-5 segundos	TCP + negociación MQTT
-Pila tarea módem	4KB	Tarea FreeRTOS
-Pila tarea MQTT	8KB	Tarea FreeRTOS
-Pila tarea LED	2KB	Tarea FreeRTOS
-Uso de Flash	~250KB	Firmware + datos
-Consumo en reposo	~150mA	ESP32 + BG95 inactivo
-Consumo en transmisión	~500mA	Transmisión LTE-M

==================================================================================================================================

Pruebas Unitarias (UNIT TEST)

I (261) MAIN: ╔══════════════════════════════════════╗
I (261) MAIN: ║   SISTEMA TELEMETRÍA IoT v1.0      ║
I (261) MAIN: ║   ESP32-C6 + Quectel BG95-M3        ║
I (271) MAIN: ╚══════════════════════════════════════╝
I (281) MAIN: [1/4] LEDs inicializados - GPIO4,5,12
I (291) MAIN: [2/4] Inicializando módem BG95-M3...
I (301) MODEM: UART: 115200 baudios, TX=7, RX=10
I (301) MODEM: Encendiendo BG95 (GPIO15)...
I (4351) MODEM: Esperando arranque (20s)...
I (24351) MODEM: ✓ AT → OK
I (24351) MODEM: ✓ Registrado en red celular
I (24351) MAIN: ✓ Módem inicializado correctamente
I (24351) MAIN: [3/4] Esperando registro en red...
I (24361) MAIN: ✓ Registrado en red celular Itelcel
I (24361) MAIN:    RSSI: -78 dBm
I (24371) MAIN: [4/4] Iniciando tareas del sistema...
I (24381) MQTT: ✓ Conectado a broker.hivemq.com:1883
I (24381) MQTT:   Pub: dispositivo/TuNombre/data
I (24391) MQTT:   Sub: dispositivo/TuNombre/cmd
I (24391) MAIN: ✅ SISTEMA OPERATIVO

==================================================================================================================================

Solución de Problemas

Problemas Comunes
- "BG95 no responde a AT"
Causa Raíz: Módem no encendido o problema de comunicación UART.

Pasos de Diagnóstico:

Verificar que el LED STA del BG95 esté en VERDE

Medir voltaje en VDD del BG95 (debe ser 3.3-4.3V)

Verificar que el adaptador de nivel TXB0106 esté alimentado y habilitado

Revisar conexiones UART: TX→GPIO7, RX→GPIO10

Probar velocidad alternativa: 9600 baudios

-"Sin registro en red celular"
Causa Raíz: SIM, antena o problema de cobertura.

Pasos de Diagnóstico:

Verificar que la SIM esté insertada y activa

Revisar conexión de antena

Mover dispositivo cerca de ventana/exterior

Verificar credenciales APN

-"Fallo de conexión MQTT"
Causa Raíz: Problema de red o broker.

Recuperación: Backoff automático (10s → 20s → 60s). Mensajes en cola mediante Store & Forward.

==================================================================================================================================

Conventional Commits:

feat: Añadir registro RSSI a métricas
fix: Corregir contraseña APN para Itelcel
docs: Actualizar README con diagrama de pines
refactor: Optimizar manejo de buffer UART
test: Añadir prueba de reconexión MQTT

==================================================================================================================================


