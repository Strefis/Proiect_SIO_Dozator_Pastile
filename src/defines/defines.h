#ifndef DEFINES_H
#define DEFINES_H

// CONTROLS
const int controls_set_button_pin = 2;
const int controls_panic_button_pin = 3;
const int controls_reset_button_pin = 4;
const int controls_red_led_pin = 5;
const int controls_green_led_pin = 6;
const int controls_set_long_press_duration = 2000; // 2 secunde apasare

// DISPLAY
const int display_fingerprintStateDuration = 3000; // 3 secunde

// SENSOR
const int sensor_detectionThreshold = 520;

// SERVO
const int servo_restAngle = 97;
const int servo_activeAngle = 0;

// STEPPER
const int stepper_stepsPerRevolution = 2048;
const int stepper_steps45Degrees = stepper_stepsPerRevolution / 8;

#endif // DEFINES_H
