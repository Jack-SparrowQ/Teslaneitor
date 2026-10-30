# Recursos del fabricante — Kit Robodacta 1200

Fuente: https://robodacta.com.mx/kit-1200/ (descargado el 2026-10-29). Los `.ino` son los `.txt` publicados, solo renombrados.

| Archivo | Modo |
|---|---|
| `Diagrama_Evasor_de_Obstaculos.png` + `EvasorObstaculos2WDKIT1200.ino` | Evasor (el más cercano a Teslaneitor) |
| `Diagrama_Robot_Sumo.png` + `Sumo*.ino` | Sumo (sin bordes / fondo negro / fondo blanco) |
| `Diagrama_Seguidor_de_Linea.png` + `SeguidorLinea*.ino` | Seguidor de línea negra / blanca |
| `Diagrama_Bluetooth_RC.jpg` + `BluetoothRadioControl.ino` | Control por Bluetooth (HC-06, `Serial` 9600) |
| `Diagrama_Conexiones_General.jpg` | Vista general |
| `PruebaMotoresPuenteHAdelante2WD.ino` | Prueba de motores (viene precargada en el Uno) |
| `Manual_Programacion_Kit_Sumo.pdf`, `Manual_Instalacion_Arduino_Driver.pdf` | Manuales (IDE + driver CH340) |

## Cableado original (leído del diagrama del evasor)

| Conexión | Original del kit | Teslaneitor (D-09) |
|---|---|---|
| L298N IN1 / IN2 / IN3 / IN4 | D11 / D10 / D9 / D8 (por color de cable [VERIFICAR]) | D7 / D8 / D9 / D10 |
| L298N ENA / ENB | **Puentes puestos** (velocidad fija, sin PWM) | D5 / D6 con pull-down 10 k → **quitar los puentes** |
| HC-SR04 TRIG / ECHO | D7 / D6 | D12 / D11 |
| Alimentación | 6×AA → jack del Uno; pin VIN del Uno → borna 12V del L298N | VBAT directo al L298N y al VIN del Uno (tras SW1) |
| Borna 5V del L298N | Unida al 5V del Uno | Sin conectar (J1 pin 3) |

Pines del sumo/seguidor: TCRT5000 en D4/D5 (no usados en v1, D-06).

## Qué cambia para nuestro diseño

1. **Módulo L298N confirmado:** regleta `ENA IN1 IN2 IN3 IN4 ENB` (con pines de 5 V junto a ENA/ENB para los puentes), borna de potencia `12V GND 5V` y puente `5VEN`. Resuelve el pendiente de la fase 5 sobre las bornas.
2. **No copiar su alimentación:** en el original toda la corriente de los motores pasa por el jack y el diodo de protección del Uno, y el regulador del L298N queda en paralelo con el del Uno. Nuestro esquema (VBAT directo al L298N, 5V del L298N sin conectar) evita ambas cosas.
3. **No reutilizar su lectura del HC-SR04:** `pulseIn` sin timeout (bloquea hasta 1 s) y cualquier lectura fuera de 3–25 cm se convierte en 1000 ("vía libre"). Es justo el fallo que la prueba T1 exige detectar.
4. `stopP()` pone IN1–IN4 en HIGH (freno con los puentes ENA/ENB puestos). Con nuestro PWM, ENA/ENB = 0 ya detiene.
5. **Prueba T0:** el Uno viene con la prueba de motores precargada; el manual describe la secuencia esperada (ambas adelante, alto, atrás, alto, solo derecha, alto, solo izquierda). Útil para comprobar el sentido de giro antes de recablear.
