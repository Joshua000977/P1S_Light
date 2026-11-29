#pragma once

#include <stdint.h>

enum class LightZone { All, Sides, Front, Right, Back, Left };

void beginStrip();
void setZonePower(LightZone zone, bool on);
void setZoneBrightness(LightZone zone, uint8_t brightness);
void setZoneColor(LightZone zone, uint32_t rgb);
bool isZoneOn(LightZone zone);
bool anyZoneOn();