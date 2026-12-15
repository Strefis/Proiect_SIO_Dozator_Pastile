#include "sensor.h"
#include "../defines/defines.h"

#include <Arduino.h>

namespace {
const int sensorPin = A0;
}

namespace sensorModule {

void begin() {
  pinMode(sensorPin, INPUT);
}

int read() {
  return analogRead(sensorPin);
}

int readAverage() {
  long sum = 0;
  for (int i = 0; i < sensor_samples; i++) {
    sum += analogRead(sensorPin);
  }
  return sum / sensor_samples;
}

// Pastila poate creste valoarea (reflecta) sau o poate scadea (umbreste), in functie
// de unde cade -> conteaza diferenta in orice sens fata de compartimentul gol
bool detected(int value, int baseline) {
  return abs(value - baseline) >= sensor_pillDelta;
}
}
