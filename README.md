# Projeto Automação da Sala

Projeto que visa **automatizar os projetores das salas do SENAI**. O objetivo é fazer com que os projetores liguem e desliguem automaticamente, conforme o horário e um sensor de presença preso no teto da sala.

```yml
Autores:
  Diogo Aguera Steinle de Souza;
  Eduardo dos Santos Babetto;
  Jean Sá de Oliveira;
  Nicolas Chagas Pereira;
  Rafael Ribeiro Gonçalves.
```

---

## Sumário

- [Objetivo](#objetivo)
- [Funcionalidades](#funcionalidades)
- [Hardware](#hardware)
- [PlatformIO](#platformio)
- [AWS](#aws)
- [Modo de Conexão](#modo-de-conexão)
- [Portal de Configuração WiFi](#portal-de-configuração-wifi)
- [Comunicação MQTT](#comunicação-mqtt)
- [API](#api)
- [IHM](#ihm)
- [Regras de Negócio](#regras-de-negócio)
- [Requisitos Funcionais](#requisitos-funcionais)
- [Requisitos Não Funcionais](#requisitos-não-funcionais)
- [Histórias de Usuário](#histórias-de-usuário)
---

## Objetivo

Hoje o desligamento dos projetores depende de ação manual. Quando a sala é liberada mais cedo ou às pressas, o equipamento fica ligado sem uso, o que **aumenta o consumo de energia**, **acelera o desgaste da fonte de luz** e **gera custos desnecessários**. Os professores também perdem tempo de aula ligando e ajustando os projetores.

A solução proposta é um sistema com **ESP32**, **sensor de presença** e **temporizador de 10 minutos**: quando a sala fica vazia, começa uma contagem regressiva e, ao final dela, o projetor é desligado. O controle manual continua disponível.

---

## Funcionalidades

| Funcionalidade | Descrição |
|----------------|-----------|
| **Botão físico** | Liga o projetor e inicia o pedido de desligamento |
| **Emissor infravermelho** | Envia os comandos ao projetor Epson |
| **Display LCD 20x4** | Mostra o estado do projetor |
| **Sensor de Presença** | Detecta movimento em um ambiente e aciona automaticamente |
| **Portal WiFi** | Escolha da rede pelo celular |
| **Telemetria** | Envio de dados a cada 5 s para o AWS IoT Core |
| **Comandos remotos** | Controle do projetor por MQTT |
| **API de rotina** | Horários de ligar e desligar, sem ligar em fins de semana e feriados |
| **Histórico** | Salvamento de eventos no **AWS DynamoDB** |

**Comunicação:** **ESP32** + **MQTT** (porta **8883**, com TLS) + **AWS IoT Core**.

---

## Tecnologias utilizadas

ESP32 · Sensor de movimento · Projetor · Botão · LED · Tela LCD · MQTT · AWS · API · Site HTML · Git · GitHub · Trello · Miro · Windows · Linux

---

## Hardware

Placa: **ESP32-S3 DevKitC-1 N16R8**

![Circuito do projeto no TinkerCad](docs/hardwareProjeto.png)

| Componente | Ligação |
|------------|---------|
| Sensor De Presença | GPIO 3 |
| Emissor infravermelho | GPIO 4 |
| Botão do projetor | GPIO 5 |
| LED vermelho | GPIO 6 |
| LED verde | GPIO 7 |
| Botão BOOT (portal WiFi) | GPIO 0 |
| LCD I2C 20x4 | Endereço `0x27`, pinos I2C padrão da placa |

**LED verde:** pisca enquanto o WiFi conecta e acende quando o MQTT conecta.

---

## PlatformIO

```ini
[env:esp32-s3-devkitc1-n16r8]
platform = espressif32
board = esp32-s3-devkitc1-n16r8
framework = arduino
board_build.filesystem = littlefs   
monitor_speed = 115200              

lib_deps =
    professorthiago/EpsonIR @ ^1.0.0
    professorthiago/ConectividadeESP32 @ ^4.0.0
    professorthiago/Botao @ ^1.3.0
    bblanchon/ArduinoJson @ 7.4.3
    marcoschwartz/LiquidCrystal_I2C @ ^1.1.4
    crankyoldgit/IRremoteESP8266 @ ^2.9.0
    knolleary/PubSubClient @ ^2.8
```

---

## AWS

A conexão com o **AWS IoT Core** usa autenticação mútua (TLS), com certificados guardados no **LittleFS**.

1. No console do AWS IoT Core, crie uma **Thing** para o ESP32.
2. Gere e baixe o certificado do dispositivo, a chave privada e o **Amazon Root CA 1**.
3. Crie uma **Politica** que permita conectar, publicar, assinar e receber nos tópicos do projeto, e associe-a ao certificado.
4. Renomeie os arquivos e coloque-os na pasta `data/certs/`:

```
projetoAutomacaoDaSala/
├── platformio.ini
├── data/
│   └── certs/
│       ├── AmazonRootCA1.pem    ← NUNCA vai para o GitHub
│       ├── certificate.pem.crt  ← NUNCA vai para o GitHub
│       └── private.pem.key      ← NUNCA vai para o GitHub
└── src/
    └── main.cpp
```

> ⚠ Adicione `data/certs/` ao `.gitignore`.

---

## Modo de Conexão

O projeto usa a biblioteca [ConectividadeESP32](https://github.com/professorThiago/ConectividadeESP32) no modo **AWS IoT Core**:

```cpp
conectividade.definirPortalAutomatico(true, NOME_PORTAL, SENHA_PORTAL, QNT_FALHAS_ABRIR_PORTAL);

conectividade.configurarStatus(BASE_TOPICO "/status");

ConfigAWS configuracaoAWS = {BROKER, PORTA_BROKER, CLIENT_ID, CERT_CA, CERT_DISPOSITIVO, CERT_CHAVE};
conectividade.beginAWS(WIFI_SALVO, configuracaoAWS, topicos);
```

A biblioteca copia todos os textos das structs, então você pode passar `String.c_str()` ou variáveis locais. Só os arrays de tópicos precisam ser globais.

No `loop()`, chame sempre `conectividade.update()`.

---

## Portal de Configuração WiFi

| Item | Valor |
|------|-------|
| Nome da rede | `Portal_DK` |
| Senha | Sem senha |
| Endereço | `http://192.168.4.1` |
| Abertura automática | Após 3 tentativas de conexão sem sucesso |
| Abertura manual | Segurar o botão **BOOT** por 3 segundos |
| Tempo sem uso (abertura manual) | 120 segundos |

> ⚠ No nosso caso o endereço é esse `http://192.168.4.1`.

---

## Comunicação MQTT

Tópico base: `senai134/donkeyKong/projetor`

| Tópico | Direção | Função |
|--------|---------|--------|
| `.../telemetria` | ESP32 → AWS | Dados do dispositivo a cada 5 s |
| `.../comando` | AWS → ESP32 | Comandos para o projetor |
| `.../resposta` | ESP32 → AWS | Confirmação do comando (planejado) |

### Exemplo de telemetria

```json
{
  "esp_automatizado": "esp-conectado",
  "dispositivo": "esp32-DK",
  "seq": 0,
  "temperatura": 35.4,
  "rssi": -52,
  "timestamp": 1796775420
}
```

O `timestamp` vale `0` enquanto o relógio não for sincronizado por NTP.

### Exemplo de comando

```json
{ "command": "POWER" }
```

| Grupo | Comandos |
|-------|----------|
| Energia e imagem | `POWER`, `FREEZE`, `COLOR_MODE`, `ZOOM_IN`, `ZOOM_OUT` |
| Áudio | `SILENCE_AUDIO`, `VOLUME_UP`, `VOLUME_DOWN` |
| Navegação | `MENU`, `HOME`, `CONTROL_ENTER`, `CONTROL_ESC`, `CONTROL_UP`, `CONTROL_DOWN`, `CONTROL_LEFT`, `CONTROL_RIGHT`, `DEFAULT` |
| Fonte de vídeo | `HDMI`, `COMPUTER`, `USB`, `LAN`, `SEARCH` |

---

## API

O ESP32 consulta a [BrasilAPI](https://brasilapi.com.br/) para saber se o dia é feriado nacional. Em feriados, a rotina automática não liga nem desliga o projetor.

**Requisição:** `GET https://brasilapi.com.br/api/feriados/v1/{ano}`

### Exemplo de resposta (trecho)

```json
[
  { "date": "2026-09-07", "name": "Independência do Brasil", "type": "national" },
  { "date": "2026-12-25", "name": "Natal", "type": "national" }
]
```

### Funcionamento

1. O relógio é sincronizado por **NTP** (UTC-3).
2. `atualizarStatusFeriadoHoje()` faz a consulta ao conectar no WiFi e na virada do dia.
3. `pedirParaApi()` envia o GET e devolve o texto se a resposta for HTTP `200`.
4. `deserializarJson()` procura a data de hoje na lista, usando `ArduinoJson`.
5. O resultado é guardado em `ehFeriadoHoje` e enviado na telemetria, no campo `feriado`.

### Rotina automática

| Horário / situação | Comportamento |
|--------------------|---------------|
| 07:00 | Liga o projetor, se estiver desligado |
| 11:00 | Desliga o projetor, se estiver ligado |
| Feriado nacional | Os dois horários são ignorados |
| API indisponível | Mantém o último valor consultado (ao iniciar, considera dia normal) |

> ⚠ Feriados estaduais e municipais não são considerados. O bloqueio em fins de semana ainda não foi implementado.

---

## IHM

A Interface Homem-Máquina reúne o que o usuário usa para operar e acompanhar o sistema.

### Entradas

| Elemento | Ação |
|----------|------|
| Botão do projetor (GPIO 5) | Envia o último comando recebido (padrão: `POWER`) |
| Botão BOOT (GPIO 0) | Segurar por 3 s abre o portal WiFi |
| Portal `Portal_DK` | Escolha da rede WiFi pelo celular |
| Comandos MQTT | Controle remoto do projetor |

### Saídas

| Elemento | Indicação |
|----------|-----------|
| Display LCD 20x4 | Conexão, comandos e estado do projetor |
| LED verde (GPIO 7) | Pisca na conexão inicial do WiFi e acende ao conectar no MQTT |
| LED vermelho (GPIO 6) | Pisca 2 vezes ao receber um comando MQTT |
| Monitor Serial (115200) | Logs para diagnóstico |

### Telas do LCD

| Tela | Quando aparece |
|------|----------------|
| Iniciando sistema | Ao ligar o ESP32 |
| Conectando (animação) | Enquanto não há WiFi |
| WiFi conectado | Mostra rede e IP |
| Conectando AWS IoT | Entre o WiFi e o painel |
| Conectado ao broker | Ao conectar no MQTT |
| Painel principal | Uso normal |
| Novo comando | Ao receber uma mensagem MQTT |
| Comando IR / Estado do projetor | Ao apertar o botão |
| Abrindo Portal / Portal Salvo | Durante a configuração do WiFi |
| WiFi ou broker desconectado | Em caso de queda |

### Painel principal

```text
DK PROJETOR | OFF
WiFi: OK (-52dBm)
Seq: #12
MQTT: AWS OK
```

O estado `ON`/`OFF` é estimado pelo ESP32: o infravermelho não recebe resposta do projetor.

---

## Regras de Negócio

| ID | Nome | Descrição |
|----|------|-----------|
| RN1 | Regra de fidelidade | O projeto não deve ter seu escopo modificado (como tempo de 10 minutos, tipo de sensor ou lógica de desligamento) sem aprovação formal da equipe. |
| RN2 | Regra de fidelidade | O sensor não deve ter sua configuração, posição ou comportamento alterado sem registro e validação no projeto. |
| RN3 | Regra de fidelidade | A equipe não deve improvisar soluções alternativas que fujam da arquitetura definida no projeto. |
| RN4 | Regra de fidelidade | O documento do projeto deve ser seguido como referência principal para evitar desvios até a conclusão da entrega. |

---

## Requisitos Funcionais

| ID | Descrição |
|----|-----------|
| RF1 | O sistema deve permitir que o usuário opere ou ligue o projetor manualmente quando necessário. |
| RF2 | O sistema deve monitorar a presença de pessoas na sala por meio do sensor de presença. |
| RF3 | O sistema deve desligar o projetor automaticamente após completar 10 minutos sem presença. |
| RF4 | O sistema deve iniciar uma contagem regressiva de 10 minutos quando não detectar movimento válido na sala. |
| RF5 | O sistema deve cancelar a contagem regressiva e manter o projetor ligado caso detecte presença antes do término dos 10 minutos. |
| RF6 | O sistema deve exibir uma indicação visual ou sonora de alerta nos últimos 30 segundos antes do desligamento automático. |
| RF7 | O sistema deve permitir que o usuário reinicie ou prorrogue manualmente a contagem regressiva sem precisar desligar e ligar o equipamento. |
| RF8 | O sistema deve permitir que o usuário ative ou desative o modo de desligamento automático conforme a necessidade da atividade. |

## Requisitos Não Funcionais

| ID | Descrição |
|----|-----------|
| RNF1 | O sistema não deve travar o controle manual da sala em caso de falha do sensor. |
| RNF2 | O sensor não deve reiniciar a contagem regressiva por ruídos elétricos, oscilações de sinal ou leituras falsas. |
| RNF3 | Os comandos enviados pelo projeto deverão ser executados rapidamente. |
| RNF4 | O sensor não deve ser ativado por movimentação externa em corredores ou áreas vizinhas. |
| RNF5 | O sistema deve preservar o estado de configuração em caso de queda de energia, retomando a operação após o restabelecimento. |

---

## Histórias de Usuário

**1. Desligamento automático**
Como professor, quero que o projetor desligue após 10 minutos sem presença, para evitar desperdício de energia e desgaste.
- Completados 10 minutos contínuos sem detecção, o sistema envia o comando de desligamento.
- Se houver movimento durante a contagem, ela é cancelada ou zerada.
- Antes dos 10 minutos, o desligamento automático não acontece.

**2. Atividades com pouco movimento**
Como professor, quero ser detectado mesmo parado, lendo ou digitando, para o projetor não desligar no meio da aula.
- Movimentos leves dentro da sala contam como presença.
- Movimentação em corredores ou áreas vizinhas não conta.

**3. Controle manual**
Como professor, quero ligar e operar o projetor manualmente, para não ficar refém da automação.
- Mesmo após um desligamento automático, o controle manual liga o projetor.
- Com falha no sensor, o controle manual continua funcionando.

**4. Acesso protegido**
Como equipe de suporte, quero impedir alterações por pessoas não autorizadas, para evitar falhas e desligamentos indevidos.
- Tentativas de alterar tempo, sensibilidade ou modo sem permissão são bloqueadas.
- O estado original do sistema é mantido.
---

## Próximos Passos

Checklist do andamento do projeto de automacao do projetor.

**Documentação e planejamento**
- [✅] Documento de projeto (requisitos, regras de negócio e histórias de usuário)
- [✅] Protótipo no TinkerCad
- [✅] README do projeto

**Conectividade**
- [✅] Conexão WiFi não bloqueante com reconexão automática
- [✅] Portal de configuração WiFi (`Portal_DK`), com abertura automática e pelo botão BOOT
- [✅] Conexão com o AWS IoT Core (MQTT 8883 com TLS e certificados no LittleFS)
- [✅] Status `online` / `offline` com Last Will
- [✅] Sincronização do relógio por NTP
- [✅] Envio de telemetria a cada 5 segundos
- [✅] Recebimento e leitura do JSON de comando no tópico `comando`

**Hardware**
- [✅] Emissor infravermelho configurado, com os comandos do projetor Epson mapeados
- [✅] Sensor de preseça pronto para ser acionado automaticamente
- [✅] Botão físico lendo o toque e enviando `POWER`
- [✅] Display LCD com a tela inicial do estado do projetor
- [✅] LED verde indicando WiFi e MQTT

**Comandos para fazer**
- [ 🚧 ] Acionar o projetor com o comando recebido por MQTT (chamar `comandosProjetor()` em `aoReceberMensagem`)
- [ 🚧 ] Comparar os comandos com `strcmp()` em vez de `==`
- [ 🚧 ] Corrigir o tempo do botão BOOT (trocar `uint8_t` por `uint16_t`)
- [ 🚧 ] Corrigir a sequência do botão: ligar, pedir confirmação e confirmar o desligamento
- [ 🚧 ] Corrigir o pisca do LED vermelho ao receber comando (`i > 2` por `i < 2`)
- [ 🚧 ] Liberar o controle manual mesmo sem WiFi (RNF1)
- [ 🚧 ] Publicar a confirmação do comando no tópico `resposta`
- [ 🚧 ] Trocar a temperatura simulada por uma leitura real, ou remover o campo

**Desligamento automático**
- [ ] Criar a contagem regressiva de 10 minutos sem presença (RF3 e RF4)
- [ ] Cancelar a contagem quando houver presença (RF5)
- [ ] Alertar visual ou sonoramente nos últimos 30 segundos (RF6)
- [ ] Permitir reiniciar ou prorrogar a contagem manualmente (RF7)
- [ ] Permitir ativar ou desativar o desligamento automático (RF8)
- [ ] Mostrar a contagem regressiva no display LCD

**API e nuvem**
- [ ] Definir o endereço e o formato de resposta da API
- [ ] Consultar a API no ESP32 e ler o JSON de horários
- [ ] Não ligar o projetor em fins de semana e feriados
- [ ] Criar a regra no AWS IoT Core para salvar eventos no DynamoDB
- [ ] Guardar o histórico de ligar, desligar e presença

**Segurança e estabilidade**
- [ ] Colocar senha no portal WiFi e proteger as configurações (história de usuário 4)
- [ ] Preservar as configurações após queda de energia (RNF5)
- [ ] Garantir que os comandos sejam executados rapidamente (RNF3)

**Entrega**
- [ ] Testar o sistema completo na sala
- [ ] Adicionar ao README as imagens do circuito, do LCD e do portal
- [ ] Revisar o documento do projeto (RN4)

```Legenda```:
✅ Comando feito e aprovado por todos do grupo.
🚧 Comando ainda em andamento para ser feito.
[ ] Comando nao feito por enquanto.