// Pruebas de la lógica en el PC (fase 7). Cada prueba cita el requisito que cubre.
#include <unity.h>
#include "logica.h"

static Logica l;
static uint32_t ahora;
static Salida s;

void setUp() {
  l = Logica{};
  ahora = 1000;
}
void tearDown() {}

static Entrada base() {
  Entrada e{};
  ahora += 60;
  e.ms = ahora;
  return e;
}

static void libre() { Entrada e = base(); e.lectura = L_SIN_ECO; e.bat_mV = 7200; s = paso(l, e); }
static void obstaculo(uint16_t cm) { Entrada e = base(); e.lectura = L_OK; e.cm = cm; s = paso(l, e); }
static void invalida() { Entrada e = base(); e.lectura = L_INVALIDA; s = paso(l, e); }
static void bateria(uint16_t mV) { Entrada e = base(); e.lectura = L_SIN_ECO; e.bat_mV = mV; s = paso(l, e); }
static void camara(Mensaje m, uint16_t seq) { Entrada e = base(); e.camara = m; e.camaraSeq = seq; s = paso(l, e); }
static void boton() { Entrada e = base(); e.boton = true; s = paso(l, e); }
static void esperar(uint32_t ms) { ahora += ms; Entrada e = base(); s = paso(l, e); }

static void arrancar() {
  camara(C_READY, 0);
  libre();
  boton();
  TEST_ASSERT_EQUAL(AVANZANDO, l.estado);
}

static void hastaEvidencia() {
  arrancar();
  obstaculo(20);
  esperar(REPOSO_MS);
  TEST_ASSERT_EQUAL(EVIDENCIA, l.estado);
}

static void hastaMedir() {
  hastaEvidencia();
  camara(C_ACK, l.seq);
  esperar(ATRAS_MS);
  esperar(GIRO_MS);
  TEST_ASSERT_EQUAL(E_MIDE, l.evasion);
}

// RF-01, RF-10: arranca parado y solo avanza con botón y autodiagnóstico completo.
void test_arranca_parado() {
  libre();
  TEST_ASSERT_EQUAL(SEGURO, l.estado);
  TEST_ASSERT_EQUAL(M_PARADOS, s.motores);
}
void test_boton_arranca() {
  arrancar();
  TEST_ASSERT_EQUAL(M_ADELANTE, s.motores);
}
void test_sin_boton_no_arranca() {
  camara(C_READY, 0);
  libre();
  TEST_ASSERT_EQUAL(SEGURO, l.estado);
}
void test_sin_camara_no_arranca() {  // RF-08
  libre();
  boton();
  TEST_ASSERT_EQUAL(SEGURO, l.estado);
}
void test_sin_sensor_no_arranca() {
  camara(C_READY, 0);
  libre();
  invalida();
  boton();
  TEST_ASSERT_EQUAL(SEGURO, l.estado);
}
void test_sin_lectura_de_sensor_no_arranca() {
  camara(C_READY, 0);
  Entrada e = base();
  e.bat_mV = 7200;
  paso(l, e);
  boton();
  TEST_ASSERT_EQUAL(SEGURO, l.estado);
}
void test_bateria_baja_no_arranca() {  // RF-09
  camara(C_READY, 0);
  bateria(6500);
  boton();
  TEST_ASSERT_EQUAL(SEGURO, l.estado);
}

// RF-03, RNF-01: la parada sale en el mismo ciclo que la lectura.
void test_para_bajo_el_umbral() {
  arrancar();
  obstaculo(PARADA_CM - 1);
  TEST_ASSERT_EQUAL(DETENIDO, l.estado);
  TEST_ASSERT_EQUAL(M_FRENO, s.motores);
}
void test_no_para_en_el_umbral() {
  arrancar();
  obstaculo(PARADA_CM);
  TEST_ASSERT_EQUAL(AVANZANDO, l.estado);
}
void test_sin_eco_es_via_libre() {  // RF-02
  arrancar();
  for (int i = 0; i < 10; i++) libre();
  TEST_ASSERT_EQUAL(AVANZANDO, l.estado);
}

// RF-04: foto tras 300 ms parado.
void test_evento_tras_reposo() {
  arrancar();
  obstaculo(20);
  esperar(REPOSO_MS - 100);
  TEST_ASSERT_EQUAL(DETENIDO, l.estado);
  esperar(100);
  TEST_ASSERT_EQUAL(EVIDENCIA, l.estado);
  TEST_ASSERT_EQUAL(ENV_EVT, s.envio);
  TEST_ASSERT_EQUAL(M_PARADOS, s.motores);
  TEST_ASSERT_EQUAL(20, l.cm);
  TEST_ASSERT_EQUAL(1, l.seq);
}

