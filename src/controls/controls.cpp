#include "controls.h"
#include <Arduino.h>
#include "../display/display.h"

#define NOT_SETTING 0
#define SETTING_HOUR 1
#define SETTING_MINUTES 2

namespace {
const int set_button_pin = 2;
const int panic_button_pin = 3;
const int reset_button_pin = 4;

const int red_led_pin = 5;
const int green_led_pin = 6;
const unsigned long set_long_press_duration = 2000; // 2 secunde apasare

bool set_button_pressed = false;
bool set_long_press_triggered = false;
bool set_long_press_pending = false;
bool panic_button_pressed = false;
unsigned long set_button_pressed_at = 0;

uint8_t set_state = NOT_SETTING;
uint8_t min_per_pill = 0;
uint8_t hour_per_pill = 0;
}

namespace controlsModule {
  void begin() {
    pinMode(set_button_pin, INPUT);
    pinMode(panic_button_pin, INPUT);
    pinMode(reset_button_pin, INPUT);

    pinMode(red_led_pin, OUTPUT);
    pinMode(green_led_pin, OUTPUT);

    digitalWrite(red_led_pin, LOW);
    digitalWrite(green_led_pin, LOW);

    set_button_pressed = false;
    set_long_press_triggered = false;
    set_long_press_pending = false;
    panic_button_pressed = false;
  }

  // definita inainte de update(), ca sa fie cunoscuta cand e apelata
  void setPillCooldown() {
    if (set_state == SETTING_HOUR) {
      if (hour_per_pill < 12) {
        hour_per_pill += 1;
      } else {
        hour_per_pill = 0; // dupa 12 ore se reseteaza la 0
      }
    } else if (set_state == SETTING_MINUTES) {
      if (min_per_pill < 55) {
        min_per_pill += 5;
      } else {
        min_per_pill = 0; // dupa 55 de minute se reseteaza la 0
      }
    }
    displayModule::showPillCooldown(hour_per_pill, min_per_pill);
  }

  void update() {
    unsigned long now = millis();
    bool set_button = digitalRead(set_button_pin);
    bool panic_button = digitalRead(panic_button_pin);
    bool reset_button = digitalRead(reset_button_pin);

    if (set_button) { // butonul de setare este apasat
      if (!set_button_pressed) { // abia a fost apasat
        set_button_pressed = true;
        set_button_pressed_at = now;
        set_long_press_triggered = false;
      } else if (!set_long_press_triggered && ((now - set_button_pressed_at) >= set_long_press_duration)) {
        set_long_press_pending = true;   // apasare lunga detectata
        set_long_press_triggered = true; // o singura data per apasare
      }
    } else if (set_button_pressed) { // butonul tocmai a fost eliberat
      // doar apasarea scurta schimba modul de setare
      if (!set_long_press_triggered) {
        if (set_state == NOT_SETTING) {
          set_state = SETTING_HOUR;
        } else if (set_state == SETTING_HOUR) {
          set_state = SETTING_MINUTES;
        } else {
          set_state = NOT_SETTING;
        }
        // afiseaza valorile imediat ce se schimba modul de setare
        if (set_state != NOT_SETTING) {
          displayModule::showPillCooldown(hour_per_pill, min_per_pill);
        }
      }
      set_button_pressed = false;
      set_long_press_triggered = false;
    }

    // o apasare pe butonul de urgenta = o singura incrementare
    if (panic_button && !panic_button_pressed && set_state != NOT_SETTING) {
      setPillCooldown();
    }
    panic_button_pressed = panic_button;

    if (set_button) {
      digitalWrite(red_led_pin, HIGH);
      digitalWrite(green_led_pin, LOW);
    } else if (panic_button) {
      digitalWrite(red_led_pin, LOW);
      digitalWrite(green_led_pin, HIGH);
    } else if (reset_button) {
      digitalWrite(red_led_pin, HIGH);
      digitalWrite(green_led_pin, HIGH);
    } else {
      digitalWrite(red_led_pin, LOW);
      digitalWrite(green_led_pin, LOW);
    }
  }

  int showHour() {
    return hour_per_pill;
  }

  int showState() {
    return set_state;
  }

  int SettingActive() {
    return set_state != NOT_SETTING ? 1 : 0;
  }

  bool consumeSetLongPress() {
    if (!set_long_press_pending) {
      return false;
    }
    set_long_press_pending = false;
    return true;
  }
}