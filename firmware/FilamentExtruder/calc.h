// =====================================================================
//  calc.h – ren matematikk uten Arduino-avhengigheter.
//  Brukes av firmwaren og av vertstestene i test/.
// =====================================================================
#pragma once
#include <math.h>

namespace calc {

const float PI_F = 3.14159265f;

// ADC-verdi (0..adcMax) -> °C for NTC med pull-up mot Vref.
// Returnerer 999 ved kortslutning og -273 ved åpen krets.
inline float thermistorC(float adc, float adcMax, float pullup, float r25, float beta) {
  if (adc <= 0.5f) return 999.0f;
  if (adc >= adcMax - 0.5f) return -273.0f;
  float r = pullup * adc / (adcMax - adc);
  float invT = 1.0f / 298.15f + logf(r / r25) / beta;
  return 1.0f / invT - 273.15f;
}

// Tverrsnitt av filament (mm²)
inline float area(float dia) { return PI_F * 0.25f * dia * dia; }

// Massebalanse: hvor fort (mm/min) må filamentet trekkes for å få
// ønsket diameter når skruen leverer rpm * outPerRev mm³/min?
inline float autoLineSpeed(float rpm, float outPerRev, float dia, float trimPct) {
  if (dia <= 0.0f || rpm <= 0.0f) return 0.0f;
  return rpm * outPerRev / area(dia) * (1.0f + trimPct / 100.0f);
}

// Effektiv viklediameter på spolen etter 'revs' omdreininger.
// Enkel modell: én lagvikling = width/fil omdreininger, hvert lag
// legger 2*fil til diameteren. Viklingen midt i laget brukes.
inline float effectiveDiameter(float core, float width, float fil, float revs, bool comp) {
  if (!comp || width <= 0.0f || fil <= 0.0f) return core + fil;
  float turnsPerLayer = width / fil;
  if (turnsPerLayer < 1.0f) turnsPerLayer = 1.0f;
  float layers = floorf(revs / turnsPerLayer);
  return core + (2.0f * layers + 1.0f) * fil;
}

// Spole-o/min for en gitt linjehastighet (mm/min) og viklediameter (mm)
inline float rpmForSpeed(float v, float dia) {
  return (dia > 0.0f) ? v / (PI_F * dia) : 0.0f;
}

// Steg per sekund for et turtall
inline float stepsPerSecond(float rpm, float stepsPerRev) { return rpm * stepsPerRev / 60.0f; }

// Korreksjon etter måling med skyvelære (automodus):
// Ny utbytte-faktor slik at målt diameter blir målet med trim = 0.
inline float correctedOutput(float outPerRev, float measured, float target, float trimPct) {
  return outPerRev * (measured * measured) / (target * target) * (1.0f + trimPct / 100.0f);
}

// Korreksjon i manuell modus: ny linjehastighet (samme enhet som v), trim = 0.
inline float correctedManualSpeed(float v, float measured, float target, float trimPct) {
  return v * (1.0f + trimPct / 100.0f) * (measured * measured) / (target * target);
}

// Strekkforhold (draw-down): hastighet på spolen / hastighet ut av dysen.
// > 1 betyr at strengen strekkes ned (ønsket), < 1 at den må svelle opp.
inline float drawRatio(float nozzle, float target) {
  return (target > 0.0f) ? (nozzle * nozzle) / (target * target) : 0.0f;
}

inline float clampf(float v, float lo, float hi) { return v < lo ? lo : (v > hi ? hi : v); }

}  // namespace calc
