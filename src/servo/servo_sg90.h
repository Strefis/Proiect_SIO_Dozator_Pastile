#ifndef SERVO_SG90_H
#define SERVO_SG90_H

namespace servoModule {
// Configureaza Timer1 si deschide usa. Apeleaza o data, in setup()
void begin();

// Deschide usa (servo_openAngle)
void openDoor();

// Inchide usa (servo_closedAngle)
void closeDoor();

bool isDoorOpen();
}

#endif
