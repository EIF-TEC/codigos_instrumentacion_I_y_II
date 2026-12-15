// Practica 2 - Porton optico
// CNY70 (reflectivo)  -> lector de ordenes: hoja CLARA abre, hoja OSCURA cierra
// Sensor ranurado FC-33 (LM393) -> fin de carrera de CIERRE (referencia de posicion)
// Apertura controlada por TIEMPO con estimacion de posicion.
// Ordenes por Serial (9600): a = abrir, c = cerrar, s = detener, r = reiniciar
// Placa: Arduino UNO R4 Minima (5 V). Driver tipo L298N / L9110.

// ---------- Pines ----------
const int PIN_CNY    = A0;  // CNY70: fototransistor + pull-down 10 k
const int PIN_RANURA = 2;   // OUT del sensor ranurado
const int PIN_ENA    = 5;   // PWM (velocidad) del driver
const int PIN_IN1    = 7;   // direccion
const int PIN_IN2    = 8;   // direccion

// ---------- Parametros a calibrar (ver Procedimiento) ----------
const bool BLOQUEADO_ES_HIGH = true;   // polaridad de OUT con la ranura bloqueada
const int  VELOCIDAD         = 180;    // PWM 0-255
const unsigned long T_ABRIR_MS = 4000; // tiempo medido de cerrado a abierto
const unsigned long T_MAX_MS   = T_ABRIR_MS * 3UL / 2UL; // limite de seguridad
const int  TH_CLARA  = 600;            // lectura > TH_CLARA  -> hoja clara
const int  TH_OSCURA = 400;            // lectura < TH_OSCURA -> hoja oscura
const unsigned long T_DEBOUNCE_MS = 50;

// ---------- Estados del porton ----------
enum Estado { BUSCANDO_CERRADO, CERRADO, ABRIENDO, ABIERTO,
              CERRANDO, DETENIDO, FALLA };
const char* NOMBRE[] = { "BUSCANDO_CERRADO", "CERRADO", "ABRIENDO", "ABIERTO",
                         "CERRANDO", "DETENIDO", "FALLA" };

Estado estado = BUSCANDO_CERRADO;
Estado estadoPrev = FALLA;
unsigned long posMs = 0;          // posicion estimada: 0 = cerrado, T_ABRIR_MS = abierto
unsigned long tInicioMov = 0;     // inicio del movimiento actual
unsigned long tUltimo = 0;        // para calcular dt
unsigned long tTelemetria = 0;
int hojaPrev = 0;                 // 0 = desconocida, 1 = clara, 2 = oscura

// ---------- Motor (solo estas 3 funciones dependen del actuador) ----------
void motorAbrir()  { digitalWrite(PIN_IN1, HIGH); digitalWrite(PIN_IN2, LOW);  analogWrite(PIN_ENA, VELOCIDAD); }
void motorCerrar() { digitalWrite(PIN_IN1, LOW);  digitalWrite(PIN_IN2, HIGH); analogWrite(PIN_ENA, VELOCIDAD); }
void motorParar()  { digitalWrite(PIN_IN1, LOW);  digitalWrite(PIN_IN2, LOW);  analogWrite(PIN_ENA, 0); }

// ---------- Sensor ranurado con antirrebote ----------
bool ranuraBloqueada() {
  static bool estable = false, ultima = false;
  static unsigned long tCambio = 0;
  bool lectura = (digitalRead(PIN_RANURA) == (BLOQUEADO_ES_HIGH ? HIGH : LOW));
  if (lectura != ultima) { ultima = lectura; tCambio = millis(); }
  if (millis() - tCambio >= T_DEBOUNCE_MS) estable = lectura;
  return estable;
}

// ---------- CNY70: promedio y clasificacion con histeresis ----------
int leerCNY() {
  long suma = 0;
  for (int i = 0; i < 8; i++) suma += analogRead(PIN_CNY);
  return suma / 8;
}

int clasificarHoja(int v) {
  static int hoja = 0;
  if (v > TH_CLARA)       hoja = 1;
  else if (v < TH_OSCURA) hoja = 2;   // entre ambos umbrales: conserva el valor anterior
  return hoja;
}

// ---------- Ordenes ----------
void iniciarMovimiento(bool abrir) {
  tInicioMov = millis();
  tUltimo = tInicioMov;
  if (abrir) { motorAbrir();  estado = ABRIENDO; }
  else       { motorCerrar(); estado = CERRANDO; }
}

