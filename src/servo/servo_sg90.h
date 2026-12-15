#ifndef SERVO_SG90_H
#define SERVO_SG90_H

namespace servoModule {
// Ataseaza servomotorul si il duce in pozitia de repaus (97 grade)


// Duce servomotorul in 0 grade
void openDoor();

// Aduce servomotorul inapoi in pozitia de repaus (97 grade)
void closeDoor();

//deataseaza servo-ul ca sa nu interfereze cu senzorul de amprenta
void detachServo();
}

#endif