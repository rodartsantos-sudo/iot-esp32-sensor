#include "wifi_manager.h"

void WifiManager::connect(const char* ssid, const char* pass) {
  WiFi.begin(ssid, pass);
  Serial.print("Conectando Wi-Fi");
  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 40) {
    delay(500);
    Serial.print(".");
    attempts++;
  }
  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\nWi-Fi conectado! IP: " + WiFi.localIP().toString());
  } else {
    Serial.println("\nFalha ao conectar Wi-Fi.");
  }
}

void WifiManager::reconnect() {
  if (WiFi.status() != WL_CONNECTED) {
    WiFi.reconnect();
    delay(1000);
  }
}