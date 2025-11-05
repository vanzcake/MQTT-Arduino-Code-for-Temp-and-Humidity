#include <WiFi.h>
#include <PubSubClient.h>
#include <Adafruit_Sensor.h>
#include <DHT.h>
#include <DHT_U.h>

// ---------- DHT Sensor ----------
#define DHTPIN 26
#define DHTTYPE DHT11
DHT_Unified dht(DHTPIN, DHTTYPE);
uint32_t delayMS;

// ---------- WiFi ----------
const char* ssid = "VillaflorWifi 2.4G";
const char* password = "Villaflorwifi!";

// ---------- MQTT ----------
const char* mqtt_server = "192.168.1.36"; // Your Mosquitto IP
const int mqtt_port = 1883;
const char* mqtt_user = "esp32user";      // Your MQTT username
const char* mqtt_pass = "jawe";           // <-- password you provided
const char* mqtt_topic_temp = "esp32/dht/temperature";
const char* mqtt_topic_hum  = "esp32/dht/humidity";

WiFiClient espClient;
PubSubClient client(espClient);
WiFiServer server(80);

// ---------- Timing ----------
unsigned long currentTime = millis();
unsigned long previousTime = 0;
const long timeoutTime = 2000;

// ---------- DHT Timing ----------
unsigned long lastDHTRead = 0;
const unsigned long DHTInterval = 5000; // Read every 5 seconds

String header;

// ---------- Function Prototypes ----------
void connectToWiFi();
void reconnectMQTT_nonblocking();

// ---------- Setup ----------
void setup() {
  Serial.begin(115200);

  dht.begin();
  Serial.println(F("DHTxx Unified Sensor Example"));

  sensor_t sensor;
  dht.temperature().getSensor(&sensor);
  delayMS = sensor.min_delay / 1000;

  connectToWiFi();
  client.setServer(mqtt_server, mqtt_port);

  server.begin();
  Serial.println("Web server started.");
}

// ---------- WiFi Connection ----------
void connectToWiFi() {
  Serial.print("Connecting to ");
  Serial.println(ssid);
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWiFi connected.");
  Serial.print("IP address: ");
  Serial.println(WiFi.localIP());
}

// ---------- Non-blocking MQTT reconnect ----------
void reconnectMQTT_nonblocking() {
  static unsigned long lastAttempt = 0;
  const unsigned long retryInterval = 5000; // try every 5s

  if (!client.connected() && (millis() - lastAttempt >= retryInterval)) {
    lastAttempt = millis();
    Serial.print("Attempting MQTT connection... ");
    String clientId = "ESP32Client-" + String(random(0xffff), HEX);
    if (client.connect(clientId.c_str(), mqtt_user, mqtt_pass)) {
      Serial.println("connected!");
      // subscribe here if you need to subscribe to topics
      // client.subscribe("some/topic");
    } else {
      Serial.print("failed, rc=");
      Serial.print(client.state());
      Serial.println(" (will retry)");
    }
  }
}

// ---------- Main Loop ----------
void loop() {
  // Ensure WiFi
  if (WiFi.status() != WL_CONNECTED) {
    connectToWiFi();
  }

  // Attempt non-blocking MQTT reconnect
  reconnectMQTT_nonblocking();

  // Call client.loop() regularly (safe even if not connected)
  client.loop();

  // ---------- DHT Reading Every 5 Seconds ----------
  unsigned long now = millis();
  if (now - lastDHTRead >= DHTInterval) {
    lastDHTRead = now;

    sensors_event_t eventT, eventH;
    dht.temperature().getEvent(&eventT);
    dht.humidity().getEvent(&eventH);

    float temperature = eventT.temperature;
    float humidity    = eventH.relative_humidity;

    if (!isnan(temperature)) {
      Serial.print(F("Temperature: "));
      Serial.print(temperature);
      Serial.println(F(" °C"));
    } else {
      Serial.println(F("Temperature: NAN"));
    }

    if (!isnan(humidity)) {
      Serial.print(F("Humidity: "));
      Serial.print(humidity);
      Serial.println(F(" %"));
    } else {
      Serial.println(F("Humidity: NAN"));
    }

    // Publish only if MQTT is connected
    if (client.connected() && !isnan(temperature) && !isnan(humidity)) {
      client.publish(mqtt_topic_temp, String(temperature).c_str(), true);
      client.publish(mqtt_topic_hum,  String(humidity).c_str(),  true);
      Serial.println("Data sent to MQTT broker.");
    } else {
      if (!client.connected()) Serial.println("MQTT not connected — skipping publish.");
    }
  }

  // ---------- Web Server (still responsive even if MQTT down) ----------
  WiFiClient webClient = server.accept();   // accept() replaces deprecated available()
  if (webClient) {
    currentTime = millis();
    previousTime = currentTime;
    Serial.println("New Web Client.");
    String currentLine = "";
    while (webClient.connected() && currentTime - previousTime <= timeoutTime) {
      currentTime = millis();
      if (webClient.available()) {
        char c = webClient.read();
        header += c;
        if (c == '\n') {
          if (currentLine.length() == 0) {
            webClient.println("HTTP/1.1 200 OK");
            webClient.println("Content-type:text/html");
            webClient.println("Connection: close");
            webClient.println();

            // Read sensor events for webpage
            sensors_event_t eventT, eventH;
            dht.temperature().getEvent(&eventT);
            dht.humidity().getEvent(&eventH);

            float webTemp = eventT.temperature;
            float webHum  = eventH.relative_humidity;

            webClient.println("<!DOCTYPE html><html>");
            webClient.println("<head><meta http-equiv='refresh' content='4'>");
            webClient.println("<meta charset='UTF-8'>");
            webClient.println("<style>body{font-family:Arial;text-align:center;padding:20px;}</style>");
            webClient.println("<body><h1>ESP32 Web Server with MQTT</h1>");
            if (!isnan(webTemp)) {
              webClient.println("<p>Temperature: " + String(webTemp) + " &deg;C</p>");
            } else {
              webClient.println("<p>Temperature: N/A</p>");
            }
            if (!isnan(webHum)) {
              webClient.println("<p>Humidity: " + String(webHum) + " %</p>");
            } else {
              webClient.println("<p>Humidity: N/A</p>");
            }
            // show mqtt status
            webClient.println("<p>MQTT: " + String(client.connected() ? "Connected" : "Disconnected") + "</p>");
            webClient.println("</body></html>");
            webClient.println();
            break;
          } else {
            currentLine = "";
          }
        } else if (c != '\r') {
          currentLine += c;
        }
      }
    }
    header = "";
    webClient.stop();
    Serial.println("Client disconnected.\n");
  }
}