// RF-06: evasión tras la respuesta de la cámara.
void test_ack_inicia_evasion() {
  hastaEvidencia();
  camara(C_ACK, l.seq);
  TEST_ASSERT_EQUAL(EVASION, l.estado);
  TEST_ASSERT_EQUAL(M_ATRAS, s.motores);
}
void test_ack_de_otro_evento_se_ignora() {
  hastaEvidencia();
  camara(C_ACK, l.seq + 1);
  TEST_ASSERT_EQUAL(EVIDENCIA, l.estado);
}
void test_evasion_retrocede_y_gira() {
  hastaEvidencia();
  camara(C_ACK, l.seq);
  esperar(ATRAS_MS);
  TEST_ASSERT_EQUAL(M_GIRO, s.motores);
  esperar(GIRO_MS);
  TEST_ASSERT_EQUAL(M_PARADOS, s.motores);
}
void test_via_libre_reanuda() {
  hastaMedir();
  obstaculo(LIBRE_CM + 1);
  TEST_ASSERT_EQUAL(AVANZANDO, l.estado);
}
void test_sin_eco_reanuda() {
  hastaMedir();
  libre();
  TEST_ASSERT_EQUAL(AVANZANDO, l.estado);
}
void test_histeresis_no_reanuda_en_50() {
  hastaMedir();
  obstaculo(LIBRE_CM);
  TEST_ASSERT_EQUAL(EVASION, l.estado);
  TEST_ASSERT_EQUAL(M_GIRO, s.motores);
}
void test_atrapado_tras_4_giros() {
  hastaMedir();
  for (uint8_t giro = 1; giro < MAX_GIROS; giro++) {
    obstaculo(30);
    TEST_ASSERT_EQUAL(EVASION, l.estado);
    esperar(GIRO_MS);
  }
  obstaculo(30);
  TEST_ASSERT_EQUAL(FALLO, l.estado);
  TEST_ASSERT_EQUAL(F_ATRAPADO, l.fallo);
  TEST_ASSERT_EQUAL(ENV_LOG, s.envio);
}
void test_nueva_evasion_reinicia_giros() {
  hastaMedir();
  obstaculo(30);
  esperar(GIRO_MS);
  libre();
  obstaculo(20);
  esperar(REPOSO_MS);
  camara(C_ACK, l.seq);
  TEST_ASSERT_EQUAL(0, l.giros);
}

// RF-07
void test_tres_invalidas_en_marcha_fallan() {
  arrancar();
  invalida();
  invalida();
  TEST_ASSERT_EQUAL(AVANZANDO, l.estado);
  invalida();
  TEST_ASSERT_EQUAL(FALLO, l.estado);
  TEST_ASSERT_EQUAL(F_SENSOR, l.fallo);
  TEST_ASSERT_EQUAL(M_PARADOS, s.motores);
  TEST_ASSERT_EQUAL(ENV_LOG, s.envio);
}
void test_invalidas_no_consecutivas_no_fallan() {
  arrancar();
  invalida();
  invalida();
  libre();
  invalida();
  invalida();
  TEST_ASSERT_EQUAL(AVANZANDO, l.estado);
}
void test_invalidas_en_evasion_fallan() {
  hastaMedir();
  invalida();
  invalida();
  invalida();
  TEST_ASSERT_EQUAL(F_SENSOR, l.fallo);
  TEST_ASSERT_EQUAL(FALLO, l.estado);
}

// RF-08, D-11
void test_timeout_sigue_sin_foto() {
  hastaEvidencia();
  esperar(RESPUESTA_MS);
  TEST_ASSERT_EQUAL(EVASION, l.estado);
  TEST_ASSERT_EQUAL(1, l.fallosCamara);
}
void test_ack_tardio_se_ignora() {
  hastaEvidencia();
  uint16_t seq = l.seq;
  esperar(RESPUESTA_MS);
  camara(C_ACK, seq);
  TEST_ASSERT_EQUAL(1, l.fallosCamara);
}
static void eventoFallido() {
  obstaculo(20);
  esperar(REPOSO_MS);
  camara(C_ERR, l.seq);
}
void test_tres_fallos_de_camara() {
  arrancar();
  for (int i = 0; i < 2; i++) {
    eventoFallido();
    TEST_ASSERT_EQUAL(EVASION, l.estado);
    esperar(ATRAS_MS);
    esperar(GIRO_MS);
    libre();
  }
  eventoFallido();
  TEST_ASSERT_EQUAL(FALLO, l.estado);
  TEST_ASSERT_EQUAL(F_CAMARA, l.fallo);
  TEST_ASSERT_EQUAL(M_PARADOS, s.motores);
}
void test_ack_reinicia_fallos_de_camara() {
  arrancar();
  eventoFallido();
  esperar(ATRAS_MS);
  esperar(GIRO_MS);
  libre();
  obstaculo(20);
  esperar(REPOSO_MS);
  camara(C_ACK, l.seq);
  TEST_ASSERT_EQUAL(0, l.fallosCamara);
}

