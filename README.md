# PingWatch

An Arduino motion alarm with a live LCD display and a Python event logger. Press a button to arm it, walk away during a 5-second exit delay, and if anything comes within 20 cm of the ultrasonic sensor, a buzzer sounds and the LCD shows `INTRUDER!`. Every alarm is also streamed over USB to a Python script that saves it to a CSV file and plots it.

Built as my first coding project, using an ELEGOO Super Starter Kit.

<p align="center">
  <img src="docs/images/pingwatch.jpg" alt="Pingwatch showing INTRUDER! Alarm 2: 19 cm on the LCD" width="700">
  <br>
  <em>The alarm going off: something came within 19 cm of the sensor.</em>
</p>

<p align="center">
  <a href="https://www.youtube.com/watch?v=WzY3XZVQroM">
    <img src="https://img.youtube.com/vi/WzY3XZVQroM/hqdefault.jpg" alt="Watch the Pingwatch demo on YouTube" width="560">
  </a>
  <br>
  <em>Click to watch the demo on YouTube</em>
</p>

## Features

- **Four-state machine:** `DISARMED`, `ARMING`, `ARMED`, `TRIGGERED`
- **Exit delay:** a 5-second countdown after arming so you can walk away
- **Live LCD:** shows the current state, alarm count, and live distance while armed
- **False-alarm filter:** an object must be seen 3 readings in a row before the alarm fires
- **Auto-silence:** the alarm sounds for 5 seconds, then goes quiet and returns to `ARMED`
- **Python logger:** records each event with a timestamp and plots alarm distances
- **Non-blocking timing:** uses `millis()` instead of `delay()`, so the button always responds

## How it works

```
DISARMED --button--> ARMING --5 s--> ARMED --object < 20 cm--> TRIGGERED
    ^                  |               |                          |
    +------button------+----button-----+<-------after 5 s--------+
```

| State | What happens |
|---|---|
| `DISARMED` | Idle. The LCD shows how many alarms have gone off. |
| `ARMING` | 5-second exit delay with a countdown on the LCD. |
| `ARMED` | Reads the sensor every 100 ms and shows the distance. |
| `TRIGGERED` | Buzzer beeps for 5 seconds, then the system returns to `ARMED`. |

Pressing the button disarms the system from any state except `DISARMED`.

### A walk through one cycle

Pressing the button doesn't arm the system straight away. It starts a countdown first, so whoever armed it has time to step back.

<table>
  <tr>
 <td align="center"><img width="1400" height="1050" alt="arming" src="https://github.com/user-attachments/assets/5757b3b2-1ae7-44fb-836a-bd3ef1d6ab36" />
 <td align="center"><img width="1400" height="1050" alt="armed" src="https://github.com/user-attachments/assets/a49d9c50-a74f-4bd5-90d5-e76c18f36915" />
  </tr>
  <tr>
    <td width="350" valign="top"><b>1. Arming.</b> The LCD counts down the 5-second exit delay.</td>
    <td width="350" valign="top"><b>2. Armed.</b> The sensor is now watching. The top line keeps a running alarm count, and the bottom line shows the live distance: 24 cm here, just outside the 20 cm limit.</td>
  </tr>
</table>

If something stays closer than 20 cm for three readings in a row, the system switches to `TRIGGERED`. The buzzer sounds, and the LCD shows the alarm number and how close the object got, as in the photo at the top. After 5 seconds the buzzer stops and the system goes back to watching.

### Serial output

The Arduino prints one line per event over USB at 9600 baud:

```
STATE,ARMED
ALARM,14
```

`logger/log_alarms.py` reads these lines, adds a timestamp, and appends them to `pingwatch_log.csv`.

## Results

While the alarm runs, the Python logger records every event on the laptop. This plot comes from one of my test sessions:

<img width="1668" height="967" alt="IMG_0353" src="https://github.com/user-attachments/assets/d93ab973-4ad9-46d6-b7ca-712c97cf25b4" />

Each red dot is one alarm, placed by when it happened and how close the object was. The dashed line is the 20 cm limit, and every dot sits below it, which confirms the alarm only fires inside that range.

## Hardware

| Part | Notes |
|---|---|
| ELEGOO UNO R3 | Arduino Uno compatible |
| LCD1602 | 16x2 character display, parallel mode |
| 10K potentiometer | LCD contrast |
| HC-SR04 | Ultrasonic distance sensor |
| Active buzzer | Sounds when powered (not the passive one) |
| Push button | Arm and disarm |
| Breadboard and jumper wires | |

