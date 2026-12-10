# Bad Breath Showdown

A party game built on the **SparkFun Bad Breath Gas Sensor (GM-512B)**. Contestants eat something smelly, breathe on the sensor, and a laptop shows a live graph, their score, and a leaderboard. Stinkiest breath wins.

[![Watch the video](https://img.youtube.com/vi/USJFEcYw_DY/hqdefault.jpg)](https://www.youtube.com/watch?v=USJFEcYw_DY)

Read the tutorial: [The Science of Bad Breath](https://learn.sparkfun.com/tutorials/the-science-of-bad-breath)
## How it works

```
GM-512B sensor ──Qwiic──▶ Microcontroller ──USB──▶ Laptop (Chrome / Edge)
                          (Arduino or MicroPython)   bad_breath_dashboard.html
```

- The board reads the sensor 10 times a second and sends each reading over USB as a line of text.
- The dashboard is a single HTML file that runs in the browser. It reads the USB connection with Web Serial and runs the whole game: countdown, scoring, graphs and leaderboard.
- No internet, server or app install is needed.

## Hardware

- [SparkFun Bad Breath Gas Sensor - GM-512B (Qwiic)](https://www.sparkfun.com/sparkfun-bad-breath-gas-sensor-gm-512b-qwiic.html) (SEN-32069)
- A microcontroller board with a Qwiic connector that runs Arduino or MicroPython
- Qwiic cable
- USB cable that carries data, not just power
- Laptop with Chrome or Edge

Plug the sensor into the board with the Qwiic cable, then plug the board into the laptop. There's no soldering, and no pins to set in code: both firmware versions use the board's Qwiic port.

## What's in this repo

```
bad_breath_dashboard.html        Laptop page: live graph, rounds, scoring, leaderboard
arduino/BadBreath/BadBreath.ino  Arduino firmware
micropython/main.py              MicroPython firmware
micropython/gm512b.py            Small GM-512B driver used by main.py
micropython/qwiic_i2c/           SparkFun's Qwiic I2C package (https://github.com/sparkfun/qwiic_i2c_py)
```

## 1. Load the firmware

Both versions send exactly the same data, so the dashboard works with either. 

### Option A: Arduino

1. In the Arduino IDE Library Manager, search **SparkFun GM-X02** and install **SparkFun Qwiic Gas Sensor GM-X02B**. Also install **SparkFun Toolkit** if it's offered.
2. Open `arduino/BadBreath/BadBreath.ino` and upload it to your board.
3. In the Serial Monitor (115200 baud), you should see `E,ready` followed by lines like `D,412.5`. Close the Serial Monitor before you open the dashboard, because only one program can use the port at a time.

The sketch uses SparkFun's library by default. If the library won't start but the sensor answers, the sketch switches to reading the sensor directly. 

### Option B: MicroPython

1. Make sure your board has [MicroPython](https://micropython.org/download/) on it.
2. Copy `main.py`, `gm512b.py` and the `qwiic_i2c` folder to the board. 
3. Press **RST**. The REPL should show `E,ready` followed by `D,` lines. Disconnect your IDE from the board before you open the dashboard.

## 2. Run the dashboard

1. Open `bad_breath_dashboard.html` in **Chrome or Edge** on a desktop or laptop. It needs Web Serial. Other browsers, including privacy browsers such as Mullvad, may not support it or may block it.
2. Click **Connect sensor** and choose your board's port. The page resets the board, and readings start to appear.
3. Let the sensor warm up for a few minutes before the first round. Its readings drift while it heats up.

To try the dashboard without any hardware, click **Demo mode**. It generates fake data.

## 3. Play

1. Type the contestant's name, then press **Enter**, **Start round** or the **spacebar**.
2. **Countdown (3 s):** the page measures the room level. Keep away from the sensor.
3. **BLOW (4 s):** the contestant breathes slowly onto the sensor.
4. **Measuring (5 s):** the sensor keeps reacting after the breath, so the page keeps watching for the peak.
5. **Result:** the page shows the score and a level, and adds the contestant to the leaderboard.
6. **Airing out:** the page waits until the reading returns near the room level before the next round can start. Click **Skip cool-down** to go straight to the next round.

The **Round replay** graph compares each round with the current leader's. Click a name on the leaderboard to see that round's replay.

The leaderboard is saved in the browser, so it's kept after a reload but stays on that one computer and browser. Use **Export CSV** to keep a copy. **Delete selected** and **Clear all** remove entries.

## Scoring

The score is how far the breath raised the reading, as a percentage of the room level:

```
score = (peak reading − room level) ÷ room level × 100
```

For example, a room level of 400 and a peak of 520 give a score of **+30.0%**. Using a percentage means a player's score depends less on how high the room level happens to be when they play.

| Score | Level |
|---|---|
| under 8% | Fresh |
| 8–12% | Just Normal |
| 12–20% | A Little Funky |
| 20–40% | Stinky |
| 40–60% | Offensively Bad |
| 60% and up | Legendary Dragon Breath |

To change the levels, edit the `verdict()` function in `bad_breath_dashboard.html`.

### Timings

Change these in the dashboard's **Settings** panel. Changes there last until the page is reloaded. To change the starting values permanently, edit the `value="…"` of each setting in the HTML.

| Setting | Default |
|---|---|
| Countdown | 3 s |
| Blow window | 4 s |
| Keep measuring after blow | 5 s |
| Ready when back within | 8 counts of the room level |
| Max cool-down | 90 s |

The result stays on screen for 4 s before the cool-down starts. To change that, edit `if (el > 4)` in the `tick()` function.

## Things to know about the sensor

- **It measures gas, not smell.** The GM-512B has one sensing element that responds to breath compounds such as hydrogen sulfide and ammonia, and also to alcohol and other vapors. It can't tell mint from garlic: fresh toothpaste or mouthwash with alcohol can score high. You may want a "no mouthwash" rule.
- **The readings are relative.** They're raw 0–1023 numbers from the board's 10-bit ADC, not calibrated ppm, which is fine for comparing players against each other.
- **It needs to warm up.** Give it a few minutes after power-up before the first round.

## Data format

The board sends text lines at 115200 baud. Any firmware that sends these lines works with the dashboard.

| Line | Meaning |
|---|---|
| `D,<raw>` | Sensor reading, 0–1023. Each is the average of 4 reads, sent 10 times a second. |
| `E,<message>` | Status or error. Shown in the dashboard's **Board messages** card. |
| `B` | Optional: starts a round, for example from a hardware button. |

When the page connects, it resets the board through the USB chip's reset line. If no data arrives, it tries other reset-line settings and sends Ctrl-C / Ctrl-D. That restarts a MicroPython board that's sitting at its prompt, and an Arduino sketch ignores it.

## Troubleshooting

Check the **Board messages** card on the dashboard first.

| Symptom | Try |
|---|---|
| "Could not open port" | Close any IDE serial monitor or REPL connected to the board. |
| Connected but no readings | Make sure the board has firmware from step 1 on it. Unplug the board, plug it back in, reload the page and connect again. |
| `E,sensor not found at 0x56` | Reseat the Qwiic cable and check that the sensor's red power LED is on. The Arduino sketch also lists every I2C device it can see in **Board messages**. |
| Connect button does nothing / "Web Serial not available" | Use Chrome or Edge, and open the file directly, not in a preview pane. |
| Scores seem too high or too low | Let the sensor warm up, keep the countdown clean, and adjust the levels in `verdict()`. |


## License
This project is _**open source**_! 

Various bits of the code have different licenses applied. Anything SparkFun wrote is beerware; if you see me (or any other SparkFun employee) at the local, and you've found our code helpful, please buy us a round!

Please use, reuse, and modify these files as you see fit. Please maintain attribution to SparkFun Electronics and release anything derivative under the same license.

Distributed as-is; no warranty is given.

- Your friends at SparkFun.
