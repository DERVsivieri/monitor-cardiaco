# Monitor de Frequência Cardíaca com ESP32

Firmware para ESP32, desenvolvido na **Arduino IDE**, que lê um sensor de pulso óptico analógico (PPG), detecta os batimentos em tempo real e calcula a frequência cardíaca em **BPM**, enviando o resultado pela porta serial.

```
BPM,72.4
BPM,72.6
BPM,73.1
```

O formato `rótulo,valor` permite acompanhar o BPM em gráfico direto no **Serial Plotter** da Arduino IDE.

---

## Sumário

- [Hardware](#hardware)
- [Ligações](#ligações)
- [Como compilar e gravar](#como-compilar-e-gravar)
- [Como o algoritmo funciona](#como-o-algoritmo-funciona)
- [Parâmetros ajustáveis](#parâmetros-ajustáveis)
- [Limitações e melhorias futuras](#limitações-e-melhorias-futuras)
- [Aviso](#aviso)
- [Licença](#licença)

---

## Hardware

| Componente | Observação |
|---|---|
| ESP32 (DevKit v1 ou similar) | Qualquer placa com ADC1 disponível |
| Sensor de pulso analógico | Ex.: Pulse Sensor (PPG), saída analógica 0–3,3 V |
| Cabo USB | Alimentação, gravação e monitor serial |

## Ligações

| Sensor | ESP32 |
|---|---|
| VCC (+) | 3V3 |
| GND (−) | GND |
| Sinal (S) | GPIO34 (`ADC1_CHANNEL_6`) |

> ⚠️ Alimente o sensor com **3,3 V**. O ADC do ESP32 não tolera tensões acima disso.

## Como compilar e gravar

O projeto foi desenvolvido na **Arduino IDE** com o pacote de placas ESP32.

Estrutura do projeto:

```
monitor-cardiaco/
├── C++.ino
└── README.md
```

> A Arduino IDE exige que o arquivo `.ino` tenha o mesmo nome da pasta.

### 1. Instale o suporte ao ESP32

1. Em **Arquivo → Preferências**, no campo *URLs adicionais para Gerenciadores de Placas*, adicione:
   ```
   https://espressif.github.io/arduino-esp32/package_esp32_index.json
   ```
2. Em **Ferramentas → Placa → Gerenciador de Placas**, procure por **esp32** (da Espressif Systems) e instale.

### 2. Grave na placa

1. Abra `monitor-bpm-esp32.ino`.
2. Em **Ferramentas → Placa**, selecione **ESP32 Dev Module** (ou o modelo da sua placa).
3. Em **Ferramentas → Porta**, escolha a porta do ESP32 (ex.: `COM3` no Windows, `/dev/ttyUSB0` no Linux).
4. Clique em **Carregar** (→). Se a gravação travar em *Connecting...*, segure o botão **BOOT** da placa até começar.

### 3. Veja o resultado

Abra o **Monitor Serial** ou o **Serial Plotter** (menu Ferramentas) com velocidade de **115200 baud**.

## Como o algoritmo funciona

O sensor é amostrado a cada **10 ms (100 Hz)**. Cada amostra passa pelas etapas abaixo dentro de `calculateBPM()`:

1. **Remoção da linha de base (componente DC)**
   Uma média móvel exponencial lenta (α = 0,01) acompanha o nível médio do sinal. Subtraindo-a da leitura bruta, sobra só a componente pulsátil (AC).

2. **Filtro passa-baixa**
   Outra média exponencial (α = 0,25) suaviza o sinal AC e reduz ruído de alta frequência.

3. **Envelope de amplitude adaptativo**
   A amplitude sobe rápido quando o sinal cresce (α = 0,10) e desce devagar quando diminui (α = 0,01). Assim o sistema se adapta a pessoas, dedos e pressões diferentes no sensor.

4. **Limiar dinâmico**
   `limiar = max(20, 0,55 × amplitude)`
   O limiar acompanha o sinal, mas nunca fica abaixo de 20 para não disparar com ruído.

5. **Detecção do batimento**
   Um batimento é contado na **borda de subida**, ou seja, quando o sinal cruza o limiar de baixo para cima, desde que a amplitude seja maior que 25.

6. **Validação do intervalo**
   Só são aceitos intervalos entre **300 ms e 2000 ms** entre batimentos, o que equivale a **30–200 BPM**. Valores fora disso são descartados como artefato.

7. **Suavização do BPM**
   `BPM = 0,75 × BPM_anterior + 0,25 × BPM_novo`
   Evita que o valor exibido oscile demais entre batimentos.

8. **Timeout**
   Se nenhum batimento for detectado por **2,5 s** (dedo retirado, por exemplo), o BPM volta para 0.

## Parâmetros ajustáveis

| Parâmetro | Valor | Efeito |
|---|---|---|
| `SAMPLE_INTERVAL_MS` | 10 ms | Período de amostragem |
| α da linha de base | 0,01 | Menor = linha de base mais estável, porém mais lenta |
| α do filtro | 0,25 | Menor = sinal mais suave, porém com mais atraso |
| Fator do limiar | 0,55 | Maior = menos falsos positivos, risco de perder batimentos |
| Limiar mínimo | 20 | Piso contra ruído |
| Amplitude mínima | 25 | Ignora sinal fraco demais |
| Intervalo válido | 300–2000 ms | Faixa de 30–200 BPM |
| Peso da suavização | 0,75 / 0,25 | Mais peso no anterior = BPM mais estável |
| Timeout | 2500 ms | Tempo sem batimento até zerar |

## Limitações

- O código usa a API **legada** do ADC (`driver/adc.h`), que pode gerar aviso de *deprecated* nas versões 3.x do pacote ESP32. Trocar por `analogRead()` ou pela API `esp_adc/adc_oneshot.h` é uma melhoria natural.
- O `printf` roda a cada amostra (100 vezes por segundo). Para reduzir o tráfego serial, dá para imprimir com menos frequência ou só quando o BPM muda.
- Movimento e luz ambiente afetam sinais PPG; o algoritmo não compensa esses artefatos.
- Possíveis extensões: exibir o BPM em um display OLED, enviar por Bluetooth/Wi-Fi, calcular variabilidade da frequência cardíaca (HRV).

## Aviso

Projeto educacional. **Não é um dispositivo médico** e não deve ser usado para diagnóstico ou monitoramento clínico.

## Autores

Gabriel Marques, Universidade Federal de Uberlândia (UFU)
Vinícius Goncalves Sivieri, Universidade Federal de Uberlândia (UFU)
Lucas Alexandre Guedes Garcia, Universidade Federal de Uberlândia (UFU)
Pedro Marques Siqueira, Universidade Federal de Uberlândia (UFU)
Pietro Campagnollo Machado, Universidade Federal de Uberlândia (UFU)
