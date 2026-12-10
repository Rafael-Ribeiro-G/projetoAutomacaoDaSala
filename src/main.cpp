#include <Arduino.h>
#include <ConectividadeESP32.h>
#include <ArduinoJson.h>
#include <time.h>
#include <LiquidCrystal_I2C.h>
#include <EpsonIR.h>
#include <HTTPClient.h>
#include <Botao.h>

void inicioConexao();
time_t tempoAgora_posix();
void verificarBotaoBoot();
void verificarBotao();
void enviarTelemetria();

void aoConectarWiFi();
void aoDesconectarWiFi();
void aoSalvarPortal(const String&);
void aoConectarMQTT();
void aoDesconectarMQTT();
void aoReceberMensagem(const char* topico, const String& mensagem);

void comandosProjetor(const String&);
String pedirParaApi(String);
bool deserializarJson(const String& json);
void atualizarStatusFeriadoHoje();
void verificarAgendamentoAutomatico();
void manterConexaoEC2();

void telaInicialDisplay();
void atualizarTelaStatus();
void animacaoConectandoWiFi();

void iniciarHorario();
void atualizarHorario();

// Protótipos do Sensor PIR (Código 2)
void iniciarSensor();
bool aquecerSensor();
bool lerMovimento();
void analisarSensor();
void imprimirStatus(bool movimento, unsigned long agora);


// --------Portal---------
#define NOME_PORTAL "Portal_DK"
#define SENHA_PORTAL nullptr
const uint8_t QNT_FALHAS_ABRIR_PORTAL = 3;
const uint8_t TEMPO_Portal_SEG = 120;

const String enderecoAPI = "https://brasilapi.com.br/api/feriados/v1/";


// ---------AWS IOT CORE------------
#define BROKER "a108gd2p77i451-ats.iot.us-east-1.amazonaws.com"
#define PORTA_BROKER 8883
#define CLIENT_ID "esp32-DK"
#define BASE_TOPICO "senai134/donkeyKong/projetor"
#define CERT_CA "/certs/AmazonRootCA1.pem"
#define CERT_DISPOSITIVO "/certs/certificate.pem.crt"
#define CERT_CHAVE "/certs/private.pem.key"

const uint32_t INTERVALO_ENVIO_MS = 60000LU;


//--------Relogio & Agendamento-----------
#define FUSO_HORARIO "<-03>3"
#define SERVIDOR_NTP_1 "pool.ntp.org"
#define SERVIDOR_NTP_2 "time.google.com"

const time_t TS_MINIMO = 1767225600LL;
struct tm timeinfo;

bool ehFeriadoHoje = false;
int diaUltimaVerificacaoAPI = -1;


//---TOPICOS GLOBAIS----
const char* TOPICO_PUB[] = {
  BASE_TOPICO "/telemetria",
  BASE_TOPICO "/resposta"
};

const char* TOPICO_SUB[] = {
  BASE_TOPICO "/comando"
};

ConfigTopicos topicos = {TOPICO_PUB, 2, TOPICO_SUB, 1};


//---------------- PROJETOR ----------------------
#define IR_TX_PIN 4
EpsonIR projetor(IR_TX_PIN);
String comando = "POWER";


//------------- BOTAO ----------------
Botao PINO_BUTTON(5);


//-------------- LCD -----------------
LiquidCrystal_I2C lcd(0x27, 20, 4);

enum EstadoTelaLCD {
  TELA_CONECTANDO_WIFI,
  TELA_WIFI_OK,
  TELA_AGUARDANDO_MQTT,
  TELA_MQTT_OK,
  TELA_PAINEL
};

EstadoTelaLCD estadoTela = TELA_CONECTANDO_WIFI;
uint32_t tempoTrocaTela_ms = 0;
uint16_t ultimaSeqEnviada = 0;
bool projetorLigado = false;


// ----------HARDWARE---------
const int PINO_BOOT = 0;
const int PINO_LED_VERMELHO = 6;
const int PINO_LED_VERDE = 7;
const uint32_t TEMPO_BOTAO_ABRIR_PORTAL_MS = 3000;


