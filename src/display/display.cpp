#include "display.h"
#include "../controls/controls.h"
#include <Arduino.h>
#include <SSD1306.h>

namespace {
  SSD1306 display;
  bool fingerprintStateActive = false;
  bool fingerprintStatePersistent = false;
  unsigned long fingerprintStateStartedAt = 0;
  const unsigned long fingerprintStateDuration = 2500;

  void renderFingerprintState(const __FlashStringHelper* title, const __FlashStringHelper* fixedMessage, const char* message = nullptr) {
    display.clear();
    display.setScale(1);
    display.setCaret(0, 0);
    display.print(title);
    display.setCaret(0, 16);
    if (fixedMessage) {
      display.print(fixedMessage);
    } else {
      display.print(message);
    }
    display.update();
  }

  // afiseaza 07 in loc de 7
  void printTwoDigits(int value) {
    if (value < 10) {
      display.print(F("0"));
    }
    display.print(value);
  }
}

namespace displayModule {
  void begin() {
    display.init();
  }

  void showStartupMessage() {
    display.clear();
    display.setScale(1);
    display.setCaret(0, 0);
    display.print(F("OLED OK"));
    display.update();
  }

  void showClock(bool rtcReadOk, const tmElements_t& time) {
    if (fingerprintStateActive) {
      if (fingerprintStatePersistent || ((millis() - fingerprintStateStartedAt) < fingerprintStateDuration)) {
        return;
      }
      fingerprintStateActive = false;
    }
    if (controlsModule::SettingActive()) {
      return;
    }

    display.clear();
    display.setScale(1);
    display.setCaret(0, 0);
    display.print(rtcReadOk ? F("RTC OK") : F("RTC FAIL"));
    if (rtcReadOk) {
      display.setScale(2);
      display.setCaret(0, 16);
      printTwoDigits(time.Hour);
      display.print(F(":"));
      printTwoDigits(time.Minute);
      display.print(F(":"));
      printTwoDigits(time.Second);
    }
  }

  void showFingerprintRecognized(unsigned int id) {
    display.clear();
    display.setScale(1);
    display.setCaret(0, 0);
    display.print(F("FINGERPRINT OK"));
    display.setCaret(0, 16);
    display.print(F("ID: "));
    display.print(static_cast<int>(id));
    display.update();

    fingerprintStateActive = true;
    fingerprintStatePersistent = false;
    fingerprintStateStartedAt = millis();
  }

  void showFingerprintUnrecognized() {
    renderFingerprintState(F("FINGERPRINT"), F("Not recognized"));
    fingerprintStateActive = true;
    fingerprintStatePersistent = false;
    fingerprintStateStartedAt = millis();
  }

  void showFingerprintEnrollment(const char* message) {
    renderFingerprintState(F("ENROLLMENT"), nullptr, message);
    fingerprintStateActive = true;
    fingerprintStatePersistent = true;
  }

  void clearFingerprintState() {
    fingerprintStateActive = false;
    fingerprintStatePersistent = false;
  }

  void showPillCooldown(int hour, int minute) {
    display.clear();
    display.setScale(3);
    display.setCaret(0, 16);
    printTwoDigits(hour);
    display.print(F(":"));
    printTwoDigits(minute);
    display.update();
  }

  void update() {
    display.update();
  }
}