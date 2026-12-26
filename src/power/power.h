#ifndef POWER_H
#define POWER_H
#include <Arduino.h>
#include "IRelay.h"

class Power {
    private:
        IRelay* _relay;
        bool _longPressActive = false;
        unsigned long _longPressStart = 0;
        unsigned long _longPressDuration = 0;
    public:
        Power(IRelay* r) : _relay(r) {}

        void setup() {
            _relay->configure();
        }

        void triggerPulse() {
            _relay->setHigh();
            delay(500);
            _relay->setLow();
        }

        /**
         * Holds the power button without blocking the main loop.
         * update() releases it once the duration has passed.
         */
        void startLongPress(unsigned long durationMillis) {
            _relay->setHigh();
            _longPressActive = true;
            _longPressStart = millis();
            _longPressDuration = durationMillis;
        }

        void release() {
            _relay->setLow();
            _longPressActive = false;
        }

        void update() {
            if (!_longPressActive) return;
            if (millis() - _longPressStart < _longPressDuration) return;

            _relay->setLow();
            _longPressActive = false;
        }
};
#endif
