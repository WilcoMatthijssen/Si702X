#ifndef SI7021_HPP
#define SI7021_HPP
#include <Arduino.h>
#include <Wire.h>

/// @file
/// Arduino library for the Si7020 and Si7021 humidity and temperature sensors.

/// A Si7020 or Si7021 sensor on an I2C bus.
class Si702X {
public:

    enum Error : uint8_t {
        Success = 0,
        DataTooLong = 1,
        AddressNack = 2,
        DataNack = 3,
        BusError = 4,
        HeaterLevelTooHigh = 5,
        VoltageTooLow = 6
    };
 
    /// Values are the RES1 (bit 7) and RES0 (bit 0) bits of user register 1.
    enum class Resolution : uint8_t {
        Rh12Temp14 = 0x00, // power-on default
        Rh8Temp12  = 0x01,
        Rh10Temp13 = 0x80,
        Rh11Temp11 = 0x81  // fastest temperature conversion
    };
 
    /// Humidity and temperature taken from one measurement.
    struct Reading {
        float humidity; // %RH
        float celsius;
        explicit operator bool() const { return !isnan(humidity) && !isnan(celsius); }
    };

    /// @param bus I2C bus the sensor is connected to.
    explicit Si702X(TwoWire &bus = Wire) : bus(bus) {}

    /// @return "true" if a device answers at the sensor"s address.
    bool isConnected() const;

    /// @name Measurements
    /// Each call starts a new measurement and waits for it, up to about 23 ms at
    /// the default resolution. The get functions return "NAN" on failure.
    /// @{

    /// Measures humidity and temperature together; faster than two separate calls.
    Reading read() const;

    /// Relative humidity in %, 0-100.
    float getRH() const;

    /// Temperature in degrees Celsius.
    float getCelsius() const;

    /// Temperature in kelvin.
    float getKelvin() const { return toKelvin(getCelsius()); }

    /// Temperature in degrees Fahrenheit.
    float getFahrenheit() const { return toFahrenheit(getCelsius()); }

    /// Temperature in degrees Newton, see toNewton().
    float getNewton() const { return toNewton(getCelsius()); }

    /// Temperature in degrees Rankine, see toRankine().
    float getRankine() const { return toRankine(getCelsius()); }

    /// Temperature in degrees Delisle, see toDelisle().
    float getDelisle() const { return toDelisle(getCelsius()); }

    /// Temperature in degrees Réaumur, see toReaumur().
    float getReaumur() const { return toReaumur(getCelsius()); }

    /// Temperature in degrees Rømer, see toRomer().
    float getRomer() const { return toRomer(getCelsius()); }

    /// @}

    /// @name Conversions
    /// Convert a Celsius value without measuring again.
    /// @{

    /// Converts Celsius to Kelvin.
    ///
    /// An absolute scale of temperature.
    /// The temperature difference of one Kelvin degree is defined as equal to one Celsius degree.
    static constexpr float toKelvin(const float celsius) { return celsius + 273.15f; }

    /// Converts Celsius to Fahrenheit.
    static constexpr float toFahrenheit(const float celsius) { return celsius * 1.8f + 32.0f; }

    /// Converts Celsius to Newton.
    ///
    /// The Newton scale is a temperature scale that sets a fixed zero point equal to the freezing point of water.
    /// The scale uses both arithmetic progression and geometric progression.
    /// The scale defines 18 reference points and the corresponding "degrees of heat" and geometric progressions.
    static constexpr float toNewton(const float celsius) { return celsius * 0.33f; }

    /// Converts Celsius to Rankine.
    ///
    /// An absolute scale of temperature.
    /// The temperature difference of one Rankine degree is defined as equal to one Fahrenheit degree.
    /// Fahrenheit Equivalent for Kelvin to Celsius.
    static constexpr float toRankine(const float celsius) { return (celsius + 273.15f) * 1.8f; }

