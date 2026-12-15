#ifndef DEFINES_H
#define DEFINES_H

#include <Arduino.h> // pentru A1 si uint8_t

// CONTROLS
const int buzzerPin = A2;
const int controls_set_button_pin = 2;
const int controls_panic_button_pin = 3;
const int controls_reset_button_pin = 4;
const int controls_red_led_pin = 5;
const int controls_green_led_pin = 6;
const int controls_set_long_press_duration = 2000; // 2 secunde apasare
const int controls_debounce_ms = 30; // cat timp trebuie sa fie stabil un buton ca sa conteze
const int controls_reset_hold_duration = 2000; // RESET tinut 2 s = failsafe (compartiment marcat gol)

// DISPLAY
const int display_fingerprintStateDuration = 3000; // 3 secunde

// RTC (DS3231)
const int rtc_int_pin = A1; // INT/SQW, activ LOW (open-drain)

// PILL SCHEDULE (intervalul se pastreaza in EEPROM-ul Arduino, DS3231 nu are RAM)
const int pill_default_hours = 6;
const int pill_default_minutes = 0;
const int eeprom_magic_addr = 0;
const int eeprom_hours_addr = 1;
const int eeprom_minutes_addr = 2;
const uint8_t eeprom_magic_value = 0xA5;
const int eeprom_refs_magic_addr = 3;     // referintele senzorului (usa inchisa)
const int eeprom_baseline_addr = 4;       // int, 2 octeti (4-5): compartiment gol
const int eeprom_pillRef_addr = 6;        // int, 2 octeti (6-7): cu pastila

// SENSOR (A0) - citit doar cu usa inchisa (cu usa deschisa nu se vede diferenta)
// Calibrare, usa inchisa: gol 509-562 (variaza de la o sesiune la alta), pastila cazuta: +17..+46 sau -77.
// In aceeasi sesiune citirea e stabila (+-3), deci se compara cu referinte masurate recent:
//   baseline = compartiment gol, pillRef = cu pastila. Ambele sunt tinute la zi (vezi door.cpp).
const int sensor_pillDelta = 8;          // schimbare minima fata de baseline = pastila (zgomot ~+-3)
const int sensor_defaultBaseline = 540;  // folosit pana la prima masurare
const int sensor_defaultPillEffect = 45; // pillRef implicit = baseline + 45
const int sensor_saveChange = 4;         // salveaza in EEPROM doar daca referinta s-a schimbat cu atat
const int sensor_settle_ms = 300;     // asteptare dupa ce usa s-a inchis, inainte de citire
const int sensor_samples = 16;        // citiri mediate pentru o verificare

// DOOR
const int door_unlockDuration = 10000; // ms cat sta deschisa usa dupa amprenta / PANIC, apoi se verifica
const long door_refreshInterval = 300000; // 5 min: compartiment gol -> usa se inchide scurt si remasoara baseline
const int door_trackInterval = 2000;     // ms: cu pastila (usa inchisa) se urmareste deriva senzorului

// SERVO
const int servo_pin = 9;                 // trebuie sa fie 9 (OC1A, iesirea hardware a Timer1)
const int servo_closedAngle = 90;        // usa inchisa
const int servo_openAngle = 0;           // usa deschisa
const int servo_moveDuration = 500;      // ms pana ajunge servo-ul in pozitie

// STEPPER
const int stepper_stepsPerRevolution = 2048;
const int stepper_steps45Degrees = stepper_stepsPerRevolution / 8;

#endif // DEFINES_H
