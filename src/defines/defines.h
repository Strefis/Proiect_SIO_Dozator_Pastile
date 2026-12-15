#ifndef DEFINES_H
#define DEFINES_H

#include <Arduino.h> // pentru A1 si uint8_t

// CONTROLS
const int controls_set_button_pin = 2;
const int controls_panic_button_pin = 3;
const int controls_reset_button_pin = 4;
const int controls_red_led_pin = 5;
const int controls_green_led_pin = 6;
const int controls_set_long_press_duration = 2000; // 2 secunde apasare
const int controls_debounce_ms = 30; // cat timp trebuie sa fie stabil un buton ca sa conteze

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

// SENSOR
const int sensor_detectionThreshold = 520;

// SERVO
const int servo_restAngle = 95;
const int servo_activeAngle = 5;

// STEPPER
const int stepper_stepsPerRevolution = 2048;
const int stepper_steps45Degrees = stepper_stepsPerRevolution / 8;

#endif // DEFINES_H
