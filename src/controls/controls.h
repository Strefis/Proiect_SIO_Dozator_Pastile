#ifndef CONTROLS_H
#define CONTROLS_H

namespace controlsModule {
void begin();
void update();
bool consumeSetLongPress();
bool consumePanicPress(); // PANIC apasat in afara setarilor
bool consumeResetHold();  // RESET tinut controls_reset_hold_duration
void setPillCooldown();
void setCooldown(int hour, int minutes);
int getHour();
int getMinutes();
int SettingActive();
bool sendNewCooldownSignal();
void pillOnTime();
void forgorPill();
void resetLeds();
}

#endif