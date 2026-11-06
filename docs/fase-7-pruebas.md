# Teslaneitor — Fase 7: Simulación y pruebas unitarias

> Estado: **pruebas unitarias aprobadas; simulación Wokwi preparada pero sin ejecutar.**
> Fecha: 2026-10-31

## Pruebas unitarias en el PC

```
cd firmware
pio test -e native
```

Requiere `g++` en el PATH (`scoop install mingw-winlibs`).

**Resultado: 33 de 33 pruebas correctas** (`firmware/test/test_logica/test_logica.cpp`).

| Requisito | Pruebas |
|---|---|
| RF-01, RF-08, RF-09, RF-10 Arranque y autodiagnóstico | 7 |
| RF-02 Sin eco = vía libre | 1 |
| RF-03 / RNF-01 Parada en el mismo ciclo y umbral | 2 |
| RF-04 Evento tras 300 ms | 1 |
| RF-06 Evasión, histéresis, giros máximos, `seq` | 8 |
| RF-07 Lecturas inválidas | 3 |
| RF-08 / D-11 Fallos de cámara | 4 |
| RF-09 Batería baja y caídas momentáneas | 2 |
| Salida de FALLO solo con botón | 2 |
| Desborde de `millis()` | 1 |
| Protocolo: mensajes válidos y mal formados | 2 |

**Comprobación de las pruebas:** se introdujeron a mano 6 errores en `logica.cpp` (umbrales, `seq`, límite de giros, reinicio del contador de cámara, autodiagnóstico). Las pruebas detectaron los 6.

## Compilación para el Uno

| Entorno | RAM | Flash |
|---|---|---|
| `uno` | 19,8 % (405 B) | 21,1 % (6802 B) |
| `banco` | 17,8 % (364 B) | 18,2 % (5880 B) |

## Qué no cubren estas pruebas

`main.cpp` no se prueba en el PC: medida real, motores, botón, SoftwareSerial, watchdog y captura de la causa de reinicio solo se verifican en la fase 8.

## Simulación Wokwi

Archivos: `firmware/diagram.json` y `firmware/wokwi.toml`. Simulan el entorno `banco` con el HC-SR04 y el botón. **No se ha ejecutado:** Wokwi necesita su extensión de VS Code con cuenta.

Para ejecutarla: `pio run -e banco`, abrir `firmware/` en VS Code y lanzar "Wokwi: Start Simulator".

| Paso | Resultado esperado por el monitor serie |
|---|---|
| Distancia 100 cm, pulsar el botón | `AVANZANDO` |
| Bajar la distancia a 20 cm | `DETENIDO cm=20`, `EVIDENCIA`, `EVASION` |
| Distancia en 30 cm durante la evasión | Tras 4 giros: `FALLO fallo=ATRAPADO` |
| Pulsar el botón | `SEGURO` |

Criterio de aceptación de la fase pendiente: ejecutar esta tabla y anotar el resultado.
