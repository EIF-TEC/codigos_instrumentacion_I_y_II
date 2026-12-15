// Practica 4 - Podometro con MPU6050
#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>
#include <Wire.h>
#include <math.h>

Adafruit_MPU6050 mpu;
int   stepCount  = 0;
float prevMag    = 0;
bool  stepActive = false;
const float THRESH = 1.2;   // Aumentar para correr (1.5-1.8)

void setup() {
  Serial.begin(9600);
  if (!mpu.begin()) {
    Serial.println("MPU6050 no encontrado");
    while (1);
  }
  mpu.setAccelerometerRange(MPU6050_RANGE_2_G);
  mpu.setGyroRange(MPU6050_RANGE_500_DEG);
  mpu.setFilterBandwidth(MPU6050_BAND_21_HZ);
  Serial.println("Practica 4 - Podometro listo");
}

void loop() {
  sensors_event_t a, g, temp;
  mpu.getEvent(&a, &g, &temp);

  float mag   = sqrt(a.acceleration.x * a.acceleration.x +
                     a.acceleration.y * a.acceleration.y +
                     a.acceleration.z * a.acceleration.z);
  float delta = abs(mag - prevMag);

  if (delta > THRESH && !stepActive) {
    stepCount++;
    stepActive = true;
    Serial.print("Pasos: "); Serial.println(stepCount);
  } else if (delta < THRESH * 0.5) {
    stepActive = false;   // Histeresis: evita doble conteo
  }
  prevMag = mag;
  delay(50);
}
