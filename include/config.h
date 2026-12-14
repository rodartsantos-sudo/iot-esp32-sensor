#ifndef CONFIG_H
#define CONFIG_H

/* =============================================================================
 * config.h - Configurações de rede e MQTT
 * Copie este arquivo para config_local.h e ajuste os valores sensíveis.
 * ============================================================================= */

// Wi-Fi
#define WIFI_SSID     "SUA_REDE_WIFI"
#define WIFI_PASS     "SUA_SENHA_WIFI"

// MQTT
#define MQTT_BROKER   "broker.hivemq.com"
#define MQTT_PORT     1883
#define MQTT_USER     ""
#define MQTT_PASS     ""

// Tópicos MQTT
#define DEVICE_ID     "esp32-sensor-01"
#define MQTT_TOPIC_TELEMETRY "iot/esp32/" DEVICE_ID "/telemetry"
#define MQTT_TOPIC_STATUS    "iot/esp32/" DEVICE_ID "/status"
#define MQTT_TOPIC_CMD       "iot/esp32/" DEVICE_ID "/cmd"

// Pinos I2C do sensor (ajuste conforme placa)
#define I2C_SDA_PIN 21
#define I2C_SCL_PIN 22

#endif // CONFIG_H