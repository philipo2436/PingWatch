"""
Pingwatch logger.

Reads the "STATE,<name>" and "ALARM,<cm>" lines the Arduino prints over
USB, saves them to pingwatch_log.csv with a timestamp, and plots the
alarms when you stop it with Ctrl+C.

Setup (once):   pip install pyserial matplotlib
Run:            python log_alarms.py          (auto-detects the Arduino)
                python log_alarms.py COM3     (or name the port yourself)
Plot only:      python log_alarms.py --plot   (re-plot the saved CSV)
Last alarm:     python log_alarms.py --plot --last 1
                (plot only the most recent alarm; the CSV is not changed)

Close the Arduino IDE Serial Monitor first, or the port will be busy.
"""

import csv
import os
import sys
from datetime import datetime, timedelta

import serial
from serial.tools import list_ports

LOG_FILE = "pingwatch_log.csv"
PLOT_FILE = "pingwatch_plot.png"
BAUD = 9600
ALARM_CM = 20  # same as TRIGGER_CM in the Arduino sketch


def find_port():
    """Return the first serial port that looks like an Arduino."""
    for p in list_ports.comports():
        text = f"{p.description} {p.manufacturer}".lower()
        if any(k in text for k in ("arduino", "ch340", "usb serial", "usb-serial")):
            return p.device
    return None


def log_events(port):
    """Read serial lines and append them to the CSV until Ctrl+C."""
    new_file = not os.path.exists(LOG_FILE)
    with serial.Serial(port, BAUD, timeout=1) as ser, \
            open(LOG_FILE, "a", newline="") as f:
        writer = csv.writer(f)
        if new_file:
            writer.writerow(["timestamp", "event", "value"])
        print(f"Logging from {port}. Press Ctrl+C to stop and plot.")
        while True:
            line = ser.readline().decode(errors="ignore").strip()
            parts = line.split(",")
            if len(parts) == 2 and parts[0] in ("STATE", "ALARM"):
                stamp = datetime.now().isoformat(timespec="seconds")
                writer.writerow([stamp, parts[0], parts[1]])
                f.flush()
                print(f"{stamp}  {parts[0]:5}  {parts[1]}")


def plot_log(last=None):
    """Plot the distance at each alarm from the saved CSV.

    If last is a number, only the most recent `last` alarms are plotted.
    The CSV itself is never changed.
    """
    if not os.path.exists(LOG_FILE):
        print("No log file yet. Run the logger first.")
        return
    import matplotlib.dates as mdates
    import matplotlib.pyplot as plt

    times, dists = [], []
    with open(LOG_FILE) as f:
        for row in csv.DictReader(f):
            if row["event"] == "ALARM":
                times.append(datetime.fromisoformat(row["timestamp"]))
                dists.append(int(row["value"]))
    if not times:
        print("No alarms in the log yet, so there is nothing to plot.")
        return

    total = len(times)
    if last:
        times, dists = times[-last:], dists[-last:]

    fig, ax = plt.subplots(figsize=(8, 4))
    ax.scatter(times, dists, color="tab:red", s=80, label="alarm")
    ax.axhline(ALARM_CM, linestyle="--", color="gray",
               label=f"alarm distance ({ALARM_CM} cm)")
    ax.set_ylim(0, max(ALARM_CM + 5, max(dists) + 3))
    if len(times) < total:
        ax.set_title(f"Pingwatch alarms (last {len(times)} of {total})")
    else:
        ax.set_title(f"Pingwatch alarms ({total} total)")

    # With a single point matplotlib zooms the time axis out to years,
    # so give it a one-minute window and a clock-time format.
    if len(times) == 1:
        ax.set_xlim(times[0] - timedelta(seconds=30),
                    times[0] + timedelta(seconds=30))
    ax.xaxis.set_major_formatter(mdates.DateFormatter("%H:%M:%S"))
    ax.set_xlabel("Time")
    ax.set_ylabel("Distance at trigger (cm)")
    ax.legend()
    fig.autofmt_xdate()
    fig.tight_layout()
    fig.savefig(PLOT_FILE)
    print(f"Saved {PLOT_FILE}")
    plt.show()


def main():
    args = sys.argv[1:]

    last = None
    if "--last" in args:
        i = args.index("--last")
        try:
            last = int(args[i + 1])
            if last < 1:
                raise ValueError
        except (IndexError, ValueError):
            print("Use --last with a whole number, for example: --last 1")
            return
        del args[i:i + 2]

    if args and args[0] == "--plot":
        plot_log(last)
        return

    port = args[0] if args else find_port()
    if not port:
        print("No Arduino found. Plug it in, or run: python log_alarms.py COM3")
        return

    try:
        log_events(port)
    except KeyboardInterrupt:
        print("\nStopped.")
    except serial.SerialException as err:
        print(f"Serial error: {err}")
        print("Close the Arduino IDE Serial Monitor and try again.")
        return
    plot_log(last)


if __name__ == "__main__":
    main()
