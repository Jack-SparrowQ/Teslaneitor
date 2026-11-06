# Teslaneitor — Fase 6: Diseño del firmware

> Estado: **BORRADOR para revisión.** El firmware del Uno compila y su lógica pasa las pruebas en el PC (fase 7). **No se ha ejecutado en el robot.** El firmware de la ESP32-CAM está diseñado aquí pero no escrito.
> Base: fase 3 (D-09 a D-12). Fecha: 2026-10-31

## Estructura

| Archivo | Responsabilidad | ¿Depende de Arduino? |
|---|---|---|
| `firmware/include/logica.h`, `firmware/src/logica.cpp` | Máquina de estados, contadores de fallos, filtro de batería y lectura de mensajes de la cámara | No: se prueba en el PC |
| `firmware/src/main.cpp` | Pines, medida del HC-SR04, motores, A0, botón, SoftwareSerial, watchdog, LED, registro por USB | Sí |
| `firmware/test/test_logica/` | Pruebas unitarias (fase 7) | No |
| `firmware/test/T0_marcha`, `T1_hcsr04` | Pruebas sueltas de hardware, proyectos independientes | Sí |
| ESP32-CAM (pendiente, `firmware-cam/`) | Foto, SD, NTP, `log.csv`, protocolo | — |

**Flujo de cada vuelta de `loop()`:** reiniciar watchdog → leer botón y cámara → medir cada 60 ms → `paso()` → aplicar motores → enviar mensaje → LED. `paso()` no toca el hardware: recibe una `Entrada` y devuelve una `Salida`. Por eso se puede probar todo sin el robot.

**Parada en el mismo ciclo:** `paso()` calcula los motores después de la transición, así que la orden de freno sale en la misma vuelta que la lectura.

**Entornos de PlatformIO:**

| Entorno | Uso |
|---|---|
| `uno` | Robot completo |
| `banco` | Sin ESP32-CAM ni divisor de batería: simula `READY`, `ACK` y 7,2 V. Sirve para probar marcha y sensor antes de tener esas piezas. **No usar para validar RF-04, RF-05, RF-08 ni RF-09.** |
| `native` | Pruebas en el PC |

## Decisiones de la fase 6

Detalles que la fase 3 dejaba abiertos:

| ID | Decisión | Motivo |
|---|---|---|
| D-13 | No se mide en DETENIDO, EVIDENCIA ni FALLO. | SoftwareSerial detiene las interrupciones ~1 ms por byte al recibir: un `ACK` durante una medida la falsearía ~17 cm. El robot está parado y no la necesita. |
| D-14 | La evasión tiene tres fases (atrás, giro, medir). Solo se decide con una lectura tomada ya parado. | Una lectura durante el giro apunta a otro sitio. |
| D-15 | El `seq` es uno solo para `EVT` y `LOG`. Un `ACK` con otro `seq` se ignora. | Evita que un `ACK` tardío se tome por la respuesta del evento actual. |
| D-16 | El filtro de batería baja pide 10 lecturas seguidas (~0,6 s) y solo actúa en AVANZANDO y EVASION. | Las caídas al arrancar los motores no deben causar un FALLO. Duración [SUPUESTO, T4]. |
| D-17 | Tras FALLO, el botón lleva a SEGURO, no a la marcha. Hace falta otra pulsación con el autodiagnóstico correcto. | Salir de un fallo no debe mover el robot. |
| D-18 | `BOOT,<causa>` se envía al recibir el primer `READY`. | Antes de eso la cámara no escucha. |
| D-19 | `EVT` lleva siempre `DETENIDO` como estado, como en el ejemplo del formato de log. | El evento registra el estado en que ocurrió la parada. |

## Códigos del LED (D13)

| Patrón | Significado |
|---|---|
| Parpadeo lento (1 Hz) | SEGURO |
| Fijo | AVANZANDO |
| Parpadeo rápido | DETENIDO, EVIDENCIA o EVASION |
| 1 destello y pausa | FALLO: sensor |
| 2 destellos y pausa | FALLO: batería |
| 3 destellos y pausa | FALLO: cámara |
| 4 destellos y pausa | FALLO: atrapado |

## Trazabilidad

| Requisito | Dónde se implementa | Verificación |
|---|---|---|
| RF-01 | `transicion()`, SEGURO → AVANZANDO | Prueba unitaria + T6 |
| RF-02 | `medir()` en `main.cpp` | T1 |
| RF-03 | `transicion()`, AVANZANDO → DETENIDO | Prueba unitaria + T6 |
| RF-04 | DETENIDO → EVIDENCIA, `enviar()`, ESP32-CAM | Prueba unitaria + T6 |
| RF-05 | ESP32-CAM (`log.csv`) | T3, T6 |
| RF-06 | `evasion()` | Prueba unitaria + T6 |
| RF-07 | Contador `invalidas` | Prueba unitaria + T7 |
| RF-08 | `camaraLista`, `fallosCamara` | Prueba unitaria + T7 |
| RF-09 | `batBajas`, `leerBateria()` | Prueba unitaria + T7 |
| RF-10 | `capturarReset()`, pull-down, `wdt_enable()` | Prueba unitaria (parte lógica) + T7 |
| RF-11 | Interruptor SW1 (hardware) | Inspección |
| RNF-01 | Parada en el mismo ciclo; marca de tiempo por USB | T6 |
| RNF-02 | `PWM_MARCHA` | T2 |
| RNF-07 | `logica.cpp` separado de `main.cpp` | Inspección + `pio test -e native` |

## Casos de fallo

Todos los de la fase 3, sección 6, están cubiertos. Quedan tres riesgos:

1. **Sensor desconectado (crítico):** T1 no llegó a provocar `SIN_ECO` ni `NO_SUBE` (0 casos en 947 líneas de registro). Sigue sin confirmarse que el ECHO suba sin eco. Si no sube, la vía libre se leerá como fallo y el robot se parará: es seguro, pero no funcionará. ECHO atascado en alto, o un pulso de 60 ms o más, se trata como lectura inválida. Si este clon da pulsos más largos sin eco, también pararía; se comprueba en la etapa 0 de la fase 8.
2. **Watchdog en clones:** T0 no comprobó el riesgo de la fase 3 (bucle de reinicios con bootloader antiguo). Se comprueba en la etapa 3 de la fase 8.
3. **`bootloader` en `capturarReset()`:** se asume que optiboot deja MCUSR en r2. Con otro bootloader, `BOOT` puede dar `DESCONOCIDA`. Solo afecta al registro, no a la seguridad.

## Diseño de la ESP32-CAM (pendiente de escribir)

Arranque: cámara → SD en modo 1 bit → Wi-Fi y NTP (con límite de tiempo; si falla, `SIN_HORA`) → `READY,<ntp_ok>`.
Bucle: por cada `EVT`, foto → guardar en `/img/` → línea en `/log.csv` con `flush` → `ACK` o `ERR`. Por cada `LOG` o `BOOT`, solo la línea. Se escribirá en la etapa 5 de la fase 8, cuando la placa esté disponible.
