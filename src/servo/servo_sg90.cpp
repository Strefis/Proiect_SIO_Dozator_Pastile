#include "servo_sg90.h"
#include "../defines/defines.h"

#include <Arduino.h>

// Servo SG90 pe pin 9 = OC1A, generat hardware de Timer1 (Fast PWM, mod 14).
// Pulsul e facut de timer, fara intreruperi, deci SoftwareSerial (senzorul de amprenta)
// care opreste intreruperile nu mai poate deforma pulsul -> servo-ul nu mai tremura.
// Pulsurile raman pornite tot timpul ca servo-ul sa tina usa in pozitie
// (altfel usa se poate misca si senzorul citeste gresit).
// Nu folosi biblioteca Servo.h impreuna cu acest modul: si ea foloseste Timer1.

namespace {
const int servoPin = servo_pin; // OC1A
const int closedAngle = servo_closedAngle;
const int openAngle = servo_openAngle;

// 16 MHz / prescaler 8 = 2 MHz -> 1 tick = 0.5 us
const int TICKS_PER_US = 2;
const unsigned int PERIOD_TICKS = 40000;           // 20 ms (50 Hz)
// aceleasi limite ca biblioteca Servo, ca unghiurile sa insemne acelasi lucru
const int MIN_PULSE_US = 544;
const int MAX_PULSE_US = 2400;

bool doorOpen = false;

void moveTo(int angle) {
  OCR1A = map(angle, 0, 180, MIN_PULSE_US * TICKS_PER_US, MAX_PULSE_US * TICKS_PER_US);
}
}

namespace servoModule {

void begin() {
  pinMode(servoPin, OUTPUT);

  // Fast PWM, TOP = ICR1 (mod 14), prescaler 8, iesire pe OC1A.
  // COM1B ramane 0: pinul 10 (OC1B) e RX pentru amprenta.
  OCR1A = map(openAngle, 0, 180, MIN_PULSE_US * TICKS_PER_US, MAX_PULSE_US * TICKS_PER_US);
  ICR1 = PERIOD_TICKS - 1;
  TCCR1A = _BV(COM1A1) | _BV(WGM11);
  TCCR1B = _BV(WGM13) | _BV(WGM12) | _BV(CS11);

  openDoor();
}

void openDoor() {
  moveTo(openAngle);
  doorOpen = true;
}

void closeDoor() {
  moveTo(closedAngle);
  doorOpen = false;
}

bool isDoorOpen() {
  return doorOpen;
}
}
