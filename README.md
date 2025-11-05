# MQTT-Arduino-Code-for-Temp-and-Humidity
Simple IoT temperature and humidity monitor using ESP32 and MQTT.
This project demonstrates a simple Internet of Things (IoT) setup that measures temperature and humidity using a DHT11 sensor connected to an ESP32 microcontroller. The sensor data is transmitted via Wi-Fi and published to a local Mosquitto MQTT broker. The data can be viewed in MQTT Explorer, analyzed using Wireshark, or displayed through a basic ESP32 web page.

🧩 Features

Reads temperature and humidity from DHT11 (or DHT22)

Connects to a local Wi-Fi network

Publishes readings to an MQTT topic using Mosquitto Broker

Displays live readings on a simple local web page

Supports non-blocking MQTT reconnection

Compatible with MQTT Explorer and Wireshark for verification

⚙️ Hardware Requirements

ESP32 Development Board

DHT11 or DHT22 Sensor

Breadboard and jumper wires

Wi-Fi router (local network)

Desktop computer running Mosquitto MQTT Broker

🔧 Software Requirements

Arduino IDE

Libraries:

WiFi.h

PubSubClient.h

Adafruit_Sensor.h

DHT.h

DHT_U.h

MQTT Broker: Mosquitto (local host)

MQTT Client Tools: MQTT Explorer, Wireshark

🧠 How It Works

The ESP32 reads temperature and humidity data from the DHT sensor.

It connects to your Wi-Fi network and publishes readings to the MQTT broker at regular intervals (every 5 seconds).

The MQTT broker (Mosquitto) distributes the messages to subscribers such as MQTT Explorer.

The ESP32 also hosts a simple web server that shows the current readings and MQTT connection status in plain text.

Data Flow:
DHT11 → ESP32 → Wi-Fi → MQTT Broker → MQTT Explorer/Wireshark
