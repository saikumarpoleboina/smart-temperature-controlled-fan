# Smart Temperature Controlled Fan Using NodeMCU and Blynk Cloud

## Project Overview

This project reads temperature from a DS18B20 digital temperature sensor with a NodeMCU (ESP8266), then adjusts a 12 V DC fan through a PWM-controlled transistor/MOSFET interface. Blynk Cloud provides temperature and fan-speed monitoring and a dashboard control for the temperature threshold.

The firmware details documented here are from the supplied sketch. The exact physical driver wiring and circuit component values are not included in the project files, so confirm them against the built circuit before wiring or publishing a circuit diagram.

## Problem Statement

A fan controlled only by manual switching cannot respond automatically to changing temperature. This project demonstrates temperature-based fan control and remote visibility of the readings and threshold through an IoT dashboard.

## Project Objectives

- Read temperature periodically using a DS18B20.
- Apply threshold-based fan control using the NodeMCU's PWM output.
- Report temperature and calculated fan speed to Blynk Cloud.
- Allow the temperature threshold to be synchronized and changed from Blynk.
- Keep the low-voltage controller separate from the 12 V fan power path using a driver stage.

## Key Features

- Periodic temperature sampling every 2 seconds.
- Dashboard temperature display (Blynk virtual pin V0).
- Dashboard fan-speed percentage (V3).
- Adjustable, synchronized temperature threshold (V4).
- PWM output on NodeMCU pin D5, configured for a 1 kHz frequency and a 0–1023 range.
- Explicit sensor-disconnection detection.

## Hardware Components

- NodeMCU development board based on ESP8266
- DS18B20 digital temperature sensor
- 12 V DC fan
- MOSFET/transistor fan driver stage, as implemented by the physical circuit
- 12 V DC supply suitable for the fan
- Jumper wires and supporting components appropriate to the selected sensor and driver circuit

The firmware identifies the sensor and signal pins, but does not specify the driver part numbers, resistor values, supply current rating, or a verified wiring schematic.

## Software and Technologies

- Arduino IDE
- Embedded C/C++ (Arduino framework)
- ESP8266 / NodeMCU
- OneWire and DallasTemperature libraries
- Blynk IoT Cloud (`BlynkSimpleEsp8266`)
- PWM (`analogWrite`)
- Wi-Fi communication

## System Architecture

```mermaid
flowchart TD
    S[DS18B20 temperature sensor<br/>Data: NodeMCU D2] -->|OneWire reading| N[NodeMCU ESP8266]
    N --> P[Temperature and threshold processing]
    P -->|Inverted PWM<br/>D5, 1 kHz, range 0-1023| D[Transistor / MOSFET driver stage]
    D --> F[12 V DC fan]
    N <-->|Wi-Fi, Blynk connection| B[Blynk Cloud]
    B -->|V4 threshold sync / updates| N
    N -->|V0 temperature, V3 fan speed, V4 threshold| B
```

The driver block represents the hardware described alongside the sketch. Its exact topology must be confirmed from the physical circuit; the firmware comments describe an inverted driver response.

## Working Principle

1. The NodeMCU initializes the DS18B20 and connects to Wi-Fi and Blynk using the configured credentials.
2. A Blynk timer runs `sendSensorData()` every 2 seconds. It requests a conversion and reads sensor index 0 in degrees Celsius.
3. If the sensor reports `DEVICE_DISCONNECTED_C`, the function logs an error and returns without publishing new readings or changing the existing PWM output.
4. At or below the current threshold, the calculated fan speed and PWM value are both zero. At 45 °C or above, the calculated fan speed is 100% and the PWM value is 1023.
5. Between those branches, the sketch linearly maps temperature from the current threshold to a hard-coded 30 °C endpoint into a nominal 25–100% speed. The result is then mapped to the 0–1023 PWM range.
6. The firmware inverts that PWM (`1023 - pwmValue`) before writing it to D5, following the active-low/inverting behavior described in the sketch comments.
7. Temperature, calculated fan speed, and threshold are sent to Blynk on V0, V3, and V4, respectively.

**Implementation note:** the ramp's mapping endpoint is 30 °C, while the full-speed branch starts at 45 °C. For temperatures above 30 °C and below 45 °C, Arduino's `map()` can produce values beyond the nominal 100%/1023 range. This is a mismatch in the supplied logic, not a measured fan-speed behavior. Validate and correct the ramp endpoints and constrain the output before relying on that range.

## Circuit Connections

| Signal / component | Firmware connection or information |
|---|---|
| DS18B20 data | NodeMCU D2 (`ONE_WIRE_BUS`) |
| Fan driver control input | NodeMCU D5 (`FAN_PIN`), PWM output |
| Fan power | 12 V supply via the external driver circuit |
| Sensor power and return | Not specified by the sketch; follow the DS18B20 and NodeMCU board requirements |
| Driver gate/base and power wiring | Not specified by the sketch; verify against the actual MOSFET/transistor circuit |

