#include "sensor.h"

#include <Arduino.h>

namespace {
const int sensorPin = A0;
}

namespace sensorModule {
int detectionThreshold = 500;

void begin() {
  pinMode(sensorPin, INPUT);
}

int read() {
  return analogRead(sensorPin);
}

bool detected(){
  if(detectionThreshold > analogRead(sensorPin))
  return true;
  else
  return false;
}
}
