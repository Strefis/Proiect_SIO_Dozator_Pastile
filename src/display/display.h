#ifndef DISPLAY_H
#define DISPLAY_H

#include <TimeLib.h>

namespace displayModule {
void begin();
void showStartupMessage();
void showClock(bool rtcReadOk, const tmElements_t& time,int HoursUntilNextPill, int MinutesUntilNextPill);
void showFingerprintRecognized(unsigned int id);
void showFingerprintUnrecognized();
void showFingerprintEnrollment(const char* message);
void clearFingerprintState();
void showPillCooldown(int hour, int minute);
void clearDisplay();
void update();
}

#endif