#include "ui.h"
#include "config.h"
#include "settings.h"
#include "heater.h"
#include "steppers.h"
#include "production.h"
#include "input.h"
#include "calc.h"
#include <LiquidCrystal.h>

static LiquidCrystal lcd(LCD_PINS_RS, LCD_PINS_ENABLE, LCD_PINS_D4, LCD_PINS_D5, LCD_PINS_D6,
                         LCD_PINS_D7);

static const char DEG = (char)0xDF;  // gradetegn i HD44780-tegnsettet
static const uint16_t DRAW_INTERVAL_MS = 200;
static const uint16_t FLASH_MS = 3000;

// ---------------------------------------------------------------------
//  Meny-motor
// ---------------------------------------------------------------------
enum ItemType : uint8_t { IT_ACTION, IT_FLOAT };

struct MenuItem {
  const char *label;
  ItemType type;
  float *value;            // IT_FLOAT
  float minV, maxV, step;
  uint8_t decimals;
  void (*action)();        // IT_ACTION: ved klikk. IT_FLOAT: etter bekreftet verdi
  const char *(*valueText)();  // valgfri tekst til høyre (f.eks. "PA"/"AV")
};

enum Screen : uint8_t { SCR_STATUS, SCR_MENU };

static Screen screen = SCR_STATUS;
static const MenuItem *items = nullptr;
static uint8_t itemCount = 0, sel = 0, top = 0;
static bool editing = false;
static uint32_t lastActivity = 0, lastDraw = 0;
static char flashMsg[LCD_COLS + 1] = "";
static uint32_t flashUntil = 0;
static uint32_t trimShownUntil = 0;
static uint32_t factoryArmed = 0;
static float measuredDia = DEFAULT_TARGET_DIA;
static char shown[LCD_ROWS][LCD_COLS + 1];

// ---- handlinger ----
static void openMain();
static void openSettings();
static void actBack() { screen = SCR_STATUS; editing = false; }
static void actStart() { if (production::start(RM_PRODUCE)) actBack(); }
static void actStop() { production::stop(); heater::cancelAutotune(); ui::flash("Stoppet"); }
static void actPurge() { if (production::start(RM_PURGE)) actBack(); }
static void actWind() { if (production::start(RM_WIND)) actBack(); }
static void actHeater() { heater::setEnabled(!heater::enabled()); }
static void actNewSpool() { production::newSpool(); ui::flash("Ny spole: L=0"); }
static void actMeasured() { production::applyMeasuredDiameter(measuredDia); }
static void actWinderMode() { S.winderMode = !S.winderMode; settings::markDirty(); }
static void actBuildUp() { S.buildUpComp = !S.buildUpComp; settings::markDirty(); }
static void actSave() { settings::save(); ui::flash("Lagret"); }
static void actAutotune() {
  if (production::mode() != RM_STOP) { ui::flash("Stopp motorene"); return; }
  if (heater::startAutotune()) { ui::flash("Autotune startet"); actBack(); }
  else ui::flash("Kan ikke starte");
}
static void actFactory() {
  if (factoryArmed && millis() - factoryArmed < 3000) {
    settings::resetDefaults();
    settings::save();
    factoryArmed = 0;
    ui::flash("Fabrikkinnst. OK");
  } else {
    factoryArmed = millis();
    ui::flash("Klikk igjen = reset");
  }
}
static void markDirtyAction() { settings::markDirty(); }

static const char *txtHeater() { return heater::enabled() ? "PA" : "AV"; }
static const char *txtWinderMode() { return S.winderMode ? "Manuell" : "Auto"; }
static const char *txtBuildUp() { return S.buildUpComp ? "PA" : "AV"; }

#define ACTION(lbl, fn, txt) {lbl, IT_ACTION, nullptr, 0, 0, 0, 0, fn, txt}
#define FLOAT(lbl, ptr, lo, hi, st, dec, fn) {lbl, IT_FLOAT, ptr, lo, hi, st, dec, fn, nullptr}

static const MenuItem mainMenu[] = {
  ACTION("Tilbake", actBack, nullptr),
  ACTION("Start produksjon", actStart, nullptr),
  ACTION("Stopp", actStop, nullptr),
  ACTION("Varme", actHeater, txtHeater),
  FLOAT("Temp mal", &S.targetTemp, 0, MAX_SET_TEMP, 1, 0, markDirtyAction),
  FLOAT("Skrue o/min", &S.extruderRpm, 0, EXTRUDER_MAX_RPM, 0.5, 1, markDirtyAction),
  FLOAT("Spole trim %", &S.trimPct, -50, 50, 0.5, 1, markDirtyAction),
  FLOAT("Malt diam.", &measuredDia, 0.5, 5.0, 0.01, 2, actMeasured),
  ACTION("Kun skrue (rens)", actPurge, nullptr),
  ACTION("Kun spole", actWind, nullptr),
  ACTION("Ny spole (L=0)", actNewSpool, nullptr),
  FLOAT("Vifte %", &S.fanPct, 0, 100, 5, 0, markDirtyAction),
  ACTION("Innstillinger >", openSettings, nullptr),
};

