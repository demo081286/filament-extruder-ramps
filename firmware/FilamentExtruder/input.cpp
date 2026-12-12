#include "input.h"
#include "config.h"

static volatile int16_t encRaw = 0;
static volatile bool clicked = false;
static volatile bool killLatched = false;

static volatile uint8_t *en1In, *en2In, *encIn, *killIn;
static uint8_t en1Mask, en2Mask, encMask, killMask;

static uint32_t beepUntil = 0;
static bool beeping = false;

// Kvadratur-dekoding: index = (forrige << 2) | nå
static const int8_t QUAD[16] = {0, -1, 1, 0, 1, 0, 0, -1, -1, 0, 0, 1, 0, 1, -1, 0};

ISR(TIMER4_COMPA_vect) {
  static uint8_t prev = 0;
  static uint8_t btnCnt = 0;
  static bool btnDown = false;
  static uint8_t killCnt = 0;

  uint8_t cur = ((*en1In & en1Mask) ? 2 : 0) | ((*en2In & en2Mask) ? 1 : 0);
  encRaw += QUAD[(prev << 2) | cur];
  prev = cur;

  // Knapp er aktiv lav. Krever 20 ms stabilt signal.
  bool pressed = !(*encIn & encMask);
  if (pressed) {
    if (btnCnt < 20) btnCnt++;
    else if (!btnDown) { btnDown = true; clicked = true; }
  } else {
    if (btnCnt > 0) btnCnt--;
    else btnDown = false;
  }

#if USE_KILL_BUTTON
  if (!(*killIn & killMask)) {
    if (++killCnt >= 30) killLatched = true;
  } else {
    killCnt = 0;
  }
#endif
}

static void setupPin(uint8_t pin, volatile uint8_t *&reg, uint8_t &mask) {
  pinMode(pin, INPUT_PULLUP);
  reg = portInputRegister(digitalPinToPort(pin));
  mask = digitalPinToBitMask(pin);
}

void input::begin() {
  setupPin(BTN_EN1, en1In, en1Mask);
  setupPin(BTN_EN2, en2In, en2Mask);
  setupPin(BTN_ENC, encIn, encMask);
  setupPin(KILL_PIN, killIn, killMask);
  pinMode(BEEPER_PIN, OUTPUT);
  digitalWrite(BEEPER_PIN, LOW);

  // Timer4: CTC, /64, 1 kHz
  cli();
  TCCR4A = 0;
  TCCR4B = _BV(WGM42) | _BV(CS41) | _BV(CS40);
  TCNT4 = 0;
  OCR4A = (F_CPU / 64 / 1000) - 1;
  TIMSK4 = _BV(OCIE4A);
  sei();
}

int16_t input::takeDetents() {
  uint8_t sreg = SREG;
  cli();
  int16_t d = encRaw / ENCODER_STEPS_PER_DETENT;
  encRaw -= d * ENCODER_STEPS_PER_DETENT;
  SREG = sreg;
#if ENCODER_REVERSE
  d = -d;
#endif
  return d;
}

bool input::takeClick() {
  uint8_t sreg = SREG;
  cli();
  bool c = clicked;
  clicked = false;
  SREG = sreg;
  return c;
}

bool input::killPressed() { return killLatched; }

void input::beep(uint16_t ms) {
#if USE_BEEPER
  digitalWrite(BEEPER_PIN, HIGH);
  beeping = true;
  beepUntil = millis() + ms;
#else
  (void)ms;
#endif
}

void input::update() {
  if (beeping && (int32_t)(millis() - beepUntil) >= 0) {
    digitalWrite(BEEPER_PIN, LOW);
    beeping = false;
  }
}
