// Teslaneitor — firmware del Uno. Capa de hardware: lee entradas, llama a paso() y aplica la salida (docs/fase-6-firmware.md).
// Pines D-09 (fase-3, sección 2.1): requiere el recableado de docs/fase-8-integracion.md.
// BANCO (env:banco): sin ESP32-CAM ni divisor de batería; simula READY, ACK y 7,2 V para probar marcha y sensor.
#include <Arduino.h>
#include <SoftwareSerial.h>
#include <avr/wdt.h>
#include "logica.h"

const uint8_t CAM_RX = 2, CAM_TX = 3, BOTON = 4;
const uint8_t ENA = 5, ENB = 6, IN1 = 7, IN2 = 8, IN3 = 9, IN4 = 10;
const uint8_t ECHO = 11, TRIG = 12;
const uint8_t LED = LED_BUILTIN;
const uint8_t BATERIA = A0;

const uint8_t PWM_MARCHA = 120;  // [SUPUESTO] calibrar en T2 para <= 0,3 m/s (RNF-02)
const uint32_t ESCALA_BAT_MV = 12100;  // 1,1 V * 11 (divisor); calibrar con multímetro: la referencia varía ±10 %
const uint32_t CICLO_MS = 60;
const uint32_t ANTIRREBOTE_MS = 50;
const unsigned long ESPERA_SUBIDA_US = 5000;  // ver firmware/test/T1_hcsr04
const unsigned long MAX_PULSO_US = 60000;
const unsigned long RANGO_MAX_US = 25000;

SoftwareSerial camara(CAM_RX, CAM_TX);
Logica logica;
Motores motoresActuales = M_PARADOS;
uint32_t ultimaMedida = 0;
char linea[24];  // ACK,<seq>,<archivo>: solo importan los primeros campos; el resto se recorta
uint8_t largo = 0;
bool bootEnviado = false;
#ifdef BANCO
Mensaje respuestaBanco = C_READY;
#endif

uint8_t causaReset __attribute__((section(".noinit")));

// Antes de main: guarda la causa del reinicio (optiboot la deja en r2) y apaga el watchdog heredado.
void capturarReset() __attribute__((naked, used, section(".init3")));
void capturarReset() {
  uint8_t bootloader;
  __asm__ __volatile__("mov %0, r2" : "=r"(bootloader));
  causaReset = MCUSR ? MCUSR : bootloader;
  MCUSR = 0;
  wdt_disable();
}

const __FlashStringHelper *nombreCausa() {
  if (causaReset & _BV(WDRF)) return F("WATCHDOG");
  if (causaReset & _BV(BORF)) return F("BROWNOUT");
  if (causaReset & _BV(EXTRF)) return F("EXTERNO");
  if (causaReset & _BV(PORF)) return F("POWER_ON");
  return F("DESCONOCIDA");
}

const __FlashStringHelper *nombreFallo(CodigoFallo codigo) {
  switch (codigo) {
    case F_SENSOR: return F("SENSOR");
    case F_BATERIA: return F("BATERIA");
    case F_CAMARA: return F("CAMARA");
    case F_ATRAPADO: return F("ATRAPADO");
    default: return F("NINGUNO");
  }
}

const __FlashStringHelper *nombreEstado(Estado estado) {
  switch (estado) {
    case SEGURO: return F("SEGURO");
    case AVANZANDO: return F("AVANZANDO");
    case DETENIDO: return F("DETENIDO");
    case EVIDENCIA: return F("EVIDENCIA");
    case EVASION: return F("EVASION");
    default: return F("FALLO");
  }
}

void aplicarMotores(Motores m) {
  bool freno = m == M_FRENO;
  uint8_t pwm = m == M_PARADOS ? 0 : freno ? 255 : PWM_MARCHA;
  // Sentido observado en T0: adelante = IN1 alto, IN3 alto [VERIFICAR tras recablear].
  digitalWrite(IN1, m == M_ADELANTE || m == M_GIRO);
  digitalWrite(IN2, m == M_ATRAS);
  digitalWrite(IN3, m == M_ADELANTE);
  digitalWrite(IN4, m == M_ATRAS || m == M_GIRO);
  analogWrite(ENA, pwm);
  analogWrite(ENB, pwm);
}

// Una medida completa; bloquea como máximo ~65 ms, muy por debajo del watchdog.
void medir(Entrada &e) {
  // ECHO alto antes del disparo = sensor averiado: si no, ese pulso eterno se leería como vía libre.
  if (digitalRead(ECHO) == HIGH) { e.lectura = L_INVALIDA; return; }

  digitalWrite(TRIG, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG, LOW);

  unsigned long t0 = micros();
  while (digitalRead(ECHO) == LOW) {
    if (micros() - t0 > ESPERA_SUBIDA_US) { e.lectura = L_INVALIDA; return; }
  }
  unsigned long inicio = micros();
  while (digitalRead(ECHO) == HIGH && micros() - inicio < MAX_PULSO_US) {}
  unsigned long us = micros() - inicio;

  if (us >= MAX_PULSO_US) { e.lectura = L_INVALIDA; return; }
  if (us > RANGO_MAX_US) { e.lectura = L_SIN_ECO; return; }
  e.lectura = L_OK;
  e.cm = us / 58;
}

