/* gestos-placa — o impulse do Edge Impulse reconhece o gesto na placa e acende o LED */

#include <Arduino.h>
#include "FastIMU.h"
#include <Wire.h>
#include <MovimentoGestos_inferencing.h>   // a SUA biblioteca

/* ---- Pinos ---- */
#define SDA_PIN      22
#define SCL_PIN      23
#define LED_AZUL      4   // idle
#define LED_AMARELO  21   // cima-baixo
#define LED_VERMELHO 18   // direita-esquerda

/* ---- Sensor (MPU6500 ou MPU6050) ---- */
MPU6500 mpu;
calData calib = { 0 };

/* ---- Janela: 1 s a 100 Hz, 6 eixos ---- */
const int AMOSTRA_MS = 10;
const int LEITURAS   = 100;
const int EIXOS      = 6;
const int PASSO      = 20;   // classifica a cada 200 ms

float janela[LEITURAS * EIXOS];   // ax, ay, az, gx, gy, gz, ax, ...
int contador = 0;
uint32_t tempoAnterior = 0;

ei_classifier_smooth_t smooth;

void classificarJanela();
void acionarSaida(const char* gesto);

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

  if (LEITURAS * EIXOS != EI_CLASSIFIER_DSP_INPUT_FRAME_SIZE) {
    Serial.println("Erro: no Studio, a janela tem que ser de 1000 ms, com os 6 eixos");
    while (1);
  }

  /* ---- Suavização: das 10 últimas, 7 iguais, nota 0.8, anomalia abaixo de 0.3 ---- */
  ei_classifier_smooth_init(&smooth, 10, 7, 0.8, 0.3);

  pinMode(LED_AZUL,     OUTPUT);
  pinMode(LED_AMARELO,  OUTPUT);
  pinMode(LED_VERMELHO, OUTPUT);

  Serial.println("Sistema pronto. Faça um gesto.");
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

    // ---- A janela anda: sai a leitura mais antiga, entra a nova no fim ----
    for (int i = 0; i < (LEITURAS - 1) * EIXOS; i++) {
      janela[i] = janela[i + EIXOS];
    }
    int fim = (LEITURAS - 1) * EIXOS;
    janela[fim + 0] = accel.accelX;
    janela[fim + 1] = accel.accelY;
    janela[fim + 2] = accel.accelZ;
    janela[fim + 3] = gyro.gyroX;
    janela[fim + 4] = gyro.gyroY;
    janela[fim + 5] = gyro.gyroZ;

    contador++;
    if (contador >= LEITURAS && contador % PASSO == 0) {
      classificarJanela();
    }
  }
}

/* ---- Inferência: a janela crua entra, o impulse faz as features e roda a rede ---- */
void classificarJanela() {
  signal_t sinal;
  numpy::signal_from_buffer(janela, LEITURAS * EIXOS, &sinal);
  ei_impulse_result_t resultado = { 0 };

  if (run_classifier(&sinal, &resultado, false) != EI_IMPULSE_OK) {
    Serial.println("Erro: a inferencia falhou");
    return;
  }

  const char* gesto = ei_classifier_smooth_update(&smooth, &resultado);

  Serial.printf("%-18s features: %lld us   rede: %lld us   anomalia: %lld us\r\n",
                gesto, resultado.timing.dsp_us, resultado.timing.classification_us,
                resultado.timing.anomaly_us);

  acionarSaida(gesto);
}

/* ---- Acende o LED do gesto (uncertain e anomaly: tudo apagado) ---- */
void acionarSaida(const char* gesto) {
  digitalWrite(LED_AZUL,     LOW);
  digitalWrite(LED_AMARELO,  LOW);
  digitalWrite(LED_VERMELHO, LOW);

  if      (strcmp(gesto, "idle")             == 0) digitalWrite(LED_AZUL,     HIGH);
  else if (strcmp(gesto, "cima-baixo")       == 0) digitalWrite(LED_AMARELO,  HIGH);
  else if (strcmp(gesto, "direita-esquerda") == 0) digitalWrite(LED_VERMELHO, HIGH);
}
