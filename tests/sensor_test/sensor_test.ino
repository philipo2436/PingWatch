// Sensor + buzzer test for Pingwatch (no button needed)
// LCD shows the distance. Buzzer sounds when something is under 30 cm.

#include <LiquidCrystal.h>

LiquidCrystal lcd(2, 3, 4, 5, 6, 7);  // RS, E, D4, D5, D6, D7

const int BUZZER = 8;
const int TRIG = A0;
const int ECHO = A1;
const int TRIGGER_CM = 30;

long readDistanceCm() {
  digitalWrite(TRIG, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG, LOW);
  long us = pulseIn(ECHO, HIGH, 25000);  // 25 ms timeout
  if (us == 0) return 999;               // nothing detected
  return us / 58;                        // microseconds -> cm
}

void setup() {
  pinMode(BUZZER, OUTPUT);
  pinMode(TRIG, OUTPUT);
  pinMode(ECHO, INPUT);
  lcd.begin(16, 2);
  lcd.print("Sensor test");
}

void loop() {
  long d = readDistanceCm();

  lcd.setCursor(0, 1);
  lcd.print("Dist: ");
  lcd.print(d);
  lcd.print(" cm   ");                   // spaces clear old digits

  digitalWrite(BUZZER, d < TRIGGER_CM ? HIGH : LOW);
  delay(150);
}
