#include <WiFi.h>
#include <PubSubClient.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include "DHT.h"

const char* WIFI_SSID = "Wokwi-GUEST"; 
const char* WIFI_PASS = "";

const char* MQTT_SERVER = "broker.hivemq.com";
const int   MQTT_PORT   = 1883;

const char* TOPIC_PREFIX = "Nemeskristof1";

const int DHT_PIN   = 15;
const int LED_PIN   = 2;
const int FAN_PIN   = 4;
#define DHT_TYPE DHT22

const int OLED_WIDTH  = 128;
const int OLED_HEIGHT = 64;
const uint8_t OLED_ADDR = 0x3C;

const float FAN_ON_TEMP  = 35.0;
const float FAN_OFF_TEMP = 33.0;

const unsigned long PUBLISH_INTERVAL_MS = 5000;

enum FanMode { FAN_AUTO, FAN_FORCE_ON, FAN_FORCE_OFF };

DHT dht(DHT_PIN, DHT_TYPE);
WiFiClient wifiClient;
PubSubClient mqtt(wifiClient);
Adafruit_SSD1306 display(OLED_WIDTH, OLED_HEIGHT, &Wire, -1);

String topicSensor;
String topicLed;
String topicLedState;
String topicFan;
String topicFanState;

unsigned long lastPublish = 0;
float lastTemp = NAN;
float lastHum  = NAN;
bool fanOn = false;
bool ledOn = false;
bool oledOk = false;
FanMode fanMode = FAN_AUTO;

void drawDisplay() {
  if (!oledOk) return;

  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);

  display.setTextSize(1);
  display.setCursor(0, 0);
  display.print("IoT rendszer");
  display.setCursor(80, 0);
  display.print(mqtt.connected() ? "MQTT OK" : "MQTT --");
  display.drawLine(0, 10, OLED_WIDTH - 1, 10, SSD1306_WHITE);

  display.setTextSize(2);
  display.setCursor(0, 16);
  if (isnan(lastTemp)) display.print("-- C");
  else { display.print(lastTemp, 1); display.print(" C"); }

  display.setCursor(0, 36);
  if (isnan(lastHum)) display.print("-- %");
  else { display.print(lastHum, 1); display.print(" %"); }

  display.setTextSize(1);
  display.setCursor(0, 56);
  display.print("Fan:");
  display.print(fanOn ? "ON " : "OFF");
  display.print("  LED:");
  display.print(ledOn ? "ON" : "OFF");

  display.display();
}

void connectWifi() {
  Serial.print("Wi-Fi csatlakozas");
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  while (WiFi.status() != WL_CONNECTED) {
    delay(300);
    Serial.print(".");
  }
  Serial.println(" kesz!");
}

void setLed(bool on) {
  ledOn = on;
  digitalWrite(LED_PIN, on ? HIGH : LOW);
  mqtt.publish(topicLedState.c_str(), on ? "ON" : "OFF", true);
  Serial.println(on ? "LED: BE" : "LED: KI");
  drawDisplay();
}

void publishFanState() {
  if (mqtt.connected()) {
    mqtt.publish(topicFanState.c_str(), fanOn ? "ON" : "OFF", true);
  }
}

void setFan(bool on) {
  if (on == fanOn) return;
  fanOn = on;
  digitalWrite(FAN_PIN, on ? HIGH : LOW);
  Serial.println(on ? "VENTILATOR: BE" : "VENTILATOR: KI");
  publishFanState();
  drawDisplay();
}

void updateFan() {
  if (fanMode == FAN_FORCE_ON) {
    setFan(true);
  } else if (fanMode == FAN_FORCE_OFF) {
    setFan(false);
  } else if (!isnan(lastTemp)) {
    if (lastTemp > FAN_ON_TEMP) setFan(true);
    else if (lastTemp < FAN_OFF_TEMP) setFan(false);
  }
}

void onMessage(char* topic, byte* payload, unsigned int length) {
  String msg;
  for (unsigned int i = 0; i < length; i++) msg += (char)payload[i];
  msg.trim();
  msg.toUpperCase();

  Serial.printf("Uzenet [%s]: %s\n", topic, msg.c_str());

  if (String(topic) == topicLed) {
    if (msg == "ON" || msg == "1") setLed(true);
    else if (msg == "OFF" || msg == "0") setLed(false);
  } else if (String(topic) == topicFan) {
    if (msg == "ON")        fanMode = FAN_FORCE_ON;
    else if (msg == "OFF")  fanMode = FAN_FORCE_OFF;
    else if (msg == "AUTO") fanMode = FAN_AUTO;
    else return;
    updateFan();
  }
}

void connectMqtt() {
  while (!mqtt.connected()) {
    Serial.print("MQTT csatlakozas...");
    String clientId = "esp32-" + String((uint32_t)ESP.getEfuseMac(), HEX);
    if (mqtt.connect(clientId.c_str())) {
      Serial.println(" kesz!");
      mqtt.subscribe(topicLed.c_str());
      mqtt.subscribe(topicFan.c_str());
      publishFanState();
      drawDisplay();
    } else {
      Serial.printf(" hiba (rc=%d), ujra 2 mp mulva\n", mqtt.state());
      delay(2000);
    }
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(LED_PIN, OUTPUT);
  pinMode(FAN_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);
  digitalWrite(FAN_PIN, LOW);
  dht.begin();

  Wire.begin(21, 22);
  oledOk = display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR);
  if (!oledOk) Serial.println("Hiba: az OLED kijelzo nem talalhato!");
  drawDisplay();

  topicSensor   = String(TOPIC_PREFIX) + "/sensor";
  topicLed      = String(TOPIC_PREFIX) + "/led";
  topicLedState = String(TOPIC_PREFIX) + "/led/state";
  topicFan      = String(TOPIC_PREFIX) + "/fan";
  topicFanState = String(TOPIC_PREFIX) + "/fan/state";

  connectWifi();
  mqtt.setServer(MQTT_SERVER, MQTT_PORT);
  mqtt.setCallback(onMessage);
}

void loop() {
  if (!mqtt.connected()) connectMqtt();
  mqtt.loop();

  unsigned long now = millis();
  if (now - lastPublish >= PUBLISH_INTERVAL_MS) {
    lastPublish = now;

    float t = dht.readTemperature();
    float h = dht.readHumidity();

    if (isnan(t) || isnan(h)) {
      Serial.println("Hiba: a DHT22 nem ad adatot!");
      return;
    }

    lastTemp = t;
    lastHum  = h;
    updateFan();
    drawDisplay();

    char payload[110];
    snprintf(payload, sizeof(payload),
             "{\"temperature\":%.1f,\"humidity\":%.1f,\"fan\":\"%s\"}",
             t, h, fanOn ? "ON" : "OFF");

    mqtt.publish(topicSensor.c_str(), payload);
    Serial.printf("Kuldve [%s]: %s\n", topicSensor.c_str(), payload);
  }
}