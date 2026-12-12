#pragma once
#include <Arduino.h>

// Tidsstyrt stepping: Timer1 driver ekstruderskruen, Timer3 driver spolen.
// Hver motor har sin egen frekvens og en myk rampe (akselerasjon).
namespace steppers {

enum Channel : uint8_t { EXTRUDER = 0, WINDER = 1 };

void begin();
void update();                          // kalles ofte fra loop()
void setTargetRpm(Channel c, float rpm);
float targetRpm(Channel c);
float currentRpm(Channel c);
void stopAll(bool immediate);           // immediate = uten rampe (nødstopp)
uint32_t stepCount(Channel c);          // steg siden start / siste nullstilling
void resetStepCount(Channel c);
float stepsPerRev(Channel c);           // inkl. mikrosteg og gir

}
