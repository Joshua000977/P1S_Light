#include <Arduino.h>
#include <WiFi.h>
#include <PubSubClient.h>
#include <ctype.h>
#include <stdlib.h>
#include <string.h>
#include "secrets.h"
#include "led_strip.h"

constexpr uint8_t LED_PIN = 4;        // Change to the GPIO wired to DIN
constexpr uint16_t LED_COUNT = 80;   // Change to your actual LED count
constexpr uint8_t BRIGHTNESS = 24;   // 0–255

constexpr char COMMAND_TOPIC[] = "p1s/light/set/#";
constexpr char STATE_TOPIC[] = "p1s/light/state";
constexpr char AVAILABILITY_TOPIC[] = "p1s/light/availability";

WiFiClient wifi;
PubSubClient mqtt(wifi);

void publishState() {
    mqtt.publish(STATE_TOPIC, anyZoneOn() ? "ON" : "OFF", true);
    mqtt.publish("p1s/light/state/front", isZoneOn(LightZone::Front) ? "ON" : "OFF", true);
    mqtt.publish("p1s/light/state/right", isZoneOn(LightZone::Right) ? "ON" : "OFF", true);
    mqtt.publish("p1s/light/state/back",  isZoneOn(LightZone::Back)  ? "ON" : "OFF", true);
    mqtt.publish("p1s/light/state/left",  isZoneOn(LightZone::Left)  ? "ON" : "OFF", true);
    mqtt.publish("p1s/light/state/sides", isZoneOn(LightZone::Sides) ? "ON" : "OFF", true);
}

bool zoneFromTopic(const char* topic, LightZone& zone) {
    constexpr char base[] = "p1s/light/set";
    constexpr size_t baseLength = sizeof(base) - 1;

    if (strncmp(topic, base, baseLength) != 0) return false;

    const char* suffix = topic + baseLength;
    if (*suffix == '\0') {
        zone = LightZone::All;
        return true;
    }

    if (strcmp(suffix, "/sides") == 0) zone = LightZone::Sides;
    else if (strcmp(suffix, "/front") == 0) zone = LightZone::Front;
    else if (strcmp(suffix, "/right") == 0) zone = LightZone::Right;
    else if (strcmp(suffix, "/back") == 0) zone = LightZone::Back;
    else if (strcmp(suffix, "/left") == 0) zone = LightZone::Left;
    else return false;

    return true;
}

void onMqttMessage(char* topic, byte* payload, unsigned int length) {
    char command[11];  // RGB:RRGGBB plus '\0'
    LightZone zone;

    if (!zoneFromTopic(topic, zone) ||
        length == 0 || length >= sizeof(command) ||
        memchr(payload, '\0', length) != nullptr) {
        return;
    }

    memcpy(command, payload, length);
    command[length] = '\0';
    Serial.printf("MQTT received [%s]: %s\n", topic, command);

    if (strcmp(command, "ON") == 0) {
        setZonePower(zone, true);
    } else if (strcmp(command, "OFF") == 0) {
        setZonePower(zone, false);
    } else if (strncmp(command, "BRI:", 4) == 0) {
        const char* digits = command + 4;
        const size_t count = strlen(digits);
        if (count < 1 || count > 3) return;

        for (size_t i = 0; i < count; ++i) {
            if (!isdigit(static_cast<unsigned char>(digits[i]))) return;
        }

        const unsigned long value = strtoul(digits, nullptr, 10);
        if (value < 1 || value > 255) return;
        setZoneBrightness(zone, static_cast<uint8_t>(value));
    } else if (strncmp(command, "RGB:", 4) == 0 && length == 10) {
        const char* hex = command + 4;

        for (size_t i = 0; i < 6; ++i) {
            if (!isxdigit(static_cast<unsigned char>(hex[i]))) return;
        }

        setZoneColor(zone, strtoul(hex, nullptr, 16));
    } else {
        return;
    }

    publishState();
}

void setup() {
    Serial.begin(115200);

    beginStrip();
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