// RF-09
void test_bateria_baja_sostenida_falla() {
  arrancar();
  for (uint8_t i = 0; i < BAT_BAJA_LECTURAS - 1; i++) bateria(6500);
  TEST_ASSERT_EQUAL(AVANZANDO, l.estado);
  bateria(6500);
  TEST_ASSERT_EQUAL(FALLO, l.estado);
  TEST_ASSERT_EQUAL(F_BATERIA, l.fallo);
}
void test_caida_momentanea_no_falla() {
  arrancar();
  for (int i = 0; i < 3; i++) {
    for (uint8_t j = 0; j < BAT_BAJA_LECTURAS - 1; j++) bateria(6000);
    bateria(7000);
  }
  TEST_ASSERT_EQUAL(AVANZANDO, l.estado);
}

// Salida de FALLO: solo con el botón, y sin arrancar el motor.
void test_fallo_no_sale_solo() {
  arrancar();
  for (int i = 0; i < 3; i++) invalida();
  for (int i = 0; i < 5; i++) libre();
  TEST_ASSERT_EQUAL(FALLO, l.estado);
  TEST_ASSERT_EQUAL(M_PARADOS, s.motores);
}
void test_boton_rearma_a_seguro() {
  arrancar();
  for (int i = 0; i < 3; i++) invalida();
  boton();
  TEST_ASSERT_EQUAL(SEGURO, l.estado);
  TEST_ASSERT_EQUAL(M_PARADOS, s.motores);
  TEST_ASSERT_EQUAL(F_NINGUNO, l.fallo);
}

// El contador de ms da la vuelta a los ~49 días.
void test_reposo_con_desborde_de_millis() {
  ahora = 0xFFFFFF00;
  arrancar();
  obstaculo(20);
  esperar(REPOSO_MS);
  TEST_ASSERT_EQUAL(EVIDENCIA, l.estado);
}

// Protocolo (fase-3, sección 3)
void test_mensajes_validos() {
  uint16_t seq = 0;
  TEST_ASSERT_EQUAL(C_READY, leerMensaje("READY,1", seq));
  TEST_ASSERT_EQUAL(C_READY, leerMensaje("READY,0", seq));
  TEST_ASSERT_EQUAL(C_ACK, leerMensaje("ACK,7,/img/2026.jpg", seq));
  TEST_ASSERT_EQUAL(7, seq);
  TEST_ASSERT_EQUAL(C_ERR, leerMensaje("ERR,65535,SD", seq));
  TEST_ASSERT_EQUAL(65535, seq);
}
void test_mensajes_mal_formados() {
  uint16_t seq = 0;
  const char *malas[] = {"", "ACK", "ACK,", "ACK,7", "ACK,7,", "ACK,x,a", "ACK,65536,a", "READY", "READY,", "READY,2",
                         "READY,1x", "ERR,,SD", "ets Jun  8 2016", "ack,1,a"};
  for (const char *m : malas) TEST_ASSERT_EQUAL_MESSAGE(C_NADA, leerMensaje(m, seq), m);
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_arranca_parado);
  RUN_TEST(test_boton_arranca);
  RUN_TEST(test_sin_boton_no_arranca);
  RUN_TEST(test_sin_camara_no_arranca);
  RUN_TEST(test_sin_sensor_no_arranca);
  RUN_TEST(test_sin_lectura_de_sensor_no_arranca);
  RUN_TEST(test_bateria_baja_no_arranca);
  RUN_TEST(test_para_bajo_el_umbral);
  RUN_TEST(test_no_para_en_el_umbral);
  RUN_TEST(test_sin_eco_es_via_libre);
  RUN_TEST(test_evento_tras_reposo);
  RUN_TEST(test_ack_inicia_evasion);
  RUN_TEST(test_ack_de_otro_evento_se_ignora);
  RUN_TEST(test_evasion_retrocede_y_gira);
  RUN_TEST(test_via_libre_reanuda);
  RUN_TEST(test_sin_eco_reanuda);
  RUN_TEST(test_histeresis_no_reanuda_en_50);
  RUN_TEST(test_atrapado_tras_4_giros);
  RUN_TEST(test_nueva_evasion_reinicia_giros);
  RUN_TEST(test_tres_invalidas_en_marcha_fallan);
  RUN_TEST(test_invalidas_no_consecutivas_no_fallan);
  RUN_TEST(test_invalidas_en_evasion_fallan);
  RUN_TEST(test_timeout_sigue_sin_foto);
  RUN_TEST(test_ack_tardio_se_ignora);
  RUN_TEST(test_tres_fallos_de_camara);
  RUN_TEST(test_ack_reinicia_fallos_de_camara);
  RUN_TEST(test_bateria_baja_sostenida_falla);
  RUN_TEST(test_caida_momentanea_no_falla);
  RUN_TEST(test_fallo_no_sale_solo);
  RUN_TEST(test_boton_rearma_a_seguro);
  RUN_TEST(test_reposo_con_desborde_de_millis);
  RUN_TEST(test_mensajes_validos);
  RUN_TEST(test_mensajes_mal_formados);
  return UNITY_END();
}
