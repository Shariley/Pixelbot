<div align="center">

# Pixelbot

**An ESP32-powered desktop robot for indoor climate monitoring**

*An individual university project combining embedded programming, electronics, IoT and visual interaction design.*

<img src="assets/pixelbot-front.jpeg" alt="Front view of the finished Pixelbot desktop robot" width="650">

*As I wasn't in my home country while doing this project, my options and abilities for the quality of the look of Pixelbot was limited. Pls show mercy T-T*

</div>

---

## Overview

Pixelbot is handmade desktop robot that monitors indoor temperature, humidity, ambient light and changes in relative air quality. I designed and built it as an individual project for the *Digitalisierung von Maschinen* (Digitalization of Machines) module at Anhalt University of Applied Sciences in 2026.

Instead of presenting sensor readings alone, Pixelbot translates them into **three easy-to-understand states**, facial expressions, colored LED feedback and practical recommendations. The goal was to make indoor climate conditions more accessible at a glance and help users recognize conditions that may contribute to problems such as mold growth.

Pixelbot operates locally without a network connection but can additionally publish readings and status information over MQTT.

## Features

- **Environmental monitoring:** DHT11 for temperature and humidity, MQ-135 for relative air-quality changes, and an LDR for ambient light.
- **Three-state evaluation:** `GOOD`, `OK`, or `CRITICAL`, based on defined thresholds. A critical individual reading makes the overall state critical.
- **Expressive feedback:** Three custom pixel-mouth graphics on one OLED, two LED eyes, and an RGB status indicator (green, yellow, red).
- **Actionable advice:** A second OLED displays measurements and recommendations; multiple relevant messages rotate approximately every four seconds.
- **Automatic night mode:** In low light, the displays and LEDs turn off while the ESP32 and sensors continue operating.
- **MQTT integration:** Sensor readings, recommendations, overall status and sleep-mode state are published to individual topics approximately every five seconds when connected.

## Hardware & Technologies

| Component / technology | Purpose |
| --- | --- |
| ESP32 DevKit · Arduino/C++ | Main controller and application logic |
| DHT11 | Temperature and relative humidity |
| MQ-135 | Relative air-quality indication from analog readings |
| LDR | Ambient light sensing and automatic night mode |
| 2 × SSD1306 OLED (128 × 64) | Mouth graphics and text-based recommendations |
| RGB LED + 2 white LEDs | Status color and illuminated eyes |
| Wi-Fi · MQTT | Optional remote telemetry |
| Fritzing · UMLet | Circuit and system documentation |
| Aseprite · Image2CPP | Custom monochrome mouth graphics and bitmap conversion |

### System architecture

The sensors send their readings to the ESP32, which evaluates them, chooses an overall state, and generates recommendations. The results are shown locally through the OLEDs and LEDs and optionally transmitted to an MQTT broker.

<img src="assets/system-architecture.png" alt="System architecture made with UMLet" width="600">


**A technical challenge:** Both OLED modules use the same I²C address (`0x3C`). I used the ESP32's two separate I²C controllers so that the mouth display and information display could operate independently.

## How Pixelbot communicates its state

| State | Visual feedback | Meaning |
| --- | --- | --- |
| `GOOD` | Green LED + happy mouth | Evaluated conditions are within the defined preferred ranges |
| `OK` | Yellow LED + neutral mouth | At least one reading is outside the preferred range, but none is critical |
| `CRITICAL` | Red LED + sad mouth | At least one reading exceeds a critical threshold |

The thresholds are prototype-specific, particularly for the MQ-135. **MQ-135 readings are uncalibrated analog values, not accurate CO₂ concentrations or ppm measurements.** Pixelbot is an educational prototype, not a certified air-quality or mold-detection device.

## Design & implementation highlights

Besides the electronics and firmware, I created the robot's physical housing (with cardboard T-T), arranged its components, designed its facial expressions and worked on making its feedback understandable without technical knowledge.

Two particularly interesting implementation details were:

1. **Independent OLEDs:** Separate I²C buses allow two identical-address displays to show different content.
2. **Bitmap rendering:** Custom 128 × 64 mouth graphics were converted into header files; I adjusted the rendering to account for the SSD1306's page-oriented bitmap format.

The light-based night mode turns off visible outputs rather than putting the entire ESP32 into deep sleep, allowing sensing and network communication to continue.

## Circuit diagrams & documentation

The project includes a Fritzing breadboard layout, circuit diagram, pin assignments, system architecture and a more detailed technical report.

<img src="assets/breadboard-layout-Fritzing.png" alt="Breadboard layout made with Fritzing" width="600">

### Circuit diagram
<img src="assets/circuit-diagram-Fritzing.png" alt="Breadboard layout made with Fritzing" width="600">

- [Technical documentation (PDF)](docs/Pixelbot_Technical_Documentation.pdf)
- [Hardware](docs/hardware_overview.md)

## Source code

The main application is an Arduino sketch together with three bitmap header files for the mouth expressions (`perfect.h`, `normal.h`, `bad.h`). The firmware uses ESP32 Wi-Fi, MQTT, Wire, Adafruit GFX, Adafruit SSD1306 and DHT libraries.

To build the project, you need compatible ESP32 hardware, the matching sensor/display wiring, the required Arduino libraries and **your own** Wi-Fi/MQTT configuration. No credentials should be committed to this repository. The complete setup and pin assignments are documented in the technical report.

## Testing & limitations

I tested the sensor readings, facial expressions, RGB feedback, automatic night mode, recommendations and MQTT output. The tests and observed behavior are discussed in the technical documentation.

This was a working university prototype rather than a calibrated measuring instrument. In particular, MQ-135 thresholds depend on the environment and warm-up conditions; the sensor should not be used here to infer exact gas concentrations. A planned manual switch was not implemented in the final prototype.


## Project information

**Type:** Individual university project

**Project Origin:** Self-initiated concept, independently designed and developed

**Module:** Digitalisierung von Maschinen  

**Institution:** Anhalt University of Applied Sciences  

**Year:** 2026  

**Role:** Concept, electronics assembly, embedded programming, visual design, testing and documentation

*Created by Shirley Herzog*
