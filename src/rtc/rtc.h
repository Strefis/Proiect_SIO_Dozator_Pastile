#ifndef RTC_MODULE_H
#define RTC_MODULE_H

#include <TimeLib.h>

namespace rtcModule {
  bool read(tmElements_t &time);
  bool write(tmElements_t &time);
  bool chipPresent();
  bool getCompileTime(tmElements_t &t, const char *date, const char *time);
  void handleSerialSet();   // setare oră din Serial Monitor

  void ensure24HourMode(); // trece DS3231 din mod 12h in 24h, daca e cazul

  // DS3231: oscilatorul s-a oprit (baterie descarcata / prima pornire) -> ora nu e valida
  bool oscillatorStopped();
  void clearOscillatorStopped();

  // DS3231 Alarm 1: declanseaza zilnic la ora:minut:secunda data, INT/SQW trece pe LOW
  void enableAlarm1Interrupt();                      // INTCN=1, A1IE=1, A2IE=0
  bool setAlarm1(uint8_t hour, uint8_t minute, uint8_t second);
  bool readAlarm1(uint8_t &hour, uint8_t &minute, uint8_t &second); // false daca alarma nu e setata de noi
  bool alarm1Fired();                                // flag A1F
  void clearAlarm1();                                // sterge A1F -> INT revine pe HIGH
}

#endif
