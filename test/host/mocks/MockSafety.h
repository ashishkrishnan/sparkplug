#ifndef MOCKSAFETY_H
#define MOCKSAFETY_H
#include "../../../src/safety/ISafety.h"

class MockSafety : public ISafety {
public:
    bool thermalSafe = true;
    bool targetOnline = false;

    bool isThermalSafe() override { return thermalSafe; }

    int targetReads = 0;

    bool isTargetOnline() override {
        targetReads++;
        return targetOnline;
    }

    bool targetStateReliable = false;

    bool isTargetStateReliable() override { return targetStateReliable; }
};

#endif //MOCKSAFETY_H
