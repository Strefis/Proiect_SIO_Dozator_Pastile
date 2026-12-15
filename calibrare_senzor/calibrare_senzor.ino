// Calibrare senzor pastila (A0): afiseaza media, minimul si maximul de 2 ori pe secunda.
// Serial Monitor la 9600 baud: trimite 'o' = deschide usa, 'c' = inchide usa,
// 's' = roteste roata cu pastile 45 de grade (pozitia 0..7).
// Sketch separat: nu face parte din firmware-ul dozatorului.

#include <Stepper.h>

const int SENSOR_PIN = A0;
const int OPEN_ANGLE = 0;    // la fel ca servo_openAngle din src/defines/defines.h
const int CLOSED_ANGLE = 90; // la fel ca servo_closedAngle

const int SAMPLES = 50;      // 50 citiri la 10 ms = ~0.5 s

bool doorOpen = true;
int wheelPosition = 0; // numarat de la pornirea acestui sketch

// Stepper 28BYJ-48, aceiasi pini ca in proiect (ordinea IN1, IN3, IN2, IN4)
Stepper motor(2048, 7, 12, 8, 13);

void releaseCoils() {
  digitalWrite(7, LOW);
  digitalWrite(8, LOW);
  digitalWrite(12, LOW);
  digitalWrite(13, LOW);
}

// Servo pe pin 9 (OC1A), PWM hardware Timer1, la fel ca in proiect
void servoWrite(int angle) {
  OCR1A = map(angle, 0, 180, 544 * 2, 2400 * 2);
}

void setup() {
  Serial.begin(9600);
  pinMode(SENSOR_PIN, INPUT);

  pinMode(9, OUTPUT);
  TCCR1A = _BV(COM1A1) | _BV(WGM11);
  TCCR1B = _BV(WGM13) | _BV(WGM12) | _BV(CS11);
  ICR1 = 39999; // 20 ms

  motor.setSpeed(10);

  servoWrite(OPEN_ANGLE);
  Serial.println(F("Calibrare senzor. Trimite 'o' (usa deschisa), 'c' (usa inchisa), 's' (roata +45 grade)"));
}

void loop() {
  if (Serial.available()) {
    char c = Serial.read();
    if (c == 'o') {
      doorOpen = true;
      servoWrite(OPEN_ANGLE);
      Serial.println(F("--- DOOR OPEN ---"));
    } else if (c == 'c') {
      doorOpen = false;
      servoWrite(CLOSED_ANGLE);
      Serial.println(F("--- DOOR CLOSED ---"));
    } else if (c == 's') {
      motor.step(2048 / 8);
      releaseCoils();
      wheelPosition = (wheelPosition + 1) % 8;
      Serial.print(F("--- WHEEL POSITION "));
      Serial.print(wheelPosition);
      Serial.println(F(" ---"));
    }
  }

  long sum = 0;
  int lo = 1023;
  int hi = 0;
  for (int i = 0; i < SAMPLES; i++) {
    int v = analogRead(SENSOR_PIN);
    sum += v;
    if (v < lo) lo = v;
    if (v > hi) hi = v;
    delay(10);
  }

  Serial.print(doorOpen ? F("open   ") : F("closed "));
  Serial.print(F("wheel=")); Serial.print(wheelPosition); Serial.print(' ');
  Serial.print(F("avg=")); Serial.print(sum / SAMPLES);
  Serial.print(F(" min=")); Serial.print(lo);
  Serial.print(F(" max=")); Serial.println(hi);
}
