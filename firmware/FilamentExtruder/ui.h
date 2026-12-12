#pragma once
#include <Arduino.h>

// Statusbilde og meny på 20x4-displayet.
namespace ui {
void begin();
void update();
void flash(const char *msg);   // kort melding nederst i 3 sekunder
}
