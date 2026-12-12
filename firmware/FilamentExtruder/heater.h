#pragma once
#include <Arduino.h>

enum HeaterFault : uint8_t {
  HF_NONE = 0,
  HF_MAXTEMP,         // for varm / kortsluttet sensor
  HF_MINTEMP,         // sensor frakoblet
  HF_HEATING_FAILED,  // temperaturen stiger ikke under oppvarming
  HF_RUNAWAY          // temperaturen falt bort fra målet (sensor falt ut?)
};

enum AutotuneEvent : uint8_t { AT_NONE = 0, AT_DONE, AT_FAILED };

// PID-styrt varmeelement på D10 med termistor på T0 og sikkerhetsvakter.
namespace heater {
void begin();
void update();                   // kalles ofte fra loop()
void setEnabled(bool on);
bool enabled();
float temperature();
uint8_t powerPct();
HeaterFault fault();
const char *faultText(HeaterFault f);
void kill();                     // slå av øyeblikkelig (nødstopp)

bool startAutotune();            // kjører relé-autotune rundt S.targetTemp
void cancelAutotune();
bool autotuning();
uint8_t autotuneCycle();
AutotuneEvent takeAutotuneEvent();
}
