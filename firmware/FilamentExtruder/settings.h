#pragma once
#include <Arduino.h>

// Innstillinger som kan endres i menyen og lagres i EEPROM.
struct Settings {
  uint16_t magic;
  uint8_t  version;
  float targetTemp;      // °C
  float extruderRpm;     // skrue o/min
  float trimPct;         // % justering av spolehastighet
  float manualSpeed;     // m/min (manuell spolemodus / "kun spole")
  float fanPct;          // 0-100
  float targetDia;       // mm
  float outputPerRev;    // mm³ per skrueomdreining
  float coreDia;         // mm
  float spoolWidth;      // mm
  float minExtrudeTemp;  // °C
  float Kp, Ki, Kd;
  uint8_t winderMode;    // 0 = auto (følger skrua), 1 = manuell m/min
  uint8_t buildUpComp;   // 1 = kompenser for spoleoppbygging
  uint16_t checksum;
};

extern Settings S;

namespace settings {
void load();
void save();
void resetDefaults();
void markDirty();   // lagres automatisk 10 s etter siste endring
void update();
}
