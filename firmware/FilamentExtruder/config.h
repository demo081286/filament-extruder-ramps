// =====================================================================
//  config.h – ALT du normalt trenger å tilpasse ligger her.
//
//  Antagelser (endre hvis din maskin er annerledes):
//   * Kort: Arduino Mega 2560 (ATmega2560) + RAMPS 1.4
//   * Display: RepRapDiscount Smart Controller, 20x4 tegn, blått/hvitt,
//     koblet med to flatkabler (EXP1/EXP2). Dreieknappen er en
//     roterende enkoder med trykk (ikke et ekte potmeter).
//   * Termistor: 100k NTC, beta 3950 (vanlig "100k 3D-printer"-sensor),
//     i T0-kontakten. RAMPS har 4,7k pull-up.
//   * Varmeelement: 12 V 50 W på D10 (hotend-utgangen).
//   * Ekstruderskrue-motor på E0-sokkelen, spole-motor på E1-sokkelen.
//   * Dyse 3,0 mm: strengen trekkes (strekkes) ned til 1,75 mm av spolen.
// =====================================================================
#pragma once
#include "pins_ramps14.h"

// ---------------------------------------------------------------------
//  Motorer – hvilken RAMPS-sokkel brukes til hva
// ---------------------------------------------------------------------
#define EXTRUDER_STEP_PIN    E0_STEP_PIN
#define EXTRUDER_DIR_PIN     E0_DIR_PIN
#define EXTRUDER_ENABLE_PIN  E0_ENABLE_PIN

#define WINDER_STEP_PIN      E1_STEP_PIN
#define WINDER_DIR_PIN       E1_DIR_PIN
#define WINDER_ENABLE_PIN    E1_ENABLE_PIN

// Snu retning hvis motoren går feil vei (true/false)
#define EXTRUDER_INVERT_DIR  false
#define WINDER_INVERT_DIR    false

// Ekstruderskrue
#define EXTRUDER_MOTOR_STEPS  200     // hele steg per omdr. (1,8° = 200)
#define EXTRUDER_MICROSTEPS   16      // jumpere under driveren (A4988: 16)
#define EXTRUDER_GEAR_RATIO   1.0     // motoromdr. per skrueomdr. (f.eks. 5.18 for 5,18:1 planetgir)
#define EXTRUDER_MAX_RPM      60.0    // maks skrue-o/min som kan stilles inn
#define EXTRUDER_ACCEL_RPM_S  5.0     // rampe (o/min per sekund) – myk start/stopp

// Spole (opptrekk)
#define WINDER_MOTOR_STEPS    200
#define WINDER_MICROSTEPS     16
#define WINDER_GEAR_RATIO     1.0     // motoromdr. per spoleomdr.
#define WINDER_MAX_RPM        60.0
#define WINDER_ACCEL_RPM_S    20.0

// Hold motorstrøm på når motoren står stille (1) eller slå av driver (0)
#define HOLD_MOTORS_WHEN_STOPPED 0

// ---------------------------------------------------------------------
//  Dyse
// ---------------------------------------------------------------------
// Diameter på dysehullet. Brukes til å vise strekkforholdet på displayet
// (hvor mye fortere spolen trekker enn plasten kommer ut av dysen).
// Selve hastighetsberegningen bruker massebalanse og virker for alle dyser.
#define NOZZLE_DIA  3.0   // mm

// ---------------------------------------------------------------------
//  Termistor
// ---------------------------------------------------------------------
#define THERMISTOR_R25     100000.0   // ohm ved 25 °C
#define THERMISTOR_BETA    3950.0     // beta-verdi fra databladet
#define THERMISTOR_PULLUP  4700.0     // pull-up på RAMPS (4,7k)
#define TEMP_OVERSAMPLE    16         // antall ADC-målinger per avlesning

// ---------------------------------------------------------------------
//  Varme og sikkerhet
// ---------------------------------------------------------------------
#define HEATER_MAX_PWM        255     // 0-255. Senk hvis elementet er for kraftig
#define MAX_SET_TEMP          260     // høyeste temperatur som kan stilles inn
#define MAX_TEMP              275     // over dette: NØDSTOPP (også ved kortsluttet sensor)
#define MIN_TEMP              -5      // under dette: sensor frakoblet -> NØDSTOPP
#define PID_FUNCTIONAL_RANGE  15      // utenfor ±15 °C: full på / helt av

// Oppvarmingsvakt: under oppvarming må temp stige minst
// WATCH_INCREASE_C grader hvert WATCH_PERIOD_S sekund.
#define WATCH_PERIOD_S        60
#define WATCH_INCREASE_C      2

// Termisk rømming: når måltemp er nådd, og temp faller mer enn
// RUNAWAY_HYSTERESIS_C under mål i mer enn RUNAWAY_PERIOD_S sekunder.
#define RUNAWAY_PERIOD_S      60
#define RUNAWAY_HYSTERESIS_C  15

// PID-standardverdier (enheter: PWM 0-255, °C, sekunder).
// Kjør "PID autotune" fra menyen for å finne riktige verdier.
#define DEFAULT_KP   20.0
#define DEFAULT_KI   0.8
#define DEFAULT_KD   80.0
#define AUTOTUNE_CYCLES       5
#define AUTOTUNE_TIMEOUT_MIN  20

// ---------------------------------------------------------------------
//  Display og knapper
// ---------------------------------------------------------------------
#define LCD_COLS  20
#define LCD_ROWS  4
#define ENCODER_STEPS_PER_DETENT 4    // 4 for de fleste Smart Controller-enkodere
#define ENCODER_REVERSE   0           // 1 = snu dreieretning
#define USE_KILL_BUTTON   1           // 1 = stopp-knappen (D41) gir nødstopp
#define USE_BEEPER        1
#define MENU_TIMEOUT_S    60          // tilbake til statusbildet etter inaktivitet
#define TRIM_STEP_PCT     0.5         // trim per klikk på statusbildet

// ---------------------------------------------------------------------
//  Fabrikkinnstillinger (kan endres i menyen, lagres i EEPROM)
// ---------------------------------------------------------------------
#define DEFAULT_TARGET_TEMP       190.0   // °C
#define DEFAULT_EXTRUDER_RPM      10.0    // skrue o/min
#define DEFAULT_TARGET_DIA        1.75    // mm ferdig filament
#define DEFAULT_OUTPUT_PER_REV    200.0   // mm³ plast per skrueomdreining (KALIBRERES!)
#define DEFAULT_MANUAL_SPEED      1.0     // m/min i manuell spolemodus
#define DEFAULT_CORE_DIA          100.0   // mm, diameter på spolekjernen der filamentet ligger
#define DEFAULT_SPOOL_WIDTH       65.0    // mm, innvendig bredde på spolen
#define DEFAULT_MIN_EXTRUDE_TEMP  170.0   // °C, skruen går ikke under dette
#define DEFAULT_FAN_PCT           0.0
#define DEFAULT_BUILDUP_COMP      1       // 1 = kompenser for at spolen blir tykkere
