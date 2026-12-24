#ifndef SYSTEM_MANAGER_H
#define SYSTEM_MANAGER_H

#include "../power/power.h"
#include "../boot/boot.h"
#include "../safety/ISafety.h"
#include "../logger/EventLogger.h"
#include "../config/Settings.h"

enum class CommandResult {
    SUCCESS,
    BUSY,
    COOLING_DOWN,
    THERMAL_UNSAFE,
    ALREADY_ONLINE,
    ALREADY_OFFLINE
};

inline const char *toString(CommandResult result) {
    switch (result) {
        case CommandResult::SUCCESS: return "success";
        case CommandResult::BUSY: return "busy";
        case CommandResult::COOLING_DOWN: return "cooling down";
        case CommandResult::THERMAL_UNSAFE: return "thermal limit exceeded";
        case CommandResult::ALREADY_ONLINE: return "target already online";
        case CommandResult::ALREADY_OFFLINE: return "target already offline";
    }
    return "unknown";
}

class SystemManager {
private:
    Power *_power = nullptr;
    Boot *_boot = nullptr;
    ISafety *_safety = nullptr;

public:
    void setup(Power *power, Boot *boot, ISafety *safety) {
        _power = power;
        _boot = boot;
        _safety = safety;
    }

    CommandResult triggerWake(String os, String strategy, bool force = false, String source = "Unknown") {
        Log.log("[Manager] Wake Request from " + source);

        if (!_safety->isThermalSafe()) {
            return CommandResult::THERMAL_UNSAFE;
        }

        if (_boot->isBusy()) {
            return CommandResult::BUSY;
        }

        if (!force && _boot->isCoolingDown()) {
            Log.log("[Manager] Wake Rejected. Cooling down in progress (" + String(_boot->getCoolDownRemaining()) + "s)");
            return CommandResult::COOLING_DOWN;
        }

        if (_safety->isTargetOnline()) {
            Log.log("[Manager] Wake Skipped. Target Online");
            return CommandResult::ALREADY_ONLINE;
        }

        Log.log("[Manager] Target PC is offline. Executing Wake for " + os);
        _power->triggerPulse();
        _boot->startSequence(os, strategy);

        return CommandResult::SUCCESS;
    }

    /**
     * @param force skips the cooldown period.
     * @param hard  holds the power button until the board cuts power (for a frozen PC).
     *              Unsaved work on the target is lost. Implies force.
     *
     * Deliberately not blocked by the thermal limit: shutting the PC down is what you want when things run hot.
     */
    CommandResult triggerShutdown(String source = "Unknown", bool force = false, bool hard = false) {
        Log.log("[Manager] Shutdown Request from " + source + (hard ? " (hard power-off)" : ""));

        if (_boot->isBusy()) {
            return CommandResult::BUSY;
        }

        if (hard) {
            // A frozen PC does not answer ping, so only a hardware reading may veto a hard power-off.
            if (_safety->isTargetStateReliable() && !_safety->isTargetOnline()) {
                Log.log("[Manager] Hard power-off Skipped. Target Offline");
                return CommandResult::ALREADY_OFFLINE;
            }

            Log.log("[Manager] Executing hard power-off. Holding power button for " +
                    String(settings.hardPowerOffMillis()) + "ms");
            _power->startLongPress(settings.hardPowerOffMillis());
            _boot->startShutdown(settings.hardPowerOffMillis() + 5000);
            return CommandResult::SUCCESS;
        }

        if (!_safety->isTargetOnline()) {
            Log.log("[Manager] Shutdown Skipped. Target Offline");
            return CommandResult::ALREADY_OFFLINE;
        }

        if (!force && _boot->isCoolingDown()) {
            Log.log("[Manager] Shutdown Rejected. Cooling down in progress (" + String(_boot->getCoolDownRemaining()) + "s)");
            return CommandResult::COOLING_DOWN;
        }

        Log.log("[Manager] Target PC is online. Executing Shutdown");
        _power->triggerPulse();
        _boot->startShutdown();

        return CommandResult::SUCCESS;
    }

    bool isBusy() {
        return _boot && _boot->isBusy();
    }

    long getCoolDownRemaining() {
        return _boot->getCoolDownRemaining();
    }

    void update() {
        if (_power) _power->update();
        if (_boot) _boot->update();
    }
};

extern SystemManager system_manager;

#endif
