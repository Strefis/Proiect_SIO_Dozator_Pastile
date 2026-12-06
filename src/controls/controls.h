#ifndef CONTROLS_H
#define CONTROLS_H

namespace controlsModule {
void begin();
void update();
bool consumeSetLongPress();
void setPillCooldown();
int getHour();
int getMinutes();
int SettingActive();
bool sendNewCooldownSignal();
}

#endif