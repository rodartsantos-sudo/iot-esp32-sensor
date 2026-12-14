/* =============================================================================
 * main.cpp - Firmware IoT ESP32 (PlatformIO / ESP-IDF)
 * Projeto: Leitura de sensor e envio via MQTT
 * ============================================================================= */

#include <Arduino.h>
#include <WiFi.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>
#include <Adafruit_Sensor.h>
#include <Adafruit_BME280.h>

#include "config.h"
#include "sensor.h"
#include "wifi_manager.h"

// Instâncias globais
WiFiClient espClient;
PubSubClient mqttClient(espClient);
Adafruit_BME280 bme;
Sensor sensor(&bme);
WifiManager wifiManager;

// Controle de tempo
unsigned long lastMsg = 0;
const unsigned long MSG_INTERVAL_MS = 5000;  // 5 segundos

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

  // Envia leitura periodicamente
  unsigned long now = millis();
  if (now - lastMsg > MSG_INTERVAL_MS) {
    lastMsg = now;

    SensorReading reading = sensor.read();
    if (reading.valid) {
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
    } else {
      Serial.println("Leitura de sensor inválida.");
    }
  }

  delay(10);
}