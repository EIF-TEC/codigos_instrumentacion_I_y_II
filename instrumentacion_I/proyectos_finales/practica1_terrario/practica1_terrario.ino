// Practica 1 - Terrario
// FC-28 (A0), GUVA-S12SD (A1), BME280 (I2C 0x76 o 0x77)
// Placa: Arduino UNO R4 Minima (5 V, ADC de 10 bits por defecto)
// Salida en columnas separadas por tabulador: se puede copiar a una hoja de calculo.

#include <Wire.h>
#include <Adafruit_Sensor.h>
#include <Adafruit_BME280.h>

Adafruit_BME280 bme;

const int fc28Pin = A0;
const int uvPin   = A1;

// false: medicion continua (el sensor trabaja todo el tiempo)
// true : una sola medicion por lectura (reduce el autocalentamiento)
const bool MODO_FORZADO = false;
const unsigned long PERIODO_MS = 2000;

// Calibracion del FC-28: lectura al aire (0 %) y sumergido en agua (100 %)
const int FC28_SECO   = 550;
const int FC28_MOJADO = 10;

unsigned long t0;

void setup() {
  Serial.begin(9600);
  if (!(bme.begin(0x76) || bme.begin(0x77))) {
    Serial.println("BME280 no encontrado: revise cableado y direccion I2C.");
    Serial.println("(Un modulo marcado BME280 que en realidad es BMP280 tambien falla aqui.)");
    while (1);
  }
  if (MODO_FORZADO) {
    bme.setSampling(Adafruit_BME280::MODE_FORCED,
                    Adafruit_BME280::SAMPLING_X1,   // temperatura
                    Adafruit_BME280::SAMPLING_X1,   // presion
                    Adafruit_BME280::SAMPLING_X1,   // humedad
                    Adafruit_BME280::FILTER_OFF);
  }
  Serial.println("t_s\tSuelo_%\tFC28_raw\tTemp_C\tHum_%\tPres_hPa\tUV_V\tUV_idx");
  t0 = millis();
}

void loop() {
  if (MODO_FORZADO) bme.takeForcedMeasurement();

  // Humedad de sustrato (FC-28)
  int raw = analogRead(fc28Pin);
  int pct = constrain(map(raw, FC28_SECO, FC28_MOJADO, 0, 100), 0, 100);

  // UV (GUVA-S12SD): promedio de 16 lecturas; indice UV aprox. = V / 0.1 V
  long suma = 0;
  for (int i = 0; i < 16; i++) suma += analogRead(uvPin);
  float uvV   = (suma / 16.0) * 5.0 / 1023.0;
  float uvIdx = uvV / 0.1;

  Serial.print((millis() - t0) / 1000); Serial.print('\t');
  Serial.print(pct);                    Serial.print('\t');
  Serial.print(raw);                    Serial.print('\t');
  Serial.print(bme.readTemperature(), 2);        Serial.print('\t');
  Serial.print(bme.readHumidity(), 1);           Serial.print('\t');
  Serial.print(bme.readPressure() / 100.0, 1);   Serial.print('\t');
  Serial.print(uvV, 3);                 Serial.print('\t');
  Serial.println(uvIdx, 1);

  delay(PERIODO_MS);
}
