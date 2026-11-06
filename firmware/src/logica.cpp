#include "logica.h"
#include <string.h>

static void entrar(Logica &l, Estado estado, uint32_t ms) {
  l.estado = estado;
  l.desde = ms;
}

static Envio fallar(Logica &l, CodigoFallo codigo, uint32_t ms) {
  l.fallo = codigo;
  l.seq++;
  entrar(l, FALLO, ms);
  return ENV_LOG;
}

static void fase(Logica &l, FaseEvasion f, uint32_t ms) {
  l.evasion = f;
  l.desde = ms;
}

static void respuestaCamara(Logica &l, bool correcta, uint32_t ms) {
  l.fallosCamara = correcta ? 0 : l.fallosCamara + 1;
  l.giros = 0;
  entrar(l, EVASION, ms);
  fase(l, E_ATRAS, ms);
}

static Envio evasion(Logica &l, const Entrada &e) {
  switch (l.evasion) {
    case E_ATRAS:
      if (e.ms - l.desde >= ATRAS_MS) {
        l.giros++;
        fase(l, E_GIRO, e.ms);
      }
      break;
    case E_GIRO:
      if (e.ms - l.desde >= GIRO_MS) fase(l, E_MIDE, e.ms);
      break;
    case E_MIDE:
      if (e.lectura == L_SIN_ECO || (e.lectura == L_OK && e.cm > LIBRE_CM)) {
        entrar(l, AVANZANDO, e.ms);
      } else if (e.lectura == L_OK) {
        if (l.giros >= MAX_GIROS) return fallar(l, F_ATRAPADO, e.ms);
        l.giros++;
        fase(l, E_GIRO, e.ms);
      }
      break;
  }
  return ENV_NADA;
}

static Envio transicion(Logica &l, const Entrada &e) {
  bool enMarcha = l.estado == AVANZANDO || l.estado == EVASION;
  if (enMarcha && l.invalidas >= MAX_INVALIDAS) return fallar(l, F_SENSOR, e.ms);
  if (enMarcha && l.batBajas >= BAT_BAJA_LECTURAS) return fallar(l, F_BATERIA, e.ms);

  switch (l.estado) {
    case SEGURO:
      if (e.boton && l.camaraLista && l.sensorOk && l.bat_mV >= BAT_BAJA_MV) entrar(l, AVANZANDO, e.ms);
      break;
    case AVANZANDO:
      // Primera lectura válida, sin promediar: un falso positivo solo causa una parada de más.
      if (e.lectura == L_OK && e.cm < PARADA_CM) {
        l.cm = e.cm;
        entrar(l, DETENIDO, e.ms);
      }
      break;
    case DETENIDO:
      if (e.ms - l.desde >= REPOSO_MS) {
        l.seq++;
        entrar(l, EVIDENCIA, e.ms);
        return ENV_EVT;
      }
      break;
    case EVIDENCIA: {
      bool respondio = (e.camara == C_ACK || e.camara == C_ERR) && e.camaraSeq == l.seq;
      if (respondio) respuestaCamara(l, e.camara == C_ACK, e.ms);
      else if (e.ms - l.desde >= RESPUESTA_MS) respuestaCamara(l, false, e.ms);
      if (l.fallosCamara >= MAX_FALLOS_CAMARA) return fallar(l, F_CAMARA, e.ms);
      break;
    }
    case EVASION:
      return evasion(l, e);
    case FALLO:
      if (e.boton) {
        l.fallo = F_NINGUNO;
        l.fallosCamara = 0;
        entrar(l, SEGURO, e.ms);
      }
      break;
  }
  return ENV_NADA;
}

static Motores motores(const Logica &l) {
  switch (l.estado) {
    case AVANZANDO: return M_ADELANTE;
    case DETENIDO: return M_FRENO;
    case EVASION:
      if (l.evasion == E_ATRAS) return M_ATRAS;
      return l.evasion == E_GIRO ? M_GIRO : M_PARADOS;
    default: return M_PARADOS;
  }
}

Salida paso(Logica &l, const Entrada &e) {
  if (e.lectura == L_INVALIDA) {
    if (l.invalidas < MAX_INVALIDAS) l.invalidas++;
  } else if (e.lectura != L_NINGUNA) {
    l.invalidas = 0;
  }
  if (e.lectura != L_NINGUNA) l.sensorOk = e.lectura != L_INVALIDA;
  if (e.bat_mV) {
    l.bat_mV = e.bat_mV;
    if (e.bat_mV >= BAT_BAJA_MV) l.batBajas = 0;
    else if (l.batBajas < BAT_BAJA_LECTURAS) l.batBajas++;
  }
  if (e.camara == C_READY) l.camaraLista = true;

  Envio envio = transicion(l, e);
  return {motores(l), envio};  // en el mismo ciclo: la parada no espera a la vuelta siguiente (RNF-01)
}

// Lee un número sin signo de hasta 65535. Devuelve el puntero tras los dígitos, o nullptr si no es válido.
static const char *leerNumero(const char *p, uint16_t &valor) {
  if (*p < '0' || *p > '9') return nullptr;
  uint32_t n = 0;
  for (; *p >= '0' && *p <= '9'; p++) {
    n = n * 10 + (*p - '0');
    if (n > 65535) return nullptr;
  }
  valor = n;
  return p;
}

Mensaje leerMensaje(const char *linea, uint16_t &seq) {
  uint16_t ntp;
  if (strncmp(linea, "READY,", 6) == 0) {
    const char *fin = leerNumero(linea + 6, ntp);
    return fin && *fin == '\0' && ntp <= 1 ? C_READY : C_NADA;
  }
  Mensaje tipo = strncmp(linea, "ACK,", 4) == 0 ? C_ACK : strncmp(linea, "ERR,", 4) == 0 ? C_ERR : C_NADA;
  if (tipo == C_NADA) return C_NADA;
  const char *fin = leerNumero(linea + 4, seq);
  return fin && fin[0] == ',' && fin[1] != '\0' ? tipo : C_NADA;
}
