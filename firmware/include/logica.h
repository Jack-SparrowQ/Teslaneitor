// Lógica de decisión del Uno (fase-3, sección 5). Sin dependencias de Arduino: se prueba en el PC (fase 7).
#pragma once
#include <stdint.h>

enum Estado : uint8_t { SEGURO, AVANZANDO, DETENIDO, EVIDENCIA, EVASION, FALLO };
enum Motores : uint8_t { M_PARADOS, M_ADELANTE, M_FRENO, M_ATRAS, M_GIRO };
enum Lectura : uint8_t { L_NINGUNA, L_OK, L_SIN_ECO, L_INVALIDA };  // SIN_ECO = vía libre; INVALIDA = ECHO no subió
enum Mensaje : uint8_t { C_NADA, C_READY, C_ACK, C_ERR };
enum Envio : uint8_t { ENV_NADA, ENV_EVT, ENV_LOG };
enum CodigoFallo : uint8_t { F_NINGUNO, F_SENSOR, F_BATERIA, F_CAMARA, F_ATRAPADO };
enum FaseEvasion : uint8_t { E_ATRAS, E_GIRO, E_MIDE };

// D-12
const uint16_t PARADA_CM = 25;
const uint16_t LIBRE_CM = 50;
const uint16_t BAT_BAJA_MV = 6600;
const uint8_t BAT_BAJA_LECTURAS = 10;  // ~0,6 s: ignora las caídas al arrancar los motores [SUPUESTO, T4]

const uint8_t MAX_INVALIDAS = 3;
const uint8_t MAX_FALLOS_CAMARA = 3;  // D-11
const uint8_t MAX_GIROS = 4;
const uint32_t REPOSO_MS = 300;      // parado antes de la foto, para que salga nítida
const uint32_t RESPUESTA_MS = 1500;
const uint32_t ATRAS_MS = 350;       // ~10 cm a 0,3 m/s [SUPUESTO, T2]
const uint32_t GIRO_MS = 400;        // ~90° [SUPUESTO, T2]

struct Entrada {
  uint32_t ms;
  Lectura lectura;  // L_NINGUNA si en este ciclo no se midió
  uint16_t cm;
  uint16_t bat_mV;  // 0 si en este ciclo no se midió
  bool boton;       // flanco de pulsación
  Mensaje camara;
  uint16_t camaraSeq;
};

struct Salida {
  Motores motores;
  Envio envio;  // datos del mensaje en Logica: seq, cm, bat_mV, fallo
};

struct Logica {
  Estado estado;
  FaseEvasion evasion;
  CodigoFallo fallo;
  uint32_t desde;  // ms de entrada en el estado o fase actual
  uint16_t seq, cm, bat_mV;
  uint8_t invalidas, batBajas, fallosCamara, giros;
  bool camaraLista, sensorOk;
};

Salida paso(Logica &l, const Entrada &e);

// Interpreta una línea de la cámara. Devuelve C_NADA si está mal formada (fase-3, sección 3).
Mensaje leerMensaje(const char *linea, uint16_t &seq);
