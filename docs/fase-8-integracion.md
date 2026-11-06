# Teslaneitor — Fase 8: Integración por etapas

> Estado: **NO INICIADA.** Lista de comprobación: cada etapa debe pasar antes de la siguiente.
> Comandos desde `firmware/`, con `pio` = `& "$env:USERPROFILE\.platformio\penv\Scripts\python.exe" -m platformio`.

## Etapa 0 — Terminar T1 (cableado actual)

Hay que hacerla antes de recablear. El firmware depende de este resultado.

- [ ] Subir `firmware/test/T1_hcsr04` y guardar el registro.
- [ ] Obstáculo plano a 10, 25, 50 y 100 cm, 20 lecturas de cada uno. Error medio ≤ ±2 cm.
- [ ] Sensor hacia un espacio abierto (más de 4 m): anotar si sale `SIN_ECO` y la duración del pulso.
- [ ] Desconectar ECHO en marcha: debe salir `NO_SUBE`.
- [ ] Desconectar VCC en marcha: debe salir `NO_SUBE`, nunca `SIN_ECO`.

Si sin eco no sale `SIN_ECO`, o sensor desconectado no sale `NO_SUBE`, **parar** y aplicar la alternativa de la fase 3 (pull-down en ECHO y timeout más corto).

## Etapa 1 — Recablear a D-09

Con las pilas desconectadas.

| Señal | Ahora (kit) | D-09 |
|---|---|---|
| IN1 | D11 | **D7** |
| IN2 | D10 | **D8** |
| IN3 | D9 | **D9** |
| IN4 | D8 | **D10** |
| ENA | puente puesto | **quitar puente**, a **D5** con 10 kΩ a GND |
| ENB | puente puesto | **quitar puente**, a **D6** con 10 kΩ a GND |
| TRIG | D7 | **D12** |
| ECHO | D6 | **D11** |
| Botón | — | **D4** a GND (provisional: un cable a GND) |

- [ ] Las pilas alimentan directamente el L298N y VIN del Uno tras SW1, no por el jack.
- [ ] Borna 5V del L298N sin conectar, `5VEN` puesto.
- [ ] Multímetro: 5 V en el pin 5V del Uno y sin cortos entre VBAT y GND.

## Etapa 2 — Motores (T2)

- [ ] `PWM_MARCHA` calibrado cronometrando 1 m a varios PWM: ≤ 0,3 m/s. Actualizar `firmware/src/main.cpp`.
- [ ] Sentido: adelante y atrás correctos. `aplicarMotores()` se dedujo de T0 y del color de los cables.
- [ ] Lado: T0 sugiere que IN3/IN4 mueven el motor **izquierdo**, y D-09 dice que es el derecho. Si es así, corregir la tabla de la fase 3 o intercambiar los motores.
- [ ] Distancia de frenado medida desde 0,3 m/s.
- [ ] `ATRAS_MS` y `GIRO_MS` ajustados (~10 cm y ~90°) en `firmware/include/logica.h`.

## Etapa 3 — Lógica en el robot, modo banco

`pio run -e banco -t upload`, con las ruedas en el aire la primera vez.

- [ ] Sin pulsar nada: LED lento y motores parados.
- [ ] Botón → avanza. Mano a menos de 25 cm → frena, retrocede, gira y sigue.
- [ ] Desconectar ECHO en marcha → FALLO, 1 destello.
- [ ] Botón → SEGURO, sin que se mueva.
- [ ] **Watchdog:** con un bucle infinito temporal en `loop()`, comprobar que reinicia una vez y arranca en SEGURO con `BOOT,WATCHDOG`. Si entra en un bucle de reinicios, quitar `wdt_enable()` y grabar optiboot.
- [ ] 10 aproximaciones sin contacto, con el registro de USB guardado para RNF-01.

## Etapa 4 — Batería

- [ ] Montar el divisor 100k/10k y C3. Medir VBAT con el multímetro y ajustar `ESCALA_BAT_MV`.
- [ ] Con motores en marcha, anotar la caída mínima. Ajustar `BAT_BAJA_LECTURAS` si hace falta.

## Etapa 5 — Cámara (T3, T4, T5)

- [ ] Ajustar el buck a 5,0 V **antes** de conectar la ESP32-CAM.
- [ ] Escribir y probar el firmware de la cámara por USB (T3).
- [ ] Medir RX de la ESP32-CAM ≤ 3,4 V antes de conectarla (T5).
- [ ] 50/50 eventos con `ACK` (T5) y 10 min con motores sin reinicios (T4).

## Etapa 6 — Sistema completo

- [ ] `pio run -e uno -t upload`.
- [ ] T6 y T7 pasan a la fase 9.
