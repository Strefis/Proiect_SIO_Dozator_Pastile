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

void openDoor() {
  servo.attach(servoPin);
  servo.write(activeAngle);
}
void detachServo(){
  servo.detach();
}

void closeDoor() {
  servo.attach(servoPin);
  servo.write(restAngle);
}
}
