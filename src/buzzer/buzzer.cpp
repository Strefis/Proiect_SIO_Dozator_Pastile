#include "buzzer.h"
#include "../defines/defines.h"
#include <Arduino.h>

namespace {
const int beepCount = 3;
const unsigned long onTimeMs = 200;    // cat timp suna un bip
const unsigned long offTimeMs = 200;   // pauza dintre bipuri

bool active = false;                   // secventa in curs
bool buzzerOn = false;
int beepsLeft = 0;
unsigned long lastChange = 0;
}

namespace buzzerModule {
void begin() {
  pinMode(buzzerPin, OUTPUT);
  digitalWrite(buzzerPin, LOW);
}

void beep3() {
  beepsLeft = beepCount;
  active = true;
  buzzerOn = false;
  // lastChange ramane vechi, deci primul bip porneste la urmatorul update()
  lastChange = millis() - offTimeMs;
}

void update(unsigned long now) {
  if (!active) {
    return;
  }

  if (buzzerOn) {
    // Bipul curent s-a terminat?
    if (now - lastChange >= onTimeMs) {
      digitalWrite(buzzerPin, LOW);
      buzzerOn = false;
      lastChange = now;
      beepsLeft--;
      if (beepsLeft <= 0) {
        active = false;
      }
    }
  } else {
    // Pauza s-a terminat? Pornim urmatorul bip
    if (now - lastChange >= offTimeMs) {
      digitalWrite(buzzerPin, HIGH);
      buzzerOn = true;
      lastChange = now;
    }
  }
}

bool isBusy() {
  return active;
}
}