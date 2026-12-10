#include "servo_sg90.h"
#include "../defines/defines.h"

#include <Arduino.h>
#include <Servo.h>

namespace {
const int servoPin = 9;
const int restAngle = servo_restAngle;
const int activeAngle = servo_activeAngle;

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
