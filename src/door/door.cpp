#include "door.h"
#include "../defines/defines.h"
#include "../sensor/sensor.h"
#include "../servo/servo_sg90.h"
#include "../stepper/stepper_28BYJ.h"

#include <Arduino.h>
#include <EEPROM.h>

namespace {
enum class DoorState {
  OpenEmpty,   // usa deschisa, compartiment gol (implicit)
  Checking,    // usa inchisa, se asteapta citirea senzorului
  ClosedPill,  // usa inchisa, pastila inauntru
  Unlocked     // usa deschisa temporar (amprenta / PANIC)
};

enum class CheckReason {
  Startup,
  AfterDrop,
  AfterUnlock,
  Refresh,     // verificare periodica cu compartimentul gol (remasoara baseline)
  Reset        // failsafe RESET: compartimentul e declarat gol, se remasoara baseline
};

// usa trebuie sa ajunga inchisa (servo_moveDuration) si citirea sa se stabilizeze (sensor_settle_ms)
const unsigned long moveDelay = servo_moveDuration;
const unsigned long settleDelay = sensor_settle_ms;
const unsigned long checkDelay = moveDelay + settleDelay;
const unsigned long unlockDuration = door_unlockDuration;
const unsigned long refreshInterval = door_refreshInterval;
const unsigned long trackInterval = door_trackInterval;

DoorState state = DoorState::OpenEmpty;
CheckReason reason = CheckReason::Startup;
unsigned long unlockedAt = 0;
unsigned long checkStartedAt = 0;
unsigned long lastRefreshAt = 0;
unsigned long lastTrackAt = 0;
bool openAfterDrop = false; // PANIC: dupa ce pastila cade, usa se deschide singura

// Referintele senzorului cu usa inchisa. Senzorul deriva lent (zeci de puncte intre sesiuni),
// asa ca ambele sunt tinute la zi si mutate impreuna cu deriva.
int baseline = sensor_defaultBaseline;                          // compartiment gol
int pillRef = sensor_defaultBaseline + sensor_defaultPillEffect; // cu pastila
int savedBaseline = baseline;
int savedPillRef = pillRef;

// Timpul scurs de la un moment salvat cu millis(). Folosim mereu millis() acum, nu o valoare
// citita la inceputul loop(): unlock() / startCheck() salveaza millis() mai tarziu, iar
// (now - since) ar da negativ -> pe unsigned long un numar urias -> usa se inchidea imediat.
unsigned long elapsed(unsigned long since) {
  return millis() - since;
}

bool validReading(int value) {
  return value >= 0 && value <= 1023;
}

void loadRefs() {
  if (EEPROM.read(eeprom_refs_magic_addr) == eeprom_magic_value) {
    int b, p;
    EEPROM.get(eeprom_baseline_addr, b);
    EEPROM.get(eeprom_pillRef_addr, p);
    if (validReading(b) && validReading(p)) {
      baseline = b;
      pillRef = p;
    }
  }
  savedBaseline = baseline;
  savedPillRef = pillRef;
}

// EEPROM are ~100.000 scrieri pe octet: scriem doar cand referinta s-a schimbat vizibil
void saveRefs(bool force) {
  if (!force && abs(baseline - savedBaseline) < sensor_saveChange
      && abs(pillRef - savedPillRef) < sensor_saveChange) {
    return;
  }
  EEPROM.put(eeprom_baseline_addr, baseline);
  EEPROM.put(eeprom_pillRef_addr, pillRef);
  EEPROM.update(eeprom_refs_magic_addr, eeprom_magic_value);
  savedBaseline = baseline;
  savedPillRef = pillRef;
}

void startCheck(CheckReason why) {
  servoModule::closeDoor();
  state = DoorState::Checking;
  reason = why;
  checkStartedAt = millis();
}

void enterOpenEmpty() {
  servoModule::openDoor();
  state = DoorState::OpenEmpty;
  lastRefreshAt = millis();
}

void enterClosedPill() {
  state = DoorState::ClosedPill; // usa ramane inchisa
  lastTrackAt = millis();
}

void printResult(const __FlashStringHelper *message, int value) {
  Serial.print(message);
  Serial.print(F(" (A0="));
  Serial.print(value);
  Serial.print(F(", empty="));
  Serial.print(baseline);
  Serial.print(F(", pill="));
  Serial.print(pillRef);
  Serial.println(')');
}

bool decidePill(int value) {
  if (reason == CheckReason::AfterDrop || reason == CheckReason::Refresh) {
    // baseline-ul e proaspat (masurat chiar inainte / acum 5 min): orice schimbare = pastila
    return sensorModule::detected(value, baseline);
  }
  // la pornire si dupa deblocare: mai aproape de "gol" sau de "cu pastila"?
  // Asa o deriva de pana la jumatate din efectul pastilei nu duce la decizie gresita.
  return abs(value - pillRef) < abs(value - baseline);
}

void finishCheck() {
  int value = sensorModule::readAverage();

  if (reason == CheckReason::Reset) {
    // utilizatorul a confirmat ca e gol: citirea de acum devine referinta "gol"
    baseline = value;
    pillRef = value + sensor_defaultPillEffect;
    saveRefs(true);
    printResult(F("RESET: compartment marked empty"), value);
    enterOpenEmpty();
    return;
  }

  bool pill = decidePill(value);

  if (pill) {
    if (reason == CheckReason::Startup || reason == CheckReason::AfterUnlock) {
      baseline += value - pillRef; // aceeasi pastila: diferenta e deriva, o aplicam si la gol
    }
    pillRef = value;
  } else {
    pillRef += value - baseline;   // compartiment gol: diferenta e deriva
    baseline = value;
  }
  saveRefs(reason == CheckReason::AfterDrop);

  bool panicDrop = (reason == CheckReason::AfterDrop) && openAfterDrop;
  openAfterDrop = false;

  if (pill) {
    if (reason == CheckReason::Startup) printResult(F("Pill inside at startup"), value);
    else if (reason == CheckReason::AfterDrop) printResult(F("Pill dispensed"), value);
    else if (reason == CheckReason::AfterUnlock) printResult(F("Pill not taken -> door stays closed"), value);
    else printResult(F("Pill detected"), value);
    enterClosedPill();
    if (panicDrop) doorModule::unlock(); // pastila de urgenta: usa se deschide ca sa poata fi luata
  } else {
    if (reason == CheckReason::Startup) printResult(F("Compartment empty"), value);
    else if (reason == CheckReason::AfterDrop) printResult(F("No pill detected after drop"), value);
    else if (reason == CheckReason::AfterUnlock) printResult(F("Pill taken"), value);
    // Refresh cu compartimentul gol: nimic de afisat, doar s-a actualizat baseline
    enterOpenEmpty();
  }
}

// Usa e deja inchisa cu pastila inauntru: citim fara sa miscam usa si urmarim deriva
void trackDrift() {
  int value = sensorModule::readAverage();
  baseline += value - pillRef;
  pillRef = value;
  saveRefs(false);
}
}

