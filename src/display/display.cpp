#include "display.h"
#include "../controls/controls.h"
#include "../defines/defines.h"
#include <Arduino.h>
#include <GyverOLED.h>

namespace {
  GyverOLED<SSD1306_128x64, OLED_NO_BUFFER> display;
  bool fingerprintStateActive = false;
  bool fingerprintStatePersistent = false;
  unsigned long fingerprintStateStartedAt = 0;
  const unsigned long fingerprintStateDuration = display_fingerprintStateDuration;
  int prevminute=0; // folosit ca ceasul sa dea clear o singura data la fiecare trecere de min pe rtc

  void printTwoDigits(int value) {
    if (value < 10) display.print('0');
    display.print(value);
  }

  void renderFingerprintState(const char* title, const char* message) {
    display.clear();
    display.setScale(1);
    display.setCursor(0, 0);   // coloana in pixeli, rand in linii de 8 px
    display.print(title);
    display.setCursor(0, 2);   // = y 16 px
    display.print(message);
  }
}

namespace displayModule {
  void begin() {
    display.init();
    display.clear();
  }

  void showStartupMessage() {
    display.clear();
    display.setScale(1);
    display.setCursor(0, 0);
    display.print(F("OLED OK"));
  }

  void showClock(bool rtcReadOk, const tmElements_t& time, int HoursUntilNextPill, int MinutesUntilNextPill) {
    if (fingerprintStateActive) {
      if (fingerprintStatePersistent || ((millis() - fingerprintStateStartedAt) < fingerprintStateDuration)) {
        return;
      }
      fingerprintStateActive = false;
    }
        if (controlsModule::SettingActive()) {
      return;
    }
    display.setScale(1);
    display.setCursor(0, 0);
    display.print(rtcReadOk ? F("RTC OK") : F("RTC FAIL"));
    if (rtcReadOk) {
      if(prevminute != time.Minute){
        display.clear();
      }
      prevminute = time.Minute;
      display.setScale(2);
      display.setCursor(0, 2);
      // format 24h: HH:MM:SS
      printTwoDigits(time.Hour);
      display.print(':');
      printTwoDigits(time.Minute);
      display.print(':');
      printTwoDigits(time.Second);

      display.setScale(1);
      display.setCursor(0, 5);
      display.print(F("Next Pill in:"));
      display.setCursor(0, 6);
      if(HoursUntilNextPill< 10){
        display.print(F("0"));
        display.print(HoursUntilNextPill);
      }else{
        display.print(HoursUntilNextPill);
      }
      display.print(':');
           
      if(MinutesUntilNextPill < 10){
        display.print(F("0"));
        display.print(MinutesUntilNextPill);
      }else{
        display.print(MinutesUntilNextPill);
      }
    }
  }

  void showFingerprintRecognized(unsigned int id) {
    display.clear();
    display.setScale(1);
    display.setCursor(0, 0);
    display.print(F("FINGERPRINT OK"));
    display.setCursor(0, 2);
    display.print(F("ID: "));
    display.print(id);

    fingerprintStateActive = true;
    fingerprintStatePersistent = false;
    fingerprintStateStartedAt = millis();
  }

  void showFingerprintUnrecognized() {
    renderFingerprintState("FINGERPRINT", "Not recognized");
    fingerprintStateActive = true;
    fingerprintStatePersistent = false;
    fingerprintStateStartedAt = millis();
  }

  void showFingerprintEnrollment(const char* message) {
    renderFingerprintState("ENROLLMENT", message);
    fingerprintStateActive = true;
    fingerprintStatePersistent = true;
  }

  void clearFingerprintState() {
    fingerprintStateActive = false;
    fingerprintStatePersistent = false;
  }

void showPillCooldown(int hour, int minute){
        display.setScale(3);
    display.setCursor(0, 3);
    if(hour< 10){
        display.print(F("0"));
        display.print(hour);
      }else{
        display.print(hour);
      }
      display.print(':');
           
      if(minute < 10){
        display.print(F("0"));
        display.print(minute);
      }else{
        display.print(minute);
      }
  }
void clearDisplay(){
  display.clear();
}
  void update() {
    // fara buffer, textul apare direct pe ecran; nu mai e nimic de trimis
  }
}
