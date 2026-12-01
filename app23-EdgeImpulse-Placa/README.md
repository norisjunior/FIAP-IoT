# Edge Impulse na placa: a palavra e o gesto

O impulse treinado no Edge Impulse vira uma **biblioteca Arduino**: um `.zip` com o modelo, as
features e a matemática. Nesta aula ele roda em duas placas:

- **a palavra, com o microfone do professor** (INMP441 na ESP32-S3): o "Ei Fioti" reconhecido
  dentro da placa, em tempo real, e o desk buddy abrindo os olhos;
- **os gestos, com o MPU de cada grupo** (a placa da torre): o acelerômetro e o giroscópio vão
  para o Edge Impulse pelo data forwarder, o grupo treina, e a biblioteca volta para a placa,
  onde o gesto acende o LED.

| Pasta | O que é | Quem roda |
|---|---|---|
| [`gestos-coleta/`](gestos-coleta/) | o MPU manda `ax,ay,az,gx,gy,gz` pela USB, 100 vezes por segundo (g e °/s) | os grupos, na prática |
| [`gestos-placa/`](gestos-placa/) | a biblioteca do grupo na placa da torre: o gesto acende o LED | os grupos, na prática |
| [`wakeword-placa/`](wakeword-placa/) | o exemplo `esp32_microphone_continuous` com os 4 ajustes, passo a passo: a palavra na S3, só com o microfone | referência: os 4 ajustes do apêndice |
| [`deskbuddy-toque/`](deskbuddy-toque/) | a mesma palavra com olhos numa tela redonda, dormindo e acordado; um botão touch (curto acorda, longo liga o mudo) e o LED da placa mostrando o estado | o professor, na teoria |
| [`deskbuddy-deepsleep/`](deskbuddy-deepsleep/) | o desk buddy com toque e deep sleep: o toque longo põe a placa para dormir de verdade | o professor, se sobrar tempo |

A placa da prática é a da torre (a DevKit). Se precisar montar de novo:

| Recurso | Pino do ESP32 |
|---|---|
| MPU · VCC | 3V3 |
| MPU · GND | GND |
| MPU · SDA | 22 |
| MPU · SCL | 23 |
| LED azul (`idle`) | 4 |
| LED amarelo (`cima-baixo`) | 21 |
| LED vermelho (`direita-esquerda`) | 18 |

Cada LED tem um resistor de 220 Ω até o GND. Nenhum programa desta pasta usa Wi-Fi.

---

## Antes da aula

