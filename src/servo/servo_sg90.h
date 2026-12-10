#ifndef SERVO_SG90_H
#define SERVO_SG90_H

namespace servoModule {
// Ataseaza servomotorul si il duce in pozitia de repaus (97 grade)
// Apeleaza o data, in setup()
void begin();

// Duce servomotorul in 0 grade
void openDoor();

// Aduce servomotorul inapoi in pozitia de repaus (97 grade)
void closeDoor();
}

#endif