// Practica 6 - Calidad de agua: conductividad y TDS con compensacion de temperatura
// TDS Gravity (DFRobot) en A1; BME280 (I2C) como referencia de temperatura.
// Placa: Arduino UNO R4 Minima (5 V, ADC de 10 bits por defecto).
// No usa la libreria GravityTDS: la ecuacion se ve completa en el codigo.

#include <Wire.h>
#include <Adafruit_BME280.h>

const int   TDS_PIN     = A1;
const float VREF        = 5.0;     // referencia del ADC (V)
const int   N_MUESTRAS  = 30;      // muestras por medicion (se usa la mediana)

// Calibracion: con la sonda en solucion patron de 1413 uS/cm (= 706.5 ppm),
// K_CAL = 706.5 / (TDS_ppm leido con K_CAL = 1.0)
float K_CAL = 1.0;
const float FACTOR_TDS    = 0.5;   // TDS (ppm) = conductividad (uS/cm) x 0.5
const float COEF_TEMP     = 0.02;  // compensacion: 2 % por grado C
const float TH_ALERTA_PPM = 600;   // umbral de alerta (LED de la placa)

Adafruit_BME280 bme;
float tempC = 25.0;                // si no hay BME280, se asume 25 C
bool hayBME = false;

// Mediana de un arreglo (ordenamiento por insercion)
int mediana(int *a, int n) {
  for (int i = 1; i < n; i++) {
    int x = a[i], j = i - 1;
    while (j >= 0 && a[j] > x) { a[j + 1] = a[j]; j--; }
    a[j + 1] = x;
  }
  return a[n / 2];
}

// Ecuacion polinomica del sensor Gravity TDS (voltaje compensado -> ppm)
float voltajeAPpm(float v) {
  return (133.42 * v * v * v - 255.86 * v * v + 857.39 * v) * FACTOR_TDS * K_CAL;
}

void setup() {
  Serial.begin(9600);
  pinMode(LED_BUILTIN, OUTPUT);
  hayBME = bme.begin(0x76) || bme.begin(0x77);
  if (!hayBME) {
    Serial.println("BME280 no encontrado: se usa temperatura fija de 25 C.");
  }
  Serial.println("T_C\tV\tEC_uS\tTDS_ppm\tTDS_sin_comp_ppm");
}

void loop() {
  if (hayBME) tempC = bme.readTemperature();

  int buf[N_MUESTRAS];
  for (int i = 0; i < N_MUESTRAS; i++) { buf[i] = analogRead(TDS_PIN); delay(10); }
  float v = mediana(buf, N_MUESTRAS) * VREF / 1023.0;

  float vComp  = v / (1.0 + COEF_TEMP * (tempC - 25.0));  // compensa a 25 C
  float tds    = voltajeAPpm(vComp);
  float tdsSin = voltajeAPpm(v);                          // sin compensar, para comparar
  float ec     = tds / FACTOR_TDS;                        // conductividad en uS/cm

  Serial.print(tempC, 1);  Serial.print('\t');
  Serial.print(v, 3);      Serial.print('\t');
  Serial.print(ec, 0);     Serial.print('\t');
  Serial.print(tds, 0);    Serial.print('\t');
  Serial.println(tdsSin, 0);

  digitalWrite(LED_BUILTIN, tds > TH_ALERTA_PPM);   // alerta si supera el umbral
  delay(1000);
}
