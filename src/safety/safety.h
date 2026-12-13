#ifndef SAFETY_H
#define SAFETY_H

#include "ISafety.h"
#include "../system/systeminfo.h"
#include "../connectivity/connectivity.h"
#include "../power/IPowerSense.h"
#include "../logger/EventLogger.h"
#include "../config/config.h"

class Safety : public ISafety {
private:
    IConnection *_network = nullptr;
    IPowerSense *_powerSense = nullptr;

public:
    void setup(IConnection *network, IPowerSense *powerSense) {
        _network = network;
        _powerSense = powerSense;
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

    /**
     * Prefers the hardware power-sense pin when one is wired (PIN_POWER_SENSE),
     * because ping reports a running PC as offline whenever ICMP is blocked,
     * the OS is still booting, or the IP has changed.
     */
    bool isTargetOnline() override {
        if (_powerSense && _powerSense->isAvailable()) {
            return _powerSense->isPoweredOn();
        }
        return _network && _network->isTargetPCAlive();
    }

    bool isTargetStateReliable() override {
        return _powerSense && _powerSense->isAvailable();
    }
};

#endif
