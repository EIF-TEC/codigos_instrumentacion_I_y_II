// Practica 5 - Hidrofono con piezo + MAX4466

const int micPin    = A0;
const int LED_AZ    = 6;
const int LED_RJ    = 7;
const int NIV_NORM  = 400;   // Umbral silencio/moderado
const int NIV_ALTO  = 700;   // Umbral moderado/alto
const unsigned long WINDOW = 50;   // Ventana de medicion (ms)

void setup() {
  Serial.begin(9600);
  pinMode(LED_AZ, OUTPUT);
  pinMode(LED_RJ, OUTPUT);
  Serial.println("Practica 5 - Hidrofono");
  Serial.println("PicoAPico,Clasificacion");
}

void loop() {
  unsigned long t0 = millis();
  int sMax = 0, sMin = 1024;

  while (millis() - t0 < WINDOW) {
    int s = analogRead(micPin);
    if (s > sMax) sMax = s;
    if (s < sMin) sMin = s;
  }
  int pp = sMax - sMin;
  Serial.print(pp); Serial.print(",");

  if (pp < NIV_NORM) {
    Serial.println("Silencioso");
    digitalWrite(LED_AZ, HIGH); digitalWrite(LED_RJ, LOW);
  } else if (pp < NIV_ALTO) {
    Serial.println("Moderado");
    digitalWrite(LED_AZ, HIGH); digitalWrite(LED_RJ, HIGH);
  } else {
    Serial.println("ALTO-ALERTA");
    digitalWrite(LED_AZ, LOW);  digitalWrite(LED_RJ, HIGH);
  }
}
