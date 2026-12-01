# Desk buddy: olhos que acordam com a wake word, com toque e LED

Um companheiro de mesa com dois olhos na tela redonda. Ele dorme de olhos fechados, com um "Zz"
subindo. Quando ouve **"Ei Fioti"**, abre os olhos, olha em volta e pisca. Depois de 6 s sem
ouvir a wake word de novo, fecha os olhos devagar e volta a dormir. Ele também tem um **botão
touch** e usa o **LED RGB** que já vem na placa.

É o [`wakeword-placa`](../wakeword-placa/) com uma tela, um botão e o LED. A wake word não
muda: mesmo exemplo do Edge Impulse, mesmos `// AJUSTE`, mesmo modelo `WakeWord-EiFIOT`.

O LED mostra o estado, como a luz da Alexa. Nesta versão, o verde quer dizer "acordado". Na
versão com comando de voz, vai querer dizer "pode falar".

## Estados

| Estado | Como entra | Olhos | LED |
|---|---|---|---|
| **Dormindo** | ao ligar, ou 6 s sem ouvir a wake word | fechados, com "Zz" | amarelo |
| **Acordado** | **"Ei Fioti"** ou **toque curto** | abertos, olham em volta e piscam | verde |
| **Feliz** | toque curto quando já está acordado | "^ ^" em magenta por 1,5 s | verde |
| **Mudo** | **toque longo** (2 s) | fechados, vermelhos e parados | vermelho |

Outro toque longo tira do mudo, e ele volta a dormir. No mudo, nem a wake word nem o toque
curto fazem nada.

O mudo desta versão **ignora** a wake word, mas o microfone continua ligado e o modelo
continua rodando: no Monitor Serial, a linha `>>> WakeWord` ainda aparece. Na versão com
comando de voz, mudo vai querer dizer que nada é gravado nem enviado.

## Hardware

| INMP441 | ESP32-S3 Super Mini | | Tela GC9A01 | ESP32-S3 Super Mini |
|---|---|---|---|---|
| VDD | 3V3 (nunca 5V) | | VCC | 3V3 |
| GND | GND | | GND | GND |
| L/R | GND | | SCL | GPIO 9 |
| SCK | GPIO 5 | | SDA | GPIO 10 |
| WS | GPIO 6 | | DC | GPIO 11 |
| SD | GPIO 7 | | CS | GPIO 12 |
| | | | RST | GPIO 13 |

| TTP223B (botão touch) | ESP32-S3 Super Mini |
|---|---|
| VCC | 3V3 (nunca 5V: o sinal sai com a tensão do VCC) |
| GND | GND |
| SIG (em alguns, I/O) | GPIO 4 |

A tela é uma TFT redonda de 1,28" e 240×240 pixels, com o controlador GC9A01. Ela fala
**SPI**: os pinos se chamam SCL e SDA na plaquinha, mas são o clock e o dado do SPI, não I2C.
Os GPIOs 9 a 13 estão na ordem dos pinos da plaquinha.

O LED RGB já vem soldado na placa, ligado no GPIO 48: não tem nada para ligar.

O TTP223B se calibra ao ser ligado. **Não encoste no botão nesse momento**, senão ele passa a
considerar o dedo como "sem toque".

## O que mudou em relação ao wakeword-placa

| Onde | O quê |
|---|---|
| `platformio.ini` | a biblioteca `TFT_eSPI` e a configuração da tela, nas linhas `OLHOS`. O LED não precisa de biblioteca: usa o `neopixelWrite()` do core |
| `src/olhos.hpp` | **novo**: o desenho e a animação dos olhos (`OLHOS`); o modo mudo, os olhos felizes e a tarefa da tela lendo o toque e acendendo o LED (`TOQUE`, `LED`) |
| `src/toque.hpp` | **novo**: separa o toque curto do toque longo |
| `src/led.hpp` | **novo**: uma cor para cada estado |
| `src/deskbuddy.ino` | o `wakeword.ino` do wakeword-placa com trechos `// OLHOS` e `// TOQUE` |

Os trechos do sketch:

1. `#include "olhos.hpp"`;
2. no `setup()`, `olhos::iniciar()` e sem o `while (!Serial)`: o desk buddy roda num
   carregador de celular, sem o PC, e esperar o Monitor Serial o deixaria parado para sempre;
3. no `loop()`, `olhos::acordar()` quando a classe `WakeWord` passa do `LIMIAR`, menos no modo
   mudo.

## Por que a tela roda em outro núcleo

