/* =============================================================================
 * main.cpp - Firmware IoT ESP32 (PlatformIO / ESP-IDF)
 * Projeto: Leitura de sensor e envio via MQTT
 * ============================================================================= */

#include <Arduino.h>
#include <WiFi.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>
#include <WebServer.h>
#include <Adafruit_Sensor.h>
#include <Adafruit_BME280.h>

#include "config.h"
#include "sensor.h"
#include "wifi_manager.h"

// Instâncias globais
WiFiClient espClient;
PubSubClient mqttClient(espClient);
WebServer server(80);  // Servidor web na porta 80
Adafruit_BME280 bme;
Sensor sensor(&bme);
WifiManager wifiManager;

// Leitura mais recente do sensor (compartilhada entre loop e servidor web)
SensorReading lastReading{0, 0, 0, false};

// Controle de tempo
unsigned long lastMsg = 0;
const unsigned long MSG_INTERVAL_MS = 5000;  // 5 segundos
unsigned long lastSensorRead = 0;
const unsigned long SENSOR_READ_INTERVAL_MS = 2000;  // mínimo 2s entre leituras

// ---------- Página HTML da interface web ----------
const char HTML_PAGE[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="pt-BR">
<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width, initial-scale=1.0">
  <title>ESP32 IoT Sensor</title>
  <style>
    * { box-sizing: border-box; margin: 0; padding: 0; }
    body { font-family: 'Segoe UI', Tahoma, Geneva, Verdana, sans-serif; background: #f0f4f8; color: #333; padding: 20px; }
    .container { max-width: 600px; margin: 0 auto; background: #fff; border-radius: 12px; padding: 30px; box-shadow: 0 4px 20px rgba(0,0,0,0.1); }
    h1 { color: #2c3e50; margin-bottom: 24px; text-align: center; }
    .card { background: #f8f9fa; border-radius: 8px; padding: 20px; margin-bottom: 20px; border: 1px solid #e9ecef; }
    .card h2 { font-size: 1.1rem; color: #6c757d; margin-bottom: 12px; text-transform: uppercase; letter-spacing: 1px; }
    .value { font-size: 2.5rem; font-weight: 700; color: #2c3e50; margin-bottom: 8px; }
    .unit { font-size: 1rem; color: #6c757d; }
    .status { display: flex; justify-content: space-between; align-items: center; padding: 12px 0; border-bottom: 1px solid #e9ecef; }
    .status:last-child { border-bottom: none; }
    .status-label { font-size: 0.95rem; color: #495057; }
    .status-value { font-weight: 600; }
    .badge { display: inline-block; padding: 4px 10px; border-radius: 12px; font-size: 0.8rem; font-weight: 600; }
    .badge-ok { background: #d4edda; color: #155724; }
    .badge-warn { background: #fff3cd; color: #856404; }
    .badge-error { background: #f8d7da; color: #721c24; }
    .refresh { text-align: center; margin-top: 24px; }
    .btn-refresh { background: #007bff; color: #fff; border: none; padding: 10px 24px; border-radius: 6px; cursor: pointer; font-size: 1rem; }
    .btn-refresh:hover { background: #0056b3; }
    .footer { text-align: center; margin-top: 30px; font-size: 0.85rem; color: #6c757d; }
  </style>
</head>
<body>
  <div class="container">
    <h1>ESP32 IoT Sensor</h1>
    <div class="card">
      <h2>Leitura do Sensor</h2>
      <div class="status">
        <span class="status-label">Temperatura</span>
        <span class="status-value" id="temp">-- °C</span>
      </div>
      <div class="status">
        <span class="status-label">Umidade</span>
        <span class="status-value" id="hum">-- %</span>
      </div>
      <div class="status">
        <span class="status-label">Pressão</span>
        <span class="status-value" id="press">-- hPa</span>
      </div>
    </div>
    <div class="card">
      <h2>Status da Conexão</h2>
      <div class="status">
        <span class="status-label">Wi-Fi</span>
        <span class="status-value" id="wifi">--</span>
      </div>
      <div class="status">
        <span class="status-label">MQTT</span>
        <span class="status-value" id="mqtt">--</span>
      </div>
      <div class="status">
        <span class="status-label">IP do ESP32</span>
        <span class="status-value" id="ip">--</span>
      </div>
      <div class="status">
        <span class="status-label">Dispositivo</span>
        <span class="status-value" id="device">--</span>
      </div>
    </div>
    <div class="refresh">
      <button class="btn-refresh" onclick="location.reload()">Atualizar</button>
    </div>
    <div class="footer">
      ESP32 IoT Sensor Firmware · Atualiza a cada 5s
    </div>
  </div>
  <script>
    async function carregarDados() {
      try {
        const res = await fetch('/api/sensor');
        const data = await res.json();
        document.getElementById('temp').textContent = data.temperature !== undefined ? data.temperature.toFixed(2) + ' °C' : '-- °C';
        document.getElementById('hum').textContent = data.humidity !== undefined ? data.humidity.toFixed(2) + ' %' : '-- %';
        document.getElementById('press').textContent = data.pressure !== undefined ? data.pressure.toFixed(2) + ' hPa' : '-- hPa';
        document.getElementById('device').textContent = data.device_id || '--';
      } catch (e) {
        console.error('Erro ao carregar dados:', e);
      }
    }
    carregarDados();
    setInterval(carregarDados, 5000);
  </script>
</body>
</html>
)rawliteral";

// ---------- Handlers do servidor web ----------
void handleRoot() {
  String ip = WiFi.localIP().toString();
  String html = String(HTML_PAGE);
  server.send(200, "text/html", html);
}

void handleApiSensor() {
  StaticJsonDocument<256> doc;
  doc["device_id"] = DEVICE_ID;
  doc["temperature"] = lastReading.temperature;
  doc["humidity"] = lastReading.humidity;
  doc["pressure"] = lastReading.pressure;
  doc["valid"] = lastReading.valid;
  doc["rssi"] = WiFi.RSSI();
  doc["uptime_ms"] = millis();
  doc["wifi_connected"] = WiFi.status() == WL_CONNECTED;
  doc["mqtt_connected"] = mqttClient.connected();

  String response;
  serializeJson(doc, response);
  server.send(200, "application/json", response);
}

void handleNotFound() {
  server.send(404, "text/plain", "Não encontrado");
}

void mqttCallback(char* topic, byte* payload, unsigned int length) {
  Serial.print("Mensagem MQTT recebida [");
  Serial.print(topic);
  Serial.print("]: ");
  for (unsigned int i = 0; i < length; i++) {
    Serial.print((char)payload[i]);
  }
  Serial.println();
}

void reconnectMQTT() {
  while (!mqttClient.connected()) {
    Serial.print("Tentando conectar MQTT...");
    String clientId = "ESP32Client-" + String((uint32_t)ESP.getEfuseMac(), HEX);
    if (mqttClient.connect(clientId.c_str(), MQTT_USER, MQTT_PASS)) {
      Serial.println("conectado");
      mqttClient.publish(MQTT_TOPIC_STATUS, "online");
      mqttClient.subscribe(MQTT_TOPIC_CMD);
    } else {
      Serial.print("falhou, rc=");
      Serial.print(mqttClient.state());
      Serial.println(" tentando novamente em 5s");
      delay(5000);
    }
  }
}

void setup() {
  Serial.begin(115200);
  delay(500);

  Serial.println("\n=== Iniciando ESP32 IoT Sensor ===");

  // Inicializa sensor
  if (!sensor.begin()) {
    Serial.println("ERRO: Sensor BME280 não encontrado! Verifique a ligação I2C.");
    while (1) delay(10);
  }
  Serial.println("Sensor BME280 inicializado.");

  // Conecta Wi-Fi
  wifiManager.connect(WIFI_SSID, WIFI_PASS);

  // Configura MQTT
  mqttClient.setServer(MQTT_BROKER, MQTT_PORT);
  mqttClient.setCallback(mqttCallback);

  // Configura servidor web
  server.on("/", handleRoot);
  server.on("/api/sensor", handleApiSensor);
  server.onNotFound(handleNotFound);
  server.begin();
  Serial.println("Servidor web iniciado na porta 80");
  Serial.print("Acesse: http://");
  Serial.println(WiFi.localIP());
}

void loop() {
  // Mantém conexões ativas
  if (WiFi.status() != WL_CONNECTED) {
    wifiManager.reconnect();
  }
  if (!mqttClient.connected()) {
    reconnectMQTT();
  }
  mqttClient.loop();

  // Atende requisições do servidor web
  server.handleClient();

  // Leitura periódica do sensor
  unsigned long now = millis();
  if (now - lastSensorRead > SENSOR_READ_INTERVAL_MS) {
    lastSensorRead = now;

    SensorReading reading = sensor.read();
    if (reading.valid) {
      lastReading = reading;

      // Publica via MQTT
      if (mqttClient.connected()) {
        StaticJsonDocument<256> doc;
        doc["device_id"] = DEVICE_ID;
        doc["temperature"] = reading.temperature;
        doc["humidity"] = reading.humidity;
        doc["pressure"] = reading.pressure;
        doc["rssi"] = WiFi.RSSI();
        doc["uptime_ms"] = millis();

        char payload[256];
        size_t n = serializeJson(doc, payload);
        mqttClient.publish(MQTT_TOPIC_TELEMETRY, payload, n);
        Serial.printf("Telemetria enviada: %.2f°C, %.2f%%, %.2fhPa\n",
                      reading.temperature, reading.humidity, reading.pressure);
      }
    } else {
      Serial.println("Leitura de sensor inválida.");
    }
  }

  delay(10);
}