#include "stepper_28BYJ.h"
#include "../defines/defines.h"
#include <Arduino.h>
#include <Stepper.h>

namespace {
const int in1Pin = 7;
const int in2Pin = 8;
const int in3Pin = 12;
const int in4Pin = 13;

const int stepsPerRevolution = stepper_stepsPerRevolution;                   // 28BYJ-48, full-step
const int steps45Degrees = stepper_steps45Degrees;     // 256 pasi

// Atentie la ordinea pinilor: IN1, IN3, IN2, IN4
Stepper motor(stepsPerRevolution, in1Pin, in3Pin, in2Pin, in4Pin);

void releaseCoils() {
  // Opreste curentul prin bobine ca sa nu se incalzeasca motorul si driverul
  digitalWrite(in1Pin, LOW);
  digitalWrite(in2Pin, LOW);
  digitalWrite(in3Pin, LOW);
  digitalWrite(in4Pin, LOW);
}
}

namespace stepperModule {
void begin(int rpm) {
  motor.setSpeed(rpm);
}

void dropPill() {
  motor.step(steps45Degrees);
  releaseCoils();
}

void rotate45Reverse() {
  motor.step(-steps45Degrees);
  releaseCoils();
}
}