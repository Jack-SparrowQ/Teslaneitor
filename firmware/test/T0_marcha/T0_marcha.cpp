// T0 — Prueba de marcha (references/vendor/README.md): comprueba motores y sentido de giro antes de recablear.
// Pines del cableado actual (como el kit original): motA D8/D9, motB D10/D11, puentes ENA/ENB puestos (sin PWM).
// Al arrancar: 5 s de cuenta atrás (LED L parpadea), una sola secuencia y parada definitiva. RESET la repite.
// Secuencia del manual: adelante, alto, atrás, alto, solo derecha, alto, solo izquierda, alto.
#include <Arduino.h>

void mover(const __FlashStringHelper *nombre, bool a0, bool a1, bool b0, bool b1, unsigned long ms);

const uint8_t MOT_A0 = 8;
const uint8_t MOT_A1 = 9;
const uint8_t MOT_B0 = 10;
const uint8_t MOT_B1 = 11;
const uint8_t LED = LED_BUILTIN;
const uint8_t CUENTA_ATRAS_S = 5;
const unsigned long RECTA_MS = 1500;  // sin PWM va a toda velocidad: deja ~1 m libre [SUPUESTO, medir en T2]
const unsigned long GIRO_MS = 800;
const unsigned long ALTO_MS = 1000;

void setup() {
  Serial.begin(115200);
  pinMode(LED, OUTPUT);
  pinMode(MOT_A0, OUTPUT);
  pinMode(MOT_A1, OUTPUT);
  pinMode(MOT_B0, OUTPUT);
  pinMode(MOT_B1, OUTPUT);
  mover(F("# cuenta atras"), LOW, LOW, LOW, LOW, 0);

  for (uint8_t i = 0; i < CUENTA_ATRAS_S * 2; i++) {
    digitalWrite(LED, i % 2 == 0);
    delay(500);
  }
  digitalWrite(LED, HIGH);  // LED fijo = motores en marcha

  mover(F("adelante"), LOW, HIGH, LOW, HIGH, RECTA_MS);
  mover(F("alto"), HIGH, HIGH, HIGH, HIGH, ALTO_MS);
  mover(F("atras"), HIGH, LOW, HIGH, LOW, RECTA_MS);
  mover(F("alto"), HIGH, HIGH, HIGH, HIGH, ALTO_MS);
  mover(F("derecha"), LOW, HIGH, LOW, LOW, GIRO_MS);
  mover(F("alto"), HIGH, HIGH, HIGH, HIGH, ALTO_MS);
  mover(F("izquierda"), LOW, LOW, LOW, HIGH, GIRO_MS);
  mover(F("alto"), HIGH, HIGH, HIGH, HIGH, ALTO_MS);

  mover(F("# fin"), LOW, LOW, LOW, LOW, 0);
  digitalWrite(LED, LOW);
}

void loop() {}

void mover(const __FlashStringHelper *nombre, bool a0, bool a1, bool b0, bool b1, unsigned long ms) {
  Serial.println(nombre);
  digitalWrite(MOT_A0, a0);
  digitalWrite(MOT_A1, a1);
  digitalWrite(MOT_B0, b0);
  digitalWrite(MOT_B1, b1);
  delay(ms);
}
