#ifndef STEPPER_28BYJ_H
#define STEPPER_28BYJ_H
namespace stepperModule {
// Initializeaza motorul (apeleaza o data, in setup())
void begin(int rpm = 10);

// Roteste motorul cu 45 de grade (sens orar)
void dropPill();

// Roteste motorul cu 45 de grade (sens invers)
void rotate45Reverse();
}

#endif