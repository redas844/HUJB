#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <PubSubClient.h>

// --- Configurações da Rede ---
const char* WIFI_SSID     = "Visitantes-HUJB";
const char* WIFI_PASSWORD = "";

// --- Configurações do HiveMQ Cloud ---
const char* MQTT_BROKER   = "f27157bcbace4d41b859e6c19ac00451.s1.eu.hivemq.cloud"; 
const int   MQTT_PORT     = 8883; 
const char* MQTT_USER     = "reidner";
const char* MQTT_PASS     = "Z@baleta2026";

// --- Tópicos MQTT ---
const char* TOPIC_NIVEL_NUM = "caixa_agua/nivel/porcentagem";

// --- Pinos do Sensor AJ-SR04M ---
const int PIN_TRIG = 26;
const int PIN_ECHO = 25;

// --- Calibração das Distâncias (em centímetros) ---
const int DISTANCIA_MAX_VAZIA = 290; // 0%
const int DISTANCIA_MIN_CHEIA = 76;  // 100%
const float ZONA_CEGA_MINIMA   = 25.0; // Ponto cego do sensor //ADICIONEI ESSE PONTO CEDO, PODENDO AUMENTAR

WiFiClientSecure espClient;
PubSubClient client(espClient);

int ultimoNivelEnviado = -1;

unsigned long ultimoTempoLeitura = 0;
const unsigned long INTERVALO_LEITURA_MS = 5000; // Lê a cada 60 segundos

void setupWiFi() {
  delay(10);
  Serial.print("Conectando ao Wi-Fi: ");
  Serial.println(WIFI_SSID);
  
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\n[OK] Wi-Fi Conectado!");
}

float lerDistanciaCm() {
  digitalWrite(PIN_TRIG, LOW);
  delayMicroseconds(4);
  digitalWrite(PIN_TRIG, HIGH);
  delayMicroseconds(10);
  digitalWrite(PIN_TRIG, LOW);

  long duracao = pulseIn(PIN_ECHO, HIGH, 30000); // Timeout de 30ms

  if (duracao == 0) return -1.0;

  return (duracao * 0.0343) / 2.0;
}

void ordenarVetor(float arr[], int tamanho) {
  for (int i = 0; i < tamanho - 1; i++) {
    for (int j = 0; j < tamanho - i - 1; j++) {
      if (arr[j] > arr[j + 1]) {
        float temp = arr[j];
        arr[j] = arr[j + 1];
        arr[j + 1] = temp;
      }
    }
  }
}

int calcularNivelPorcentagem() {
  float amostras[7];
  int leiturasValidas = 0;

  for (int i = 0; i < 7; i++) {
    float dist = lerDistanciaCm();
    
    // Ignora leituras dentro da zona cega (< 25cm) ou sem eco
    if (dist >= ZONA_CEGA_MINIMA && dist <= 450.0) {
      amostras[leiturasValidas] = dist;
      leiturasValidas++;
    }
    delay(40); // Tempo para o som dissipar dentro da caixa/tubo
  }

  if (leiturasValidas < 3) {
    Serial.println("[ERRO] Ruído ou falha na leitura do ultrassom.");
    return -1;
  }

  ordenarVetor(amostras, leiturasValidas);

  // Pega a mediana das leituras
  float distanciaFiltrada = amostras[leiturasValidas / 2];

  // Cálculo da porcentagem
  float pct = (float)(DISTANCIA_MAX_VAZIA - distanciaFiltrada) * 100.0 / (DISTANCIA_MAX_VAZIA - DISTANCIA_MIN_CHEIA);

  if (pct < 0) pct = 0;
  if (pct > 100) pct = 100;

  Serial.printf("[AJ-SR04M] Distância: %.1f cm | Calculado: %.0f%%\n", distanciaFiltrada, pct);

  return (int)round(pct);
}

void processarEEnviarNivel(int nivelAtual) {
  if (nivelAtual < 0) {
    Serial.println("[AVISO] Leitura inválida descartada. Aguardando próxima leitura.");
    return;
  }

  // Envia via MQTT apenas se o valor mudou
  if (nivelAtual != ultimoNivelEnviado) {
    ultimoNivelEnviado = nivelAtual;

    String payload = String(nivelAtual);
    Serial.println(">>> Enviando ao MQTT (Retained): " + payload + "%");

    // Publica no broker com retentividade ativa (true)
    client.publish(TOPIC_NIVEL_NUM, payload.c_str(), true);
  }
}

void reconnect() {
  while (!client.connected()) {
    Serial.print("Conectando ao HiveMQ Cloud...");
    String clientId = "ESP32_CaixaAgua_";
    clientId += String(random(0xffff), HEX);
    
    if (client.connect(clientId.c_str(), MQTT_USER, MQTT_PASS)) {
      Serial.println("\n[OK] Conectado!");
    } else {
      delay(2000);
    }
  }
}

void setup() {
  Serial.begin(115200);
  delay(1000);

  pinMode(PIN_TRIG, OUTPUT);
  pinMode(PIN_ECHO, INPUT);

  setupWiFi();
  espClient.setInsecure();
  client.setServer(MQTT_BROKER, MQTT_PORT);
}

void loop() {
  if (!client.connected()) {
    reconnect();
  }
  client.loop();

  unsigned long tempoAtual = millis();
  if (tempoAtual - ultimoTempoLeitura >= INTERVALO_LEITURA_MS) {
    ultimoTempoLeitura = tempoAtual;

    int nivelAtual = calcularNivelPorcentagem();
    processarEEnviarNivel(nivelAtual);
  }
}