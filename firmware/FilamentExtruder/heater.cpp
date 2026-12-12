#include "heater.h"
#include "config.h"
#include "settings.h"
#include "calc.h"

static const uint16_t SAMPLE_INTERVAL_MS = 100;
static const uint16_t STARTUP_GRACE_MS = 1500;

static bool en = false;
static bool killed = false;
static float tempC = 20.0f, lastTemp = 20.0f;
static uint8_t pwm = 0;
static HeaterFault flt = HF_NONE;
static uint32_t lastSample = 0;

// PID
static float integ = 0.0f, dFilt = 0.0f;

// Vakter
static float lastTargetSeen = -1000.0f;
static bool reached = false;
static float watchTemp = 0.0f;
static uint32_t watchNext = 0;
static uint32_t belowSince = 0;

// Autotune
static bool atActive = false;
static bool atHeating = true;
static uint8_t atCycles = 0;
static uint32_t atStart = 0, atT1 = 0, atT2 = 0;
static int32_t atHigh = 0, atLow = 0;
static float atBias = 0, atD = 0, atMax = -1000, atMin = 1000;
static float atKp = 0, atKi = 0, atKd = 0;
static AutotuneEvent atEvent = AT_NONE;

static void setPwm(uint8_t v) {
  if (killed || flt != HF_NONE) v = 0;
  pwm = v;
  analogWrite(HEATER_0_PIN, v);
}

static float readTemp() {
  uint32_t sum = 0;
  for (uint8_t i = 0; i < TEMP_OVERSAMPLE; i++) sum += analogRead(TEMP_0_PIN);
  return calc::thermistorC(sum / (float)TEMP_OVERSAMPLE, 1023.0f, THERMISTOR_PULLUP,
                           THERMISTOR_R25, THERMISTOR_BETA);
}

static void raise(HeaterFault f) {
  if (flt == HF_NONE) flt = f;
  en = false;
  atActive = false;
  setPwm(0);
}

static void resetWatch(uint32_t now) {
  reached = false;
  watchTemp = tempC;
  watchNext = now + WATCH_PERIOD_S * 1000UL;
  belowSince = 0;
}

static void protect(float target, uint32_t now) {
  if (target != lastTargetSeen) {
    lastTargetSeen = target;
    resetWatch(now);
  }
  if (!reached) {
    if (tempC >= target - 3.0f) {
      reached = true;
      belowSince = 0;
    } else if ((int32_t)(now - watchNext) >= 0) {
      if (tempC < watchTemp + WATCH_INCREASE_C) {
        raise(HF_HEATING_FAILED);
        return;
      }
      watchTemp = tempC;
      watchNext = now + WATCH_PERIOD_S * 1000UL;
    }
  } else {
    if (tempC < target - RUNAWAY_HYSTERESIS_C) {
      if (!belowSince) belowSince = now;
      else if (now - belowSince > RUNAWAY_PERIOD_S * 1000UL) raise(HF_RUNAWAY);
    } else {
      belowSince = 0;
    }
  }
}

static uint8_t pidStep(float target, float dt) {
  float err = target - tempC;
  float out;
  if (target <= 0.0f || err < -PID_FUNCTIONAL_RANGE) {
    out = 0;
    integ = 0;
  } else if (err > PID_FUNCTIONAL_RANGE) {
    out = HEATER_MAX_PWM;
    integ = 0;
  } else {
    integ = calc::clampf(integ + S.Ki * err * dt, 0.0f, HEATER_MAX_PWM);
    float d = -(tempC - lastTemp) / dt;
    dFilt = dFilt * 0.7f + d * 0.3f;
    out = S.Kp * err + integ + S.Kd * dFilt;
  }
  return (uint8_t)calc::clampf(out, 0.0f, HEATER_MAX_PWM);
}

