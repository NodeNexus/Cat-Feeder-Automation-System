# Cat feeder

Three meals a day on time, a top-up when the bowl runs low, and a button for treats.

**[Try it in your browser](https://nodenexus.github.io/Cat-Feeder-Automation-System/)**

[![Cat feeder, shown in its browser demo](https://nodenexus.github.io/Cat-Feeder-Automation-System/preview.png)](https://nodenexus.github.io/Cat-Feeder-Automation-System/)

## What it does

- Serves up to three scheduled meals a day, using internet time.
- Tops up the bowl when it stays under 20%, at most once an hour.
- Stops at six portions a day, so a dirty sensor cannot empty the hopper.
- Feeds on demand from the page, and remembers meal times after a power cut.

## Parts

- ESP32 dev board
- Servo with a gate on the food hopper
- HC-SR04 above the bowl
- 1 kΩ and 2 kΩ resistor
- 5 V supply that can drive the servo

## Wiring

| Part | Pin | Board | Note |
|---|---|---|---|
| Servo | signal | GPIO18 |  |
| HC-SR04 | TRIG | GPIO5 |  |
| HC-SR04 | ECHO | GPIO17 | through a 1 kΩ / 2 kΩ divider, the sensor answers at 5 V |

Power the servo from the 5 V supply, not from the ESP32's 3.3 V pin. Join the grounds.

## Build it

1. Next to `CatFeederAutomationSystem.ino`, copy `secrets.example.h` to `secrets.h` and put your Wi-Fi name and password in it. Git ignores that file.
2. Open `CatFeederAutomationSystem.ino` in the Arduino IDE, choose the board **ESP32 Dev Module** and upload.
3. Open the Serial Monitor at 115200 baud. It prints the address to open on your phone.
4. Set `TIMEZONE` if you are not in India, then weigh one portion and adjust `PORTION_MS`.

Libraries, from the Arduino Library Manager: ArduinoJson 7.4.3, ESP32Servo 6.0.0.

## Settings

At the top of `CatFeederAutomationSystem.ino`:

| Setting | Default | What it does |
|---|---|---|
| `PORTION_MS` | 1000 | How long the gate stays open for one portion. |
| `BOWL_FULL_CM`, `BOWL_EMPTY_CM` | 5, 15 | Sensor to food, full and empty. |
| `TOP_UP_BELOW_PCT`, `TOP_UP_GAP_MS` | 20%, 1 h | When to top up, and how often at most. |
| `MAX_FEEDS_PER_DAY` | 6 | Daily limit, counting every kind of portion. |

## Tested

The sketch compiles for the **ESP32 Dev Module** (esp32:esp32 4.0.0), and GitHub compiles it again on every push. The code was rewritten in December 2026 and has not run on a real board since. Check the wiring and try it without a load first.

## Good to know

- Scheduled meals need internet time once after each power cut. Until then only the button and top-ups work.
- Do not rely on it alone for a pet while you are away.

## Licence

[MIT](LICENSE)
