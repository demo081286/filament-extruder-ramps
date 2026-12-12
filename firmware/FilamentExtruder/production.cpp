#include "production.h"
#include "config.h"
#include "settings.h"
#include "calc.h"
#include "heater.h"
#include "steppers.h"
#include "input.h"
#include "ui.h"

static const uint16_t UPDATE_INTERVAL_MS = 20;

static RunMode runMode = RM_STOP;
static bool errorState = false;
static const char *errText = "";
static uint32_t lastUpdate = 0;
static uint32_t lastWinderCount = 0;
static float woundM = 0.0f;
static float lineMpm = 0.0f;
static uint32_t lastClampWarn = 0;

void production::begin() {
  pinMode(FAN_PIN, OUTPUT);
  digitalWrite(FAN_PIN, LOW);
  // Slå av drivere i sokler som ikke brukes (ellers står de på og blir varme)
  const uint8_t unused[] = {X_ENABLE_PIN, Y_ENABLE_PIN, Z_ENABLE_PIN};
  for (uint8_t p : unused) {
    if (p == EXTRUDER_ENABLE_PIN || p == WINDER_ENABLE_PIN) continue;
    pinMode(p, OUTPUT);
    digitalWrite(p, HIGH);
  }
  if (E0_ENABLE_PIN != EXTRUDER_ENABLE_PIN && E0_ENABLE_PIN != WINDER_ENABLE_PIN) {
    pinMode(E0_ENABLE_PIN, OUTPUT);
    digitalWrite(E0_ENABLE_PIN, HIGH);
  }
  if (E1_ENABLE_PIN != EXTRUDER_ENABLE_PIN && E1_ENABLE_PIN != WINDER_ENABLE_PIN) {
    pinMode(E1_ENABLE_PIN, OUTPUT);
    digitalWrite(E1_ENABLE_PIN, HIGH);
  }
}

static bool hotEnough() {
  return heater::enabled() && heater::temperature() >= S.minExtrudeTemp;
}

bool production::start(RunMode m) {
  if (errorState) return false;
  if (m == RM_PRODUCE || m == RM_PURGE) {
    if (!heater::enabled()) {
      ui::flash("Slaa paa varmen!");
      input::beep(200);
      return false;
    }
    if (!hotEnough()) {
      ui::flash("For kald - vent");
      input::beep(200);
      return false;
    }
  }
  runMode = m;
  input::beep(30);
  return true;
}

void production::stop() { runMode = RM_STOP; }
RunMode production::mode() { return runMode; }

const char *production::modeText() {
  switch (runMode) {
    case RM_PRODUCE: return "KJORER";
    case RM_PURGE: return "RENSER";
    case RM_WIND: return "SPOLER";
    default: return "STOPP";
  }
}

bool production::inError() { return errorState; }
const char *production::errorText() { return errText; }

void production::raiseError(const char *text) {
  if (errorState) return;
  errorState = true;
  errText = text;
  runMode = RM_STOP;
  heater::kill();
  steppers::stopAll(true);
  analogWrite(FAN_PIN, 0);
  input::beep(1500);
}

float production::spoolDiameter() {
  float revs = steppers::stepCount(steppers::WINDER) / steppers::stepsPerRev(steppers::WINDER);
  return calc::effectiveDiameter(S.coreDia, S.spoolWidth, S.targetDia, revs, S.buildUpComp);
}

float production::lineSpeedMpm() { return lineMpm; }
float production::woundLengthM() { return woundM; }

void production::newSpool() {
  steppers::resetStepCount(steppers::WINDER);
  lastWinderCount = 0;
  woundM = 0.0f;
}

void production::applyMeasuredDiameter(float measured) {
  if (measured < 0.5f || measured > 5.0f) return;
  if (S.winderMode == 0) {
    S.outputPerRev = calc::correctedOutput(S.outputPerRev, measured, S.targetDia, S.trimPct);
  } else {
    S.manualSpeed = calc::correctedManualSpeed(S.manualSpeed, measured, S.targetDia, S.trimPct);
  }
  S.trimPct = 0.0f;
  settings::markDirty();
  ui::flash("Korrigert, trim=0");
}

void production::update() {
  if (errorState) return;

  if (input::killPressed()) { raiseError("NODSTOPP (knapp)"); return; }
  HeaterFault f = heater::fault();
  if (f != HF_NONE) { raiseError(heater::faultText(f)); return; }

  uint32_t now = millis();
  if (now - lastUpdate < UPDATE_INTERVAL_MS) return;
  lastUpdate = now;

  bool needsHeat = (runMode == RM_PRODUCE || runMode == RM_PURGE);
  // Kald-ekstruderingsvern: aldri drei skruen i kald plast
  if (needsHeat && (!heater::enabled() || heater::temperature() < S.minExtrudeTemp - 5.0f)) {
    runMode = RM_STOP;
    needsHeat = false;
    ui::flash("For kald - stoppet");
    input::beep(500);
  }

  steppers::setTargetRpm(steppers::EXTRUDER, needsHeat ? S.extruderRpm : 0.0f);

  // Lengdetelling ut fra faktiske steg på spolen
  uint32_t cnt = steppers::stepCount(steppers::WINDER);
  float D = spoolDiameter();
  if (cnt != lastWinderCount) {
    woundM += (cnt - lastWinderCount) / steppers::stepsPerRev(steppers::WINDER) * calc::PI_F * D / 1000.0f;
    lastWinderCount = cnt;
  }

  // Ønsket linjehastighet (mm/min)
  float v = 0.0f;
  float trim = 1.0f + S.trimPct / 100.0f;
  if (runMode == RM_PRODUCE) {
    if (S.winderMode == 0)
      v = calc::autoLineSpeed(steppers::currentRpm(steppers::EXTRUDER), S.outputPerRev, S.targetDia, S.trimPct);
    else
      v = S.manualSpeed * 1000.0f * trim;
  } else if (runMode == RM_WIND) {
    v = S.manualSpeed * 1000.0f * trim;
  }

  float rpm = calc::rpmForSpeed(v, D);
  if (rpm > WINDER_MAX_RPM) {
    rpm = WINDER_MAX_RPM;
    if (now - lastClampWarn > 5000) {
      lastClampWarn = now;
      ui::flash("Spole paa maks o/min");
    }
  }
  steppers::setTargetRpm(steppers::WINDER, rpm);
  lineMpm = steppers::currentRpm(steppers::WINDER) * calc::PI_F * D / 1000.0f;

  analogWrite(FAN_PIN, (uint8_t)(calc::clampf(S.fanPct, 0, 100) * 2.55f));
}
