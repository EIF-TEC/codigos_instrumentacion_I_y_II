// Practica 3 - Campo magnetico con bobina PCB
#include <Wire.h>
#include <QMC5883LCompass.h>

QMC5883LCompass compass;
const int acsPin = A1;   // ACS712-05B: 185 mV/A
const int ledPin = 7;    // LED verde con 470 ohm a GND (~6 mA)
const float I_LED = 0.10;  // A: por encima de este valor se enciende el LED

void setup() {
  Serial.begin(9600);
  pinMode(ledPin, OUTPUT);
  compass.init();
  // Si ya calibraste, descomentar:
  // compass.setCalibrationOffsets(ox, oy, oz);
  // compass.setCalibrationScales(sx, sy, sz);
  Serial.println("I(A)\tB(raw)\tX\tY\tZ");
}

void loop() {
  compass.read();
  int x = compass.getX();
  int y = compass.getY();
  int z = compass.getZ();
  float mag = sqrt(float(x)*x + float(y)*y + float(z)*z);

  float V = (analogRead(acsPin) / 1023.0) * 5.0;
  float I = (V - 2.5) / 0.185;
  digitalWrite(ledPin, fabs(I) > I_LED ? HIGH : LOW);  // bobina energizada

  Serial.print(I,3);   Serial.print('\t');
  Serial.print(mag,1); Serial.print('\t');
  Serial.print(x);     Serial.print('\t');
  Serial.print(y);     Serial.print('\t');
  Serial.println(z);
  delay(500);
}