// ----------EC2--------------
const char* ec2_ip = "34.235.88.108";
const int ec2_porta = 1883;

WiFiClient wifiEC2;
PubSubClient clientEC2(wifiEC2);


//--------Sensor de movimento (Código 2)---------
const int PIR_PIN = 13;

const unsigned long TEMPO_AQUECIMENTO     = 30000; // 30 s para o PIR estabilizar
const unsigned long TIMEOUT_SEM_MOVIMENTO = 15000; // 15 s sem movimento = projetor desligado
const unsigned long INTERVALO_PRINT       = 700;   // intervalo de verificação de print

unsigned long inicioAquecimento = 0;
unsigned long ultimoMovimento   = 0;
unsigned long ultimoPrint       = 0;

bool pirPronto = false;


void setup() {
  Serial.begin(115200);

  projetor.begin();
  PINO_BUTTON.iniciar();

  lcd.init();
  lcd.backlight();

  pinMode(PINO_LED_VERMELHO, OUTPUT);
  pinMode(PINO_LED_VERDE, OUTPUT);

  iniciarSensor();

  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("==== DONKEY KONG ====");
  lcd.setCursor(0, 1);
  lcd.print("  Iniciando sistema ");
  delay(1000);

  inicioConexao();

  wifiEC2.setTimeout(1);
  clientEC2.setServer(ec2_ip, ec2_porta);

  if (conectividade.mqttConectado()) {
    estadoTela = TELA_MQTT_OK;
    tempoTrocaTela_ms = millis();
  } else {
    estadoTela = TELA_PAINEL;
    atualizarTelaStatus();
  }
}


void loop() {
  // 1. PRIORIDADE MÁXIMA: Leitura rápida do botão e rede
  PINO_BUTTON.atualizar();
  if (PINO_BUTTON.pressionou()) {
    verificarBotao();
  }
  verificarBotaoBoot();

  conectividade.update();
  manterConexaoEC2();

  // 2. Animação não-bloqueante caso o WiFi caia
  if (WiFi.status() != WL_CONNECTED) {
    estadoTela = TELA_CONECTANDO_WIFI;
    animacaoConectandoWiFi();
  }

  // 3. Máquina de estados do LCD (sem delay)
  if (estadoTela == TELA_WIFI_OK && (millis() - tempoTrocaTela_ms >= 1500)) {
    estadoTela = TELA_AGUARDANDO_MQTT;
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("=== WI-FI CONECTADO =");
    lcd.setCursor(0, 1);
    lcd.print("Conectando AWS IoT..");
    lcd.setCursor(0, 2);
    lcd.print("ID: ");
    lcd.print(CLIENT_ID);
    tempoTrocaTela_ms = millis();
  }
  else if (estadoTela == TELA_AGUARDANDO_MQTT && (millis() - tempoTrocaTela_ms >= 2500)) {
    estadoTela = TELA_PAINEL;
    atualizarTelaStatus();
  }
  else if (estadoTela == TELA_MQTT_OK && (millis() - tempoTrocaTela_ms >= 2500)) {
    estadoTela = TELA_PAINEL;
    atualizarTelaStatus();
  }

  // 4. Aquecimento e análise do sensor PIR (sem travar o loop)
  if (!pirPronto) {
    pirPronto = aquecerSensor();
  } else {
    analisarSensor();
  }

  // 5. Envio periódico de telemetria
  static uint32_t ultimoEnvio_ms = 0;
  if (millis() - ultimoEnvio_ms > INTERVALO_ENVIO_MS) {
    ultimoEnvio_ms = millis();
    enviarTelemetria();
    if (estadoTela == TELA_PAINEL) {
      atualizarTelaStatus();
    }
  }

  // 6. Atualiza horário e verifica agendamento automático (07h e 11h)
  atualizarHorario();
  verificarAgendamentoAutomatico();
}


// -------- FUNÇÕES DO SENSOR PIR (Código 2) --------
void iniciarSensor() {
  pinMode(PIR_PIN, INPUT);
  inicioAquecimento = millis();
  Serial.println("[PIR] Aquecendo o sensor (30s)...");
}

