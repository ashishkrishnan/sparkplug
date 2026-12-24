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

struct SystemStatus {
    bool targetOnline = false;
    bool targetReliable = false;
    unsigned long targetAgeSeconds = 0;
    const char *sequenceState = "ready";
    const char *action = nullptr;
    long cooldownRemainingSeconds = 0;
    bool lastBootKnown = false;
    String lastBootOs;
    unsigned long lastBootSecondsAgo = 0;
    bool dualBoot = true;
};

class SystemManager {
private:
    Power *_power = nullptr;
    Boot *_boot = nullptr;
    ISafety *_safety = nullptr;

    bool _targetRead = false;
    bool _targetOnline = false;
    unsigned long _targetReadAt = 0;

    const char *_action = nullptr;
    bool _lastBootKnown = false;
    String _lastBootOs;
    unsigned long _lastBootAt = 0;

    bool readTargetOnline() {
        _targetOnline = _safety->isTargetOnline();
        _targetReadAt = millis();
        _targetRead = true;
        return _targetOnline;
    }

    void startWake(String os, String strategy) {
        _power->triggerPulse();
        _boot->startSequence(os, strategy);

        _action = "wake";
        _lastBootKnown = true;
        _lastBootOs = settings.isDualBoot() ? os : String(OS_NAME_PRIMARY);
        _lastBootAt = millis();
    }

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

        if (isBusy()) {
            return CommandResult::BUSY;
        }

        if (!force && _boot->isCoolingDown()) {
            Log.log("[Manager] Wake Rejected. Cooling down in progress (" + String(_boot->getCoolDownRemaining()) + "s)");
            return CommandResult::COOLING_DOWN;
        }

        if (readTargetOnline()) {
            Log.log("[Manager] Wake Skipped. Target Online");
            return CommandResult::ALREADY_ONLINE;
        }

        Log.log("[Manager] Target PC is offline. Executing Wake for " + os);
        startWake(os, strategy);

        return CommandResult::SUCCESS;
    }

    CommandResult triggerShutdown(String source = "Unknown", bool force = false, bool hard = false) {
        Log.log("[Manager] Shutdown Request from " + source + (hard ? " (hard power-off)" : ""));

        if (isBusy()) {
            return CommandResult::BUSY;
        }

        if (hard) {
            if (_safety->isTargetStateReliable() && !readTargetOnline()) {
                Log.log("[Manager] Hard power-off Skipped. Target Offline");
                return CommandResult::ALREADY_OFFLINE;
            }

            Log.log("[Manager] Executing hard power-off. Holding power button for " +
                    String(settings.hardPowerOffMillis()) + "ms");
            _power->startLongPress(settings.hardPowerOffMillis());
            _boot->startShutdown(settings.hardPowerOffMillis() + 5000);
            _action = "shutdown";
            return CommandResult::SUCCESS;
        }

        if (!readTargetOnline()) {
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
        _action = "shutdown";

        return CommandResult::SUCCESS;
    }

    SystemStatus status() {
        bool stale = (millis() - _targetReadAt) >= TARGET_STATE_MAX_AGE_IN_SECONDS * 1000;
        if (!_targetRead || (stale && !isBusy())) readTargetOnline();

        SystemStatus status;
        status.targetOnline = _targetOnline;
        status.targetReliable = _safety->isTargetStateReliable();
        status.targetAgeSeconds = (millis() - _targetReadAt) / 1000;
        status.cooldownRemainingSeconds = getCoolDownRemaining();
        status.sequenceState = isBusy() ? "busy" : (_boot->isCoolingDown() ? "cooling_down" : "ready");
        status.action = (isBusy() || _boot->isCoolingDown()) ? _action : nullptr;
        status.lastBootKnown = _lastBootKnown;
        status.lastBootOs = _lastBootOs;
        status.lastBootSecondsAgo = _lastBootKnown ? (millis() - _lastBootAt) / 1000 : 0;
        status.dualBoot = settings.isDualBoot();
        return status;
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
