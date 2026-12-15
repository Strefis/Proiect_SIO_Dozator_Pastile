#include "controls.h"
#include <Arduino.h>
#include "../display/display.h"
#include "../defines/defines.h"

#define NOT_SETTING 0
#define SETTING_HOUR 1
#define SETTING_MINUTES 2

namespace {
const int set_button_pin = controls_set_button_pin;
const int panic_button_pin = controls_panic_button_pin;
const int reset_button_pin = controls_reset_button_pin;

const int red_led_pin = controls_red_led_pin;
const int green_led_pin = controls_green_led_pin;
const unsigned long set_long_press_duration = controls_set_long_press_duration; // 2 secunde apasare
const unsigned long debounce_duration = controls_debounce_ms;
const unsigned long reset_hold_duration = controls_reset_hold_duration;

bool set_button_pressed = false;
bool set_long_press_triggered = false;
bool set_long_press_pending = false;
bool set_button_toggle = false;
bool newCooldown = false;

unsigned long set_button_pressed_at = 0;

uint8_t set_state = NOT_SETTING;
uint8_t min_per_pill = pill_default_minutes;
uint8_t hour_per_pill = pill_default_hours;

// Debounce: starea unui buton se schimba doar dupa ce citirea ramane la fel controls_debounce_ms
struct Button {
  int pin;
  bool stable;          // starea debounced
  bool lastRaw;         // ultima citire bruta
  unsigned long changedAt;
};

Button set_btn = {set_button_pin, false, false, 0};
Button panic_btn = {panic_button_pin, false, false, 0};
Button reset_btn = {reset_button_pin, false, false, 0};
bool panic_was_pressed = false;
bool panic_press_pending = false; // PANIC apasat in afara setarilor -> deschide usa
bool reset_was_pressed = false;
bool reset_hold_triggered = false; // o singura data pe apasare
bool reset_hold_pending = false;   // RESET tinut reset_hold_duration -> failsafe
unsigned long reset_pressed_at = 0;

bool readDebounced(Button &b, unsigned long now) {
  bool raw = digitalRead(b.pin);
  if (raw != b.lastRaw) {
    b.lastRaw = raw;
    b.changedAt = now;
  } else if (now - b.changedAt >= debounce_duration) {
    b.stable = raw;
  }
  return b.stable;
}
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
  }

  void setPillCooldown(){
    if(set_state == SETTING_HOUR){
      if(hour_per_pill < 12){
        hour_per_pill +=1;
      }else{
        hour_per_pill = 0; //daca a trecut de 12 ore se reseteaza la 0
        displayModule::clearDisplay();
      }
    }else if (set_state == SETTING_MINUTES){
      if(min_per_pill < 59){
        min_per_pill += 1;
      }
      else{ //daca a trecut de 59 de min se reseteaza la 0;
        min_per_pill = 0;
        displayModule::clearDisplay(); 
      }
    }
    displayModule::showPillCooldown(hour_per_pill, min_per_pill);
  }

  void update() {
    unsigned long now = millis();
    bool set_button = readDebounced(set_btn, now);
    bool panic_button = readDebounced(panic_btn, now);
    bool reset_button = readDebounced(reset_btn, now);

    if (set_button) { // daca butonul de setare este apasat
      if (!set_button_pressed) { // daca nu a fost apasat anterior
        set_button_pressed = true;
        set_button_pressed_at = now;
        set_long_press_triggered = false;
      } else if (!set_long_press_triggered && ((now - set_button_pressed_at) >= set_long_press_duration)) { // daca a fost apasat suficient de mult timp
        set_long_press_pending = true; // marcheaza ca o apasare lunga a fost detectata
        set_long_press_triggered = true; // marcheaza ca apasarea lunga a fost deja procesata
      }
    } else { 
      // logica pentru setarea cooldown-ului pentru pastila
      // apasare scurta = eliberat inainte de 2 secunde; dupa o apasare lunga (inrolare) nu se intra in setari
      if(set_button_pressed && !set_long_press_triggered){
          displayModule::clearDisplay();
        if(!set_state){
          set_state = SETTING_HOUR;
           displayModule::showPillCooldown(hour_per_pill, min_per_pill);
        }else if(set_state == 1){
          set_state = SETTING_MINUTES;
           displayModule::showPillCooldown(hour_per_pill, min_per_pill);
        }else {
          set_state = NOT_SETTING;
          if(hour_per_pill == 0 && min_per_pill == 0){
            min_per_pill = 1; // intervalul 00:00 nu e permis
          }
          newCooldown = true;
        }
      }
      // reseteaza la fiecare eliberare, si dupa apasare lunga, altfel butonul ramane blocat
      set_button_pressed = false;
      set_long_press_triggered = false;
    }


    //aici e momentan logica pentru setarea cooldown-ului la pastile
    // +1 o singura data pe apasare, nu la fiecare loop cat timp e tinut apasat
    if(panic_button && !panic_was_pressed){ //daca butonul de urgenta e apasat
      if(set_state){
        setPillCooldown();          // in setari: +1 la ore / minute
      }else{
        panic_press_pending = true; // altfel: deschide usa
      }
    }
    panic_was_pressed = panic_button;

    // RESET tinut apasat 2 s -> failsafe (o apasare scurta nu face nimic, ca sa nu fie declansat din greseala)
    if (reset_button) {
      if (!reset_was_pressed) {
        reset_pressed_at = now;
        reset_hold_triggered = false;
      } else if (!reset_hold_triggered && now - reset_pressed_at >= reset_hold_duration) {
        reset_hold_triggered = true;
        reset_hold_pending = true;
      }
    }
    reset_was_pressed = reset_button;
    if (set_button) {
      digitalWrite(red_led_pin, HIGH);
    } else if (panic_button) {
      digitalWrite(green_led_pin, HIGH);
    } else if (reset_button) {
      digitalWrite(red_led_pin, HIGH);
      digitalWrite(green_led_pin, HIGH);
    } else {
      digitalWrite(red_led_pin, LOW);
      digitalWrite(green_led_pin, LOW);
    }
  }

    void setCooldown(int hour, int minutes){
      hour_per_pill = hour;
      min_per_pill = minutes;
    }

    int getHour(){
      return hour_per_pill;
    }

    int getMinutes(){
      return min_per_pill;
    }

    bool sendNewCooldownSignal(){
      if(newCooldown){
        newCooldown = false;
        return true;
      }
      return 0;
    }

    int SettingActive(){
      if(set_state){
        return 1;
      }else{
        return 0;
      }
    }

  bool consumeResetHold() {
    if (!reset_hold_pending) {
      return false;
    }
    reset_hold_pending = false;
    return true;
  }

  bool consumePanicPress() {
    if (!panic_press_pending) {
      return false;
    }
    panic_press_pending = false;
    return true;
  }

  bool consumeSetLongPress() {
    if (!set_long_press_pending) {
      return false;
    }
    set_long_press_pending = false;
    return true;
  }
}