static const MenuItem settingsMenu[] = {
  ACTION("< Tilbake", openMain, nullptr),
  FLOAT("Mal diam. mm", &S.targetDia, 1.0, 3.5, 0.01, 2, markDirtyAction),
  ACTION("Spolemodus", actWinderMode, txtWinderMode),
  FLOAT("Manuell m/min", &S.manualSpeed, 0, 20, 0.05, 2, markDirtyAction),
  FLOAT("Utbytte mm3", &S.outputPerRev, 1, 5000, 0.5, 1, markDirtyAction),
  FLOAT("Kjerne mm", &S.coreDia, 10, 300, 1, 0, markDirtyAction),
  FLOAT("Spolebredde", &S.spoolWidth, 10, 200, 1, 0, markDirtyAction),
  ACTION("Oppbygg.komp", actBuildUp, txtBuildUp),
  FLOAT("Min ekstr. C", &S.minExtrudeTemp, 50, MAX_SET_TEMP, 1, 0, markDirtyAction),
  FLOAT("PID Kp", &S.Kp, 0, 500, 0.5, 1, markDirtyAction),
  FLOAT("PID Ki", &S.Ki, 0, 50, 0.01, 2, markDirtyAction),
  FLOAT("PID Kd", &S.Kd, 0, 2000, 1, 0, markDirtyAction),
  ACTION("PID autotune", actAutotune, nullptr),
  ACTION("Lagre naa", actSave, nullptr),
  ACTION("Fabrikkinnst.", actFactory, nullptr),
};

static void openMenu(const MenuItem *m, uint8_t n) {
  items = m;
  itemCount = n;
  sel = top = 0;
  editing = false;
  screen = SCR_MENU;
}
static void openMain() { openMenu(mainMenu, sizeof(mainMenu) / sizeof(mainMenu[0])); }
static void openSettings() { openMenu(settingsMenu, sizeof(settingsMenu) / sizeof(settingsMenu[0])); }

// ---------------------------------------------------------------------
//  Tegning
// ---------------------------------------------------------------------
static void putLine(uint8_t row, const char *text) {
  char buf[LCD_COLS + 1];
  uint8_t i = 0;
  for (; i < LCD_COLS && text[i]; i++) buf[i] = text[i];
  for (; i < LCD_COLS; i++) buf[i] = ' ';
  buf[LCD_COLS] = 0;
  if (strcmp(buf, shown[row]) == 0) return;  // unngå unødig skriving/flimmer
  strcpy(shown[row], buf);
  lcd.setCursor(0, row);
  lcd.print(buf);
}

static char *fmt(char *out, float v, int8_t width, uint8_t dec) {
  dtostrf(v, width, dec, out);
  return out;
}

static void drawStatus() {
  char l[LCD_COLS + 8], a[12], b[12];
  int t = (int)lroundf(heater::temperature());

  if (heater::autotuning())
    snprintf(l, sizeof l, "T%4d/%3d%c Tune %d/%d", t, (int)S.targetTemp, DEG,
             heater::autotuneCycle(), AUTOTUNE_CYCLES);
  else if (heater::enabled())
    snprintf(l, sizeof l, "T%4d/%3d%cC Pwr%3d%%", t, (int)S.targetTemp, DEG, heater::powerPct());
  else
    snprintf(l, sizeof l, "T%4d%cC   Varme AV", t, DEG);
  putLine(0, l);

  snprintf(l, sizeof l, "Skrue %s o/min", fmt(a, steppers::currentRpm(steppers::EXTRUDER), 5, 1));
  putLine(1, l);

  snprintf(l, sizeof l, "Spole %s o/min", fmt(a, steppers::currentRpm(steppers::WINDER), 5, 2));
  putLine(2, l);

  uint32_t now = millis();
  if ((int32_t)(flashUntil - now) > 0) {
    putLine(3, flashMsg);
  } else if ((int32_t)(trimShownUntil - now) > 0 || (now / 3000) % 3 == 1) {
    snprintf(l, sizeof l, "Trim%c%s%% L%sm", S.trimPct < 0 ? '-' : '+',
             fmt(a, fabsf(S.trimPct), 4, 1), fmt(b, production::woundLengthM(), 6, 1));
    putLine(3, l);
  } else if ((now / 3000) % 3 == 2) {
    snprintf(l, sizeof l, "Dyse%s Strekk x%s", fmt(a, NOZZLE_DIA, 3, 1),
             fmt(b, calc::drawRatio(NOZZLE_DIA, S.targetDia), 4, 2));
    putLine(3, l);
  } else {
    snprintf(l, sizeof l, "%sm/min %8s", fmt(a, production::lineSpeedMpm(), 5, 2),
             production::modeText());
    putLine(3, l);
  }
}