bool aquecerSensor() {
  unsigned long agora = millis();

  if (agora - inicioAquecimento >= TEMPO_AQUECIMENTO) {
    ultimoMovimento = agora;
    Serial.println("[PIR] Sensor pronto!");
    return true;
  }
  return false;
}

bool lerMovimento() {
  return digitalRead(PIR_PIN) == HIGH;
}

void analisarSensor() {
  unsigned long agora = millis();
  bool movimento = lerMovimento();

  if (movimento) {
    ultimoMovimento = agora;
  }

  if (agora - ultimoPrint >= INTERVALO_PRINT) {
    ultimoPrint = agora;
    imprimirStatus(movimento, agora);
  }
}

void imprimirStatus(bool movimento, unsigned long agora) {
  static int ultimoEstadoLog = -1; // 0 = sem mov, 1 = mov detectado, 2 = timeout projetor desligado

  if (movimento) {
    if (ultimoEstadoLog != 1) {
      Serial.println("[PIR] Movimento detectado");
      ultimoEstadoLog = 1;
    }
  } else if (agora - ultimoMovimento >= TIMEOUT_SEM_MOVIMENTO) {
    if (ultimoEstadoLog != 2) {
      Serial.println("[PIR] Nao esta tendo movimento");
      for(int i = 0; i < 3; i++){
        comandosProjetor("POWER");
        projetorLigado = false;
        delay(40);
      }
      Serial.println("[PIR] O PROJETOR ESTA DESLIGADO!!!!");
      ultimoEstadoLog = 2;
    }
  } else {
    if (ultimoEstadoLog != 0) {
      Serial.println("[PIR] Sem movimento");
      ultimoEstadoLog = 0;
    }
  }
}


// -------- DESSERIALIZAÇÃO DA API DE FERIADOS --------
bool deserializarJson(const String& json) {
  if (json.isEmpty()) {
    Serial.println("[API] JSON vazio.");
    return false;
  }

  JsonDocument doc;
  DeserializationError erro = deserializeJson(doc, json);

  if (erro) {
    Serial.printf("[API JSON ERRO] %s\n", erro.c_str());
    return false;
  }

  if (!getLocalTime(&timeinfo, 0)) {
    Serial.println("[API] Horario NTP ainda nao disponivel para comparar data.");
    return false;
  }

  char dataHoje[12];
  strftime(dataHoje, sizeof(dataHoje), "%Y-%m-%d", &timeinfo);

  JsonArray feriados = doc.as<JsonArray>();

  for (JsonObject item : feriados) {
    const char* dataFeriado = item["date"];
    if (dataFeriado != nullptr && strcmp(dataHoje, dataFeriado) == 0) {
      const char* nomeFeriado = item["name"] | "Feriado";
      Serial.printf("[API] Feriado detectado hoje (%s): %s\n", dataHoje, nomeFeriado);
      return true;
    }
  }

  Serial.printf("[API] %s eh dia normal (nao eh feriado).\n", dataHoje);
  return false;
}


void atualizarStatusFeriadoHoje() {
  if (WiFi.status() != WL_CONNECTED) return;
  if (!getLocalTime(&timeinfo, 0)) return;

  if (timeinfo.tm_yday == diaUltimaVerificacaoAPI) return;

  char anoAtual[6];
  strftime(anoAtual, sizeof(anoAtual), "%Y", &timeinfo);

  Serial.println("[API] Consultando calendario de feriados...");
  String resposta = pedirParaApi(String(anoAtual));

  if (!resposta.isEmpty()) {
    ehFeriadoHoje = deserializarJson(resposta);
    diaUltimaVerificacaoAPI = timeinfo.tm_yday;
  }
}