uint16_t leerBateria() {
#ifdef BANCO
  return 7200;
#else
  return (uint32_t)analogRead(BATERIA) * ESCALA_BAT_MV / 1023;
#endif
}

bool botonPulsado(uint32_t ms) {
  static bool pulsado = false;
  static uint32_t cambio = 0;
  bool ahora = digitalRead(BOTON) == LOW;
  if (ahora == pulsado || ms - cambio < ANTIRREBOTE_MS) return false;
  pulsado = ahora;
  cambio = ms;
  return pulsado;
}

void leerCamara(Entrada &e) {
#ifdef BANCO
  e.camara = respuestaBanco;
  e.camaraSeq = logica.seq;
  respuestaBanco = C_NADA;
#else
  while (camara.available() && e.camara == C_NADA) {
    char c = camara.read();
    if (c == '\n') {
      linea[largo] = '\0';
      if (largo && linea[largo - 1] == '\r') linea[largo - 1] = '\0';
      e.camara = leerMensaje(linea, e.camaraSeq);
      largo = 0;
    } else if (largo < sizeof(linea) - 1) {
      linea[largo++] = c;
    }
  }
#endif
}

void enviar(Envio envio) {
#ifdef BANCO
  if (envio == ENV_EVT) respuestaBanco = C_ACK;
#else
  if (envio == ENV_EVT) {
    camara.print(F("EVT,")); camara.print(logica.seq); camara.print(',');
    camara.print(logica.cm); camara.print(F(",DETENIDO,")); camara.println(logica.bat_mV);
  } else if (envio == ENV_LOG) {
    camara.print(F("LOG,")); camara.print(logica.seq); camara.print(F(",FALLO,"));
    camara.print(nombreFallo(logica.fallo)); camara.print(','); camara.println(logica.bat_mV);
  }
#endif
}

// SEGURO: lento. AVANZANDO: fijo. FALLO: tantos destellos como el código, y pausa. Resto: rápido.
void actualizarLed(uint32_t ms) {
  bool encendido;
  if (logica.estado == SEGURO) {
    encendido = ms / 500 % 2;
  } else if (logica.estado == AVANZANDO) {
    encendido = true;
  } else if (logica.estado == FALLO) {
    uint8_t paso = ms / 200 % ((logica.fallo + 2) * 2);
    encendido = paso % 2 == 0 && paso < logica.fallo * 2;
  } else {
    encendido = ms / 100 % 2;
  }
  digitalWrite(LED, encendido);
}

void setup() {
  // Motores parados primero; los pull-down de ENA/ENB cubren el tramo hasta aquí (RF-10).
  aplicarMotores(M_PARADOS);
  uint8_t salidas[] = {ENA, ENB, IN1, IN2, IN3, IN4, TRIG, LED};
  for (uint8_t pin : salidas) pinMode(pin, OUTPUT);
  pinMode(ECHO, INPUT);
  pinMode(BOTON, INPUT_PULLUP);
  analogReference(INTERNAL);
  analogRead(BATERIA);  // la primera conversión tras cambiar de referencia no es fiable

  Serial.begin(115200);
  camara.begin(9600);
  Serial.print(F("BOOT,")); Serial.println(nombreCausa());
  wdt_enable(WDTO_500MS);
}

void loop() {
  wdt_reset();
  Entrada e = {};
  e.ms = millis();
  e.boton = botonPulsado(e.ms);
  leerCamara(e);

  // Parado no se mide: la llegada del ACK por SoftwareSerial falsearía el pulso.
  bool mide = logica.estado == SEGURO || logica.estado == AVANZANDO || logica.estado == EVASION;
  if (mide && e.ms - ultimaMedida >= CICLO_MS) {
    ultimaMedida = e.ms;
    medir(e);
    e.bat_mV = leerBateria();
  }

  Estado anterior = logica.estado;
  Salida s = paso(logica, e);

  if (s.motores != motoresActuales) {
    motoresActuales = s.motores;
    aplicarMotores(s.motores);
  }
  if (e.camara == C_READY && !bootEnviado) {
    bootEnviado = true;
    camara.print(F("BOOT,")); camara.println(nombreCausa());
  }
  enviar(s.envio);
  actualizarLed(e.ms);

  // Marca de tiempo por USB: es como se mide la latencia de RNF-01 sin osciloscopio.
  if (logica.estado != anterior) {
    Serial.print(millis() - e.ms); Serial.print(F(" ms tras leer | "));
    Serial.print(e.ms); Serial.print(F(" ms: ")); Serial.print(nombreEstado(logica.estado));
    Serial.print(F(" cm=")); Serial.print(e.cm);
    Serial.print(F(" fallo=")); Serial.println(nombreFallo(logica.fallo));
  }
}
