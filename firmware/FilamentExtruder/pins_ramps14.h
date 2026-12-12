// =====================================================================
//  Pinnekart for RAMPS 1.4 på Arduino Mega 2560 (ATmega2560)
//  + RepRapDiscount Smart Controller (20x4 LCD, enkoder, EXP1/EXP2)
//
//  Tallene er Arduino-pinnenummer og samsvarer med Marlin sin
//  pins_RAMPS.h. Du skal normalt ikke trenge å endre noe her.
//  Hvilken driver-sokkel som brukes til hva, velges i config.h.
// =====================================================================
#pragma once

// ---- Stepper-sokler ----
#define X_STEP_PIN    54   // A0
#define X_DIR_PIN     55   // A1
#define X_ENABLE_PIN  38

#define Y_STEP_PIN    60   // A6
#define Y_DIR_PIN     61   // A7
#define Y_ENABLE_PIN  56   // A2

#define Z_STEP_PIN    46
#define Z_DIR_PIN     48
#define Z_ENABLE_PIN  62   // A8

#define E0_STEP_PIN   26
#define E0_DIR_PIN    28
#define E0_ENABLE_PIN 24

#define E1_STEP_PIN   36
#define E1_DIR_PIN    34
#define E1_ENABLE_PIN 30

// ---- MOSFET-utganger ----
#define HEATER_0_PIN  10   // D10: "hotend"-utgangen (brukes til varmerøret)
#define FAN_PIN        9   // D9:  vifte (valgfri kjøling av filament)
#define HEATER_BED_PIN 8   // D8:  sengvarme (ikke i bruk, holdes AV)

// ---- Temperatursensorer (analoge kanaler) ----
#define TEMP_0_PIN    13   // A13: T0 (brukes)
#define TEMP_1_PIN    15   // A15: T1 (ikke i bruk)
#define TEMP_BED_PIN  14   // A14: T2 (ikke i bruk)

// ---- RepRapDiscount Smart Controller (EXP1/EXP2) ----
#define LCD_PINS_RS      16
#define LCD_PINS_ENABLE  17
#define LCD_PINS_D4      23
#define LCD_PINS_D5      25
#define LCD_PINS_D6      27
#define LCD_PINS_D7      29

#define BTN_EN1          31   // enkoder A
#define BTN_EN2          33   // enkoder B
#define BTN_ENC          35   // klikk på knappen
#define BEEPER_PIN       37   // aktiv summer
#define KILL_PIN         41   // stopp-knapp på displayet (hvis montert)
