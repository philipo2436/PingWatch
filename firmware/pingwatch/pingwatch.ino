/*
  Pingwatch v2
  Arduino alarm: arm it, leave during a 5 second exit delay, and if
  something comes within 20 cm of the ultrasonic sensor the alarm sounds.

  Design notes:
  - Four-state machine: DISARMED -> ARMING -> ARMED -> TRIGGERED
  - Timing uses millis() instead of delay(), so the button is always
    checked and the system never freezes while doing something else.
  - A close object must be seen 3 times in a row before the alarm fires,
    which ignores one-off stray echoes.
  - Events are printed over serial as "STATE,<name>" and "ALARM,<cm>"
    so log_alarms.py on a laptop can record them.

  Wiring: see BUILD.md
*/

#include <LiquidCrystal.h>

// ---- Pins ----
LiquidCrystal lcd(2, 3, 4, 5, 6, 7);  // RS, E, D4, D5, D6, D7
const int BUZZER = 8;
const int TRIG   = A0;
const int ECHO   = A1;
const int BUTTON = A2;                // other leg to GND (internal pull-up)

// ---- Settings ----
const int TRIGGER_CM = 20;                    // alarm distance
const int CONFIRM_READS = 3;                  // close readings in a row before alarm
const unsigned long READ_INTERVAL    = 100;   // ms between distance reads
const unsigned long ECHO_TIMEOUT_US  = 6000;  // stop waiting at ~100 cm
const unsigned long BEEP_INTERVAL    = 200;   // ms between buzzer toggles
const unsigned long DEBOUNCE_MS      = 300;   // ignore button bounce
const unsigned long ALARM_MS         = 5000;  // alarm length before re-arming
const unsigned long EXIT_DELAY_MS    = 5000;  // time to leave after arming
const unsigned long DISPLAY_INTERVAL = 200;   // ms between LCD refreshes

// ---- State ----
enum State { DISARMED, ARMING, ARMED, TRIGGERED };
State state = DISARMED;

unsigned long stateStart = 0;
unsigned long lastRead = 0;
unsigned long lastBeep = 0;
unsigned long lastPress = 0;
unsigned long lastDisplay = 0;
bool buzzerOn = false;
int closeCount = 0;
int alarmCount = 0;
long lastDist = 999;
long triggerDist = 0;

long readDistanceCm() {
  digitalWrite(TRIG, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG, LOW);
  long us = pulseIn(ECHO, HIGH, ECHO_TIMEOUT_US);  // 6 ms max wait
  if (us == 0) return 999;                         // nothing detected
  return us / 58;                                  // microseconds -> cm
}

const char* stateName(State s) {
  if (s == DISARMED) return "DISARMED";
  if (s == ARMING)   return "ARMING";
  if (s == ARMED)    return "ARMED";
  return "TRIGGERED";
}

// Print text padded to 16 characters so old characters get overwritten
void printRow(int row, const char* text) {
  char buf[17];
  snprintf(buf, sizeof(buf), "%-16s", text);
  lcd.setCursor(0, row);
  lcd.print(buf);
}

void updateDisplay() {
  char line[24];
  if (state == DISARMED) {
    printRow(0, "DISARMED");
    snprintf(line, sizeof(line), "Alarms: %d", alarmCount);
    printRow(1, line);
  } else if (state == ARMING) {
    unsigned long elapsed = millis() - stateStart;
    unsigned long remaining = (elapsed >= EXIT_DELAY_MS) ? 0 : EXIT_DELAY_MS - elapsed;
    printRow(0, "ARMING...");
    snprintf(line, sizeof(line), "Leave in: %ds", (int)((remaining + 999) / 1000));
    printRow(1, line);
  } else if (state == ARMED) {
    snprintf(line, sizeof(line), "ARMED  Alarms:%d", alarmCount);
    printRow(0, line);
    if (lastDist >= 999) {
      printRow(1, "Dist: >100 cm");
    } else {
      snprintf(line, sizeof(line), "Dist: %ld cm", lastDist);
      printRow(1, line);
    }
  } else {
    printRow(0, "INTRUDER!");
    snprintf(line, sizeof(line), "Alarm %d: %ld cm", alarmCount, triggerDist);
    printRow(1, line);
  }
}

// Change state; t is the current millis() so timers start from "now"
void setState(State s, unsigned long t) {
  state = s;
  stateStart = t;
  closeCount = 0;
  buzzerOn = false;
  digitalWrite(BUZZER, LOW);
  Serial.print("STATE,");
  Serial.println(stateName(s));
  lcd.clear();
  updateDisplay();
}

void setup() {
  pinMode(BUZZER, OUTPUT);
  pinMode(TRIG, OUTPUT);
  pinMode(ECHO, INPUT);
  pinMode(BUTTON, INPUT_PULLUP);
  Serial.begin(9600);
  lcd.begin(16, 2);
  setState(DISARMED, millis());
}

void loop() {
  unsigned long now = millis();

  // Button: from DISARMED start arming, from anything else disarm
  if (digitalRead(BUTTON) == LOW && now - lastPress > DEBOUNCE_MS) {
    lastPress = now;
    if (state == DISARMED) {
      setState(ARMING, now);
    } else {
      setState(DISARMED, now);
    }
  }

  // Exit delay finished: start watching
  if (state == ARMING && now - stateStart >= EXIT_DELAY_MS) {
    setState(ARMED, now);
  }

  // While armed, check distance on a fixed interval
  if (state == ARMED && now - lastRead >= READ_INTERVAL) {
    lastRead = now;
    lastDist = readDistanceCm();
    if (lastDist < TRIGGER_CM) {
      closeCount++;                      // ignore one-off stray echoes
    } else {
      closeCount = 0;
    }
    if (closeCount >= CONFIRM_READS) {
      alarmCount++;
      triggerDist = lastDist;
      Serial.print("ALARM,");
      Serial.println(triggerDist);
      setState(TRIGGERED, now);
    }
  }

  // After ALARM_MS, silence the alarm and go back to watching
  if (state == TRIGGERED && now - stateStart >= ALARM_MS) {
    setState(ARMED, now);
  }

  // While triggered, beep without blocking
  if (state == TRIGGERED && now - lastBeep >= BEEP_INTERVAL) {
    lastBeep = now;
    buzzerOn = !buzzerOn;
    digitalWrite(BUZZER, buzzerOn);
  }

  // Refresh the LCD a few times per second
  if (now - lastDisplay >= DISPLAY_INTERVAL) {
    lastDisplay = now;
    updateDisplay();
  }
}