// Relé-autotune (Åström–Hägglund), samme prinsipp som Marlin M303.
static void autotuneStep(float target, uint32_t now) {
  if (tempC > atMax) atMax = tempC;
  if (tempC < atMin) atMin = tempC;

  if (atHeating && tempC > target && now - atT2 > 5000) {
    atHeating = false;
    setPwm((uint8_t)(atBias - atD));
    atT1 = now;
    atHigh = atT1 - atT2;
    atMax = tempC;
  }
  if (!atHeating && tempC < target && now - atT1 > 5000) {
    atHeating = true;
    atT2 = now;
    atLow = atT2 - atT1;
    if (atCycles > 0) {
      atBias += (atD * (atHigh - atLow)) / (float)(atLow + atHigh);
      atBias = calc::clampf(atBias, 20, HEATER_MAX_PWM - 20);
      atD = (atBias > HEATER_MAX_PWM / 2) ? HEATER_MAX_PWM - 1 - atBias : atBias;
      if (atCycles > 2) {
        float amp = (atMax - atMin) / 2.0f;
        if (amp < 0.1f) amp = 0.1f;
        float ku = (4.0f * atD) / (calc::PI_F * amp);
        float tu = (atLow + atHigh) / 1000.0f;
        atKp = 0.6f * ku;
        atKi = 2.0f * atKp / tu;
        atKd = atKp * tu / 8.0f;
      }
    }
    setPwm((uint8_t)(atBias + atD));
    atCycles++;
    atMin = tempC;
  }

  if (atCycles > AUTOTUNE_CYCLES && atKp > 0) {
    S.Kp = atKp;
    S.Ki = atKi;
    S.Kd = atKd;
    settings::save();
    atActive = false;
    atEvent = AT_DONE;
    integ = 0;
    return;
  }
  if (tempC > target + 25.0f || now - atStart > AUTOTUNE_TIMEOUT_MIN * 60000UL) {
    atActive = false;
    en = false;
    setPwm(0);
    atEvent = AT_FAILED;
  }
}

void heater::begin() {
  pinMode(HEATER_0_PIN, OUTPUT);
  digitalWrite(HEATER_0_PIN, LOW);
  pinMode(HEATER_BED_PIN, OUTPUT);
  digitalWrite(HEATER_BED_PIN, LOW);
  tempC = lastTemp = readTemp();
}

void heater::update() {
  uint32_t now = millis();
  if (now - lastSample < SAMPLE_INTERVAL_MS) return;
  float dt = (now - lastSample) / 1000.0f;
  lastSample = now;

  float raw = readTemp();
  tempC = (raw < -100.0f || raw > 500.0f) ? raw : tempC * 0.5f + raw * 0.5f;

  if (killed || flt != HF_NONE) {
    setPwm(0);
    return;
  }

  if (now > STARTUP_GRACE_MS) {
    if (tempC > MAX_TEMP) { raise(HF_MAXTEMP); return; }
    if (tempC < MIN_TEMP) { raise(HF_MINTEMP); return; }
  }

  if (!en) {
    setPwm(0);
    integ = 0;
    lastTemp = tempC;
    return;
  }

  float target = S.targetTemp;
  protect(target, now);
  if (flt != HF_NONE) return;

  if (atActive) autotuneStep(target, now);
  else setPwm(pidStep(target, dt));
  lastTemp = tempC;
}

void heater::setEnabled(bool on) {
  if (on && (killed || flt != HF_NONE)) return;
  if (on && !en) {
    lastTargetSeen = -1000.0f;  // start vaktene på nytt
    integ = 0;
    dFilt = 0;
  }
  en = on;
  if (!on) {
    atActive = false;
    setPwm(0);
  }
}

bool heater::enabled() { return en; }
float heater::temperature() { return tempC; }
uint8_t heater::powerPct() { return (uint16_t)pwm * 100 / 255; }
HeaterFault heater::fault() { return flt; }

const char *heater::faultText(HeaterFault f) {
  switch (f) {
    case HF_MAXTEMP: return "For varm/sensorfeil";
    case HF_MINTEMP: return "Sensor frakoblet";
    case HF_HEATING_FAILED: return "Varmer ikke opp";
    case HF_RUNAWAY: return "Termisk romming";
    default: return "";
  }
}

void heater::kill() {
  killed = true;
  en = false;
  atActive = false;
  setPwm(0);
}

bool heater::startAutotune() {
  if (killed || flt != HF_NONE || S.targetTemp < 50) return false;
  setEnabled(true);
  atActive = true;
  atHeating = true;
  atCycles = 0;
  atStart = atT1 = atT2 = millis();
  atBias = atD = HEATER_MAX_PWM / 2;
  atMax = -1000;
  atMin = 1000;
  atKp = atKi = atKd = 0;
  atEvent = AT_NONE;
  setPwm(HEATER_MAX_PWM);
  return true;
}

void heater::cancelAutotune() {
  if (!atActive) return;
  atActive = false;
  integ = 0;
}

bool heater::autotuning() { return atActive; }
uint8_t heater::autotuneCycle() { return atCycles; }

AutotuneEvent heater::takeAutotuneEvent() {
  AutotuneEvent e = atEvent;
  atEvent = AT_NONE;
  return e;
}
