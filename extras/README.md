# Material extra, fora do plano das aulas

| Pasta | O que é |
|---|---|
| [`Inferencia-AI-Cloud_Escalares_AQI/`](Inferencia-AI-Cloud_Escalares_AQI/README.md) | a qualidade do ar classificada na nuvem por uma rede neural, com alerta no Telegram e um chat |
| [`app31-TinyML-TensorFlowLite/`](app31-TinyML-TensorFlowLite/app23-TinyML-TensorFlowLite/README.md) | a irrigação inteligente antiga: uma rede neural com TensorFlow Lite no ESP32 decide a bomba pela secura do solo e pela temperatura; e o calibrador do sensor de umidade |
| [`app32-TinyML-IrrigInteligente/`](app32-TinyML-IrrigInteligente/Device1-TinyML/README.md) | a mesma irrigação com dois ESP32: o sensor decide e publica, a bomba obedece; o n8n cancela se vier chuva, e o chat liga e desliga |
| [`app33-MagicWand/`](app33-MagicWand/app25-2-VarinhaMLDetectaMov-ESP32/README.md) | a varinha mágica antiga: os gestos do MPU no Edge Impulse (em m/s² e rad/s, a 50 Hz), a coleta e a detecção no ESP32 |
| [`app34-MagicWand-MQTT/`](app34-MagicWand-MQTT/app26-Device1-MagicWand/README.md) | a mesma varinha mandando o gesto por MQTT para uma segunda placa, que aciona |
| [`app36-Audio/`](app36-Audio/README.md) | a trilha de áudio original: o microfone lido cru, a palavra no Android, os desk buddies com toque e com deep sleep, o microfone analógico |

O TinyML das aulas agora é o pivô central, em
[`app21-TinyML-PivoCentral/`](../app21-TinyML-PivoCentral/README.md): a mesma ideia da irrigação,
com a rede do motor e a regra de quem manda na bomba.

Os gestos e a palavra na placa, nas aulas, estão em
[`app23-EdgeImpulse-Placa/`](../app23-EdgeImpulse-Placa/README.md).
