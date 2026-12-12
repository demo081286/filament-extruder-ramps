#include "settings.h"
#include "config.h"
#include <EEPROM.h>

Settings S;

static const uint16_t SETTINGS_MAGIC = 0xF1A5;
static const uint8_t  SETTINGS_VERSION = 1;
static const int      EEPROM_ADDR = 0;
static const uint32_t AUTOSAVE_DELAY_MS = 10000;

static bool dirty = false;
static uint32_t dirtySince = 0;

static uint16_t computeChecksum(const Settings &s) {
  // Fletcher-16 over alt unntatt checksum-feltet
  const uint8_t *p = reinterpret_cast<const uint8_t *>(&s);
  uint16_t a = 0, b = 0;
  for (size_t i = 0; i < offsetof(Settings, checksum); i++) {
    a = (a + p[i]) % 255;
    b = (b + a) % 255;
  }
  return (b << 8) | a;
}

static bool sane(const Settings &s) {
  const float *vals[] = {&s.targetTemp, &s.extruderRpm, &s.trimPct, &s.manualSpeed, &s.fanPct,
                         &s.targetDia, &s.outputPerRev, &s.coreDia, &s.spoolWidth,
                         &s.minExtrudeTemp, &s.Kp, &s.Ki, &s.Kd};
  for (const float *v : vals)
    if (isnan(*v) || isinf(*v)) return false;
  return s.targetDia > 0.5f && s.outputPerRev > 0.0f && s.coreDia > 0.0f;
}

void settings::resetDefaults() {
  S.magic = SETTINGS_MAGIC;
  S.version = SETTINGS_VERSION;
  S.targetTemp = DEFAULT_TARGET_TEMP;
  S.extruderRpm = DEFAULT_EXTRUDER_RPM;
  S.trimPct = 0.0f;
  S.manualSpeed = DEFAULT_MANUAL_SPEED;
  S.fanPct = DEFAULT_FAN_PCT;
  S.targetDia = DEFAULT_TARGET_DIA;
  S.outputPerRev = DEFAULT_OUTPUT_PER_REV;
  S.coreDia = DEFAULT_CORE_DIA;
  S.spoolWidth = DEFAULT_SPOOL_WIDTH;
  S.minExtrudeTemp = DEFAULT_MIN_EXTRUDE_TEMP;
  S.Kp = DEFAULT_KP;
  S.Ki = DEFAULT_KI;
  S.Kd = DEFAULT_KD;
  S.winderMode = 0;
  S.buildUpComp = DEFAULT_BUILDUP_COMP;
  S.checksum = 0;
}

void settings::load() {
  Settings tmp;
  EEPROM.get(EEPROM_ADDR, tmp);
  if (tmp.magic == SETTINGS_MAGIC && tmp.version == SETTINGS_VERSION &&
      tmp.checksum == computeChecksum(tmp) && sane(tmp)) {
    S = tmp;
  } else {
    resetDefaults();
  }
}

void settings::save() {
  S.magic = SETTINGS_MAGIC;
  S.version = SETTINGS_VERSION;
  S.checksum = computeChecksum(S);
  EEPROM.put(EEPROM_ADDR, S);  // put() skriver bare bytes som er endret
  dirty = false;
}

void settings::markDirty() {
  dirty = true;
  dirtySince = millis();
}

void settings::update() {
  if (dirty && millis() - dirtySince > AUTOSAVE_DELAY_MS) save();
}
