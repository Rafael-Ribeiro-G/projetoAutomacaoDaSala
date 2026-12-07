# Projeto Automação da Sala

Projeto que visa automatizar os projetores da sala do Senai. O objetivo é fazer com que os projetores liguem e desliguem sozinho automaticamente conforme horário e sensor de presença preso no teto da sala.

```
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

