#include "rtc.h"
#include <Arduino.h>
#include <DS1307RTC.h>
#include <TimeLib.h>
#include <stdio.h>
#include <string.h>

namespace rtcModule {

bool read(tmElements_t &time) {
  return RTC.read(time);
}

bool write(tmElements_t &time) {
  return RTC.write(time);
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