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


// --------Portal---------
#define NOME_PORTAL "Portal_DK"       // Nome da rede para configurar o WiFi
#define SENHA_PORTAL nullptr               // Ponteiro vazio -> sem senha
const uint8_t QNT_FALHAS_ABRIR_PORTAL = 3; //tentativas de conexao para abrir o portal autimaticamente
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
EpsonIR projetor(IR_TX_PIN);

String comando = "";

//------------- BOTAO ----------------
Botao PINO_BUTTON(5);

//-------------- LCD -----------------
LiquidCrystal_I2C lcd(0x27,20,4);

// ----------HARDWARE---------
const int PINO_BOOT = 0;
const int PINO_LED_VERMELHO = 6;
const int PINO_LED_VERDE = 7;
const uint8_t TEMPO_BOTAO_ABRIR_PORTAL_MS = 3000;  //quando o botao for apertado por 3s abre o portal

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
  inicioConexao();
  clientEC2.setServer(ec2_ip, ec2_porta);
  telaInicialDisplay();
}

void loop() {
  conectividade.update();
  PINO_BUTTON.atualizar();
  manterConexaoEC2();
  if(PINO_BUTTON.pressionou()) verificarBotao();
  verificarBotaoBoot();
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
  
  conectividade.registrarCallbackMensagem(aoReceberMensagem);
  
  ConfigAWS configuracaoAWS = {BROKER,PORTA_BROKER,CLIENT_ID,CERT_CA,CERT_DISPOSITIVO,CERT_CHAVE};
  conectividade.beginAWS(WIFI_SALVO,configuracaoAWS, topicos);
  

  uint32_t ultimoPisca = 0;
  while(!WiFi.isConnected()){
    conectividade.update();       // Essencial para o portal e reconexão funcionarem
    verificarBotaoBoot();         // Permite abrir o portal pelo botão mesmo antes de conectar
    
    if(millis() - ultimoPisca >= 500){
      ultimoPisca = millis();
      digitalWrite(PINO_LED_VERDE, !digitalRead(PINO_LED_VERDE));
    }
    delay(10); // Evita reiniciar o ESP32 por Watchdog Timer
  }
  digitalWrite(PINO_LED_VERDE, LOW);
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
  digitalWrite(PINO_LED_VERDE,HIGH);
  Serial.printf("Conectado ao broker %s:%d comp %s", BROKER, PORTA_BROKER, CLIENT_ID);
}

void aoDesconectarMQTT(){
  Serial.println("Broker desconectado - as mensagens vao ser salvas em fila");
}

void enviarTelemetria(){
  static uint16_t sequencia = 0;
  JsonDocument doc;
  doc["esp_automatizado"] = "esp-conectado";
  doc["dispositivo"] = CLIENT_ID;
  doc["seq"] = sequencia++;
  doc["temperatura"] = 35.4;
  doc["rssi"] = WiFi.RSSI(); //* Sinal da rede WiFi do ESP32
  doc["timestamp"] = (uint32_t)tempoAgora_posix();

  String json;
  serializeJson(doc,json);

  bool enviou = conectividade.publicar(0,json); //* publica no topico do indice 0

  if(clientEC2.connected()){
    clientEC2.publish(TOPICO_PUB[0], json.c_str());
  }

  Serial.printf("Telemetria %s: %s\n",enviou ? "Enviado" : "Na fila", json.c_str());
}

void aoReceberMensagem(const char* topico, const String& mensagem){
  Serial.printf("Recebido em %s: %s\n\r", topico,mensagem.c_str());

  if(clientEC2.connected()){
    clientEC2.publish(topico, mensagem.c_str());
  }

  for(int i = 0 ; i < 2; i++){
    digitalWrite(PINO_LED_VERMELHO,HIGH);
    delay(500);
    digitalWrite(PINO_LED_VERMELHO,LOW);
  }

  JsonDocument doc;
  DeserializationError erroJson = deserializeJson(doc, mensagem );

   switch(erroJson.code()){
    case DeserializationError :: Ok: break;;
    case DeserializationError::InvalidInput: Serial.println("Json mal formado"); return;
    case DeserializationError :: EmptyInput : Serial.println("JSON vazio ou timeout"); return;
    case DeserializationError::IncompleteInput: Serial.println("JSON incompleto"); return;
    case DeserializationError :: NoMemory : Serial.println("Sem memoriat"); return;
    case DeserializationError:: TooDeep : Serial.println("Alinhamento acima do limite definido pela funcao"); return;

    default: Serial.println(erroJson.c_str()); break;
 
  }

  if (erroJson) {
    Serial.printf("Erro no JSON: %s\n\r", erroJson.c_str());
    return;
  }

  if (doc["command"].is<const char*>()) {
    comando = doc["command"].as<String>(); // Copia o texto de forma segura para a String global
    Serial.printf("Comando recebido: %s\n\r", comando.c_str());
    
    comandosProjetor(comando); // Executa o comando IR imediatamente ao receber
  } else {
    Serial.println("Chave 'command' nao encontrada no JSON.");
  }
}

time_t tempoAgora_posix(){
  time_t agora = time(nullptr);

   if(agora < TS_MINIMO) return 0;

    return agora;

}

