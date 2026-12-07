#include <Arduino.h>
#include <ConectividadeESP32.h>
#include <ArduinoJson.h>
#include <time.h>
#include <LiquidCrystal_I2C.h>
#include <EpsonIR.h>

void iniciarConexao();
time_t tempoAgora_posix();
void verificarBotao();
void enviarTelemetria();

void aoConectarWiFi();
void aoDesconectarWiFi();
void aoSalvarPortal(const String&);
void aoConectarMQTT();
void aoDesconectarMQTT();
void aoReceberMensagem(const char* topico, const String& mensagem);
void confirmarRecebimentoMensagem(const char* id, bool ok, const String& texto);




// --------Portal---------
#define NOME_PORTAL "Portal_DK"       // Nome da rede para configurar o WiFi
#define SENHA_PORTAL nullptr               // Ponteiro vazio -> sem senha
const uint8_t QNT_FALHAS_ABRIR_PORTAL = 3; //tentativas de conexao para abrir o portal autimaticamente
const uint8_t TEMPO_Portal_SEG = 120;

// ---------AWS IOT CORE------------
#define BROKER "a6pav3ztqx9y6-ats.iot.us-east-1.amazonaws.com"
#define PORTA_BROKER 8883
#define CLIENT_ID "esp32-DK"
#define BASE_TOPICO "senai134/donkeyKong/projetores"
#define CERT_CA "/certs/AmazonRootCA1.pem"
#define CERT_DISPOSITIVO "/certs/certificate.pem.crt"
#define CERT_CHAVE "/certs/private.pem.key"


const uint32_t INTERVALO_ENVIO_MS = 5000LU;

//--------Relogio-----------
#define FUSO_HORARIO "<-03>3"
#define SERVIDOR_NTP_1 "pool.ntp.org"
#define SERVIDOR_NTP_2 "time.google.com"
const time_t TS_MINIMO = 1767225600LL; //* 1.767.225.600 -> 01/01/2026 00:00


//---TOPICOS GLOBAIS(a biblioteca so guarda o endereco)----
const char* TOPICO_PUB[]= {BASE_TOPICO "/telemetria", //*indice 0 -> envia dados
  BASE_TOPICO "/resposta" //* indice 1 -> confirma o comando
};

const char* TOPICO_SUB[] = {
  BASE_TOPICO "/comando"    //* indice 0 -> recebe o comando
};

//* Informa a biblioteca sobre onde estao os topicos e suas quantidades
ConfigTopicos topicos = {TOPICO_PUB,2, TOPICO_SUB,1};

//---------------- PROJETOR ----------------------
#define IR_TX_PIN 4
//* Construtor do projetor
EpsonIR projector(IR_TX_PIN);

//-------------- LCD -----------------
LiquidCrystal_I2C lcd(0x27,20,4);

// ----------HARDWARE---------
const int PINO_BOOT = 0;
const uint8_t TEMPO_BOTAO_ABRIR_PORTAL_MS = 3000;  //quando o botao for apertado por 3s abre o portal

void inicioConexao();

void setup() {
  Serial.begin(115200);
  lcd.init();
  lcd.backlight();
  pinMode(PINO_BOOT, INPUT_PULLUP);
  inicioConexao();
}

void loop() {
  conectividade.update();
  verificarBotao();
  static uint32_t ultimoEnvio_ms = 0;
  if(millis() - ultimoEnvio_ms > INTERVALO_ENVIO_MS){
    ultimoEnvio_ms = millis();
    enviarTelemetria();
  }

}

void inicioConexao() {
  conectividade.definirPortalAutomatico(true,NOME_PORTAL,SENHA_PORTAL,QNT_FALHAS_ABRIR_PORTAL);
  // Registra a funcao qe a biblioteca chama quando algum clica em "Salvar e conectar" na pagina do portal
  conectividade.registrarCallbackPortalSalvo(aoSalvarPortal);
  //Registra a funcao chamada toda vez que o WiFi conecta
  conectividade.registrarCallbackWiFiConectado(aoConectarWiFi);
  //Registra a funcao chamada quando a conexao que exisitia cai
  conectividade.registrarCallbackWiFiDesconectado(aoDesconectarWiFi);
  // Registra a funcao chamada quando o MQTT eh conectado
  conectividade.registrarCallbackMQTTConectado(aoConectarMQTT);
  // Registra a funcao chamada quando o MQTT eh desconectado
  conectividade.registrarCallbackMQTTDesconectado(aoDesconectarMQTT);

  conectividade.configurarStatus(BASE_TOPICO "/status");

  ConfigAWS configuracaoAWS = {BROKER,PORTA_BROKER,CLIENT_ID,CERT_CA,CERT_DISPOSITIVO,CERT_CHAVE};
  conectividade.beginAWS(WIFI_SALVO,configuracaoAWS, topicos);

  conectividade.registrarCallbackMensagem(aoReceberMensagem);
}

void aoSalvarPortal(const String& ssid){
  Serial.printf("Rede selecionada: %s\n\r",ssid.c_str());
}

void aoConectarWiFi(){
  Serial.printf("Conectado a %s - IP %s\n\r", conectividade.ssidAtual().c_str(), WiFi.localIP().toString().c_str());

  configTzTime(FUSO_HORARIO, SERVIDOR_NTP_1, SERVIDOR_NTP_2);
}

void aoDesconectarWiFi(){
  Serial.println("WiFi desconectado - tentando reconectar.");
}

void aoConectarMQTT(){
  Serial.printf("Conectado ao broker %s:%d comp %s", BROKER, PORTA_BROKER, CLIENT_ID);
}

void aoDesconectarMQTT(){
  Serial.println("Broker desconectado - as mensagens vao ser salvas em fila");
}

void enviarTelemetria(){
  static uint16_t sequencia = 0;
  JsonDocument doc;
  doc["dispositivo"] = CLIENT_ID;
  doc["seq"] = sequencia++;
  doc["temperatura"] = 35.4;
  doc["rssi"] = WiFi.RSSI(); //* Sinal da rede WiFi do ESP32
  doc["timestamp"] = (uint32_t)tempoAgora_posix();

  String json;
  serializeJson(doc,json);

  bool enviou = conectividade.publicar(0,json); //* publica no topico do indice 0
  Serial.printf("Telemetria %s: %s\n",enviou ? "Enviado" : "Na fila", json.c_str());
}

void aoReceberMensagem(const char* topico, const String& mensagem){
  Serial.printf("Recebido em %s: %s\n\r", topico,mensagem.c_str());
}

time_t tempoAgora_posix(){
  time_t agora = time(nullptr);

   if(agora < TS_MINIMO) return 0;

    return agora;

}

void verificarBotao(){
 static uint32_t tempoInicioAperto_ms = 0;
 bool estadoBotaoBoot = digitalRead(PINO_BOOT);
 if(estadoBotaoBoot == HIGH){
  tempoInicioAperto_ms = 0;
  return;
 }

 if(tempoInicioAperto_ms == 0){
  tempoInicioAperto_ms = millis();
 }

 uint32_t duracaoAperto = millis() - tempoInicioAperto_ms;
 if(duracaoAperto < TEMPO_BOTAO_ABRIR_PORTAL_MS){
    return;
 }

 if(conectividade.portalAtivo()){
  return;
 }

 conectividade.iniciarPortalConfiguracao(NOME_PORTAL,SENHA_PORTAL,TEMPO_Portal_SEG);

}