// -------- FUNÇÃO AUTOMÁTICA (07:00 LIGA / 11:00 DESLIGA) --------
void verificarAgendamentoAutomatico() {
  if (!getLocalTime(&timeinfo, 0)) return;

  if (timeinfo.tm_yday != diaUltimaVerificacaoAPI) {
    atualizarStatusFeriadoHoje();
  }

  static int minutoExecutado = -1;
  int hora = timeinfo.tm_hour;
  int minuto = timeinfo.tm_min;

  if (minuto == 00 && (hora == 7 || hora == 11) && minutoExecutado != hora) {
    minutoExecutado = hora;

    if (ehFeriadoHoje) {
      Serial.printf("[AGENDA] %02d:00 ignorado porque hoje eh feriado!\n", hora);
      return;
    }

    if (hora == 7 && !projetorLigado) {
      Serial.println("[AGENDA] 07:00 -> Ligando projetor automaticamente.");
      for(int i = 0 ; i < 5; i++){
      comandosProjetor("POWER");
      projetorLigado = !projetorLigado;
      }
      if (estadoTela == TELA_PAINEL) atualizarTelaStatus();
    }
    else if (hora == 11 && projetorLigado) {
      Serial.println("[AGENDA] 11:00 -> Desligando projetor automaticamente.");
      for(int i = 0 ; i < 5; i++){
      comandosProjetor("POWER");
      projetorLigado = !projetorLigado;
      }
      if (estadoTela == TELA_PAINEL) atualizarTelaStatus();
    }
  }

  if (minuto != 0) {
    minutoExecutado = -1;
  }
}


void verificarBotao() {
  String cmdAtual = comando.isEmpty() ? "POWER" : comando;

  // Envia o pulso IR 3 vezes para maior confiabilidade sem bagunçar o estado booleano
  for (int i = 0; i < 3; i++) {
    if (cmdAtual == "POWER") {
      projetor.send(EPSON_CMD_POWER);
    } else {
      comandosProjetor(cmdAtual);
    }
    delay(40);
  }

  if (cmdAtual == "POWER") {
    projetorLigado = !projetorLigado;
  }

  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("==== COMANDO IR ====");

  if (projetorLigado) {
    lcd.setCursor(0, 1);
    lcd.print("Ligando projetor... ");
    delay(250);

    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("Estado do projetor:");
    lcd.setCursor(0, 1);
    lcd.print("Ligado Aguardando");
    lcd.setCursor(0, 2);
    lcd.print("Comando");
  } else {
    lcd.setCursor(0, 1);
    lcd.print("Desligando proj...  ");
    delay(250);
    telaInicialDisplay();
  }

  Serial.printf("[BOTAO] Clique executado (%s) -> Projetor %s\n",
                cmdAtual.c_str(),
                projetorLigado ? "LIGADO" : "DESLIGADO");
}


void inicioConexao() {
  conectividade.definirPortalAutomatico(
    true,
    NOME_PORTAL,
    SENHA_PORTAL,
    QNT_FALHAS_ABRIR_PORTAL
  );

  conectividade.registrarCallbackPortalSalvo(aoSalvarPortal);
  conectividade.registrarCallbackWiFiConectado(aoConectarWiFi);
  conectividade.registrarCallbackWiFiDesconectado(aoDesconectarWiFi);
  conectividade.registrarCallbackMQTTConectado(aoConectarMQTT);
  conectividade.registrarCallbackMQTTDesconectado(aoDesconectarMQTT);
  conectividade.configurarStatus(BASE_TOPICO "/status");
  conectividade.registrarCallbackMensagem(aoReceberMensagem);

  ConfigAWS configuracaoAWS = {
    BROKER,
    PORTA_BROKER,
    CLIENT_ID,
    CERT_CA,
    CERT_DISPOSITIVO,
    CERT_CHAVE
  };

  conectividade.beginAWS(WIFI_SALVO, configuracaoAWS, topicos);

  uint32_t ultimoPisca = 0;
  uint8_t frameIdx = 0;
  const char* frames[] = {
    "     Conectando     ",
    "    #Conectando#    ",
    "   ##Conectando##   ",
    "  ###Conectando###  ",
    " ####Conectando#### ",
    "#####Conectando#####"
  };

  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("==== REDE WI-FI ====");
  lcd.setCursor(0, 1);
  lcd.print(frames[0]);

  while (!WiFi.isConnected()) {
    conectividade.update();
    verificarBotaoBoot();

    PINO_BUTTON.atualizar();
    if (PINO_BUTTON.pressionou()) {
      verificarBotao();
    }

    if (millis() - ultimoPisca >= 500) {
      ultimoPisca = millis();
      digitalWrite(PINO_LED_VERDE, !digitalRead(PINO_LED_VERDE));
      frameIdx = (frameIdx + 1) % 6;
      lcd.setCursor(0, 1);
      lcd.print(frames[frameIdx]);
    }
    delay(5);
  }

  digitalWrite(PINO_LED_VERDE, LOW);
}


