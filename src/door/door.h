#ifndef DOOR_H
#define DOOR_H

// Logica usii. Senzorul vede pastila doar cu usa inchisa, deci verificarea se face
// inchizand usa:
//  - compartiment gol: usa deschisa
//  - la ora pastilei: usa se inchide, stepper-ul da pastila, se verifica
//      pastila detectata -> usa ramane inchisa; altfel se redeschide
//  - amprenta / PANIC cu pastila inauntru: usa se deschide door_unlockDuration,
//    apoi se inchide si se verifica: pastila luata -> se deschide, altfel ramane inchisa
//  - la pornire: usa se inchide, se verifica, apoi se deschide daca e gol
//  - compartiment gol: la fiecare door_refreshInterval usa se inchide ~1 s si remasoara "gol"
//  - pastila inauntru (usa inchisa): citirea e urmarita continuu ca sa compenseze deriva senzorului
namespace doorModule {
// Apeleaza in setup(), dupa servoModule::begin(), sensorModule::begin() si stepperModule::begin()
void begin();

// Apeleaza in fiecare loop()
void update();

// Amprenta: deschide usa ca sa poata fi luata pastila (doar daca e o pastila inauntru)
void unlock();

// Failsafe (RESET tinut 2 s): compartimentul e declarat gol, se remasoara referinta "gol",
// se sterge starea "pastila inauntru" si usa se deschide. Doar cu compartimentul GOL!
void reset();

// PANIC: compartiment gol -> da o pastila acum (in afara programului) si deschide usa;
// pastila deja inauntru -> doar deschide usa
void panic();

// true cat timp usa e deschisa temporar sau se verifica; ora pastilei trebuie amanata
bool busy();

// true daca ultima verificare a gasit o pastila (si usa e inchisa)
bool pillInside();

// Inchide usa, da o pastila si verifica. Doar cand !busy() si !pillInside()
void dispense();
}

#endif
