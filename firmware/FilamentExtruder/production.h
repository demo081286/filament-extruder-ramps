#pragma once
#include <Arduino.h>

enum RunMode : uint8_t {
  RM_STOP = 0,
  RM_PRODUCE,   // skrue + spole i takt (vanlig produksjon)
  RM_PURGE,     // kun skrue (rens / tre filamentet)
  RM_WIND       // kun spole, manuell hastighet
};

// Binder sammen varme, motorer og sikkerhet.
namespace production {
void begin();
void update();
bool start(RunMode m);        // false (+ melding på display) hvis ikke tillatt
void stop();
RunMode mode();
const char *modeText();

bool inError();
const char *errorText();
void raiseError(const char *text);

float lineSpeedMpm();         // faktisk linjehastighet, m/min
float spoolDiameter();        // aktuell viklediameter, mm
float woundLengthM();         // meter viklet på denne spolen
void newSpool();
void applyMeasuredDiameter(float measured);
}
