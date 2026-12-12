#include "steppers.h"
#include "config.h"
#include "calc.h"

// Timer1 og Timer3 i CTC-modus, prescaler 64 -> 250 kHz tellefrekvens.
// Laveste steghastighet ~3,8 steg/s, høyeste begrenset av MAX_STEP_RATE.
static const float TIMER_HZ = F_CPU / 64.0f;
static const float MIN_STEP_RATE = 4.0f;
static const float MAX_STEP_RATE = 10000.0f;
static const uint16_t MIN_OCR = 24;
static const uint16_t UPDATE_INTERVAL_MS = 5;

struct Chan {
  volatile uint8_t *stepPort;
  uint8_t stepMask;
  uint8_t enablePin;
  float spr;          // steg per omdreining (utgående aksel)
  float maxRpm;
  float accel;        // steg/s²
  float target;       // steg/s
  float current;      // steg/s
  bool driverOn;
  volatile uint32_t count;
};

static Chan ch[2];
static uint32_t lastUpdate = 0;

// Kort steg-puls (~2 µs, holder for A4988 og DRV8825)
#define STEP_PULSE(c)                         \
  do {                                        \
    *(c).stepPort |= (c).stepMask;            \
    __builtin_avr_delay_cycles(F_CPU / 500000); \
    *(c).stepPort &= ~(c).stepMask;           \
    (c).count++;                              \
  } while (0)

ISR(TIMER1_COMPA_vect) { STEP_PULSE(ch[0]); }
ISR(TIMER3_COMPA_vect) { STEP_PULSE(ch[1]); }

static void setupChannel(Chan &c, uint8_t stepPin, uint8_t dirPin, uint8_t enPin, bool invertDir,
                         float motorSteps, float micro, float gear, float maxRpm, float accelRpmS) {
  pinMode(stepPin, OUTPUT);
  digitalWrite(stepPin, LOW);
  pinMode(dirPin, OUTPUT);
  digitalWrite(dirPin, invertDir ? HIGH : LOW);
  pinMode(enPin, OUTPUT);
  digitalWrite(enPin, HIGH);  // aktiv lav: HIGH = av
  c.stepPort = portOutputRegister(digitalPinToPort(stepPin));
  c.stepMask = digitalPinToBitMask(stepPin);
  c.enablePin = enPin;
  c.spr = motorSteps * micro * gear;
  c.maxRpm = maxRpm;
  c.accel = accelRpmS * c.spr / 60.0f;
  c.target = c.current = 0;
  c.driverOn = false;
  c.count = 0;
}

static void applyRate(uint8_t i, float rate) {
  bool run = rate >= MIN_STEP_RATE;
  uint16_t ocr = 65535;
  if (run) {
    float o = TIMER_HZ / rate - 1.0f;
    if (o > 65535.0f) o = 65535.0f;
    if (o < MIN_OCR) o = MIN_OCR;
    ocr = (uint16_t)o;
  }
  uint8_t sreg = SREG;
  cli();
  if (i == 0) {
    if (run) {
      OCR1A = ocr;
      if (TCNT1 > ocr) TCNT1 = 0;
      TIMSK1 |= _BV(OCIE1A);
    } else {
      TIMSK1 &= ~_BV(OCIE1A);
    }
  } else {
    if (run) {
      OCR3A = ocr;
      if (TCNT3 > ocr) TCNT3 = 0;
      TIMSK3 |= _BV(OCIE3A);
    } else {
      TIMSK3 &= ~_BV(OCIE3A);
    }
  }
  SREG = sreg;
}

static void setDriver(Chan &c, bool on) {
  if (c.driverOn == on) return;
  c.driverOn = on;
  digitalWrite(c.enablePin, on ? LOW : HIGH);
}

void steppers::begin() {
  setupChannel(ch[0], EXTRUDER_STEP_PIN, EXTRUDER_DIR_PIN, EXTRUDER_ENABLE_PIN, EXTRUDER_INVERT_DIR,
               EXTRUDER_MOTOR_STEPS, EXTRUDER_MICROSTEPS, EXTRUDER_GEAR_RATIO, EXTRUDER_MAX_RPM,
               EXTRUDER_ACCEL_RPM_S);
  setupChannel(ch[1], WINDER_STEP_PIN, WINDER_DIR_PIN, WINDER_ENABLE_PIN, WINDER_INVERT_DIR,
               WINDER_MOTOR_STEPS, WINDER_MICROSTEPS, WINDER_GEAR_RATIO, WINDER_MAX_RPM,
               WINDER_ACCEL_RPM_S);

  // Arduino-kjernen setter Timer1/3 opp for PWM; vi tar dem over.
  cli();
  TCCR1A = 0;
  TCCR1B = _BV(WGM12) | _BV(CS11) | _BV(CS10);  // CTC, /64
  TCNT1 = 0;
  OCR1A = 65535;
  TIMSK1 = 0;
  TCCR3A = 0;
  TCCR3B = _BV(WGM32) | _BV(CS31) | _BV(CS30);
  TCNT3 = 0;
  OCR3A = 65535;
  TIMSK3 = 0;
  sei();
}

void steppers::setTargetRpm(Channel c, float rpm) {
  rpm = calc::clampf(rpm, 0.0f, ch[c].maxRpm);
  float rate = calc::stepsPerSecond(rpm, ch[c].spr);
  if (rate > MAX_STEP_RATE) rate = MAX_STEP_RATE;
  ch[c].target = rate;
}

float steppers::targetRpm(Channel c) { return ch[c].target * 60.0f / ch[c].spr; }
float steppers::currentRpm(Channel c) { return ch[c].current * 60.0f / ch[c].spr; }
float steppers::stepsPerRev(Channel c) { return ch[c].spr; }

uint32_t steppers::stepCount(Channel c) {
  uint8_t sreg = SREG;
  cli();
  uint32_t v = ch[c].count;
  SREG = sreg;
  return v;
}

void steppers::resetStepCount(Channel c) {
  uint8_t sreg = SREG;
  cli();
  ch[c].count = 0;
  SREG = sreg;
}

void steppers::stopAll(bool immediate) {
  for (uint8_t i = 0; i < 2; i++) {
    ch[i].target = 0;
    if (immediate) {
      ch[i].current = 0;
      applyRate(i, 0);
      setDriver(ch[i], false);
    }
  }
}

void steppers::update() {
  uint32_t now = millis();
  uint32_t elapsed = now - lastUpdate;
  if (elapsed < UPDATE_INTERVAL_MS) return;
  lastUpdate = now;
  float dt = elapsed / 1000.0f;
  if (dt > 0.1f) dt = 0.1f;

  for (uint8_t i = 0; i < 2; i++) {
    Chan &c = ch[i];
    float before = c.current;
    float step = c.accel * dt;
    if (c.current < c.target) {
      c.current = min(c.target, c.current + step);
    } else if (c.current > c.target) {
      c.current = max(c.target, c.current - step);
    }
    bool moving = c.current >= MIN_STEP_RATE || c.target > 0;
    setDriver(c, moving || HOLD_MOTORS_WHEN_STOPPED);
    if (c.current != before || !moving) applyRate(i, c.current);
  }
}
