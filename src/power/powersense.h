#ifndef POWERSENSE_H
#define POWERSENSE_H
#include <Arduino.h>
#include "IPowerSense.h"
#include "../config/config.h"

/**
 * Reads PIN_POWER_SENSE. Disabled (isAvailable() == false) while the pin is -1.
 *
 * The pin is pulled to its inactive level, so a disconnected wire reads as "off".
 */
class GpioPowerSense : public IPowerSense {
public:
    void configure() override {
        if (!isAvailable()) return;
        pinMode(PIN_POWER_SENSE, POWER_SENSE_ACTIVE_HIGH ? INPUT_PULLDOWN : INPUT_PULLUP);
    }

    bool isAvailable() override {
        return PIN_POWER_SENSE >= 0;
    }

    bool isPoweredOn() override {
        if (!isAvailable()) return false;
        int activeLevel = POWER_SENSE_ACTIVE_HIGH ? HIGH : LOW;

        // Short debounce: any active reading counts as "powered".
        // Sleep (S3) is not distinguished: a blinking power LED reads as on or off
        // depending on the moment it is sampled.
        for (int i = 0; i < POWER_SENSE_SAMPLES; i++) {
            if (digitalRead(PIN_POWER_SENSE) == activeLevel) return true;
            delay(POWER_SENSE_SAMPLE_INTERVAL_IN_MILLIS);
        }
        return false;
    }
};

#endif //POWERSENSE_H
