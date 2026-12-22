#include "input.h"

#include <Arduino.h>

#include "config.h"

namespace input {
namespace {

volatile int32_t encCount = 0;
volatile uint8_t encState = 0;
portMUX_TYPE encMux = portMUX_INITIALIZER_UNLOCKED;

// Valid quadrature transitions: +1 / -1; invalid (bounce) ones count 0.
const int8_t QDEC[16] = {0, -1, 1, 0, 1, 0, 0, -1, -1, 0, 0, 1, 0, 1, -1, 0};

void IRAM_ATTR onEncoder() {
  uint8_t s = (uint8_t)((digitalRead(PIN_ENC_A) << 1) | digitalRead(PIN_ENC_B));
  portENTER_CRITICAL_ISR(&encMux);
  encState = (uint8_t)(((encState << 2) | s) & 0x0F);
  encCount += QDEC[encState];
  portEXIT_CRITICAL_ISR(&encMux);
}

struct Button {
  uint8_t pin;
  bool stable;     // true = pressed
  bool lastRaw;
  uint32_t changedAt;
  uint32_t pressedAt;
  bool holdFired;
};

Button knob{PIN_ENC_PUSH, false, false, 0, 0, false};
Button top{PIN_BLACKOUT, false, false, 0, 0, false};
Button k0{PIN_K0, false, false, 0, 0, false};

// Returns +1 on press, -1 on release, 0 otherwise.
int update(Button& b, uint32_t now) {
  bool raw = digitalRead(b.pin) == LOW;
  if (raw != b.lastRaw) {
    b.lastRaw = raw;
    b.changedAt = now;
  }
  if (raw != b.stable && now - b.changedAt >= BUTTON_DEBOUNCE_MS) {
    b.stable = raw;
    if (raw) {
      b.pressedAt = now;
      b.holdFired = false;
      return 1;
    }
    return -1;
  }
  return 0;
}

// Ignore the release debounce interval when deciding if it was a hold.
// If a redraw covered the threshold, also recognize a hold on release.
bool held(const Button& b,int edge,uint32_t now) {
  return !b.holdFired &&
         ((b.stable && b.lastRaw && now-b.pressedAt >= K0_HOLD_MS) ||
          (edge==-1 && b.changedAt-b.pressedAt >= K0_HOLD_MS));
}

}  // namespace

void begin() {
  pinMode(PIN_ENC_A, INPUT_PULLUP);
  pinMode(PIN_ENC_B, INPUT_PULLUP);
  pinMode(PIN_ENC_PUSH, INPUT_PULLUP);
  pinMode(PIN_BLACKOUT, INPUT_PULLUP);
  pinMode(PIN_K0, INPUT_PULLUP);
  encState = (uint8_t)((digitalRead(PIN_ENC_A) << 1) | digitalRead(PIN_ENC_B));
  attachInterrupt(digitalPinToInterrupt(PIN_ENC_A), onEncoder, CHANGE);
  attachInterrupt(digitalPinToInterrupt(PIN_ENC_B), onEncoder, CHANGE);
}

int takeSteps() {
  portENTER_CRITICAL(&encMux);
  int32_t steps = encCount / ENCODER_STEPS_PER_DETENT;
  encCount -= steps * ENCODER_STEPS_PER_DETENT;
  portEXIT_CRITICAL(&encMux);
  return ENCODER_REVERSE ? -steps : steps;
}

Event poll(uint32_t now) {
  int b = update(top, now);
  if (held(top,b,now)) {
    top.holdFired = true;
    return Event::TopHold;
  }
  if (b == -1 && !top.holdFired) return Event::TopPress;
  if (update(knob, now) == 1) return Event::KnobPress;

  int e = update(k0, now);
  if (held(k0,e,now)) {
    k0.holdFired = true;
    return Event::K0Hold;
  }
  if (e == -1 && !k0.holdFired) return Event::K0Press;
  return Event::None;
}

}  // namespace input
