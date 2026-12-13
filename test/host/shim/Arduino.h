#ifndef HOST_ARDUINO_SHIM_H
#define HOST_ARDUINO_SHIM_H

// Minimal stand-in for <Arduino.h> so the hardware-independent logic
// (Boot, SystemManager, Power, WolPacket) compiles and runs on a laptop.
// Time is fake: delay() returns immediately and just moves the clock forward.

#include <cstdint>
#include <cstddef>
#include <cstdio>
#include <string>

#define HEX 16
#define DEC 10

typedef uint8_t byte;

class String {
private:
    std::string _value;

public:
    String() = default;
    String(const char *text) : _value(text ? text : "") {}
    String(const std::string &text) : _value(text) {}
    String(int number) : _value(std::to_string(number)) {}
    String(long number) : _value(std::to_string(number)) {}
    String(unsigned long number) : _value(std::to_string(number)) {}

    String(uint8_t number, int base) {
        char buffer[8];
        snprintf(buffer, sizeof(buffer), base == HEX ? "%x" : "%u", number);
        _value = buffer;
    }

    const char *c_str() const { return _value.c_str(); }
    unsigned int length() const { return _value.length(); }

    int indexOf(const String &needle) const {
        size_t position = _value.find(needle._value);
        return position == std::string::npos ? -1 : (int) position;
    }

    String &operator+=(const String &other) {
        _value += other._value;
        return *this;
    }

    friend String operator+(const String &left, const String &right) {
        return String(left._value + right._value);
    }

    friend String operator+(const String &left, const char *right) {
        return String(left._value + right);
    }

    friend String operator+(const char *left, const String &right) {
        return String(left + right._value);
    }

    friend bool operator==(const String &left, const String &right) {
        return left._value == right._value;
    }

    friend bool operator==(const String &left, const char *right) {
        return left._value == right;
    }

    friend bool operator!=(const String &left, const char *right) {
        return left._value != right;
    }
};

namespace FakeClock {
    inline unsigned long nowMillis = 0;

    inline void reset() { nowMillis = 0; }
    inline void advance(unsigned long millis) { nowMillis += millis; }
}

inline unsigned long millis() { return FakeClock::nowMillis; }
inline void delay(unsigned long ms) { FakeClock::advance(ms); }

#endif //HOST_ARDUINO_SHIM_H