| Part | Arduino pin |
|---|---|
| LCD RS, E, D4, D5, D6, D7 | 2, 3, 4, 5, 6, 7 |
| Buzzer (+) | 8 |
| HC-SR04 Trig | A0 |
| HC-SR04 Echo | A1 |
| Button | A2 (other leg to GND) |

Full wiring tables and build steps are in [docs/BUILD.md](docs/BUILD.md).

## Getting started

### Arduino

1. Install the [Arduino IDE](https://www.arduino.cc/en/software).
2. In the Library Manager, install **LiquidCrystal** (by Arduino, Adafruit).
3. Wire the circuit using [docs/BUILD.md](docs/BUILD.md).
4. Open `firmware/pingwatch/pingwatch.ino`, select **Arduino Uno** and your port, and upload.

### Python logger (optional)

```
pip install -r logger/requirements.txt
python logger/log_alarms.py          # auto-detects the Arduino
python logger/log_alarms.py COM3     # or name the port yourself
python logger/log_alarms.py --plot   # re-plot the saved CSV
python logger/log_alarms.py --plot --last 1   # plot only the most recent alarm
```

Close the Arduino IDE Serial Monitor first, or the port will be busy. Press Ctrl+C to stop; it saves `pingwatch_plot.png` next to the log.

## Project structure

```
pingwatch/
├── firmware/pingwatch/pingwatch.ino     main Arduino sketch
├── tests/lcd_test/lcd_test.ino          LCD wiring check
├── tests/sensor_test/sensor_test.ino    sensor + buzzer check
├── logger/log_alarms.py                 Python serial logger and plotter
├── logger/requirements.txt
└── docs/
    ├── BUILD.md                         wiring and build guide
    └── images/                          photos and the alarm plot
```

The two test sketches exist so each part can be checked on its own before everything is combined.

## Design decisions

**State machine.** Explicit states made the behavior predictable and easy to extend. Adding the exit delay later meant adding one state, `ARMING`, rather than changing logic throughout the code.

**`millis()` instead of `delay()`.** `delay()` freezes the whole program. Timestamps let the main loop run continuously, so the button, sensor, buzzer, and display all keep working.

**Confirm before alarming.** The ultrasonic sensor occasionally returns a stray close reading. Requiring 3 close readings in a row (about 0.3 seconds) filters out one-off echoes.

**Short sensor timeout.** `pulseIn()` blocks while waiting for the echo. I cut its wait from 25 ms to 6 ms (about 100 cm of range) so the loop checks the button more often.

**Auto-silence.** A real alarm shouldn't scream forever, so the alarm stops after 5 seconds and the system re-arms.

## Problems I ran into

1. **Arduino not detected after wiring the LCD.** LCD pin 1 (VSS) was wired incorrectly instead of to GND. Fixing that wire made the board show up again. Lesson: check power and ground first, and wire one part at a time.
2. **`LiquidCrystal.h: No such file or directory`.** The library wasn't installed in my IDE. I installed it from the Library Manager.
3. **Compile errors after updating the sketch.** I had pasted new code on top of the old code. Clearing the file and opening the new one fixed it.
4. **Alarm triggered too easily.** I lowered the alarm distance from 30 cm to 20 cm, added the 3-reading confirmation, and moved wires and the pot out of the sensor's line of sight.
5. **Button flipped between states by itself.** Both wires were on button legs that are connected inside the button, so it behaved as if it were held down. Using diagonally opposite legs fixed it.
6. **Button sometimes missed presses.** The sensor read could block the loop for up to 25 ms, so a quick tap could land inside that window. I shortened the sensor's timeout to 6 ms, and the button has responded every time since.
7. **Alarm had to be turned off by hand.** I added a 5-second auto-silence that returns to `ARMED`.

## Limitations and next steps

- The button is polled rather than interrupt-driven.
- `pulseIn()` is still a blocking call, just a short one.
- There's no authentication. Anyone can press the button to disarm it.
- Ideas: IR remote PIN code, RGB status LED, Wi-Fi alerts, a servo that sweeps the sensor.

## What I learned

Debugging in layers works: check power and wiring first, then test each part with a small sketch before combining them. One wrong wire made the whole board disappear, which looked like a software problem. I also learned how timing affects responsiveness, and how a state machine made it easy to add features like the exit delay and auto-silence without rewriting everything.
