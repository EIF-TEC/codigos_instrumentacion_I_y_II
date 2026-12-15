// Practica 2 - Prueba de sensores (sin motor)
// 1) Verifica la polaridad de OUT del sensor ranurado FC-33.
// 2) Mide el CNY70 para elegir TH_CLARA y TH_OSCURA.

const int PIN_RANURA = 2;
const int PIN_CNY    = A0;

void setup() {
  Serial.begin(9600);
  pinMode(PIN_RANURA, INPUT);
  Serial.println("OUT_ranura\tCNY70");
}

void loop() {
  Serial.print(digitalRead(PIN_RANURA));
  Serial.print('\t');
  Serial.println(analogRead(PIN_CNY));
  delay(200);
}