void aoSalvarPortal(const String& ssid) {
  Serial.printf("[PORTAL] Rede selecionada: %s\n", ssid.c_str());
  lcd.clear();
  lcd.setCursor(0, 1);
  lcd.print("  Portal Salvo!     ");
  lcd.setCursor(0, 2);
  lcd.printf("SSID: %-14s", ssid.c_str());
}


void aoConectarWiFi() {
  Serial.printf(
    "[WIFI] Conectado a %s - IP %s\n",
    conectividade.ssidAtual().c_str(),
    WiFi.localIP().toString().c_str()
  );

  estadoTela = TELA_WIFI_OK;
  tempoTrocaTela_ms = millis();

  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("==WIFI CONECTADO!===");
  lcd.setCursor(0, 1);
  lcd.printf("Rede:%-15s", conectividade.ssidAtual().c_str());
  lcd.setCursor(0, 2);
  lcd.printf("IP:%-17s", WiFi.localIP().toString().c_str());
  lcd.setCursor(0, 3);
  lcd.print("Sincronizando NTP...");

  iniciarHorario();
  atualizarStatusFeriadoHoje();
}


void aoDesconectarWiFi() {
  estadoTela = TELA_CONECTANDO_WIFI;
  lcd.clear();
  lcd.setCursor(0, 1);
  lcd.print("--WIFI DESCONECTADO-");
  Serial.println("[WIFI] Desconectado - tentando reconectar.");
}


void aoConectarMQTT() {
  digitalWrite(PINO_LED_VERDE, HIGH);
  estadoTela = TELA_MQTT_OK;
  tempoTrocaTela_ms = millis();

  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("-Conectado ao broker-");
  lcd.setCursor(0, 1);
  lcd.printf("Broker:%-13s", BROKER);
  lcd.setCursor(0, 2);
  lcd.printf("Porta:%d", PORTA_BROKER);
  lcd.setCursor(0, 3);
  lcd.printf("Comp:%s", CLIENT_ID);

  Serial.printf("[MQTT] Conectado ao broker %s:%d (%s)\n", BROKER, PORTA_BROKER, CLIENT_ID);
}


void aoDesconectarMQTT() {
  lcd.clear();
  lcd.setCursor(0, 1);
  lcd.print("Broker desconectado");
  lcd.setCursor(0, 2);
  lcd.print("Mensagens em fila");
  Serial.println("[MQTT] Broker desconectado - mensagens salvas em fila.");
}


void enviarTelemetria() {
  static uint16_t sequencia = 0;
  ultimaSeqEnviada = sequencia;

  JsonDocument doc;
  doc["esp_automatizado"] = "esp-conectado";
  doc["dispositivo"] = CLIENT_ID;
  doc["seq"] = sequencia++;
  doc["temperatura"] = 35.4;
  doc["rssi"] = WiFi.RSSI();
  doc["feriado"] = ehFeriadoHoje;
  doc["timestamp"] = (uint32_t)tempoAgora_posix();

  String json;
  serializeJson(doc, json);

  bool enviou = conectividade.publicar(0, json);

  if (clientEC2.connected()) {
    clientEC2.publish(TOPICO_PUB[0], json.c_str());
  }

  Serial.printf("[TELEMETRIA] %s: %s\n", enviou ? "Enviado" : "Na fila", json.c_str());
}


