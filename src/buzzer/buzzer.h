#ifndef BUZZER_H
#define BUZZER_H

namespace buzzerModule {
// Initializeaza pinul buzzerului (apeleaza o data, in setup())
void begin();

// Porneste secventa de 3 bipuri (nu blocheaza)
void beep3();

// Apeleaz-o la fiecare iteratie din loop(), cu valoarea lui millis()
void update(unsigned long now);

// true cat timp secventa de bipuri este in curs
bool isBusy();
}

#endif