# DHT22 + Wi-Fi + MQTT (ESP-IDF / PlatformIO)

Firmware para ESP32 que le um sensor DHT22 (temperatura e umidade),
conecta via Wi-Fi e publica os dados em um broker MQTT usando a pilha nativa
ESP-IDF (sem dependencias Arduino).

## Estrutura do projeto

```
.
├── platformio.ini          # Configuracao PlatformIO
├── CMakeLists.txt          # Build ESP-IDF (nivel raiz)
├── components/
│   └── main/
│       └── CMakeLists.txt  # Registro de fontes do componente
├── include/
│   ├── dht22.h             # Driver DHT22
│   └── wifi_mqtt.h         # Wi-Fi + MQTT
├── partitions.csv          # Tabela de particoes
├── sdkconfig.defaults      # Configuracoes padrao do SDK
├── README.md               # Este arquivo
└── src/
    ├── main.c              # app_main (ponto de entrada)
    ├── dht22.c             # Driver DHT22
    └── wifi_mqtt.c         # Pilha Wi-Fi + MQTT
```

## Hardware

| Componente | Pino ESP32 |
|------------|------------|
| DHT22 DATA | GPIO 4     |
| DHT22 VCC  | 3.3V       |
| DHT22 GND  | GND        |

O DHT22 requer um pull-up de 4.7k–10k entre DATA e VCC (o codigo habilita
o pull-up interno do GPIO, mas um pull-up externo e recomendado).

## Configuracao

Edite `sdkconfig.defaults` (ou use `idf.py menuconfig`) para definir:

- `CONFIG_ESP_WIFI_SSID` — SSID da rede Wi-Fi
- `CONFIG_ESP_WIFI_PASSWORD` — senha Wi-Fi
- `CONFIG_MQTT_BROKER_URI` — URI do broker MQTT (p.ex. `mqtt://test.mosquitto.org`)
- `CONFIG_MQTT_TOPIC_SENSOR` — topico de publicacao (p.ex. `sensores/dht22`)

## Build e upload

```bash
# Build
pio run

# Upload para o ESP32
pio run -t upload

# Monitor serial
pio device monitor
```

## Funcionamento

1. `app_main()` inicializa o GPIO do DHT22.
2. Inicializa Wi-Fi como estacao (STA) e conecta ao AP configurado.
3. Inicializa o cliente MQTT e conecta ao broker.
4. A cada 30 segundos:
   - Le o DHT22 (com ate 3 tentativas e validacao de checksum).
   - Monta um payload JSON: `{"temperature":23.5,"humidity":45.2,"valid":true}`.
   - Publica no topico MQTT configurado.

## Tratamento de erros

- DHT22: timeouts de nivel, falha de bits, checksum invalido → ate 3 retentativas.
- Wi-Fi: desconexão → retentativa automatica (max. `WIFI_MAX_RETRY`).
- MQTT: falha de publicacao → log de erro, continua no proximo ciclo.
- NVS: sem paginas livres → formata e reinicializa.

## Particoes

Definidas em `partitions.csv`:

| Nome     | Tipo    | Subtipo | Offset  | Tamanho |
|----------|---------|---------|---------|---------|
| nvs      | data    | nvs     | 0x9000  | 0x4000  |
| phy_init | data    | phy     | 0xd000  | 0x1000  |
| factory  | app     | factory | 0x10000 | 0x1M    |