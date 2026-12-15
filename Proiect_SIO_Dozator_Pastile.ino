#include <Wire.h>
#include <TimeLib.h>
#include <Servo.h>

#include "src/controls/controls.h"
#include "src/display/display.h"
#include "src/finger/finger.h"
#include "src/i2c_scanner/i2c_scanner.h"
#include "src/rtc/rtc.h"
#include "src/sensor/sensor.h"
#include "src/stepper/stepper_28BYJ.h"
#include "src/servo/servo_sg90.h"

tmElements_t tm;
uint8_t cooldown_mins;
uint8_t cooldown_hour;

//Ora si minutul la care se ia pastila
uint8_t nextPillHour;
uint8_t nextPillMinutes;
uint8_t min_overflow;
uint8_t min_underflow;

//Cate ore si minute mai sunt pana la pastila
uint8_t MinutesUntilNextPill;
uint8_t HoursUntilNextPill;



void setup() {
  Serial.begin(9600);
  Serial.setTimeout(100);
  Wire.begin();
  Wire.setClock(100000);
  Serial.println(F("1. setup start"));

  //set first interval
  cooldown_mins = 0;
  cooldown_hour = 6;
  min_overflow = 0;
  // Setup RTC: scrie ora doar dacă RTC-ul e oprit
  if (!rtcModule::read(tm)) {
    tmElements_t ct;
    if (rtcModule::getCompileTime(ct, __DATE__, __TIME__) && rtcModule::write(ct)) {
      Serial.println(F("RTC was stopped -> set to compile time"));
    } else {
      Serial.println(F("RTC write FAILED (check wiring/battery)"));
    }
  } else {
    Serial.println(F("RTC already running!"));
  }

  displayModule::begin();
  Serial.println(F("2. display init done"));

  displayModule::showStartupMessage();
  Serial.println(F("3. OLED test text sent"));

  i2cScannerModule::scan();

  sensorModule::begin();
  controlsModule::begin();
  fingerModule::begin();
  stepperModule::begin(10);

  if(tm.Hour + cooldown_hour >= 24){
    nextPillHour = tm.Hour + cooldown_hour - 24;
  }else{
    nextPillHour = tm.Hour + cooldown_hour;
  }
  nextPillMinutes = tm.Minute;
  calculateTimeUntilNextPill();
}

void loop() {


//seteaza RTC
  rtcModule::handleSerialSet();

//Calculeaza durata de timp pana la urmatoarea pastila
  calculateTimeUntilNextPill();

// incepe cronometrarea pentru functii
unsigned long now = millis();

  bool ok = rtcModule::read(tm);
  if (ok) {
    Serial.print(tm.Hour); Serial.print(':');
    Serial.print(tm.Minute); Serial.print(':');
    Serial.println(tm.Second);
  } else {
    Serial.println(rtcModule::chipPresent() ? F("(chip present but clock stopped)") : F("(chip not found)"));
  }

  displayModule::showClock(ok, tm, HoursUntilNextPill, MinutesUntilNextPill);

  int value_A0 = sensorModule::read();
  Serial.println(value_A0);

  displayModule::update();
  controlsModule::update();
  fingerModule::update(now);

  if(controlsModule::sendNewCooldownSignal()){
    cooldown_mins = controlsModule::getMinutes();
    cooldown_hour = controlsModule::getHour();
    Serial.print("controlsModule::getHour():");
    Serial.println(controlsModule::getHour());

    setNewCooldown();
  }

  if((HoursUntilNextPill == 0) && (MinutesUntilNextPill == 0)){
    Serial.print(tm.Hour); Serial.print(':');
    Serial.print(tm.Minute); Serial.print(':');
    Serial.println(tm.Second);
    stepperModule::dropPill();
    setNewCooldown();
  }

  Serial.print("Minutes for next pill ");
  Serial.println(nextPillMinutes);
  Serial.print("Hour for next pill ");
  Serial.println(nextPillHour);

  Serial.print("fingerModule::getServoActiveTime()");
  Serial.println(fingerModule::getServoActiveTime());

    Serial.print("fingerModule::getServoActive:");
  Serial.println(fingerModule::getServoActive());
}

void setNewCooldown(){
  if(tm.Minute + cooldown_mins >= 60){
    min_overflow = 1;
    nextPillMinutes = tm.Minute + cooldown_mins - 60;
  }else{
    nextPillMinutes = tm.Minute + cooldown_mins;
    min_overflow = 0;
  }

  if(tm.Hour + cooldown_hour + min_overflow >= 24){
    nextPillHour = tm.Hour + cooldown_hour + min_overflow - 24;
  }else{
    nextPillHour = tm.Hour + cooldown_hour + min_overflow;
  }
}

  void calculateTimeUntilNextPill(){
    if(nextPillMinutes - tm.Minute < 0){
      MinutesUntilNextPill = 60 + nextPillMinutes - tm.Minute;
      min_underflow = 1;
    }else{
      MinutesUntilNextPill = nextPillMinutes - tm.Minute;
      min_underflow = 0;
    }
    if(nextPillHour - tm.Hour - min_underflow < 0){
      HoursUntilNextPill = 24 - tm.Hour + nextPillHour - min_underflow;
    }else{
      HoursUntilNextPill = nextPillHour - tm.Hour - min_underflow;
    }
    
  }

