# Smart Home Automation System

An ESP32-based four-channel home automation prototype integrating Arduino IoT Cloud, local manual switching, timer-based appliance control, current sensing and email notifications.

## Features

- Four active-low relay outputs with independent cloud and manual control.
- Wi-Fi status indication using an LED.
- Automatic switch-off timer for channel 2.
- Current-based possible bulb failure indication on channel 1.
- SMTP email alerts for a suspected bulb failure and timer completion.
- Estimated power telemetry on the Arduino IoT Cloud dashboard.

## Hardware

ESP32 development board, four-channel relay module, four manual switches, analog current sensor (firmware assumes ACS712-style 185 mV/A sensitivity), LED and prototype loads.

| Channel | Relay GPIO | Manual switch GPIO |
|---|---:|---:|
| 1 | 5 | 13* |
| 2 | 18 | 12 |
| 3 | 19 | 14 |
| 4 | 21 | 27* |

Wi-Fi LED: GPIO 2. Current sensor: GPIO 34 (ADC1).

*GPIO 13 and 27 are inferred from a malformed original pin declaration; confirm against physical wiring before use. GPIO 12 is a boot-strapping pin on the classic ESP32; verify the external circuitry does not interfere with boot.

## Architecture

Arduino IoT Cloud dashboard communicates with the ESP32 over Wi-Fi. The ESP32 synchronizes cloud variables and manual inputs, drives the relay channels, samples the current sensor, and sends notifications over SMTP (port 465).

## Setup

1. Install the ESP32 board package, ArduinoIoTCloud, Arduino_ConnectionHandler and a compatible ESP Mail Client library.
2. Create an Arduino IoT Cloud Thing and configure four read/write Boolean properties named `switch1` through `switch4`, a read/write numeric timer property `switch2_timer_min` (minutes, nonnegative), and a read-only floating-point property `powerConsumption`. Use on-change callbacks matching the firmware for the read/write properties.
3. Obtain the generated `thingProperties.h` and any device/Wi-Fi configuration files from Arduino IoT Cloud and place them in the sketch directory as required. These files are not included because the original cloud configuration was not supplied and may contain private credentials.
4. Copy `firmware/HomeAutomation/secrets.example.h` to `secrets.h` in the same directory and fill in your own SMTP credentials. Never commit this file.
5. Open `firmware/HomeAutomation/HomeAutomation.ino`, select your ESP32 board, compile and upload after verifying the pin assignments. Verify operation using isolated low-voltage test loads first.

## Limitations and safety

This repository preserves the supplied prototype logic with corrected pin declarations and private credentials removed. Compilation and physical validation have not been performed here. The current-sensing method uses a single instantaneous ADC sample with a nominal 230 V multiplier, not calibrated RMS current or true AC power. It is not suitable for accurate energy metering or reliable fault protection. The original timer does not cancel on early manual switch-off, and manual inputs lack explicit debouncing. Review these issues before deployment. Use a correctly conditioned, isolated sensor output within ESP32 ADC limits, and do not connect mains to the ESP32. Mains wiring requires suitable isolation, enclosure, protection and qualified supervision.

## Author

Kishore Palanivel — Electronics and Communication Engineering.