void ordenAbrir() {
  if (estado == FALLA || estado == BUSCANDO_CERRADO) return;
  if (posMs >= T_ABRIR_MS) { estado = ABIERTO; return; }
  iniciarMovimiento(true);
}

void ordenCerrar() {
  if (estado == FALLA || estado == BUSCANDO_CERRADO) return;
  if (ranuraBloqueada()) { estado = CERRADO; return; }
  iniciarMovimiento(false);
}

void ordenParar() {
  if (estado == ABRIENDO || estado == CERRANDO || estado == BUSCANDO_CERRADO) {
    motorParar();
    estado = DETENIDO;
  }
}

void falla(const char* motivo) {
  motorParar();
  estado = FALLA;
  Serial.print("FALLA: "); Serial.println(motivo);
}

void reiniciar() {
  motorParar();
  posMs = 0;
  iniciarMovimiento(false);
  estado = BUSCANDO_CERRADO;
}

// ---------- LED de la placa: indica el estado ----------
void actualizarLed() {
  unsigned long t = millis();
  if (estado == FALLA)                       digitalWrite(LED_BUILTIN, (t / 60) % 2);
  else if (estado == ABRIENDO || estado == CERRANDO || estado == BUSCANDO_CERRADO)
                                             digitalWrite(LED_BUILTIN, (t / 200) % 2);
  else                                       digitalWrite(LED_BUILTIN, estado == ABIERTO);
}

void setup() {
  Serial.begin(9600);
  pinMode(PIN_RANURA, INPUT);
  pinMode(PIN_ENA, OUTPUT); pinMode(PIN_IN1, OUTPUT); pinMode(PIN_IN2, OUTPUT);
  pinMode(LED_BUILTIN, OUTPUT);
  motorParar();

  // Inicializa el antirrebote antes de mover nada
  ranuraBloqueada(); delay(T_DEBOUNCE_MS + 10); ranuraBloqueada();
  hojaPrev = clasificarHoja(leerCNY());   // la hoja presente al arrancar NO da orden

  Serial.println("Practica 2 - Porton optico");
  Serial.println("ms\tCNY70\tRanura\tPos_ms\tEstado");
  reiniciar();                            // busca la posicion CERRADO
}

void loop() {
  // 1) Ordenes por Serial
  if (Serial.available()) {
    char c = Serial.read();
    if (c == 'a') ordenAbrir();
    else if (c == 'c') ordenCerrar();
    else if (c == 's') ordenParar();
    else if (c == 'r') reiniciar();
  }

  // 2) Orden por el CNY70: solo cuando cambia la clase de hoja
  int cny = leerCNY();
  int hoja = clasificarHoja(cny);
  if (hoja != hojaPrev) {
    if (hoja == 1) ordenAbrir();
    else if (hoja == 2) ordenCerrar();
    hojaPrev = hoja;
  }

  // 3) Maquina de estados (dt se mide DESPUES de las ordenes, que reinician el cronometro)
  unsigned long ahora = millis();
  unsigned long dt = ahora - tUltimo;
  tUltimo = ahora;
  bool bloqueado = ranuraBloqueada();

  switch (estado) {
    case BUSCANDO_CERRADO:
      if (bloqueado) { motorParar(); posMs = 0; estado = CERRADO; }
      else if (ahora - tInicioMov > T_MAX_MS) falla("no se encontro la posicion cerrada");
      break;
    case ABRIENDO:
      posMs += dt;
      if (posMs >= T_ABRIR_MS) { motorParar(); posMs = T_ABRIR_MS; estado = ABIERTO; }
      break;
    case CERRANDO:
      posMs = (posMs > dt) ? posMs - dt : 0;
      if (bloqueado) { motorParar(); posMs = 0; estado = CERRADO; }   // re-referencia
      else if (ahora - tInicioMov > T_MAX_MS) falla("tiempo maximo de cierre excedido");
      break;
    default:
      break;   // CERRADO, ABIERTO, DETENIDO, FALLA: motor parado
  }

  // 4) Indicadores y telemetria (cada 250 ms o al cambiar de estado)
  actualizarLed();
  if (estado != estadoPrev || ahora - tTelemetria >= 250) {
    Serial.print(ahora);        Serial.print('\t');
    Serial.print(cny);          Serial.print('\t');
    Serial.print(bloqueado);    Serial.print('\t');
    Serial.print(posMs);        Serial.print('\t');
    Serial.println(NOMBRE[estado]);
    tTelemetria = ahora;
    estadoPrev = estado;
  }
}
