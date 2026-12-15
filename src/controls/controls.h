#ifndef CONTROLS_H
#define CONTROLS_H

namespace controlsModule {
void begin();
void update();
bool consumeSetLongPress();
void setPillCooldown();
void setCooldown(int hour, int minutes);
int getHour();
int getMinutes();
int SettingActive();
bool sendNewCooldownSignal();
}

#endif