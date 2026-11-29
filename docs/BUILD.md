# Build Guide

Unplug the USB cable whenever you change wiring. Build and test one part at a time.

## Software setup

1. Install the Arduino IDE from [arduino.cc/en/software](https://www.arduino.cc/en/software).
2. Plug in the Uno, then set **Tools > Board > Arduino Uno** and pick your port under **Tools > Port**.
3. In the Library Manager, install **LiquidCrystal** (by Arduino, Adafruit). Skip the I2C versions.

The Arduino IDE needs a sketch to sit inside a folder with the same name, which is why the sketches live in folders like `firmware/pingwatch/`.

## Wiring

### LCD1602 (16 pins, pin 1 on the left with the screen facing you)

| LCD pin | Connects to |
|---|---|
| 1 VSS | GND |
| 2 VDD | 5V |
| 3 V0 | middle pin of the potentiometer (contrast) |
| 4 RS | Arduino pin 2 |
| 5 RW | GND |
| 6 E | Arduino pin 3 |
| 7-10 D0-D3 | not connected |
| 11 D4 | Arduino pin 4 |
| 12 D5 | Arduino pin 5 |
| 13 D6 | Arduino pin 6 |
| 14 D7 | Arduino pin 7 |
| 15 A (backlight +) | 5V |
| 16 K (backlight -) | GND |

Potentiometer: one outer pin to 5V, the other outer pin to GND, and the middle pin to LCD pin 3. Each leg needs its own breadboard column.

### Other parts

| Part | Connects to |
|---|---|
| HC-SR04 VCC | 5V |
| HC-SR04 Trig | Arduino A0 |
| HC-SR04 Echo | Arduino A1 |
| HC-SR04 GND | GND |
| Active buzzer, long leg (+) | Arduino pin 8 |
| Active buzzer, short leg (-) | GND |
| Button, one leg | Arduino A2 |
| Button, diagonally opposite leg | GND |

Use the breadboard's rails for shared 5V and GND. Place the button across the center groove, and keep the sensor's front faces clear of wires and other parts.

## Build in stages

### 1. LCD

Upload `tests/lcd_test/lcd_test.ino`. You should see `Pingwatch` and a counting `Seconds:` line.

| Symptom | Check |
|---|---|
| Blank screen or solid boxes | Turn the potentiometer through its full range |
| Nothing, backlight off | 5V and GND on LCD pins 1, 2, 15, 16 |
| Garbled text | Data wires on pins 4, 6, 11-14 |

### 2. Sensor and buzzer

Wire the sensor and buzzer, then upload `tests/sensor_test/sensor_test.ino`. The LCD shows the distance and the buzzer sounds when something is close.

| Symptom | Check |
|---|---|
| Always 999 | Swap Trig and Echo, and check the sensor's 5V and GND |
| Buzzer only clicks | It's the passive buzzer. Use the active one |
| Readings jump around | Clear anything from in front of the sensor |

### 3. Full system

Wire the button, then upload `firmware/pingwatch/pingwatch.ino`.

1. The screen shows `DISARMED` and the alarm count.
2. Press the button. `ARMING...` counts down 5 seconds, then `ARMED` shows the live distance.
3. Move a hand within 20 cm of the sensor. The screen shows `INTRUDER!` and the buzzer sounds for 5 seconds, then it returns to `ARMED`.
4. Press the button at any time to disarm.

| Symptom | Check |
|---|---|
| Button does nothing | Wires on diagonally opposite legs, one to A2 and one to GND. Rotate the button a quarter turn |
| State flips by itself | The two wired legs are connected inside the button. Move the GND wire to the diagonal leg |
| Toggles twice per press | Increase `DEBOUNCE_MS` |
| Alarm too sensitive | Lower `TRIGGER_CM`, raise `CONFIRM_READS`, and clear the sensor's view |

### 4. Logger (optional)

```
pip install -r logger/requirements.txt
python logger/log_alarms.py
```

Arm the system and trigger it a few times, then press Ctrl+C to save the plot.

## Settings

These constants are at the top of `pingwatch.ino`:

| Constant | Default | Meaning |
|---|---|---|
| `TRIGGER_CM` | 20 | Alarm distance in cm |
| `CONFIRM_READS` | 3 | Close readings in a row before the alarm |
| `EXIT_DELAY_MS` | 5000 | Time to leave after arming |
| `ALARM_MS` | 5000 | Alarm length before re-arming |
| `ECHO_TIMEOUT_US` | 6000 | Sensor wait limit (about 100 cm) |
