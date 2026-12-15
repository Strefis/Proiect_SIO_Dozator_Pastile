#include <Wire.h>
#include <TimeLib.h>
#include <EEPROM.h>

#include "src/controls/controls.h"
#include "src/defines/defines.h"
#include "src/display/display.h"
#include "src/door/door.h"
#include "src/finger/finger.h"
#include "src/i2c_scanner/i2c_scanner.h"
#include "src/rtc/rtc.h"
#include "src/sensor/sensor.h"
#include "src/stepper/stepper_28BYJ.h"
#include "src/servo/servo_sg90.h"
#include "src/buzzer/buzzer.h"

tmElements_t tm;
uint8_t cooldown_mins;
uint8_t cooldown_hour;

//Ora la care e setata alarma DS3231 pentru urmatoarea pastila
uint8_t nextPillHour;
uint8_t nextPillMinutes;
uint8_t nextPillSeconds;

//Cate ore si minute mai sunt pana la pastila
uint8_t MinutesUntilNextPill;
uint8_t HoursUntilNextPill;

bool rtcWasOk = true; // ca eroarea RTC sa fie afisata doar o data

// long (32 biti): pe Arduino Uno int are doar 16 biti si ora * 3600 ar depasi 32767
const long SECONDS_PER_MINUTE = 60;
const long SECONDS_PER_HOUR = 3600;
const long SECONDS_PER_DAY = 86400;

long secondsOfDay(uint8_t hour, uint8_t minute, uint8_t second) {
  return hour * SECONDS_PER_HOUR + minute * SECONDS_PER_MINUTE + second;
}

// Intervalul se pastreaza in EEPROM ca sa nu se piarda la repornire
void loadCooldown() {
  if (EEPROM.read(eeprom_magic_addr) == eeprom_magic_value) {
    uint8_t h = EEPROM.read(eeprom_hours_addr);
    uint8_t m = EEPROM.read(eeprom_minutes_addr);
    if (h <= 12 && m < 60 && (h || m)) {
      cooldown_hour = h;
      cooldown_mins = m;
      return;
    }
  }
  cooldown_hour = pill_default_hours;
  cooldown_mins = pill_default_minutes;
}

void saveCooldown() {
  EEPROM.update(eeprom_hours_addr, cooldown_hour);
  EEPROM.update(eeprom_minutes_addr, cooldown_mins);
  EEPROM.update(eeprom_magic_addr, eeprom_magic_value);
}

void calculateTimeUntilNextPill() {
  long left = (secondsOfDay(nextPillHour, nextPillMinutes, nextPillSeconds)
               - secondsOfDay(tm.Hour, tm.Minute, tm.Second)
               + SECONDS_PER_DAY) % SECONDS_PER_DAY;
  long minutesLeft = (left + SECONDS_PER_MINUTE - 1) / SECONDS_PER_MINUTE; // rotunjit in sus: 00:00 doar cand vine pastila
  HoursUntilNextPill = minutesLeft / 60;
  MinutesUntilNextPill = minutesLeft % 60;
}

void printNextPill() {
  Serial.print(F("Next pill at "));
  Serial.print(nextPillHour); Serial.print(':');
  Serial.print(nextPillMinutes); Serial.print(':');
  Serial.println(nextPillSeconds);
}

// Seteaza alarma DS3231 la (acum + interval). Alarma compara doar ora:minut:secunda,
// deci trecerea peste miezul noptii e automata (intervalul e maxim 12h).
void scheduleNextPill() {
  long next = (secondsOfDay(tm.Hour, tm.Minute, tm.Second)
               + secondsOfDay(cooldown_hour, cooldown_mins, 0)) % SECONDS_PER_DAY;
  nextPillHour = next / SECONDS_PER_HOUR;
  nextPillMinutes = (next / SECONDS_PER_MINUTE) % 60;
  nextPillSeconds = next % SECONDS_PER_MINUTE;

  if (!rtcModule::setAlarm1(nextPillHour, nextPillMinutes, nextPillSeconds)) {
    Serial.println(F("RTC alarm write FAILED"));
  }
  rtcModule::clearAlarm1();
  calculateTimeUntilNextPill();
  printNextPill();
}

