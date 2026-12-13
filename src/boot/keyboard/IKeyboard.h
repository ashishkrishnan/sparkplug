#ifndef IKEYBOARD_H
#define IKEYBOARD_H
#include <Arduino.h>

// Key codes understood by the Arduino HID keyboard API.
// Kept here (not in usbkeyboard.h) so boot logic does not depend on USB hardware headers.
constexpr uint8_t KEY_ENTER = 0xB0;
constexpr uint8_t KEY_ESCAPE = 0xB1;
constexpr uint8_t KEY_BACK = 0xB2;
constexpr uint8_t KEY_RIGHT = 0xD7;
constexpr uint8_t KEY_LEFT  = 0xD8;
constexpr uint8_t KEY_DOWN  = 0xD9;
constexpr uint8_t KEY_UP    = 0xDA;
constexpr uint8_t KEY_HOME  = 0xD2;
constexpr uint8_t KEY_SHIFT = 0x81;
constexpr uint8_t KEY_GUI   = 0x83; // Windows Key

class IKeyboard {
    public:
        virtual ~IKeyboard() = default;

        virtual void pressKey(uint8_t key) = 0;

        virtual void releaseAll() = 0;
};

#endif //IKEYBOARD_H
