#ifndef RTC_MODULE_H
#define RTC_MODULE_H

#include <TimeLib.h>

namespace rtcModule {
  bool read(tmElements_t &time);
  bool write(tmElements_t &time);
  bool chipPresent();
  bool getCompileTime(tmElements_t &t, const char *date, const char *time);
  void handleSerialSet();   // setare oră din Serial Monitor
}

#endif