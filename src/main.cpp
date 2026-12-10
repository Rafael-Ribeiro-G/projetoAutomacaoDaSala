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
void confirmarRecebimentoMensagem(const char* id, bool ok, const String& texto);

void comandosProjetor(const String&);
String pedirParaApi(String);
void manterConexaoEC2();

void telaInicialDisplay();
void atualizarTelaStatus();
void animacaoConectandoWiFi();

void iniciarHorario();
void atualizarHorario();


// --------Portal---------
#define NOME_PORTAL "Portal_DK"
#define SENHA_PORTAL nullptr
const uint8_t QNT_FALHAS_ABRIR_PORTAL = 3;
const uint8_t TEMPO_Portal_SEG = 120;

const String enderecoAPI = "https://brasilapi.com.br/api/feriados/v1/2026";


// ---------AWS IOT CORE------------
#define BROKER "a108gd2p77i451-ats.iot.us-east-1.amazonaws.com"
#define PORTA_BROKER 8883
#define CLIENT_ID "esp32-DK"
#define BASE_TOPICO "senai134/donkeyKong/projetor"
#define CERT_CA "/certs/AmazonRootCA1.pem"
#define CERT_DISPOSITIVO "/certs/certificate.pem.crt"
#define CERT_CHAVE "/certs/private.pem.key"


const uint32_t INTERVALO_ENVIO_MS = 60000LU;


//--------Relogio-----------
#define FUSO_HORARIO "<-03>3"
#define SERVIDOR_NTP_1 "pool.ntp.org"
#define SERVIDOR_NTP_2 "time.google.com"

const time_t TS_MINIMO = 1767225600LL;

struct tm timeinfo;


//---TOPICOS GLOBAIS(a biblioteca so guarda o endereco)----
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

String comando = "";


//------------- BOTAO ----------------
Botao PINO_BUTTON(5);


//-------------- LCD -----------------
LiquidCrystal_I2C lcd(0x27, 20, 4);

// Controle estético das etapas no LCD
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
const char* ec2_ip = "54.88.60.235";
const int ec2_porta = 1883;

WiFiClient wifiEC2;
PubSubClient clientEC2(wifiEC2);


void setup() {
  Serial.begin(115200);

  projetor.begin();
  PINO_BUTTON.iniciar();

  lcd.init();
  lcd.backlight();

  pinMode(PINO_LED_VERMELHO, OUTPUT);
  pinMode(PINO_LED_VERDE, OUTPUT);

  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("==== DONKEY KONG ====");
  lcd.setCursor(0, 1);
  lcd.print("  Iniciando sistema ");
  lcd.setCursor(0, 2);
  lcd.print("    ");
  delay(1200);

  inicioConexao();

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
  conectividade.update();

  PINO_BUTTON.atualizar();

  manterConexaoEC2();

  if(PINO_BUTTON.pressionou()) {
    verificarBotao();
  }

  verificarBotaoBoot();

  // Animação caso o WiFi caia e volte a tentar conectar
  if (WiFi.status() != WL_CONNECTED) {
    estadoTela = TELA_CONECTANDO_WIFI;
    animacaoConectandoWiFi();
  }

  // Avança etapas com tempo de leitura confortável sem travar o loop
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

  static uint32_t ultimoEnvio_ms = 0;

  if(millis() - ultimoEnvio_ms > INTERVALO_ENVIO_MS) {
    ultimoEnvio_ms = millis();

    enviarTelemetria();
    if (estadoTela == TELA_PAINEL) {
      atualizarTelaStatus();
    }
  }
  atualizarHorario();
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

  while(!WiFi.isConnected()) {

    conectividade.update();

    verificarBotaoBoot();

    if(millis() - ultimoPisca >= 500) {
      ultimoPisca = millis();

      digitalWrite(PINO_LED_VERDE, !digitalRead(PINO_LED_VERDE));

      frameIdx = (frameIdx + 1) % 6;
      lcd.setCursor(0, 1);
      lcd.print(frames[frameIdx]);
    }

    delay(10);
  }

  digitalWrite(PINO_LED_VERDE, LOW);
}


