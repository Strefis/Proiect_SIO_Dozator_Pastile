#include "rtc.h"
#include <Arduino.h>
#include <DS1307RTC.h> // registrii de ora 0x00-0x06 sunt identici la DS3231
#include <TimeLib.h>
#include <Wire.h>
#include <stdio.h>
#include <string.h>

namespace {
// DS3231 (vezi datasheet, Figure 1. Timekeeping Registers)
const uint8_t DS3231_ADDR = 0x68;
const uint8_t REG_ALARM1 = 0x07;  // 0x07 sec, 0x08 min, 0x09 ora, 0x0A zi/data
const uint8_t REG_CONTROL = 0x0E;
const uint8_t REG_STATUS = 0x0F;

const uint8_t CTRL_INTCN = 0x04;
const uint8_t CTRL_A2IE = 0x02;
const uint8_t CTRL_A1IE = 0x01;
const uint8_t STAT_OSF = 0x80;
const uint8_t STAT_A1F = 0x01;
const uint8_t ALARM_MASK_BIT = 0x80; // A1Mx

uint8_t toBcd(uint8_t v) { return ((v / 10) << 4) | (v % 10); }
uint8_t fromBcd(uint8_t v) { return (v >> 4) * 10 + (v & 0x0F); }

bool readRegs(uint8_t reg, uint8_t *buf, uint8_t len) {
  Wire.beginTransmission(DS3231_ADDR);
  Wire.write(reg);
  if (Wire.endTransmission() != 0) return false;
  if (Wire.requestFrom(DS3231_ADDR, len) != len) return false;
  for (uint8_t i = 0; i < len; i++) buf[i] = Wire.read();
  return true;
}

bool writeRegs(uint8_t reg, const uint8_t *buf, uint8_t len) {
  Wire.beginTransmission(DS3231_ADDR);
  Wire.write(reg);
  Wire.write(buf, len);
  return Wire.endTransmission() == 0;
}

bool readReg(uint8_t reg, uint8_t &value) { return readRegs(reg, &value, 1); }
bool writeReg(uint8_t reg, uint8_t value) { return writeRegs(reg, &value, 1); }

// flagurile din status pot fi doar sterse (scrise cu 0); restul bitilor raman cum sunt
void clearStatusBits(uint8_t bits) {
  uint8_t status;
  if (readReg(REG_STATUS, status)) writeReg(REG_STATUS, status & ~bits);
}
}

namespace rtcModule {

bool read(tmElements_t &time) {
  return RTC.read(time);
}

bool write(tmElements_t &time) {
  if (!RTC.write(time)) return false;
  clearOscillatorStopped(); // ora e din nou valida
  return true;
}

// Registrul de ora (0x02): bit 6 = 1 -> mod 12h, bit 5 = PM. DS1307RTC citeste doar mod 24h,
// asa ca daca modulul a fost pus pe 12h il trecem pe 24h pastrand ora.
void ensure24HourMode() {
  const uint8_t REG_HOURS = 0x02;
  const uint8_t HOUR_12H_BIT = 0x40;
  const uint8_t HOUR_PM_BIT = 0x20;
  uint8_t reg;
  if (!readReg(REG_HOURS, reg) || !(reg & HOUR_12H_BIT)) return;
  uint8_t hour = fromBcd(reg & 0x1F) % 12; // 12 AM -> 0
  if (reg & HOUR_PM_BIT) hour += 12;
  writeReg(REG_HOURS, toBcd(hour));
}

bool oscillatorStopped() {
  uint8_t status;
  return !readReg(REG_STATUS, status) || (status & STAT_OSF);
}

void clearOscillatorStopped() {
  clearStatusBits(STAT_OSF);
}

void enableAlarm1Interrupt() {
  uint8_t ctrl;
  if (!readReg(REG_CONTROL, ctrl)) return;
  ctrl |= CTRL_INTCN | CTRL_A1IE;
  ctrl &= ~CTRL_A2IE;
  writeReg(REG_CONTROL, ctrl);
}

// A1M1..A1M3 = 0, A1M4 = 1 -> "Alarm when hours, minutes, and seconds match" (Table 2)
bool setAlarm1(uint8_t hour, uint8_t minute, uint8_t second) {
  uint8_t regs[4] = {
    toBcd(second),
    toBcd(minute),
    toBcd(hour),           // bit 6 = 0 -> format 24h
    ALARM_MASK_BIT | 0x01  // ziua ignorata
  };
  return writeRegs(REG_ALARM1, regs, 4);
}

bool readAlarm1(uint8_t &hour, uint8_t &minute, uint8_t &second) {
  uint8_t regs[4];
  if (!readRegs(REG_ALARM1, regs, 4)) return false;
  // verifica modul setat de setAlarm1, altfel registrele contin altceva (ex. dupa pierderea bateriei)
  if ((regs[0] & ALARM_MASK_BIT) || (regs[1] & ALARM_MASK_BIT) || (regs[2] & 0xC0) || !(regs[3] & ALARM_MASK_BIT)) {
    return false;
  }
  second = fromBcd(regs[0]);
  minute = fromBcd(regs[1]);
  hour = fromBcd(regs[2]);
  return hour < 24 && minute < 60 && second < 60;
}

bool alarm1Fired() {
  uint8_t status;
  return readReg(REG_STATUS, status) && (status & STAT_A1F);
}

void clearAlarm1() {
  clearStatusBits(STAT_A1F);
}

bool chipPresent() {
  return RTC.chipPresent();
}

// date și time vin din .ino (__DATE__, __TIME__), ca să nu rămână blocate în cache
bool getCompileTime(tmElements_t &t, const char *date, const char *time) {
  const char *months[] = {"Jan","Feb","Mar","Apr","May","Jun","Jul","Aug","Sep","Oct","Nov","Dec"};
  char mon[4];
  int d, y, h, m, s;
  if (sscanf(date, "%3s %d %d", mon, &d, &y) != 3) return false;
  if (sscanf(time, "%d:%d:%d", &h, &m, &s) != 3) return false;
  int mi = -1;
  for (int i = 0; i < 12; i++) {
    if (strcmp(mon, months[i]) == 0) {
      mi = i;
      break;
    }
  }
  if (mi < 0) return false;

  t.Day = d;
  t.Month = mi + 1;
  t.Year = CalendarYrToTm(y);
  t.Hour = h;
  t.Minute = m;
  t.Second = s;
  return true;
}


// Trimite din Serial Monitor (cu "Newline"): 2026-12-03 15:04:00
void handleSerialSet() {
  if (!Serial.available()) return;

  char buf[32];
  size_t n = Serial.readBytesUntil('\n', buf, sizeof(buf) - 1);
  buf[n] = '\0';

  int y, mo, d, h, mi, s;
  if (sscanf(buf, "%d-%d-%d %d:%d:%d", &y, &mo, &d, &h, &mi, &s) == 6) {
    tmElements_t t;
    t.Year = CalendarYrToTm(y);
    t.Month = mo;
    t.Day = d;
    t.Hour = h;
    t.Minute = mi;
    t.Second = s;
    Serial.println(write(t) ? F("Ora setata in RTC") : F("Setare esuata"));
  } else {
    Serial.println(F("Format: YYYY-MM-DD HH:MM:SS"));
  }
}

}