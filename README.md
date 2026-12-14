# BME280 + Wi-Fi + MQTT + Interface Web (ESP-IDF / PlatformIO)

Firmware para ESP32 que le um sensor BME280 (temperatura, umidade e pressão),
conecta via Wi-Fi, publica os dados em um broker MQTT e disponibiliza uma
interface web acessível pelo navegador via IP do ESP32.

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
| BME280 SDA | GPIO 21    |
| BME280 SCL | GPIO 22    |
| BME280 VCC | 3.3V       |
| BME280 GND | GND        |

O BME280 se comunica via I2C. Os pinos padrão são SDA=GPIO21 e SCL=GPIO22 (ajustáveis em `include/config.h`).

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

## Interface Web

Após conectar o ESP32 ao Wi-Fi, o servidor web inicia automaticamente na porta 80.

1. Abra o monitor serial (`pio device monitor`) para ver o IP atribuído ao ESP32:
   ```
   Servidor web iniciado na porta 80
   Acesse: http://192.168.1.XX
   ```
2. Abra o navegador e acesse: `http://<IP_DO_ESP32>`
3. Você verá temperatura, umidade, pressão, status Wi-Fi/MQTT e IP do dispositivo.
4. Endpoint JSON disponível em: `http://<IP_DO_ESP32>/api/sensor`

## Funcionamento

1. `setup()` inicializa o GPIO do sensor BME280.
2. Inicializa Wi-Fi como estacao (STA) e conecta ao AP configurado.
3. Inicializa o cliente MQTT e conecta ao broker.
4. A cada 2 segundos:
   - Le o BME280.
   - Atualiza `lastReading` compartilhado.
   - Publica via MQTT se conectado.
5. `loop()` chama `server.handleClient()` para atender requisições HTTP.

## Tratamento de erros

- BME280: sensor não encontrado → loop infinito com mensagem de erro.
- Leitura inválida (NaN) → log de erro, não publica.
- Wi-Fi: desconexão → retentativa automática.
- MQTT: falha de conexão → reconexão com retry a cada 5s.

## Particoes

Definidas em `partitions.csv`:

| Nome     | Tipo    | Subtipo | Offset  | Tamanho |
|----------|---------|---------|---------|---------|
| nvs      | data    | nvs     | 0x9000  | 0x4000  |
| phy_init | data    | phy     | 0xd000  | 0x1000  |
| factory  | app     | factory | 0x10000 | 0x1M    |