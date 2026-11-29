#include <Arduino.h>
#include <WiFi.h>
#include <Adafruit_NeoPixel.h>
#include <PubSubClient.h>

#include "secrets.h"

constexpr uint8_t LED_PIN = 4;        // Change to the GPIO wired to DIN
constexpr uint16_t LED_COUNT = 80;   // Change to your actual LED count
constexpr uint8_t BRIGHTNESS = 24;   // 0–255

constexpr char COMMAND_TOPIC[] = "p1s/light/set";
constexpr char STATE_TOPIC[] = "p1s/light/state";
constexpr char AVAILABILITY_TOPIC[] = "p1s/light/availability";

Adafruit_NeoPixel strip(LED_COUNT, LED_PIN, NEO_GRB + NEO_KHZ800);
WiFiClient wifi;
PubSubClient mqtt(wifi);

bool lightOn = false;

void setLight(bool on) {
    lightOn = on;
    Serial.print(lightOn);
    if (on) {
        strip.fill(strip.Color(255, 255, 255));
    } else {
        strip.clear();
    }
    strip.show();
}

void publishState() {
    mqtt.publish(STATE_TOPIC, lightOn ? "ON" : "OFF", true);
}

void onMqttMessage(char*, byte* payload, unsigned int length) {
    if (length == 2 && memcmp(payload, "ON", 2) == 0) {
        setLight(true);
    } else if (length == 3 && memcmp(payload, "OFF", 3) == 0) {
        setLight(false);
    } else {
        return;
    }

    publishState();
}

void setup() {
    Serial.begin(115200);

    strip.begin();
    strip.setBrightness(BRIGHTNESS);
    setLight(false);

    WiFi.mode(WIFI_STA);
    WiFi.setAutoReconnect(true);
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

    mqtt.setServer(MQTT_HOST, MQTT_PORT);
    mqtt.setCallback(onMqttMessage);
    mqtt.setSocketTimeout(2);
}

void loop() {
    if (WiFi.status() != WL_CONNECTED) {
        delay(10);
        return;
    }

    if (mqtt.connected()) {
        mqtt.loop();
        delay(2);
        return;
    }

    static unsigned long lastAttempt = 0;
    const unsigned long now = millis();
    if (now - lastAttempt < 5000) {
        delay(10);
        return;
    }
    lastAttempt = now;

    if (mqtt.connect("p1s-light-c3", MQTT_USER, MQTT_PASSWORD,
                     AVAILABILITY_TOPIC, 0, true, "offline")) {
        mqtt.subscribe(COMMAND_TOPIC);
        publishState();
        mqtt.publish(AVAILABILITY_TOPIC, "online", true);
        Serial.println("MQTT connected");
    } else {
        Serial.printf("MQTT connection failed, state=%d\n", mqtt.state());
    }
}

