#include <dummy.h>

#include <WiFi.h>
#include <ESPPubSubClientWrapper.h>

// ---- Настройки ----
const char* WIFI_SSID     = "Pufik";
const char* WIFI_PASS     = "1234567890";
const char* MQTT_SERVER   = "192.168.1.105"; // IP брокера Mosquitto
const int   MQTT_PORT     = 1883;
const char* MQTT_CLIENT   = "esp32-relay-01";
const char* TOPIC_SUB     = "home/lamp/set";   // слушаем команды
const char* TOPIC_STATUS  = "home/lamp/state"; // публикуем состояние

#define RELAY_PIN 2
// #define RELAY_PIN 8

WiFiClient   espClient;
PubSubClient mqtt(espClient);

void onMessage(char* topic, byte* payload, unsigned int len) {
  String msg;
  for (unsigned int i = 0; i < len; i++) msg += (char)payload[i];
  msg.trim();

  Serial.println(">>> MQTT [" + String(topic) + "] = \"" + msg + "\"");

  bool on = (msg == "ON" || msg == "1");
  // bool on = (msg == "OFF" || msg == "ON");
  if(msg == "ON" || msg == "1")
  {
    // pinMode(RELAY_PIN, OUTPUT); 
    digitalWrite(RELAY_PIN,HIGH);
  }
  else 
  {
    // pinMode(RELAY_PIN, INPUT); 
    digitalWrite(RELAY_PIN,LOW);
  }
   
  // digitalWrite(IO05, on ? HIGH : LOW);

  Serial.println("    Реле: " + String(on ? "ВКЛЮЧЕНО" : "ВЫКЛЮЧЕНО"));
  Serial.println("    GPIO" + String(RELAY_PIN) + " = " + String(on ? "HIGH" : "LOW"));
  Serial.println("    Время: " + String(millis()) + " мс");

  mqtt.publish(TOPIC_STATUS, on ? "ON" : "OFF", true);
  Serial.println("    Статус опубликован -> " + String(on ? "ON" : "OFF"));
}

// ---- WiFi ----
void connectWiFi() {
  WiFi.setHostname("relay-kitchen-lightbulb");
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  Serial.print("WiFi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500); Serial.print(".");
  }
  Serial.println(" OK  IP: " + WiFi.localIP().toString());
}

// ---- MQTT ----
void connectMQTT() {
  while (!mqtt.connected()) {
    Serial.print("MQTT...");
    if (mqtt.connect(MQTT_CLIENT,
                     nullptr, nullptr,          // без авторизации
                     TOPIC_STATUS, 0, true, "OFFLINE")) { // LWT
      mqtt.subscribe(TOPIC_SUB);
      mqtt.publish(TOPIC_STATUS, "ONLINE", true);
      Serial.println(" OK");
    } else {
      Serial.println(" fail rc=" + String(mqtt.state()) + " retry 3s");
      delay(3000);
    }
  }
}

void setup() {
  Serial.begin(115200);
  gpio_reset_pin((gpio_num_t)RELAY_PIN);  
  pinMode(RELAY_PIN, OUTPUT);  
  connectWiFi();
  mqtt.setServer(MQTT_SERVER, MQTT_PORT);
  mqtt.setKeepAlive(5);      // пинг каждые 5 сек вместо 15
  mqtt.setSocketTimeout(2);  // таймаут сокета 2 сек
  mqtt.setCallback(onMessage);
  connectMQTT();
}

void loop() {
  if (!mqtt.connected()) connectMQTT();
  mqtt.loop();
}