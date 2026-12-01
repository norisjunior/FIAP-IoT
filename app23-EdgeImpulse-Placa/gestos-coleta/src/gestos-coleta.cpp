/* gestos-coleta — o MPU manda acelerômetro e giroscópio pela USB, 100 vezes por segundo, para o Edge Impulse */

#include <Arduino.h>
#include "FastIMU.h"
#include <Wire.h>

/* ---- Pinos ---- */
#define SDA_PIN 22
#define SCL_PIN 23

/* ---- Sensor (MPU6500 ou MPU6050) ---- */
MPU6500 mpu;
calData calib = { 0 };

/* ---- Amostragem: 100 Hz ---- */
const int AMOSTRA_MS = 10;
uint32_t tempoAnterior = 0;

/* ============================== SETUP ============================== */
void setup() {
  Serial.begin(115200);

  Wire.begin(SDA_PIN, SCL_PIN);
  if (mpu.init(calib, 0x68) != 0) {
    Serial.println("Erro: MPU não encontrado");
    while (1);
  }

  Serial.println("Deixe a placa parada, com o chip para cima, durante a calibracao...");
  delay(2000);
  mpu.calibrateAccelGyro(&calib);
  mpu.init(calib, 0x68);
  mpu.setAccelRange(8);

  Serial.println("MPU iniciado. Feche o monitor e abra o edge-impulse-data-forwarder.");
  tempoAnterior = millis();
}

/* ============================== LOOP =============================== */
void loop() {
  if (millis() - tempoAnterior >= AMOSTRA_MS) {
    tempoAnterior += AMOSTRA_MS;
    if (millis() - tempoAnterior >= AMOSTRA_MS) tempoAnterior = millis();

    AccelData accel;
    GyroData gyro;
    mpu.update();
    mpu.getAccel(&accel);
    mpu.getGyro(&gyro);

    // ---- ax, ay, az (g), gx, gy, gz (°/s): uma linha por leitura ----
    Serial.printf("%.4f,%.4f,%.4f,%.2f,%.2f,%.2f\r\n",
                  accel.accelX, accel.accelY, accel.accelZ,
                  gyro.gyroX, gyro.gyroY, gyro.gyroZ);
  }
}
