#include <Arduino.h>
#include <Mouse.h>

// Firmware for an optical 'spinner' control, as used on arcade game
// "Tempest" and others.
//
// See project here: https://keveney.com/posts/arcade-spinner/
//
// Reads pulses from two photointerrupters and presents as
// a mouse device on the USB port.  Only the X axis of the
// mouse is affected.
//
// The signal pins are wired to go low when the light path
// is interrupted, and have external pull-up.
//
// The photointerrupters are staggered to form a 'quadrature encoder.'
// Their state (taken as a 2 bit number) changes as follows:
//
//    forward sequence: 00 10 11 01 ...
//    reverse sequence: 00 01 11 10 ...
//
// We record the state and advance/retreat the raw position
// based on which direction it moved.
//

// The original project used these pins for the photointerrupter inputs.
// On the SAMD21 version of the Seeed studio XIAO, pins 5 and 7 share
// the same interrupt, so they should not be used together.  If you
// port to another processor, check the docs or code for similar
// restrictions.
//
#define PIN_PHINT_A 9
#define PIN_PHINT_B 10

// This scaling value worked well for the author.
// To invert reported direction, make negative.
// To speed up, increase the magnitude.
//
#define SCALE (-2)

int oldState;
int oldRawPos;
int rawPos;

// Read our pins & get curent state as a two bit integer.
//
int readState() {

  // note: If the pins are on the same physical port, we could read them
  // both at once.  Let's keep it simple for now, and see if this really
  // necessary.
  //
  return digitalRead(PIN_PHINT_A) << 1 | digitalRead(PIN_PHINT_B);
}

// Interrupt handler for both pins is assigned to this function.
// Since we leave interrupts disabled, there should be no
// reentrancy issues
//
void newState() {

  int state = readState();

  if (state == oldState) {  // sanity check
    return;
  }

  // This logic assumes no steps are missed.
  // Should we check for that?
  // If steps are missed what should we do?
  //
  switch (oldState) {
    case 0b00:  // expecting 10 or 01
      rawPos += (state == 0b10) ? 1 : -1;
      break;
    case 0b10:  // expecting 11 or 00
      rawPos += (state == 0b11) ? 1 : -1;
      break;
    case 0b11:  // expecting 01 or 10
      rawPos += (state == 0b01) ? 1 : -1;
      break;
  //case 0b01:  // expecting 00 or 11
    default:
      rawPos += (state == 0b00) ? 1 : -1;
      break;
  }
  oldState = state;
}

void setup() {

  // Serial.begin(115200);

  pinMode(PIN_PHINT_A, INPUT);
  pinMode(PIN_PHINT_B, INPUT);

  Mouse.begin();

  rawPos = oldRawPos = 0;
  oldState = readState();

  attachInterrupt(digitalPinToInterrupt(PIN_PHINT_A), newState, CHANGE);
  attachInterrupt(digitalPinToInterrupt(PIN_PHINT_B), newState, CHANGE);

}

void loop() {
  int x;
  if (oldRawPos != rawPos) {
    x = (rawPos - oldRawPos) * SCALE;
/*
    Serial.print("mouse move: ");
    Serial.print(x);
    Serial.print(" rawpos: ");
    Serial.println(rawPos);
*/
    Mouse.move(x, 0, 0);
    oldRawPos = rawPos;
  }
}