1. **O Node.js 22** ([nodejs.org](https://nodejs.org)), em pelo menos um notebook do grupo. No
   instalador do Windows, marque **"Automatically install the necessary tools"**.
2. **O `edge-impulse-cli`**, num terminal novo:

   ```
   npm install -g edge-impulse-cli --force
   ```

   Confira com `edge-impulse-data-forwarder --version`.
3. **O repositório perto da raiz do disco**, por exemplo `C:\IoT\FIAP-IoT-eval\`. O SDK do Edge
   Impulse tem pastas fundas, e o Windows não passa de 260 letras no caminho: dentro de
   `C:\Users\<nome>\OneDrive\Documentos\...`, a compilação falha com `No such file or directory`.
4. A conta do Edge Impulse da aula passada. O projeto dos gestos é público.

---

## A prática: os gestos do grupo (75 min)

### 1. O coletor (10 min)

Abra `gestos-coleta/` no PlatformIO, grave e abra o Monitor Serial, com a placa parada e o chip
para cima durante a calibração. Se o Monitor disser `Erro: MPU não encontrado`, o chip é o
MPU6050: troque `MPU6500 mpu;` por `MPU6050 mpu;` (no `gestos-placa` também).

Pronto quando o Monitor mostra 6 números por linha: parado, `az` perto de 1 e os três últimos
perto de 0.

### 2. O data forwarder (5 min)

1. No Studio: **Create new project** → `MovimentoGestos`, público. O forwarder só escolhe um
   projeto que já existe, e o nome vira o `#include` (`MovimentoGestos_inferencing.h`).
2. **Feche o Monitor Serial**: o forwarder precisa da porta.
3. Num terminal: `edge-impulse-data-forwarder`.
4. Entre com a conta do Edge Impulse e escolha o projeto `MovimentoGestos`.
5. Os nomes dos eixos, separados por vírgula: `ax,ay,az,gx,gy,gz`.
6. Um nome para a placa (o do grupo).

Pronto quando a placa aparece em **Devices**, a 100 Hz. Se o forwarder não achar a frequência,
rode de novo depois de uns 5 s; se insistir, `edge-impulse-data-forwarder --frequency 100`.

### 3. Gravar as 3 classes (15 min)

Em **Data acquisition**: a placa, o **Label**, **Sample length** 10000 ms e **Start sampling**.

| Label | O que fazer durante os 10 s | LED na placa |
|---|---|---|
| `idle` | a placa parada na mão | azul |
| `cima-baixo` | subir e descer a placa | amarelo |
| `direita-esquerda` | levar a placa da direita para a esquerda e voltar | vermelho |

O protocolo:

- por colega e por classe, **2 gravações de 10 s**, repetindo o gesto o tempo todo, no mesmo ritmo;
- **a placa sempre do mesmo jeito na mão**, com o chip para cima;
- **a mão de um colega vai inteira para o teste**: nas gravações dele, **⋮ → Move to test set**.

Os nomes das classes são esses três, escritos assim, porque o `gestos-placa` acende o LED pelo
nome. Os dois gestos mexem eixos diferentes: um gesto que é o outro de trás para frente
(cima→baixo × baixo→cima) dá os mesmos números.

### 4. O impulse e os dois treinos (13 min)

**Create impulse:**

- **Window size** 1000 ms, **Window increase** 200 ms, **Frequency** 100 Hz;
- **Add a processing block:** Spectral Analysis;
- **Add a learning block:** Classification e **Anomaly Detection (K-means)**;
- **Save impulse**.

Depois: **Spectral features** → **Save parameters** → **Generate features** (o Feature explorer
aparece); **Classifier** → **Start training**; **Anomaly detection** → **Select suggested axes**
→ **Start training**.

Pronto quando a acurácia e a matriz de confusão estão anotadas.

### 5. Testar com a mão nova (5 min)

**Model testing** → **Classify all**. Anote o acerto do teste: é a mão que o modelo nunca viu.

### 6. A biblioteca na placa (20 min)

1. **Deployment** → **Arduino library** → **Build**. Vem um `.zip`.
2. Coloque o `.zip` em `gestos-placa/lib/` e **descompacte ali mesmo**: a pasta
   `MovimentoGestos_inferencing/` fica dentro de `lib/`.
3. Se o projeto tiver outro nome, troque o `#include <MovimentoGestos_inferencing.h>` do
   `gestos-placa.cpp` pelo nome da pasta.
4. Compile e grave. **A primeira compilação leva uns 6 minutos** (o SDK inteiro; num notebook
   mais lento, mais): enquanto isso, anote o acerto do passo 5.
5. Abra o Monitor Serial e faça os gestos.

Pronto quando os LEDs seguem os gestos.

---

## O `gestos-placa`

O laço de leitura é o da torre (100 Hz, a calibração, ±8 g). A cada leitura, a janela de 1 s
anda: sai a leitura mais antiga e a nova entra no fim, 100 leituras × 6 eixos = 600 números. A
cada 200 ms, a janela crua vai para o `run_classifier()`, e a resposta passa pela linha que
decide o gesto, do exemplo do Edge Impulse:

```cpp
ei_classifier_smooth_init(&smooth, 10, 7, 0.8, 0.3);
```

A suavização guarda as **10** últimas classificações (2 s). Cada uma só conta para uma classe com
nota de pelo menos **0,8**; com nota de anomalia de **0,3** ou mais, conta como `anomaly`. A
resposta é a classe que aparece em pelo menos **7** das 10; se nenhuma aparecer, `uncertain`.
Assim, uma janela solta não acende o LED.

## Saída

```
uncertain          features: N us   rede: N us   anomalia: N us
cima-baixo         features: N us   rede: N us   anomalia: N us
```

- A palavra é a resposta da suavização: uma das 3 classes, `uncertain` ou `anomaly`
  (`uncertain` e `anomaly` apagam os LEDs).
- `features` é o Spectral Analysis; `rede` é o número que vai ao lado do `Inferencia: N us` da
  torre; `anomalia`, o K-means.
- As primeiras linhas saem `uncertain`: a suavização começa com as 10 posições em `uncertain` e
  leva 2 s para esvaziar.

## Se der errado

| Sintoma | Causa |
|---|---|
| `Access denied` ou `port busy` no forwarder | o Monitor Serial (ou o Arduino IDE) está com a porta aberta: feche |
| o forwarder não pergunta o projeto e liga no da última vez | ele guarda a configuração: `edge-impulse-data-forwarder --clean` |
| o forwarder não acha a frequência | a placa ainda está calibrando: espere a linha "MPU iniciado" e rode de novo |
| `Erro: MPU não encontrado` | o chip é o MPU6050: troque `MPU6500 mpu;` por `MPU6050 mpu;` |
| `No such file or directory` num arquivo do `edge-impulse-sdk` | o caminho da pasta passou de 260 letras: leve o repositório para perto da raiz (`C:\IoT\`) |
| `MovimentoGestos_inferencing.h: No such file` | a biblioteca não foi descompactada em `lib/`, ou o projeto tem outro nome (passo 6.3) |
| `Erro: no Studio, a janela tem que ser de 1000 ms, com os 6 eixos` | o impulse tem outra janela, ou foi feito com outros eixos: confira `ax,ay,az,gx,gy,gz` e o Window size |
| o LED não acende, e o Monitor mostra o gesto certo | o nome da classe no Studio não é um dos três de `acionarSaida()` |
| o Monitor só mostra `uncertain` | as notas não chegam a 0,8: mais gravações, ou gestos mais diferentes entre si |

## Para casa

No mesmo projeto, um segundo impulse só com o acelerômetro: **Create impulse** → **Create new
impulse** → desmarque `gx`, `gy` e `gz`. Treine, teste com a mão nova e compare o acerto com o dos
6 eixos e com o da floresta aleatória que vocês treinaram com o acelerômetro do motor. A
comparação é no Studio: o `gestos-placa` espera os 6 eixos.
