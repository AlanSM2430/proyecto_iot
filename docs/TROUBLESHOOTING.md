# 🔧 Guía de Solución de Problemas

## Diagrama de Diagnóstico

INICIO
↓
¿LED Azul? → NO → Verificar fuente de alimentación
↓ SÍ
¿LED Amarillo? → NO → Verificar pulso PWRKEY
↓ SÍ
¿LED Verde? → NO → Verificar registro en red
↓ SÍ
¿Mensajes MQTT? → NO → Verificar configuración APN
↓ SÍ
SISTEMA OK ✓


## Comandos de Depuración

### Verificar Comunicación del Módem
```bash
# Enviar comando AT manualmente
idf.py -p COM11 monitor
# Escribir: AT
# Esperado: AT\r\nOK

# En el monitor, escribir:
AT+CREG?
# Esperado: +CREG: 0,1 (registrado en red)

# Conectar al broker
mosquitto_sub -h broker.hivemq.com -t "dispositivo/prueba/data" -v

# En otra terminal, publicar prueba
mosquitto_pub -h broker.hivemq.com -t "dispositivo/prueba/cmd" -m "red"

Códigos de Error Comunes
Error	Significado	Solución
+CME ERROR: 10	SIM no insertada	Verificar tarjeta SIM
+CME ERROR: 11	PIN de SIM requerido	Desactivar PIN en teléfono
+CME ERROR: 13	Falla de SIM	Reemplazar SIM
+CMS ERROR: 331	Red no encontrada	Verificar cobertura
+QMTCONN: 0,1	Conexión rechazada	Verificar dirección del broker

Problemas Comunes
- "BG95 no responde a AT"
Causas probables:

Voltaje demasiado bajo (<3.3V) - Verificar fuente de alimentación

Falta adaptador de nivel 1.8V - Verificar hardware

Pines TX/RX intercambiados - Probar con osciloscopio

Velocidad UART incorrecta - La detección automática maneja esto

Soluciones:

Usar fuente USB de 5V/2A+

Añadir capacitor de 1000µF cerca del BG95

Verificar conexiones del adaptador de nivel

-"Sin señal celular"
Causas probables:

SIM no activada

Mala cobertura LTE-M

Configuración APN incorrecta

Soluciones:

Probar SIM en un teléfono

Moverse cerca de ventana/exterior

Verificar credenciales APN