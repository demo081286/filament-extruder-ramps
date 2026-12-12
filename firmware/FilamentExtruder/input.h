#pragma once
#include <Arduino.h>

// Enkoder, klikk-knapp, stopp-knapp og summer på Smart Controller.
// Leses av Timer4 med 1 kHz så ingen klikk går tapt mens LCD oppdateres.
namespace input {
void begin();
void update();            // styrer summeren
int16_t takeDetents();    // antall hakk siden sist (+/-)
bool takeClick();         // true én gang per trykk
bool killPressed();       // stopp-knappen er trykket (låses)
void beep(uint16_t ms);
}