namespace doorModule {

void begin() {
  loadRefs();
  startCheck(CheckReason::Startup);
}

void update() {
  if (state == DoorState::Unlocked && elapsed(unlockedAt) >= unlockDuration) {
    startCheck(CheckReason::AfterUnlock);
  }

  if (state == DoorState::OpenEmpty && elapsed(lastRefreshAt) >= refreshInterval) {
    startCheck(CheckReason::Refresh); // usa se inchide ~1 s
  }

  if (state == DoorState::ClosedPill && elapsed(lastTrackAt) >= trackInterval) {
    lastTrackAt = millis();
    trackDrift();
  }

  // citim doar dupa ce usa a ajuns inchisa si s-a stabilizat citirea
  if (state == DoorState::Checking && elapsed(checkStartedAt) >= checkDelay) {
    finishCheck();
  }
}

void unlock() {
  if (state == DoorState::ClosedPill) {
    servoModule::openDoor();
    state = DoorState::Unlocked;
    unlockedAt = millis();
    Serial.println(F("Door unlocked"));
  } else if (state == DoorState::Unlocked) {
    unlockedAt = millis(); // din nou 10 s (amprenta tinuta pe senzor / apasat iar)
  } else if (state == DoorState::Checking) {
    Serial.println(F("Unlock ignored: door is checking"));
  } else {
    Serial.println(F("Unlock ignored: compartment empty, door already open"));
  }
}

bool busy() {
  return state == DoorState::Checking || state == DoorState::Unlocked;
}

bool pillInside() {
  return state == DoorState::ClosedPill;
}

void reset() {
  openAfterDrop = false;
  Serial.println(F("RESET: re-measuring empty compartment"));
  startCheck(CheckReason::Reset); // inchide usa, masoara, apoi o deschide
}

void panic() {
  if (state == DoorState::OpenEmpty) {
    Serial.println(F("PANIC: dispensing pill now"));
    openAfterDrop = true;
    dispense(); // inchide usa, da pastila, verifica; apoi se deschide (vezi finishCheck)
  } else if (state == DoorState::Checking && reason == CheckReason::AfterDrop) {
    openAfterDrop = true; // pastila tocmai a cazut: deschide usa dupa verificare
  } else {
    unlock(); // pastila e deja inauntru: doar deschide usa
  }
}

void dispense() {
  servoModule::closeDoor();
  delay(moveDelay + settleDelay); // pastila cade doar dupa ce usa e inchisa si citirea e stabila

  // compartimentul e gol si usa inchisa: masuram referinta chiar inainte de pastila
  baseline = sensorModule::readAverage();

  stepperModule::dropPill();
  state = DoorState::Checking;
  reason = CheckReason::AfterDrop;
  checkStartedAt = millis(); // pastila are timp sa se aseze
}
}