    /// Converts Celsius to Delisle.
    ///
    /// The Delisle scale is a scale to measure temperature. It was introduced by French astronomer Joseph-Nicolas Delisle in 1732.
    /// 0 Delisle is equal to the boiling point of water under normal pressure.
    /// Josias Weitbrecht recalibrated the thermometer in 1738, so that the melting point of ice was taken into account.
    /// Ice melts at 150°De. The Delisle scale counts downwards, from the boiling point to the melting point.
    /// It was widely used in Russia in the 19th century.
    static constexpr float toDelisle(const float celsius) { return (100.0f - celsius) * 1.5f; }

    /// Converts Celsius to Réaumur.
    ///
    /// The Réaumur scale is a temperature scale for which the freezing and boiling points of water are defined as 0 and 80 degrees.
    /// The scale is named for René Antoine Ferchault de Réaumur, who first proposed a similar scale in 1730.
    static constexpr float toReaumur(const float celsius) { return celsius * 0.8f; }

    /// Converts Celsius to Rømer.
    ///
    /// In this scale, the zero was initially set using freezing brine.
    /// The boiling point of water was defined as 60 degrees.
    /// The lower fixed point is the freezing point of water at precisely 7.5 degrees.
    /// The inventor of the Fahrenheit scale Daniel Gabriel Fahrenheit learned of Rømer"s work increasing
    /// the number of divisions by a factor of four and establishing what is now known as the Fahrenheit scale.
    static constexpr float toRomer(const float celsius) { return celsius * 0.525f + 7.5f; }

    /// @}

    /// @name Configuration
    /// @{

    /// Restores the default settings. Wait 15 ms before using the sensor again.
    Error reset();

    /// Turns the heater on at the level from setHeater(). This raises the readings.
    Error enableHeater();

    /// Turns the heater off. The heater level is kept.
    Error disableHeater();

    /// Sets the heater power, but does not turn it on; see enableHeater().
    /// @param level 0 (about 3 mA) to 15 (about 94 mA), at 3.3 V.
    Error setHeater(uint8_t level = 0);

    /// Sets the measurement resolution.
    Error setResolution(Resolution resolution = Resolution::Rh12Temp14);

    /// @}

    /// @name Information
    /// @{

    /// @return First half of the 64-bit serial number, or 0 on failure.
    uint32_t getSerial() const;

    /// @return Sensor name, such as "Si7021", or "Not connected".
    String getDeviceID() const;

    /// @return Firmware version, such as "Firmware version 2.0", or "Not connected".
    String getVersion() const;

    /// @}

private:
    enum class Command : uint16_t {
        MeasureHumidity      = 0xF5, // no hold master
        MeasureTemperature   = 0xF3, // no hold master
        PreviousTemperature  = 0xE0, // temperature belonging to the last RH measurement
        Reset                = 0xFE,
        WriteUser            = 0xE6,
        ReadUser             = 0xE7,
        WriteHeater          = 0x51,
        ReadHeater           = 0x11,
        ReadSerialA          = 0xFA0F,
        ReadSerialB          = 0xFCC9,
        ReadFirmware         = 0x84B8
    };

    static constexpr uint8_t address = 0x40;
    TwoWire &bus;

    /// Begins a transmission and writes the command, but does not end it, so data can follow.
    void start(Command command) const;

    /// Sends a command without data.
    /// @param stop "false" keeps the bus claimed, for when the answer is read right after.
    Error send(Command command, bool stop = true) const;

    /// Reads exactly "size" bytes. Also fails while the sensor is still measuring.
    bool receive(uint8_t *data, uint8_t size) const;

    /// Sends a command and reads its answer. Not for measurements, which need time; see measure().
    bool query(Command command, uint8_t *data, uint8_t size) const;

    /// Starts a measurement, waits for it and verifies the checksum.
    bool measure(Command command, uint16_t &raw) const;

    /// Changes only the register bits in "mask". "value" must not have bits outside "mask".
    Error update(Command readCommand, Command writeCommand, uint8_t mask, uint8_t value);
};

#endif //SI7021_HPP