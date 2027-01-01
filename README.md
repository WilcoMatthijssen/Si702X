# Si702X

[![Build](https://github.com/WilcoMatthijssen/Si702X/actions/workflows/platformio_run.yml/badge.svg)](https://github.com/WilcoMatthijssen/Si702X/actions/workflows/platformio_run.yml)
[![PlatformIO Registry](https://badges.registry.platformio.org/packages/wilcomatthijssen/library/Si702X.svg)](https://registry.platformio.org/libraries/wilcomatthijssen/Si702X)

Arduino library for the Si7020 and Si7021 humidity and temperature sensors.

## Install

Add this to your `platformio.ini`:

```ini
lib_deps = wilcomatthijssen/Si702X@^2.0.0
```

## Usage

```cpp
#include <Arduino.h>
#include <Si702X.hpp>

Si702X sensor;

void setup() {
    Wire.begin(); // the library does not start the I2C bus itself
    Serial.begin(9600);
    Serial.println(sensor.getDeviceID());
}

void loop() {
    if (auto reading = sensor.read()) {
        Serial.print(reading.celsius);
        Serial.print(" C, ");
        Serial.print(Si702X::toFahrenheit(reading.celsius));
        Serial.print(" F, ");
        Serial.print(reading.humidity);
        Serial.println(" %RH");
    } else {
        Serial.println("Sensor not responding");
    }
    delay(500);
}
```

## Functions

| Function | What it does |
| --- | --- |
| `read()` | Measures humidity and temperature together |
| `getRH()`, `getCelsius()`, `getFahrenheit()`, ... | Measures one value, `NAN` on failure |
| `toFahrenheit(c)`, `toKelvin(c)`, ... | Converts a Celsius value without measuring |
| `setResolution(...)` | Trades precision for speed |
| `setHeater(0-15)`, `enableHeater()`, `disableHeater()` | Controls the built-in heater |
| `isConnected()`, `getDeviceID()`, `getVersion()`, `getSerial()` | Sensor information |
| `reset()` | Restores the default settings |

Also supports Kelvin, Newton, Rankine, Delisle, Réaumur and Rømer.
All functions are documented in [`Si702X.hpp`](src/Si702X.hpp).

## Used information
- [Datasheet](https://www.silabs.com/documents/public/data-sheets/Si7021-A20.pdf).