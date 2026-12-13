#ifndef MOCKSAFETY_H
#define MOCKSAFETY_H
#include "../../../src/safety/ISafety.h"

class MockSafety : public ISafety {
public:
    bool thermalSafe = true;
    bool targetOnline = false;

    bool isThermalSafe() override { return thermalSafe; }

    bool isTargetOnline() override { return targetOnline; }
};

#endif //MOCKSAFETY_H