void aoReceberMensagem(const char* topico, const String& mensagem) {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("=== NOVO COMANDO ===");
  lcd.setCursor(0, 1);
  lcd.print("     Mensagem!      ");
  lcd.setCursor(0, 2);
  lcd.printf("%-20s", mensagem.c_str());

  Serial.printf("[MQTT RX] %s: %s\n", topico, mensagem.c_str());

  if (clientEC2.connected()) {
    clientEC2.publish(topico, mensagem.c_str());
  }

  for (int i = 0; i < 2; i++) {
    digitalWrite(PINO_LED_VERMELHO, HIGH);
    delay(150);
    digitalWrite(PINO_LED_VERMELHO, LOW);
    delay(100);
  }

  JsonDocument doc;
  DeserializationError erroJson = deserializeJson(doc, mensagem);

  if (erroJson) {
    Serial.printf("[JSON ERRO] %s\n", erroJson.c_str());
    estadoTela = TELA_PAINEL;
    atualizarTelaStatus();
    return;
  }

  if (doc["command"].is<const char*>()) {
    comando = doc["command"].as<String>();
    Serial.printf("[COMANDO] Executando: %s\n", comando.c_str());

    for (int i = 0; i < 3; i++) {
      if (comando == "POWER") {
        projetor.send(EPSON_CMD_POWER);
        projetorLigado = !projetorLigado;
      } else {
        comandosProjetor(comando);
      }
      delay(40);
    }

    if (comando == "POWER") {
      projetorLigado = !projetorLigado;
    }
  } else {
    Serial.println("[JSON] Chave 'command' nao encontrada.");
  }

  estadoTela = TELA_PAINEL;
  atualizarTelaStatus();
}


time_t tempoAgora_posix() {
  time_t agora = time(nullptr);
  if (agora < TS_MINIMO) return 0;
  return agora;
}


void manterConexaoEC2() {
  if (!WiFi.isConnected()) return;

  if (!clientEC2.connected()) {
    static uint32_t ultimaTentativaEC2 = 0;
    if (millis() - ultimaTentativaEC2 >= 10000) {
      ultimaTentativaEC2 = millis();
      String idEC2 = String(CLIENT_ID) + "-websocket";
      if (clientEC2.connect(idEC2.c_str())) {
        Serial.println("[EC2] Conectado Mosquitto + EC2");
        clientEC2.publish(BASE_TOPICO "/status", "online");
      }
    }
  } else {
    clientEC2.loop();
  }
}


void comandosProjetor(const String& cmd) {
  if (cmd == "POWER") {
    projetor.send(EPSON_CMD_POWER);
    projetorLigado = !projetorLigado;
  }
  else if (cmd == "FREEZE")         projetor.send(EPSON_CMD_FREEZE);
  else if (cmd == "SILENCE_AUDIO")  projetor.send(EPSON_CMD_MUTE);
  else if (cmd == "VOLUME_UP")      projetor.send(EPSON_CMD_VOL_UP);
  else if (cmd == "VOLUME_DOWN")    projetor.send(EPSON_CMD_VOL_DOWN);
  else if (cmd == "CONTROL_ESC")    projetor.send(EPSON_CMD_ESC);
  else if (cmd == "CONTROL_ENTER")  projetor.send(EPSON_CMD_ENTER);
  else if (cmd == "CONTROL_UP")     projetor.send(EPSON_CMD_UP);
  else if (cmd == "CONTROL_DOWN")   projetor.send(EPSON_CMD_DOWN);
  else if (cmd == "CONTROL_RIGHT")  projetor.send(EPSON_CMD_RIGHT);
  else if (cmd == "CONTROL_LEFT")   projetor.send(EPSON_CMD_LEFT);
  else if (cmd == "HOME")           projetor.send(EPSON_CMD_HOME);
  else if (cmd == "MENU")           projetor.send(EPSON_CMD_MENU);
  else if (cmd == "ZOOM_IN")        projetor.send(EPSON_CMD_ZOOM_IN);
  else if (cmd == "ZOOM_OUT")       projetor.send(EPSON_CMD_ZOOM_OUT);
  else if (cmd == "HDMI")           projetor.send(EPSON_CMD_HDMI);
  else if (cmd == "COMPUTER")       projetor.send(EPSON_CMD_COMPUTER);
  else if (cmd == "USB")            projetor.send(EPSON_CMD_USB);
  else if (cmd == "LAN")            projetor.send(EPSON_CMD_LAN);
  else if (cmd == "SEARCH")         projetor.send(EPSON_CMD_SOURCE_SEARCH);
  else if (cmd == "COLOR_MODE")     projetor.send(EPSON_CMD_COLOR_MODE);
  else if (cmd == "DEFAULT")        projetor.send(EPSON_CMD_DEFAULT);
}