void manterConexaoEC2(){
  if(!WiFi.isConnected()) return;

  if(!clientEC2.connected()){
    static uint32_t ultimaTentativaEC2 = 0;
    if(millis() - ultimaTentativaEC2 >= 5000) { //Tenta a cada 5s
	ultimaTentativaEC2 = millis();
	String idEC2 = String (CLIENT_ID) + "-websocket";
	if(clientEC2.connect(idEC2.c_str())) {
	  Serial.println("Conectado Mosquitto + EC2");
	  clientEC2.publish(BASE_TOPICO "/status", "online");
	}
    }
  } else {
     clientEC2.loop();
  }
}

void comandosProjetor(const String& comando){
  if(comando == "POWER"){
    
    projetor.send(EPSON_CMD_POWER);
  }
  else if(comando == "FREEZE"){
    projetor.send(EPSON_CMD_FREEZE);
  }
  else if(comando == "SILENCE_AUDIO"){
    projetor.send(EPSON_CMD_MUTE);
  }
  else if(comando == "VOLUME_UP"){
    projetor.send(EPSON_CMD_VOL_UP);
  }
  else if(comando == "VOLUME_DOWN"){
    projetor.send(EPSON_CMD_VOL_DOWN);
  }
  else if(comando == "CONTROL_ESC"){
    projetor.send(EPSON_CMD_ESC);
  }
  else if(comando == "CONTROL_ENTER"){
    projetor.send(EPSON_CMD_ENTER);
  }
  else if(comando == "CONTROL_UP"){
    projetor.send(EPSON_CMD_UP);
  }
  else if(comando == "CONTROL_DOWN"){
    projetor.send(EPSON_CMD_DOWN);
  }
  else if(comando == "CONTROL_RIGHT"){
    projetor.send(EPSON_CMD_RIGHT);
  }
  else if(comando == "CONTROL_LEFT"){
    projetor.send(EPSON_CMD_LEFT);
  }
  else if(comando == "HOME"){
    projetor.send(EPSON_CMD_HOME);
  }
  else if(comando == "MENU"){
    projetor.send(EPSON_CMD_MENU);
  }
   else if(comando == "ZOOM_IN"){
    projetor.send(EPSON_CMD_ZOOM_IN);
  }
  else if(comando == "ZOOM_OUT"){
    projetor.send(EPSON_CMD_ZOOM_OUT);
  }
  else if(comando == "HDMI"){
    projetor.send(EPSON_CMD_HDMI);
  }
  else if(comando == "COMPUTER"){
    projetor.send(EPSON_CMD_COMPUTER);
  }
   else if(comando == "USB"){
    projetor.send(EPSON_CMD_USB);
  }
  else if(comando == "LAN"){
    projetor.send(EPSON_CMD_LAN);
  }
  else if(comando == "SEARCH"){
    projetor.send(EPSON_CMD_SOURCE_SEARCH);
  }
  else if(comando == "COLOR_MODE"){
    projetor.send(EPSON_CMD_COLOR_MODE);
  }
   else if(comando == "DEFAULT"){
    projetor.send(EPSON_CMD_DEFAULT);
  }
}

void verificarBotaoBoot(){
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

void verificarBotao(){
//  static uint32_t tempoInicioAperto_ms = 0;
//  bool estadoBotao = digitalRead(PINO_BUTTON);
//  if(estadoBotao == HIGH){
//   tempoInicioAperto_ms = 0;
//   return;
//  }

//  if(tempoInicioAperto_ms == 0){
//   tempoInicioAperto_ms = millis();
//  }

//  uint32_t duracaoAperto = millis() - tempoInicioAperto_ms;
//  if(duracaoAperto > 1){
//   comandosProjetor("POWER");
//  }   
    static bool flagLigado = false;
    static bool flagDesligando = false;
    
    if(flagLigado == false)
    {
      comandosProjetor(comando);
      flagLigado = true;
      lcd.clear();
      lcd.setCursor(0,0);
      lcd.print("Estado do projetor:");
      lcd.setCursor(0,1);
      lcd.print("Ligado Aguardando");
      lcd.setCursor(0,2);
      lcd.print("Comando");
      Serial.println(flagLigado);
      Serial.println(flagDesligando);
      Serial.println("BOTAO PRESSIONADO TESTE");

  }else
  if(flagLigado == true)
  {
    comandosProjetor(comando);
    flagDesligando = true;
    lcd.clear();
    lcd.setCursor(0,0);
    lcd.print("Deseja desligar o");
    lcd.setCursor(0,1);
    lcd.print("Projetor?");
    lcd.setCursor(0,2);
    lcd.print("Confirme novamente");
    Serial.println("Botao FOI APERTADO2");

  }else
  if(flagLigado == true && flagDesligando == true)
  {
    comandosProjetor(comando);
    flagDesligando = false;
    flagLigado = false;
    telaInicialDisplay();
    Serial.println("Botao FOI APERTADO3");

  }

}

String pedirParaApi(String codigo){
    HTTPClient http;
    http.begin(enderecoAPI + codigo);

    int codigoHTTP = http.GET(); //* Retorna o codigo HTTP ex.:200 -> OK ou 404 -> Not found

    String resposta;

    if(codigoHTTP == 200){
        resposta = http.getString();//* Retorna o conteudo HTML da pagina
    }
    else {
        Serial.printf("Deu erro. Codigo: %d\n\r",codigoHTTP );
    }
    http.end();
    return resposta;
}

void telaInicialDisplay()
{
  lcd.clear();
  lcd.setCursor(0,0);
  lcd.print("Estado do projetor:");
  lcd.setCursor(0,1);
  lcd.print("Desligado Aguardando");
  lcd.setCursor(0,2);
  lcd.print("Comando");
}

