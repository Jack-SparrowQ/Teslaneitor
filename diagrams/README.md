# Diagramas del circuito

Fuente editable (Figma): https://www.figma.com/design/RUSmHGUTPN9laHI0DrCMhg/Teslaneitor---Circuito-Tinkercad

Los PNG son exportaciones del archivo de Figma. Si cambias el Figma, vuelve a exportarlos.

| Archivo | Frame de Figma |
|---|---|
| `circuito-plano-real.png` | Teslaneitor — Plano real de implementación |
| `circuito-modo-banco.png` | Teslaneitor — Circuito modo banco (estilo Tinkercad) |

## Cambio 2026-11-07: alimentación del plano real

El portapilas 6×AA del kit se conecta con su cable directamente al **jack DC** del Uno.

- El pin VIN del Uno alimenta la entrada de SW1. De SW1 sale la alimentación al riel VBAT (L298N) y a la entrada IN+ del buck.
- El IN− del buck va al riel − inferior. La masa de la batería llega a través del Uno.
- El frame "modo banco" no se ha cambiado: sigue con el cableado anterior (batería → SW1 → VIN).

**Riesgo:** toda la corriente de los motores pasa por el diodo de protección del jack del Uno (≈1 A en el Uno original [VERIFICAR en la placa CH340]) y pierde ≈0,7 V. Medir VIN con los motores en marcha (T0). Si el Uno se reinicia o el diodo se calienta, alimentar el L298N directamente desde la batería.