Do not connect a 12 V fan directly to a NodeMCU GPIO. Use the correctly rated driver and power wiring for the actual circuit, and verify how the driver inverts the control signal before applying power. The source comments describe D5 HIGH as fan off and D5 LOW as fan fully on, but the complete circuit is not available here to independently verify that behavior.

## PWM-Based Fan Speed Control

The sketch sets `analogWriteRange(1023)` and `analogWriteFreq(1000)`, so its intended PWM configuration is a 10-bit range at 1 kHz on D5. It calculates a nominal fan-speed percentage, maps that percentage to 0–1023, and writes the inverted value to the output.

The percentage reported to Blynk is the firmware's calculated command, not feedback from a fan tachometer. The project code does not measure actual RPM. The temperature-ramp endpoint mismatch described above should be resolved and tested before treating intermediate values as bounded percentages.

## Blynk Cloud Integration

The ESP8266 connects to Blynk using `BlynkSimpleEsp8266` and the `Blynk.run()` event loop.

| Virtual pin | Direction | Use in the sketch |
|---|---|---|
| V0 | NodeMCU → Blynk | Temperature in °C |
| V3 | NodeMCU → Blynk | Calculated fan speed percentage |
| V4 | Blynk ↔ NodeMCU | Threshold: synchronized on connection, accepted by the NodeMCU, and reported back to the dashboard |

The V4 widget should provide a numeric value compatible with `param.asFloat()`. Set up the Blynk template and dashboard datastreams/widgets to match these virtual pins. The sketch does not implement a separate manual fan on/off command.

## Installation and Setup

1. Install the Arduino IDE and the ESP8266 board support package.
2. Install the **OneWire**, **DallasTemperature**, and **Blynk** libraries using the Arduino IDE Library Manager.
3. Open the project firmware sketch.
4. Configure the Blynk template and V0, V3, and V4 datastreams/widgets.
5. Copy `secrets.h.example` to `secrets.h` and fill in the Blynk device token and Wi-Fi credentials locally. `secrets.h` is excluded by `.gitignore`; do not commit it or put real credentials in the sketch or README.
6. Connect the DS18B20 data signal to D2 and the driver control input to D5. Verify the complete driver circuit and common reference/power arrangement against its component specifications.
7. Select the correct ESP8266 board and serial port, then upload the sketch.
8. Open Serial Monitor at 115200 baud and verify sensor readings and Blynk connectivity.

### Credential safety

The source shared for documentation contained credential-shaped values. If those values were real, revoke or rotate the Blynk device token and change the Wi-Fi password before publishing. Do not commit credentials, even in example screenshots or commit history. Keep any local secrets file excluded by `.gitignore`; review staged files before every commit.

## Arduino IDE Configuration

- Board family: ESP8266 / NodeMCU (select the exact board variant matching the hardware)
- Required libraries: OneWire, DallasTemperature, and Blynk
- Serial Monitor baud rate: 115200
- Firmware PWM configuration: range 1023; frequency 1000 Hz
- Firmware pin assignments: D2 for OneWire data; D5 for the fan-driver control signal

The project files should be checked for the exact Blynk library version and board variant before claiming a reproducible build; those versions are not identified by the supplied sketch.

## How to Run the Project

1. Complete the Arduino IDE and Blynk setup above.
2. Confirm credentials are supplied locally and are not staged for Git.
3. Power the NodeMCU and the fan supply through the verified driver circuit.
4. Confirm the sensor is detected in Serial Monitor.
5. Observe temperature on V0, the reported speed command on V3, and adjust the threshold through V4.
6. Check actual fan behavior safely across the control range. The V3 value is a calculated command, not measured RPM.

## Project Demo

**Demonstration video:** [View the project demo](assets/fan-demo.mp4)

The demo is included in this repository. For a YouTube-hosted alternative, replace the link with a public or unlisted video URL and optionally add its thumbnail.

## Screenshots and Hardware Setup

Add original project images to a folder such as `docs/images/` and embed them below. No screenshots or hardware photographs were supplied.

- Blynk dashboard screenshot: *Add image*
- NodeMCU, sensor, and fan-driver setup: *Add image*
- Wiring/circuit diagram verified against the actual build: *Add image*

## Future Enhancements

- Correct and bound the ramp calculation so its interpolation endpoint matches the selected full-speed temperature.
- Add hysteresis to reduce rapid fan state changes near the threshold.
- Add reconnection and safe-output handling for Wi-Fi, Blynk, and sensor faults.
- Add fan tachometer feedback if actual RPM monitoring is required.
- Document and test the exact driver circuit, component ratings, and power wiring.
- Improve local credential provisioning while keeping secrets out of the committed source and documentation.
- Add firmware tests or a documented bench test procedure for threshold boundaries and sensor-disconnection behavior.

## Author Information

**Author:** *Add your name*
**Portfolio / LinkedIn / GitHub:** *Add profile links*