O ESP32-S3 tem dois núcleos. A wake word ocupa o `loop()`, no núcleo 1, e tem prazo: a cada
375 ms chega uma fatia nova de áudio, e o modelo leva uns 55 ms com ela. Enviar um quadro para
a tela leva uns 25 ms. Se os dois dividissem o mesmo laço, o áudio atrasaria e apareceria
`Error sample buffer overrun`.

Por isso os olhos rodam numa tarefa própria, no núcleo 0. Os dois lados conversam por poucas
variáveis: o `loop()` anota a hora em que ouviu a wake word e consulta o `olhos::mudo`; a
tarefa da tela decide se está acordada comparando aquela hora com o relógio.

## Por que o toque é lido na tarefa da tela

O `loop()` só dá uma volta a cada 375 ms: ele espera a fatia de áudio e roda o modelo. Um
toque rápido, de 200 ms, poderia começar e terminar sem o `loop()` ver.

A tarefa da tela, no núcleo 0, dá uma volta a cada quadro (uns 35 ms). Por isso é ela quem lê
o botão, decide o estado e acende o LED. O `loop()` só consulta o `olhos::mudo`.

## Curto ou longo: uma regra, não um modelo

O TTP223B faz a parte difícil, a capacitiva, e entrega um sinal pronto: `HIGH` enquanto o dedo
está no botão. O `toque.hpp` só mede quanto tempo o dedo ficou:

- soltou antes de 2 s: **curto**;
- completou 2 s ainda segurando: **longo**. Ele dispara na hora, com o dedo no botão, para a
  pessoa saber que já pode soltar.

Vale comparar em aula: o toque é reconhecido por uma **regra** escrita à mão; a wake word,
por um **modelo** que aprendeu com exemplos. A regra basta quando dá para escrevê-la. Para
reconhecer "Ei Fioti" no meio de outras falas, não daria.

## Usar

```bash
pio run -t upload
pio device monitor
```

A primeira compilação baixa a `TFT_eSPI` e compila a biblioteca do Edge Impulse: leva uns 3
minutos. A lib descompactada já está em `lib/`; para usar a sua wake word, troque-a como no passo
2 do README do wakeword-placa.

## Para mexer

| Arquivo | O quê |
|---|---|
| `olhos.hpp` | no topo: a cor, o tamanho e o arredondamento dos olhos, a distância entre eles, `COR_MUDO`, `COR_FELIZ`, `ACORDADO_MS` (o tempo acordado) e `FELIZ_MS` |
| `toque.hpp` | `LONGO_MS`, quanto tempo segurar para o toque longo |
| `led.hpp` | as três cores e o brilho (40 de 255; no máximo o LED ofusca) |

## Próximos passos

- **Dormir de verdade**: o toque longo põe o ESP32 em deep sleep, no lugar do mudo. Está no
  [`deskbuddy-deepsleep`](../deskbuddy-deepsleep/).
- **Botão de emergência**: um gesto do toque publica um alerta por MQTT (a etapa
  `EMERGÊNCIA` do [PLANO.md](../../extras/app36-Audio/PLANO.md)).
- **Apertar para falar**: com o comando de voz, gravar só enquanto o dedo está no botão. Ver
  [docs/ideias-voz-depois-da-wakeword.md](../../extras/app36-Audio/docs/ideias-voz-depois-da-wakeword.md).

## Se não funcionar

| Sintoma | Causa provável |
|---|---|
| entra no mudo sozinho uns 2 s depois de ligar | o módulo entrega `LOW` com toque (saída invertida): troque `HIGH` por `LOW` no `toque.hpp` |
| o toque não faz nada | confira SIG no GPIO 4 e VCC no 3V3; não encoste no botão ao ligar |
| LED vermelho quando deveria estar verde | o LED desta placa usa outra ordem de cores: troque os dois primeiros números no `led.hpp` |
| tela toda preta ou branca | fio da tela trocado: confira SCL 9, SDA 10, DC 11, CS 12, RST 13 |
| `ERR: sem memoria para o quadro da tela` | outra parte do programa usou a RAM antes da tela |
| reinicia sozinho logo ao ligar | faltou o `-DUSE_HSPI_PORT=1` no `platformio.ini` |
| olhos amarelos em vez de ciano | a tela usa outra ordem de cores: acrescente `-DTFT_RGB_ORDER=TFT_BGR` |
| olhos certos, mas nunca acordam com a voz | é a wake word: teste o `wakeword-placa` e veja o ganho (`>> 16`) |
