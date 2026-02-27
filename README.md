# Air quality monitor

An ESP32 that watches the air in a room and shows it on your phone, without a router, an app or the internet.

**[Try it in your browser](https://nodenexus.github.io/AirQualityMonitor/)**

[![Air quality monitor, shown in its browser demo](https://nodenexus.github.io/AirQualityMonitor/preview.png)](https://nodenexus.github.io/AirQualityMonitor/)

## What it does

- Reads the gas level, temperature and humidity every two seconds.
- Compares the air with the cleanest it has seen since it started: 100 is clean, 200 is twice that signal.
- Turns the number into plain words, from "Clean" to "Poor. Open a window".
- Says so when a sensor is unplugged, instead of showing a made-up number.

## Parts

- ESP32 dev board
- MQ135 gas sensor module
- DHT22 temperature and humidity sensor
- 10 kΩ and 20 kΩ resistor

## Wiring

| Part | Pin | Board | Note |
|---|---|---|---|
| MQ135 | AOUT | GPIO34 | through a 10 kΩ / 20 kΩ divider, the module outputs up to 5 V |
| DHT22 | DATA | GPIO4 | add a 10 kΩ pull-up to 3.3 V if the sensor has no module board |

MQ135 to 5 V, DHT22 to 3.3 V, all grounds together.

## Build it

1. Open `AirQualityMonitor.ino` in the Arduino IDE and change `AP_PASSWORD` near the top (8 characters or more).
2. Choose the board **ESP32 Dev Module** and upload.
3. Join the Wi-Fi network `AirQuality-ESP32` with your phone and open <http://192.168.4.1>.
4. Wait about a minute. The MQ135 has a heater, and readings drift until it is warm.

Libraries, from the Arduino Library Manager: ESP Async WebServer 3.12.1, Async TCP 3.6.1, ArduinoJson 7.4.3, DHT sensor library 1.4.7, Adafruit Unified Sensor 1.2.0.

## Settings

At the top of `AirQualityMonitor.ino`:

| Setting | Default | What it does |
|---|---|---|
| `SAMPLE_MS` | 2000 | Time between readings. The DHT22 needs two seconds. |
| `WARMUP_MS` | 60000 | How long the gas reading is held back after power-on. |
| `MIN_GAS_MV` | 50 | Below this the gas sensor counts as unplugged. |

## Tested

The sketch compiles for the **ESP32 Dev Module** (esp32:esp32 4.0.0), and GitHub compiles it again on every push. The code was rewritten in December 2026 and has not run on a real board since. Check the wiring and try it without a load first.

## Good to know

- An MQ135 is not a calibrated instrument. The index is relative and is not an official AQI.
- The clean-air baseline starts again after every power cut.

## Licence

[MIT](LICENSE)
