// Vertstester for beregningene i calc.h.
// Kjør:  g++ -std=c++11 -I../firmware/FilamentExtruder test_calc.cpp -o t && ./t
#include <cstdio>
#include <cmath>
#include "calc.h"

static int failures = 0;
#define NEAR(a, b, tol)                                                              \
  do {                                                                               \
    double _a = (a), _b = (b);                                                       \
    if (std::fabs(_a - _b) > (tol)) {                                                \
      std::printf("FEIL %s:%d: %s = %.4f, forventet %.4f\n", __FILE__, __LINE__, #a, _a, _b); \
      failures++;                                                                    \
    }                                                                                \
  } while (0)

static float adcFor(float tempC) {
  // Invers av beta-ligningen for å lage test-ADC-verdier
  float r = 100000.0f * std::exp(3950.0f * (1.0f / (tempC + 273.15f) - 1.0f / 298.15f));
  return 1023.0f * r / (r + 4700.0f);
}

int main() {
  using namespace calc;

  // Termistor
  NEAR(thermistorC(adcFor(25), 1023, 4700, 100000, 3950), 25.0, 0.1);
  NEAR(thermistorC(adcFor(200), 1023, 4700, 100000, 3950), 200.0, 0.1);
  NEAR(thermistorC(adcFor(250), 1023, 4700, 100000, 3950), 250.0, 0.1);
  NEAR(thermistorC(0, 1023, 4700, 100000, 3950), 999.0, 0.01);      // kortslutning
  NEAR(thermistorC(1023, 1023, 4700, 100000, 3950), -273.0, 0.01);  // åpen

  // Tverrsnitt 1,75 mm
  NEAR(area(1.75f), 2.4053, 0.001);

  // 10 o/min * 200 mm3/omdr = 2000 mm3/min -> 831.5 mm/min
  NEAR(autoLineSpeed(10, 200, 1.75f, 0), 831.5, 0.5);
  NEAR(autoLineSpeed(10, 200, 1.75f, 10), 831.5 * 1.1, 0.5);
  NEAR(autoLineSpeed(0, 200, 1.75f, 0), 0.0, 1e-6);

  // Spoleoppbygging: 65 mm bredde / 1,75 = 37,1 omdr per lag
  NEAR(effectiveDiameter(100, 65, 1.75f, 0, true), 101.75, 1e-3);
  NEAR(effectiveDiameter(100, 65, 1.75f, 36, true), 101.75, 1e-3);
  NEAR(effectiveDiameter(100, 65, 1.75f, 38, true), 105.25, 1e-3);
  NEAR(effectiveDiameter(100, 65, 1.75f, 1000, false), 101.75, 1e-3);

  // Spole-o/min
  NEAR(rpmForSpeed(831.5f, 101.75f), 2.601, 0.01);
  NEAR(stepsPerSecond(60, 3200), 3200.0, 1e-3);

  // Korreksjon: målt 1.85 i stedet for 1.75 -> skruen gir mer enn antatt
  float corr = correctedOutput(200, 1.85f, 1.75f, 0);
  NEAR(corr, 200 * (1.85 * 1.85) / (1.75 * 1.75), 1e-3);
  // Etter korreksjon gir modellen en hastighet som gir 1.75 med faktisk flyt
  float vOld = autoLineSpeed(10, 200, 1.75f, 0);
  float qTrue = vOld * area(1.85f);
  float vNew = autoLineSpeed(10, corr, 1.75f, 0);
  NEAR(qTrue / vNew, area(1.75f), 1e-3);
  // Med trim aktiv
  float vTrim = autoLineSpeed(10, 200, 1.75f, 5);
  float qTrue2 = vTrim * area(1.70f);
  float corr2 = correctedOutput(200, 1.70f, 1.75f, 5);
  NEAR(qTrue2 / autoLineSpeed(10, corr2, 1.75f, 0), area(1.75f), 1e-3);
  // Manuell modus
  float vm = correctedManualSpeed(1.0f, 1.85f, 1.75f, 0);
  NEAR(1.0 * area(1.85f) / vm, area(1.75f), 1e-4);

  // Strekkforhold 3,0 mm dyse -> 1,75 mm
  NEAR(drawRatio(3.0f, 1.75f), 2.9388, 1e-3);
  NEAR(drawRatio(1.2f, 1.75f), 0.4702, 1e-3);

  if (failures) {
    std::printf("%d test(er) feilet\n", failures);
    return 1;
  }
  std::printf("Alle tester OK\n");
  return 0;
}