static void drawMenu() {
  for (uint8_t row = 0; row < LCD_ROWS; row++) {
    uint8_t idx = top + row;
    char l[LCD_COLS + 1];
    memset(l, ' ', LCD_COLS);
    l[LCD_COLS] = 0;
    if (idx < itemCount) {
      const MenuItem &it = items[idx];
      l[0] = (idx == sel) ? (editing ? '*' : '>') : ' ';
      char val[12] = "";
      if (it.type == IT_FLOAT) fmt(val, *it.value, 7, it.decimals);
      else if (it.valueText) strncpy(val, it.valueText(), sizeof(val) - 1);
      uint8_t vlen = strlen(val);
      uint8_t maxLabel = vlen ? (LCD_COLS - 2 - vlen) : (LCD_COLS - 1);
      for (uint8_t i = 0; i < maxLabel && it.label[i]; i++) l[1 + i] = it.label[i];
      memcpy(l + LCD_COLS - vlen, val, vlen);
    }
    if (row == LCD_ROWS - 1 && (int32_t)(flashUntil - millis()) > 0) putLine(row, flashMsg);
    else putLine(row, l);
  }
}

static void drawError() {
  putLine(0, "!!!    FEIL    !!!");
  putLine(1, production::errorText());
  putLine(2, "Varme+motorer AV");
  putLine(3, "Slaa av / RESET");
}

// ---------------------------------------------------------------------
void ui::flash(const char *msg) {
  strncpy(flashMsg, msg, LCD_COLS);
  flashMsg[LCD_COLS] = 0;
  flashUntil = millis() + FLASH_MS;
}

void ui::begin() {
  lcd.begin(LCD_COLS, LCD_ROWS);
  lcd.clear();
  for (uint8_t r = 0; r < LCD_ROWS; r++) shown[r][0] = 0;
  putLine(0, "Filamentekstruder");
  putLine(1, "RAMPS 1.4  v1.0");
  putLine(2, "Varme er AV ved");
  putLine(3, "oppstart.");
  delay(1500);
  lastActivity = millis();
}

void ui::update() {
  uint32_t now = millis();
  int16_t d = input::takeDetents();
  bool click = input::takeClick();
  if (d || click) lastActivity = now;
  if (click) input::beep(8);

  if (production::inError()) {
    if (now - lastDraw > 500) { lastDraw = now; drawError(); }
    return;
  }

  switch (heater::takeAutotuneEvent()) {
    case AT_DONE: flash("PID ferdig+lagret"); input::beep(300); break;
    case AT_FAILED: flash("Autotune feilet"); input::beep(800); break;
    default: break;
  }

  bool redraw = d || click;

  if (screen == SCR_STATUS) {
    // Dreie på statusbildet = finjuster spolehastigheten (trim)
    if (d) {
      S.trimPct = calc::clampf(S.trimPct + d * TRIM_STEP_PCT, -50.0f, 50.0f);
      settings::markDirty();
      trimShownUntil = now + 2000;
    }
    if (click) openMain();
  } else {
    const MenuItem &it = items[sel];
    if (editing) {
      if (d) {
        float mult = (abs(d) >= 3) ? 10.0f : 1.0f;  // rask dreiing = større steg
        *it.value = calc::clampf(*it.value + d * it.step * mult, it.minV, it.maxV);
      }
      if (click) {
        editing = false;
        if (it.action) it.action();
      }
    } else {
      if (d) {
        int16_t s = (int16_t)sel + d;
        if (s < 0) s = 0;
        if (s >= itemCount) s = itemCount - 1;
        sel = s;
        if (sel < top) top = sel;
        if (sel >= top + LCD_ROWS) top = sel - LCD_ROWS + 1;
      }
      if (click) {
        if (it.type == IT_FLOAT) {
          if (it.value == &measuredDia) measuredDia = S.targetDia;
          editing = true;
        } else if (it.action) {
          it.action();
        }
      }
    }
    if (!editing && now - lastActivity > MENU_TIMEOUT_S * 1000UL) screen = SCR_STATUS;
  }

  if (redraw || now - lastDraw >= DRAW_INTERVAL_MS) {
    lastDraw = now;
    if (screen == SCR_STATUS) drawStatus();
    else drawMenu();
  }
}