void verificarBotaoBoot() {
  static uint32_t tempoInicioAperto_ms = 0;

  if (digitalRead(PINO_BOOT) == HIGH) {
    tempoInicioAperto_ms = 0;
    return;
  }

  if (tempoInicioAperto_ms == 0) {
    tempoInicioAperto_ms = millis();
  }

  if (millis() - tempoInicioAperto_ms < TEMPO_BOTAO_ABRIR_PORTAL_MS) return;
  if (conectividade.portalAtivo()) return;

  lcd.clear();
  lcd.setCursor(0, 1);
  lcd.print("  Abrindo Portal... ");

  conectividade.iniciarPortalConfiguracao(
    NOME_PORTAL,
    SENHA_PORTAL,
    TEMPO_Portal_SEG
  );
}


String pedirParaApi(String codigo) {
  HTTPClient http;
  http.begin(enderecoAPI + codigo);
  int codigoHTTP = http.GET();
  String resposta;

  if (codigoHTTP == 200) {
    resposta = http.getString();
  } else {
    Serial.printf("[API] Erro HTTP: %d\n", codigoHTTP);
  }

  http.end();
  return resposta;
}


// -------- HORARIO / NTP --------
void iniciarHorario() {
  configTzTime(FUSO_HORARIO, SERVIDOR_NTP_1, SERVIDOR_NTP_2);

  uint8_t tentativas = 0;
  while (!getLocalTime(&timeinfo, 500) && tentativas < 10) {
    Serial.println("[NTP] Sincronizando horario...");
    tentativas++;
  }

  if (tentativas < 10) {
    Serial.println("[NTP] Horario sincronizado!");
  } else {
    Serial.println("[NTP] Falha ao sincronizar agora (tentara em segundo plano).");
  }
}


void atualizarHorario() {
  static int ultimoMinuto = -1;

  if (getLocalTime(&timeinfo, 0)) {
    if (timeinfo.tm_min != ultimoMinuto) {
      ultimoMinuto = timeinfo.tm_min;
      Serial.printf("[RELOGIO] %02d:%02d\n", timeinfo.tm_hour, timeinfo.tm_min);
    }
  }
}


void animacaoConectandoWiFi() {
  if (WiFi.status() == WL_CONNECTED) return;

  static uint32_t ultimoFrame_ms = 0;
  static uint8_t frameIdx = 0;

  if (millis() - ultimoFrame_ms < 350) return;
  ultimoFrame_ms = millis();

  const char* frames[] = {
    "     Conectando     ",
    "    #Conectando#    ",
    "   ##Conectando##   ",
    "  ###Conectando###  ",
    " ####Conectando#### ",
    "#####Conectando#####"
  };

  lcd.setCursor(0, 0);
  lcd.print("==== REDE WI-FI ====");
  lcd.setCursor(0, 1);
  lcd.print(frames[frameIdx]);
  frameIdx = (frameIdx + 1) % 6;
}


void atualizarTelaStatus() {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("DK PROJETOR | ");
  lcd.print(projetorLigado ? "ON  " : "OFF ");

  lcd.setCursor(0, 1);
  lcd.print("WiFi: ");
  if (WiFi.status() == WL_CONNECTED) {
    lcd.print("OK (");
    lcd.print(WiFi.RSSI());
    lcd.print("dBm)");
  } else {
    lcd.print("OFFLINE");
  }

  lcd.setCursor(0, 2);
  lcd.print("Seq: #");
  lcd.print(ultimaSeqEnviada);

  lcd.setCursor(0, 3);
  lcd.print("MQTT: ");
  lcd.print(conectividade.mqttConectado() ? "AWS OK   " : "FILA/OFF ");
}


void telaInicialDisplay() {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Estado do projetor:");
  lcd.setCursor(0, 1);
  lcd.print("Desligado Aguardando");
  lcd.setCursor(0, 2);
  lcd.print("Comando");
}