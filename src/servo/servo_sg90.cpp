#include "servo_sg90.h"

#include <Arduino.h>
#include <Servo.h>

namespace {
const int servoPin = 9;
const int restAngle = 97;
const int activeAngle = 0;

Servo servo;
}

namespace servoModule {
void begin() {
  servo.attach(servoPin);
  servo.write(restAngle);
}

void openDoor() {
  servo.write(activeAngle);
}

void closeDoor() {
  servo.write(restAngle);
}
}