void aoSalvarPortal(const String& ssid) {
  Serial.printf("Rede selecionada: %s\n\r", ssid.c_str());

  lcd.clear();
  lcd.setCursor(0, 1);
  lcd.print("  Portal Salvo!     ");
  lcd.setCursor(0, 2);
  lcd.printf("SSID: %-14s", ssid.c_str());
}


void aoConectarWiFi() {

  Serial.printf(
    "Conectado a %s - IP %s\n\r",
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
}


void aoDesconectarWiFi() {
  estadoTela = TELA_CONECTANDO_WIFI;

  lcd.clear();
  lcd.setCursor(0, 1);
  lcd.print("--WIFI DESCONECTADO-");

  delay(1000);

  const char* frames[] = {
    "    RECONECTANDO   ",
    "    RECONECTANDO.  ",
    "    RECONECTANDO.. ",
    "    RECONECTANDO..."
  };

  for (int i = 0; i < 4; i++) {
    lcd.setCursor(0, 1);
    lcd.print(frames[i]);
    delay(250);
  }

  Serial.println("WiFi desconectado - tentando reconectar.");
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

  Serial.printf(
    "Conectado ao broker %s:%d comp %s",
    BROKER,
    PORTA_BROKER,
    CLIENT_ID
  );
}


void aoDesconectarMQTT() {
  lcd.clear();
  lcd.setCursor(0, 1);
  lcd.print("Broker desconectado");
  lcd.setCursor(0, 2);
  lcd.print(":(");

  delay(800);

  lcd.clear();
  lcd.setCursor(0, 1);
  lcd.print("  Mensagens salvas  ");
  lcd.setCursor(0, 2);
  lcd.print("     em fila        ");

  Serial.println("Broker desconectado - as mensagens vao ser salvas em fila");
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
  doc["timestamp"] = (uint32_t)tempoAgora_posix();

  String json;

  serializeJson(doc, json);

  bool enviou = conectividade.publicar(0, json);

  if(clientEC2.connected()) {
    clientEC2.publish(TOPICO_PUB[0], json.c_str());
  }

  Serial.printf(
    "Telemetria %s: %s\n",
    enviou ? "Enviado" : "Na fila",
    json.c_str()
  );
}


void aoReceberMensagem(const char* topico, const String& mensagem) {

  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("=== NOVO COMANDO ===");

  const char* frames[] = {
    "     Mensagem!      ",
    "     Mensagem       ",
    "     Mensagem!      ",
    "     Mensagem!      "
  };

  for (int i = 0; i < 4; i++) {
    lcd.setCursor(0, 1);
    lcd.print(frames[i]);
    delay(180);
  }

  lcd.setCursor(0, 2);
  lcd.printf("%-20s", mensagem.c_str());

  Serial.printf(
    "Recebido em %s: %s\n\r",
    topico,
    mensagem.c_str()
  );

  if(clientEC2.connected()) {
    clientEC2.publish(topico, mensagem.c_str());
  }

  for(int i = 0; i < 2; i++) {

    digitalWrite(PINO_LED_VERMELHO, HIGH);
    delay(500);

    digitalWrite(PINO_LED_VERMELHO, LOW);
  }


  JsonDocument doc;

  DeserializationError erroJson = deserializeJson(doc, mensagem);


  switch(erroJson.code()) {

    case DeserializationError::Ok:
      break;

    case DeserializationError::InvalidInput:
      Serial.println("Json mal formado");
      estadoTela = TELA_PAINEL;
      tempoTrocaTela_ms = millis() - 1000;
      return;

    case DeserializationError::EmptyInput:
      Serial.println("JSON vazio ou timeout");
      estadoTela = TELA_PAINEL;
      tempoTrocaTela_ms = millis() - 1000;
      return;

    case DeserializationError::IncompleteInput:
      Serial.println("JSON incompleto");
      estadoTela = TELA_PAINEL;
      tempoTrocaTela_ms = millis() - 1000;
      return;

    case DeserializationError::NoMemory:
      Serial.println("Sem memoria");
      estadoTela = TELA_PAINEL;
      tempoTrocaTela_ms = millis() - 1000;
      return;

    case DeserializationError::TooDeep:
      Serial.println("Alinhamento acima do limite definido pela funcao");
      estadoTela = TELA_PAINEL;
      tempoTrocaTela_ms = millis() - 1000;
      return;

    default:
      Serial.println(erroJson.c_str());
      break;
  }


  if(erroJson) {
    Serial.printf("Erro no JSON: %s\n\r", erroJson.c_str());
    estadoTela = TELA_PAINEL;
    tempoTrocaTela_ms = millis() - 1000;
    return;
  }


  if(doc["command"].is<const char*>()) {

    comando = doc["command"].as<String>();

    Serial.printf("Comando recebido: %s\n\r", comando.c_str());

    comandosProjetor(comando);

  } else {

    Serial.println("Chave 'command' nao encontrada no JSON.");
  }

  estadoTela = TELA_PAINEL;
  atualizarTelaStatus();
}


time_t tempoAgora_posix() {

  time_t agora = time(nullptr);

  if(agora < TS_MINIMO) {
    return 0;
  }

  return agora;
}


void manterConexaoEC2() {

  if(!WiFi.isConnected()) {
    return;
  }

  if(!clientEC2.connected()) {

    static uint32_t ultimaTentativaEC2 = 0;

    if(millis() - ultimaTentativaEC2 >= 5000) {

      ultimaTentativaEC2 = millis();

      String idEC2 = String(CLIENT_ID) + "-websocket";

      if(clientEC2.connect(idEC2.c_str())) {

        Serial.println("Conectado Mosquitto + EC2");

        clientEC2.publish(BASE_TOPICO "/status", "online");
      }
    }

  } else {

    clientEC2.loop();
  }
}


void comandosProjetor(const String& comando) {

  if(comando == "POWER") {
    projetor.send(EPSON_CMD_POWER);
    projetorLigado = !projetorLigado;
  }

  else if(comando == "FREEZE") {
    projetor.send(EPSON_CMD_FREEZE);
  }

  else if(comando == "SILENCE_AUDIO") {
    projetor.send(EPSON_CMD_MUTE);
  }

  else if(comando == "VOLUME_UP") {
    projetor.send(EPSON_CMD_VOL_UP);
  }

  else if(comando == "VOLUME_DOWN") {
    projetor.send(EPSON_CMD_VOL_DOWN);
  }

  else if(comando == "CONTROL_ESC") {
    projetor.send(EPSON_CMD_ESC);
  }

  else if(comando == "CONTROL_ENTER") {
    projetor.send(EPSON_CMD_ENTER);
  }

  else if(comando == "CONTROL_UP") {
    projetor.send(EPSON_CMD_UP);
  }

  else if(comando == "CONTROL_DOWN") {
    projetor.send(EPSON_CMD_DOWN);
  }

  else if(comando == "CONTROL_RIGHT") {
    projetor.send(EPSON_CMD_RIGHT);
  }

  else if(comando == "CONTROL_LEFT") {
    projetor.send(EPSON_CMD_LEFT);
  }

  else if(comando == "HOME") {
    projetor.send(EPSON_CMD_HOME);
  }

  else if(comando == "MENU") {
    projetor.send(EPSON_CMD_MENU);
  }

  else if(comando == "ZOOM_IN") {
    projetor.send(EPSON_CMD_ZOOM_IN);
  }

  else if(comando == "ZOOM_OUT") {
    projetor.send(EPSON_CMD_ZOOM_OUT);
  }

  else if(comando == "HDMI") {
    projetor.send(EPSON_CMD_HDMI);
  }

  else if(comando == "COMPUTER") {
    projetor.send(EPSON_CMD_COMPUTER);
  }

  else if(comando == "USB") {
    projetor.send(EPSON_CMD_USB);
  }

  else if(comando == "LAN") {
    projetor.send(EPSON_CMD_LAN);
  }

  else if(comando == "SEARCH") {
    projetor.send(EPSON_CMD_SOURCE_SEARCH);
  }

  else if(comando == "COLOR_MODE") {
    projetor.send(EPSON_CMD_COLOR_MODE);
  }

  else if(comando == "DEFAULT") {
    projetor.send(EPSON_CMD_DEFAULT);
  }
}


void verificarBotaoBoot() {

  static uint32_t tempoInicioAperto_ms = 0;

  bool estadoBotaoBoot = digitalRead(PINO_BOOT);

  if(estadoBotaoBoot == HIGH) {

    tempoInicioAperto_ms = 0;
    return;
  }

  if(tempoInicioAperto_ms == 0) {
    tempoInicioAperto_ms = millis();
  }

  uint32_t duracaoAperto = millis() - tempoInicioAperto_ms;

  if(duracaoAperto < TEMPO_BOTAO_ABRIR_PORTAL_MS) {
    return;
  }

  if(conectividade.portalAtivo()) {
    return;
  }

  lcd.clear();
  lcd.setCursor(0, 1);
  lcd.print("  Abrindo Portal... ");

  conectividade.iniciarPortalConfiguracao(
    NOME_PORTAL,
    SENHA_PORTAL,
    TEMPO_Portal_SEG
  );
}


void verificarBotao() {

  static bool flagLigado = false;
  static bool flagDesligando = false;

  if(flagLigado == false) {

    comandosProjetor(comando);

    flagLigado = true;
    projetorLigado = true;

    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("==== COMANDO IR ====");

    const char* frames[] = {
      "Ligando projetor   ",
      "Ligando projetor.  ",
      "Ligando projetor.. ",
      "Ligando projetor..."
    };

    for (int i = 0; i < 4; i++) {
      lcd.setCursor(0, 1);
      lcd.print(frames[i]);
      delay(180);
    }

    lcd.clear();

    lcd.setCursor(0, 0);
    lcd.print("Estado do projetor:");

    lcd.setCursor(0, 1);
    lcd.print("Ligado Aguardando");

    lcd.setCursor(0, 2);
    lcd.print("Comando");

    Serial.println(flagLigado);
    Serial.println(flagDesligando);
    Serial.println("BOTAO PRESSIONADO TESTE");

  } else if(flagLigado == true && flagDesligando == false) {

    comandosProjetor(comando);

    flagDesligando = true;

    lcd.clear();

    lcd.setCursor(0, 0);
    lcd.print("Deseja desligar o");

    lcd.setCursor(0, 1);
    lcd.print("Projetor?");

    lcd.setCursor(0, 2);
    lcd.print("Confirme novamente");

    Serial.println("Botao FOI APERTADO2");

  } else if(flagLigado == true && flagDesligando == true) {

    comandosProjetor(comando);

    flagDesligando = false;
    flagLigado = false;
    projetorLigado = false;

    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("==== COMANDO IR ====");

    const char* frames[] = {
      "Desligando proj.   ",
      "Desligando proj..  ",
      "Desligando proj... ",
      "Projetor desligado!"
    };

    for (int i = 0; i < 4; i++) {
      lcd.setCursor(0, 1);
      lcd.print(frames[i]);
      delay(180);
    }

    telaInicialDisplay();

    Serial.println("Botao FOI APERTADO3");
  }
}


String pedirParaApi(String codigo) {

  HTTPClient http;

  http.begin(enderecoAPI + codigo);

  int codigoHTTP = http.GET();

  String resposta;

  if(codigoHTTP == 200) {

    resposta = http.getString();

  } else {

    Serial.printf("Deu erro. Codigo: %d\n\r", codigoHTTP);
  }

  http.end();

  return resposta;
}


// -------- HORARIO / NTP --------

void iniciarHorario() {

  configTzTime(
    FUSO_HORARIO,
    SERVIDOR_NTP_1,
    SERVIDOR_NTP_2
  );

  while(!getLocalTime(&timeinfo)) {

    Serial.println("Sincronizando horario...");

    delay(1000);
  }

  Serial.println("Horario sincronizado!");
}


void atualizarHorario() {

  if(getLocalTime(&timeinfo)) {

    int hora = timeinfo.tm_hour;
    int minuto = timeinfo.tm_min;

    Serial.printf("%02d:%02d\n", hora, minuto);
  }
}


void animacaoConectandoWiFi() {
  if (WiFi.status() == WL_CONNECTED) return;

  lcd.setCursor(0, 0);
  lcd.print("==== REDE WI-FI ====");

  const char* frames[] = {
    "     Conectando     ",
    "    #Conectando#    ",
    "   ##Conectando##   ",
    "  ###Conectando###  ",
    " ####Conectando#### ",
    "#####Conectando#####"
  };

  for (int i = 0; i < 6 && WiFi.status() != WL_CONNECTED; i++) {
    conectividade.update();
    lcd.setCursor(0, 1);
    lcd.print(frames[i]);
    Serial.print("#");
    delay(350);
  }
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