void setup() {
  Serial.begin(9600);
  Serial.setTimeout(100);
  Wire.begin();
  Wire.setClock(100000);

  // Setup RTC: scrie ora doar daca oscilatorul DS3231 s-a oprit (flag OSF)
  rtcModule::ensure24HourMode();
  bool clockLost = rtcModule::oscillatorStopped();
  if (clockLost || !rtcModule::read(tm)) {
    tmElements_t ct;
    if (rtcModule::getCompileTime(ct, __DATE__, __TIME__) && rtcModule::write(ct)) {
      Serial.println(F("RTC was stopped -> set to compile time"));
    } else {
      Serial.println(F("RTC write FAILED (check wiring/battery)"));
    }
    clockLost = true;
  } else {
    Serial.println(F("RTC already running!"));
  }
  rtcModule::read(tm); // ora actuala, si dupa ce a fost scrisa mai sus

  displayModule::begin();
  displayModule::showStartupMessage();

  i2cScannerModule::scan();

  sensorModule::begin();
  controlsModule::begin();
  fingerModule::begin();
  stepperModule::begin(10);
  servoModule::begin();
  doorModule::begin();  // inchide usa si verifica daca e o pastila (rezultat in loop())
  buzzerModule::begin();

  loadCooldown();
  controlsModule::setCooldown(cooldown_hour, cooldown_mins);

  // INT/SQW e open-drain, activ LOW
  pinMode(rtc_int_pin, INPUT_PULLUP);
  rtcModule::enableAlarm1Interrupt();

  // Alarma ramane salvata in DS3231 (pe baterie). Daca a venit ora pastilei cat timp
  // Arduino era oprit, flagul A1F ramane setat si pastila e data in primul loop().
  if (!clockLost && rtcModule::readAlarm1(nextPillHour, nextPillMinutes, nextPillSeconds)) {
    Serial.print(F("Restored from RTC alarm. "));
    printNextPill();
    calculateTimeUntilNextPill();
  } else {
    scheduleNextPill();
  }
}

void loop() {
//seteaza RTC
  rtcModule::handleSerialSet();

// incepe cronometrarea pentru functii
  unsigned long now = millis();

  bool ok = rtcModule::read(tm);
  if (ok) {
    //Calculeaza durata de timp pana la urmatoarea pastila
    calculateTimeUntilNextPill();
  } else if (rtcWasOk) {
    // afiseaza eroarea o singura data, nu la fiecare loop
    Serial.println(rtcModule::chipPresent() ? F("RTC: chip present but clock stopped") : F("RTC: chip not found"));
  }
  rtcWasOk = ok;

  displayModule::showClock(ok, tm, HoursUntilNextPill, MinutesUntilNextPill);

  displayModule::update();
  controlsModule::update();
  fingerModule::update();
  buzzerModule::update(now);
  if (controlsModule::consumeResetHold()) {
    doorModule::reset();
    controlsModule::resetLeds();
  }
  if (controlsModule::consumePanicPress()) {
    Serial.println(F("PANIC pressed"));
    doorModule::panic();
  }
  doorModule::update();

  if(controlsModule::sendNewCooldownSignal()){
    cooldown_mins = controlsModule::getMinutes();
    cooldown_hour = controlsModule::getHour();
    Serial.print(F("Interval set: "));
    Serial.print(cooldown_hour); Serial.print(F("h "));
    Serial.print(cooldown_mins); Serial.println(F("m"));

    saveCooldown();
    scheduleNextPill();
  }

  // DS3231 trage INT pe LOW cand ora == alarma si il tine asa pana stergem A1F,
  // deci pastila nu se pierde chiar daca loop-ul a fost blocat (ex. inrolare amprenta)
  // Cat timp usa e deschisa temporar sau se verifica, nu stim daca e o pastila:
  // lasam A1F setat si dam pastila dupa ce se termina verificarea.
  if (!doorModule::busy() && digitalRead(rtc_int_pin) == LOW && rtcModule::alarm1Fired()) {
    rtcModule::read(tm);
    Serial.print(F("Pill time! "));
    Serial.print(tm.Hour); Serial.print(':');
    Serial.print(tm.Minute); Serial.print(':');
    Serial.println(tm.Second);
    scheduleNextPill(); // sterge si A1F
    if (doorModule::pillInside()) {
      // pastila anterioara nu a fost luata -> nu mai dam inca una
      Serial.println(F("Previous pill still inside -> skipped"));
      controlsModule::forgorPill();
    } else {
      controlsModule::pillOnTime();
      doorModule::dispense(); // inchide usa, da pastila, verifica
      buzzerModule::beep3();
    }
  }
}
