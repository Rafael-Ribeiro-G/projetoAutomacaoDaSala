# Projeto Automação da Sala

Projeto que visa automatizar os projetores da sala do Senai. O objetivo é fazer com que os projetores liguem e desliguem sozinho automaticamente conforme horário e sensor de presença preso no teto da sala.

```yml
Autores:
  Diogo Aguera Steinle de Souza;
  Eduardo dos Santos Babetto;
  Jean Sá de Oliveira;
  Nicolas Chagas Pereira;
  Rafael Ribeiro Gonçalves.
```

--------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------

# Funcionalidades 

- **Sensor de Movimento:** Avalia presença do professor para ligar o projetor, além de confirma comparecimento de pessoas na sala par evitar o seu desligamento.
- **Sensor de infravermelho:** Vai enviar o sinal para o projetor fazendo ele ligar ou desligar.
- **API:** Configurar rotina no projetor (evitar que ele ligue em finais de semana e feriados e ligar e desligar nos horários corretos).
- **Modos de Comunicação:** MQTT **1883** e **8883** e **AWS IoT Core**.
- **Salvamento de informações:** **AWS DynamoDB**.
- **Comunicação:** **ESP32** + **MQTT** + **AWS**.

## PlatformIO

```yml
[env:esp32-s3-devkitc1-n16r8]
  
  platform = espressif32
  board = esp32-s3-devkitc1-n16r8
  framework = arduino
  board_build.filesystem = littlefs

  monitor_speed = 115200    ; Define a velocidade da Serial

  lib_deps = professorthiago/EpsonIR @ ^1.0.0
            professorthiago/ConectividadeESP32 @ ^4.0.0
            professorthiago/Botao @ ^1.3.0
            bblanchon/ArduinoJson@7.4.3
            marcoschwartz/LiquidCrystal_I2C @ ^1.1.4
            crankyoldgit/IRremoteESP8266 @ ^2.9.0
```


## AWS

## Início Rápido

## Modo de Conexão

```yml
  conectividade.definirPortalAutomatico(true,NOME_PORTAL,SENHA_PORTAL,QNT_FALHAS_ABRIR_PORTAL);

  conectividade.registrarCallbackPortalSalvo(aoSalvarPortal);

  conectividade.registrarCallbackWiFiConectado(aoConectarWiFi);

  conectividade.registrarCallbackWiFiDesconectado(aoDesconectarWiFi);

  conectividade.registrarCallbackMQTTConectado(aoConectarMQTT);

  conectividade.registrarCallbackMQTTDesconectado(aoDesconectarMQTT);

  conectividade.configurarStatus(BASE_TOPICO "/status");

  ConfigAWS configuracaoAWS = {BROKER,PORTA_BROKER,CLIENT_ID,CERT_CA,CERT_DISPOSITIVO,CERT_CHAVE};
  conectividade.beginAWS(WIFI_SALVO,configuracaoAWS, topicos);

  conectividade.registrarCallbackMensagem(aoReceberMensagem);
  ```
  A biblioteca copia todos os textos das structs, então você pode passar String.c_str() ou variáveis locais. Só os arrays de tópicos precisam ser globais.
