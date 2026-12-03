#include <Wire.h>
#include <TimeLib.h>

#include "src/controls/controls.h"
#include "src/display/display.h"
#include "src/finger/finger.h"
#include "src/i2c_scanner/i2c_scanner.h"
#include "src/rtc/rtc.h"
#include "src/sensor/sensor.h"

tmElements_t KT;

void setup() {
  Serial.begin(9600);
  Wire.begin();
  Wire.setClock(100000);   // slow the I2C bus to 100 kHz
  Serial.println(F("1. setup start"));


  //Setup RTC
   if (!rtcModule::read(KT)) {
    tmElements_t ct;
    if (rtcModule::getCompileTime(ct) && rtcModule::write(ct)) {
      Serial.println(F("RTC was stopped -> set to compile time"));
    } else {
      Serial.println(F("RTC write FAILED (check wiring/battery)"));
    }
  } else {
    Serial.println(F("RTC already running!"));
  }

  displayModule::begin();
  Serial.println(F("2. display init done"));


  // Show something immediately, before touching the RTC
  displayModule::showStartupMessage();
  Serial.println(F("3. OLED test text sent"));


  i2cScannerModule::scan();

  sensorModule::begin();
  controlsModule::begin();
  fingerModule::begin();
}

void loop() {
  bool ok = rtcModule::read(KT);
  Serial.print(F("RTC.read = "));
  Serial.print(ok ? F("OK ") : F("FAIL "));
  if (ok) {
    Serial.print(KT.Hour); Serial.print(':');
    Serial.print(KT.Minute); Serial.print(':');
    Serial.println(KT.Second);
  } else {
    Serial.println(rtcModule::chipPresent() ? F("(chip present but clock stopped)") : F("(chip not found)"));
  }

  displayModule::showClock(ok, KT);

  int value_A0 = sensorModule::read();
  Serial.println(value_A0);

  displayModule::update();
  delay(1000);

  controlsModule::update();
  fingerModule::update();
}