// =====================================================================
//  Filamentekstruder-kontroller
//  Arduino Mega 2560 + RAMPS 1.4 + RepRapDiscount Smart Controller
//
//  Styrer:
//   * Ekstruderskrue (stepper på E0) – mating av råvare
//   * Spole/opptrekk (stepper på E1) – hastighet beregnet for 1,75 mm
//   * Varmerør, 12 V 50 W på D10, PID-regulert, 100k NTC på T0
//   * 20x4-display med dreieknapp for meny
//
//  Alle innstillinger for maskinvare ligger i config.h.
// =====================================================================
#include "config.h"
#include "settings.h"
#include "heater.h"
#include "steppers.h"
#include "input.h"
#include "production.h"
#include "ui.h"

void setup() {
  // Sikker tilstand før noe annet: alt av
  heater::begin();
  steppers::begin();
  production::begin();
  settings::load();
  input::begin();
  ui::begin();
}

void loop() {
  input::update();
  heater::update();
  production::update();
  steppers::update();
  ui::update();
  settings::update();
}
