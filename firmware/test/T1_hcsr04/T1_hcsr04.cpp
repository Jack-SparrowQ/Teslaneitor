// T1 — Prueba del HC-SR04 (docs/fase-1-integracion-kit.md, tabla de pruebas).
// Pines del cableado actual (como el kit original): TRIG D7, ECHO D6. D-09 usa D12/D11. Monitor serie a 115200.
// Cada línea: n, µs del pulso, cm, estado. Cada 20 lecturas válidas: media/mín/máx.
// Estados: OK | SIN_ECO (pulso largo, nada en rango) | NO_SUBE (ECHO nunca subió → sensor desconectado?)
// Detección: LED L (D13) encendido y "# DETECTADO" a <= 25 cm; "# LIBRE" al pasar de 50 cm (umbrales de fase-3).
#include <Arduino.h>

void informar(unsigned long us, const __FlashStringHelper *estado);
void resumen();
void pausa();
void detectar(float cm);

const uint8_t TRIG = 7;
const uint8_t ECHO = 6;
const unsigned long ESPERA_SUBIDA_US = 5000;  // el HC-SR04 sube ECHO ~0,5 ms tras el disparo
const unsigned long MAX_PULSO_US = 60000;
const unsigned long RANGO_MAX_US = 25000;     // ~430 cm; más largo = sin eco [SUPUESTO, ver T1]
const uint8_t TAM_SERIE = 20;
const uint8_t LED = LED_BUILTIN;
const float UMBRAL_PARADA_CM = 25;
const float UMBRAL_LIBRE_CM = 50;  // histéresis: evita parpadeo cerca del umbral

unsigned long n = 0;
uint8_t validas = 0;
float suma = 0, minimo = 9999, maximo = 0;
unsigned int sinEco = 0, noSube = 0;
bool detectado = false;

void setup() {
  Serial.begin(115200);
  pinMode(TRIG, OUTPUT);
  pinMode(ECHO, INPUT);
  pinMode(LED, OUTPUT);
  digitalWrite(TRIG, LOW);
  Serial.println(F("n,us,cm,estado"));
}

void loop() {
  digitalWrite(TRIG, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG, LOW);

  // Medida manual (no pulseIn) para distinguir "no sube" de "pulso largo".
  unsigned long t0 = micros();
  while (digitalRead(ECHO) == LOW) {
    if (micros() - t0 > ESPERA_SUBIDA_US) { informar(0, F("NO_SUBE")); noSube++; return pausa(); }
  }
  unsigned long inicio = micros();
  while (digitalRead(ECHO) == HIGH && micros() - inicio < MAX_PULSO_US) {}
  unsigned long us = micros() - inicio;

  if (us > RANGO_MAX_US) {
    informar(us, F("SIN_ECO"));
    sinEco++;
    detectar(9999);  // nada en rango = libre
  } else {
    float cm = us / 58.0;
    informar(us, F("OK"));
    detectar(cm);
    suma += cm; validas++;
    if (cm < minimo) minimo = cm;
    if (cm > maximo) maximo = cm;
    if (validas == TAM_SERIE) resumen();
  }
  pausa();
}

void informar(unsigned long us, const __FlashStringHelper *estado) {
  Serial.print(++n); Serial.print(',');
  Serial.print(us); Serial.print(',');
  Serial.print(us / 58.0, 1); Serial.print(',');
  Serial.println(estado);
}

void resumen() {
  Serial.print(F("# serie de ")); Serial.print(TAM_SERIE);
  Serial.print(F(": media ")); Serial.print(suma / validas, 1);
  Serial.print(F(" cm, min ")); Serial.print(minimo, 1);
  Serial.print(F(", max ")); Serial.print(maximo, 1);
  Serial.print(F(" | SIN_ECO ")); Serial.print(sinEco);
  Serial.print(F(", NO_SUBE ")); Serial.println(noSube);
  validas = 0; suma = 0; minimo = 9999; maximo = 0; sinEco = 0; noSube = 0;
}

void detectar(float cm) {
  if (!detectado && cm <= UMBRAL_PARADA_CM) {
    detectado = true;
    Serial.print(F("# DETECTADO a ")); Serial.print(cm, 1); Serial.println(F(" cm"));
  } else if (detectado && cm > UMBRAL_LIBRE_CM) {
    detectado = false;
    Serial.println(F("# LIBRE"));
  }
  digitalWrite(LED, detectado);
}

void pausa() { delay(60); }  // ciclo de medida de fase-3; evita ecos del disparo anterior
