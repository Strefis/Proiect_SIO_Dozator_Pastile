#ifndef FINGER_H
#define FINGER_H

namespace fingerModule {
void begin();
void update(unsigned long now);
unsigned long getServoActiveTime();
bool getServoActive();
}

#endif

