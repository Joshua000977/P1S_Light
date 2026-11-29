#include "led_strip.h"

#include <Adafruit_NeoPixel.h>
#include "led_strip.h"

#include <Adafruit_NeoPixel.h>

namespace {
constexpr uint8_t LED_PIN = 4;
constexpr uint16_t LED_COUNT = 80;
constexpr uint8_t DEFAULT_BRIGHTNESS = 24;

Adafruit_NeoPixel strip(LED_COUNT, LED_PIN, NEO_GRB + NEO_KHZ800);

struct Segment {
    LightZone zone;
    uint16_t first;
    uint16_t count;
    bool on = false;
    uint8_t brightness = DEFAULT_BRIGHTNESS;
    uint32_t rgb = 0xFFFFFF;

    Segment(LightZone zone, uint16_t first, uint16_t count)
        : zone(zone), first(first), count(count) {}
};

Segment segments[] = {
    {LightZone::Front, 20, 20},
    {LightZone::Right, 0, 20},
    {LightZone::Back, 60, 20},
    {LightZone::Left, 40, 20},
};

bool matches(LightZone target, const Segment& segment) {
    return segment.count > 0 &&
           (target == LightZone::All || target == segment.zone ||
            (target == LightZone::Sides &&
             (segment.zone == LightZone::Left || segment.zone == LightZone::Right)));
}

uint8_t scaleChannel(uint8_t channel, uint8_t brightness) {
    return (uint32_t(channel) * brightness + 127) / 255;
}

void renderStrip() {
    strip.clear();

    for (const auto& segment : segments) {
        if (!segment.on || segment.count == 0) continue;

        const uint32_t color = strip.Color(
            scaleChannel(uint8_t(segment.rgb >> 16), segment.brightness),
            scaleChannel(uint8_t(segment.rgb >> 8), segment.brightness),
            scaleChannel(uint8_t(segment.rgb), segment.brightness)
        );
        strip.fill(color, segment.first, segment.count);
    }

    strip.show();
}
}

void beginStrip() {
    strip.begin();
    renderStrip();
}

void setZonePower(LightZone zone, bool on) {
    for (auto& segment : segments) {
        if (matches(zone, segment)) segment.on = on;
    }
    renderStrip();
}

void setZoneBrightness(LightZone zone, uint8_t brightness) {
    for (auto& segment : segments) {
        if (matches(zone, segment)) segment.brightness = brightness;
    }
    renderStrip();
}

void setZoneColor(LightZone zone, uint32_t rgb) {
    for (auto& segment : segments) {
        if (matches(zone, segment)) segment.rgb = rgb;
    }
    renderStrip();
}

bool isZoneOn(LightZone zone) {
    for (const auto& segment : segments) {
        if (matches(zone, segment) && segment.on) return true;
    }
    return false;
}

bool anyZoneOn() {
    return isZoneOn(LightZone::All);
}