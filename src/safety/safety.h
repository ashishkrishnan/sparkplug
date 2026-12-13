#ifndef SAFETY_H
#define SAFETY_H

#include "ISafety.h"
#include "../system/systeminfo.h"
#include "../connectivity/connectivity.h"
#include "../logger/EventLogger.h"
#include "../config/config.h"

class Safety : public ISafety {
private:
    IConnection *_network = nullptr;

public:
    void setup(IConnection *network) {
        _network = network;
    }

    bool isThermalSafe() override {
        float currentTemp = system_info.getInternalTemp();

        if (currentTemp > MAX_TEMP_C) {
            Log.log(
                "[Safety] CRITICAL: Temp " + String(currentTemp, 1) + "C exceeds limit (" + String(MAX_TEMP_C) + "C)");
            return false;
        }
        return true;
    }

    bool isTargetOnline() override {
        return _network && _network->isTargetPCAlive();
    }
};

#endif
