#include "Si702X.hpp"

namespace {
    constexpr uint8_t resolutionMask = 0x81;
    constexpr uint8_t lowVoltageBit = 0x40;
    constexpr uint8_t heaterBit = 0x04;
    constexpr uint8_t heaterMask = 0x0F;

    constexpr uint16_t toWord(const uint8_t high, const uint8_t low) {
        return static_cast<uint16_t>((static_cast<uint16_t>(high) << 8) | low);
    }

    constexpr float toCelsius(const uint16_t raw) {
        return raw * (175.72f / 65536.0f) - 46.85f;
    }

    float toHumidity(const uint16_t raw) {
        // Slightly outside 0-100 is normal sensor tolerance.
        return constrain(raw * (125.0f / 65536.0f) - 6.0f, 0.0f, 100.0f);
    }

    // Checksum from the datasheet: x^8 + x^5 + x^4 + 1 (0x31), starting at 0.
    uint8_t crc8(const uint8_t *data, const uint8_t size) {
        uint8_t crc = 0;
        for (uint8_t i = 0; i < size; ++i) {
            crc ^= data[i];
            for (uint8_t bit = 0; bit < 8; ++bit) {
                const bool topBitSet = crc & 0x80;
                crc <<= 1;
                if (topBitSet) {
                    crc ^= 0x31;
                }
            }
        }
        return crc;
    }

} // namespace

void Si702X::start(const Command command) const {
    const uint16_t code = static_cast<uint16_t>(command);
    bus.beginTransmission(address);
    // Some commands are two bytes long.
    if (code > 0xFF) {
        bus.write(static_cast<uint8_t>(code >> 8));
    }
    bus.write(static_cast<uint8_t>(code));
}

Si702X::Error Si702X::send(const Command command, const bool stop) const {
    start(command);
    return static_cast<Error>(bus.endTransmission(stop));
}

bool Si702X::receive(uint8_t *data, const uint8_t size) const {
    if (bus.requestFrom(address, size) != size) {
        return false;
    }
    for (uint8_t i = 0; i < size; ++i) {
        data[i] = bus.read();
    }
    return true;
}

bool Si702X::query(const Command command, uint8_t *data, const uint8_t size) const {
    return send(command, false) == Success && receive(data, size);
}

bool Si702X::measure(const Command command, uint16_t &raw) const {
    uint8_t data[3];
    if (!query(command, data, 3)) {
        return false;
    }
    raw = toWord(data[0], data[1]);
    return crc8(data, 2) == data[2];
}

Si702X::Error Si702X::update(const Command readCommand, const Command writeCommand, const uint8_t mask, const uint8_t value) {
    const Error error = send(readCommand, false);
    if (error) {
        return error;
    }

    uint8_t current;
    if (!receive(&current, 1)) {
        return BusError;
    }

    // Leave the reserved bits as they were, as the datasheet asks.
    start(writeCommand);
    bus.write(static_cast<uint8_t>((current & ~mask) | value));
    return static_cast<Error>(bus.endTransmission());
}

bool Si702X::isConnected() const {
    bus.beginTransmission(address);
    return bus.endTransmission() == 0;
}

Si702X::Reading Si702X::read() const {
    uint16_t humidity;
    uint8_t temperature[2];
    if (!measure(Command::MeasureHumidity, humidity) ||
        !query(Command::PreviousTemperature, temperature, 2)) {
        return {NAN, NAN};
    }
    return {toHumidity(humidity), toCelsius(toWord(temperature[0], temperature[1]))};
}

float Si702X::getRH() const {
    uint16_t raw;
    if (!measure(Command::MeasureHumidity, raw)) {
        return NAN;
    }
    return toHumidity(raw);
}

float Si702X::getCelsius() const {
    uint16_t raw;
    if (!measure(Command::MeasureTemperature, raw)) {
        return NAN;
    }
    return toCelsius(raw);
}

Si702X::Error Si702X::reset() {
    return send(Command::Reset);
}

Si702X::Error Si702X::enableHeater() {
    const Error error = send(Command::ReadUser, false);
    if (error) {
        return error;
    }

    uint8_t user;
    if (!receive(&user, 1)) {
        return BusError;
    }
    if (user & lowVoltageBit) {
        return VoltageTooLow;
    }
    return update(Command::ReadUser, Command::WriteUser, heaterBit, heaterBit);
}

Si702X::Error Si702X::disableHeater() {
    return update(Command::ReadUser, Command::WriteUser, heaterBit, 0);
}

Si702X::Error Si702X::setHeater(const uint8_t level) {
    if (level > heaterMask) {
        return HeaterLevelTooHigh;
    }
    return update(Command::ReadHeater, Command::WriteHeater, heaterMask, level);
}

Si702X::Error Si702X::setResolution(const Resolution resolution) {
    return update(Command::ReadUser, Command::WriteUser, resolutionMask, static_cast<uint8_t>(resolution));
}

uint32_t Si702X::getSerial() const {
    // Every second byte is a checksum. We skip those.
    uint8_t data[8];
    if (!query(Command::ReadSerialA, data, 8)) {
        return 0;
    }
    return (static_cast<uint32_t>(toWord(data[0], data[2])) << 16) | toWord(data[4], data[6]);
}

String Si702X::getDeviceID() const {
    uint8_t id;
    if (!query(Command::ReadSerialB, &id, 1)) {
        return "Not connected";
    }
    switch (id) {
    case 0x00:
    case 0xFF:
        return "Engineering sample";
    case 0x0D:
        return "Si7013";
    case 0x14:
        return "Si7020";
    case 0x15:
        return "Si7021";
    default:
        return "Unknown";
    }
}

String Si702X::getVersion() const {
    uint8_t version;
    if (!query(Command::ReadFirmware, &version, 1)) {
        return "Not connected";
    }
    switch (version) {
    case 0x20:
        return "Firmware version 2.0";
    case 0xFF:
        return "Firmware version 1.0";
    default:
        return "Firmware version unknown";
    }
}