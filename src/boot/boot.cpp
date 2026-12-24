#include "boot.h"
#include "BootStrategy.h"
#include "../config/config.h"
#include "../config/Settings.h"
#include "../logger/EventLogger.h"

Boot::Boot(IKeyboard *kb) : _kb(kb) {
    _state = IDLE;
}

bool Boot::isBusy() {
    return (_state != IDLE && _state != COOLING_DOWN);
}

bool Boot::isCoolingDown() {
    return (_state == COOLING_DOWN);
}

long Boot::getCoolDownRemaining() {
    if (!isCoolingDown()) return 0;

    unsigned long timeInState = millis() - _stateStartTime;
    unsigned long elapsedSeconds = timeInState / 1000;

    if (elapsedSeconds >= settings.cooldownSeconds()) return 0;

    return settings.cooldownSeconds() - elapsedSeconds;
}

void Boot::startSequence(String os, String strategy) {
    if (_state != IDLE && _state != COOLING_DOWN) return;

    _targetOs = os;
    _strategy = strategy;

    if (!settings.isDualBoot()) {
        _state = COOLING_DOWN;
        _stateStartTime = millis();
        Log.log("[Boot] Single OS: no boot menu navigation. Cooling down.");
        return;
    }

    _state = BOOTING_UP;
    _stateStartTime = millis();
    _lastHeartbeat = millis();

    Log.log("[Boot] Started Async Wait (" + String(settings.bootMenuWaitMillis()) + "ms)");
}

void Boot::startShutdown(unsigned long lockMillis) {
    _state = SHUTTING_DOWN;
    _shutdownLockMillis = lockMillis;
    _stateStartTime = millis();
    Log.log("[Shutdown] System Locked for Shutdown...");
}

void Boot::update() {
    unsigned long now = millis();
    unsigned long timeInState = now - _stateStartTime;

    switch (_state) {
        case IDLE:
            break;

        case BOOTING_UP:
            if (timeInState >= settings.bootMenuWaitMillis()) {
                _state = NAVIGATING;
                performNavigation();

                _state = COOLING_DOWN;
                _stateStartTime = millis();
                Log.log("[Boot] Sequence Done. Cooling down.");
                return;
            }

            if (_strategy == BootStrategy::AGGRESSIVE) {
                tapWhileWaiting(KEY_SHIFT);
            } else if (_strategy == BootStrategy::HOLD) {
                // Any key stops the boot menu countdown; Home is harmless to repeat.
                tapWhileWaiting(KEY_HOME);
            }
            break;

        case COOLING_DOWN:
            if (timeInState >= (settings.cooldownSeconds() * 1000)) {
                _state = IDLE;
                Log.log("[Boot] System Ready (Idle)");
            }
            break;

        case SHUTTING_DOWN:
            // Intentional delay (5 seconds by default) before cool down period starts
            if (timeInState > _shutdownLockMillis) {
                _state = COOLING_DOWN;
                _stateStartTime = millis();
                Log.log("[Shutdown] Shutdown lock released. Entering Cooldown period");
            }
            break;

        case NAVIGATING:
            break;
    }
}

void Boot::tapWhileWaiting(uint8_t key) {
    unsigned long now = millis();
    if (now - _lastHeartbeat <= 2000) return;

    _kb->pressKey(key);
    delay(50); // Keep a delay between key presses.
    _kb->releaseAll();
    _lastHeartbeat = now;
}

void Boot::performNavigation() {
    Log.log("[Boot] Navigating Menu...");

    if (_strategy == BootStrategy::HOLD) {
        // Start from the top entry, whatever the menu had highlighted.
        _kb->pressKey(KEY_HOME);
        delay(150); _kb->releaseAll(); delay(350);
    }

    if (_targetOs == OS_NAME_SECONDARY) {
        for (int i = 0; i < settings.grubSecondaryPosition() - 1; i++) {
            _kb->pressKey(KEY_DOWN);
            delay(150); _kb->releaseAll(); delay(350);
        }
        delay(500);
        _kb->pressKey(KEY_ENTER);
        delay(150); _kb->releaseAll();
    } else {
        _kb->pressKey(KEY_ENTER);
        delay(100); _kb->releaseAll();
    }
    Log.log("[Boot] Success. Selected " + _targetOs);
}
