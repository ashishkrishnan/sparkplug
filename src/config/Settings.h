#ifndef SETTINGS_H
#define SETTINGS_H

#include <Arduino.h>
#include <stdlib.h>
#include <string.h>
#include "config.h"
#include "../boot/BootStrategy.h"

class ISettingsStore {
public:
    virtual ~ISettingsStore() = default;

    virtual bool read(const char *key, String &value) = 0;

    virtual void write(const char *key, const String &value) = 0;

    virtual void clear() = 0;
};

class Settings {
public:
    // Names are also NVS keys, which are limited to 15 characters.
    static constexpr const char *BOOT_WAIT_MS = "boot_wait_ms";
    static constexpr const char *GRUB_POSITION = "grub_position";
    static constexpr const char *STRATEGY = "strategy";
    static constexpr const char *TARGET_IP = "target_ip";
    static constexpr const char *COOLDOWN_S = "cooldown_s";
    static constexpr const char *HARD_OFF_MS = "hard_off_ms";
    static constexpr const char *OS_COUNT = "os_count";
    static constexpr const char *SETUP_DONE = "setup_done";

    static constexpr const char *KEYS[] = {BOOT_WAIT_MS, GRUB_POSITION, STRATEGY, TARGET_IP, COOLDOWN_S, HARD_OFF_MS,
                                           OS_COUNT, SETUP_DONE};

    Settings() : _values(defaults()) {}

    void begin(ISettingsStore *store) {
        _store = store;
        _values = defaults();
        if (!_store) return;

        for (const char *key : KEYS) {
            String stored;
            String ignoredError;
            if (_store->read(key, stored)) applyTo(_values, key, stored, ignoredError);
        }
    }

    static bool isKnownKey(const char *key) {
        for (const char *known : KEYS) {
            if (strcmp(known, key) == 0) return true;
        }
        return false;
    }

    bool validate(const char *key, const String &value, String &error) const {
        Values scratch = _values;
        return applyTo(scratch, key, value, error);
    }

    bool set(const char *key, const String &value, String &error) {
        if (!applyTo(_values, key, value, error)) return false;
        if (_store) _store->write(key, value);
        return true;
    }

    void reset() {
        _values = defaults();
        if (_store) _store->clear();
    }

    String get(const char *key) const { return valueOf(_values, key); }

    String getDefault(const char *key) const { return valueOf(defaults(), key); }

    unsigned long bootMenuWaitMillis() const { return _values.bootMenuWaitMillis; }
    int grubSecondaryPosition() const { return _values.grubSecondaryPosition; }
    const String &defaultStrategy() const { return _values.defaultStrategy; }
    const String &targetIp() const { return _values.targetIp; }
    unsigned long cooldownSeconds() const { return _values.cooldownSeconds; }
    unsigned long hardPowerOffMillis() const { return _values.hardPowerOffMillis; }
    bool isDualBoot() const { return _values.osCount == 2; }
    bool isSetupDone() const { return _values.setupDone; }

private:
    struct Values {
        unsigned long bootMenuWaitMillis;
        int grubSecondaryPosition;
        String defaultStrategy;
        String targetIp;
        unsigned long cooldownSeconds;
        unsigned long hardPowerOffMillis;
        int osCount;
        bool setupDone;
    };

    Values _values;
    ISettingsStore *_store = nullptr;

    static Values defaults() {
        return Values{
            (unsigned long) TIME_TAKEN_TO_REACH_BOOT_MENU_IN_MILLIS,
            GRUB_SECONDARY_OS_POSITION,
            String(DEFAULT_BOOT_STRATEGY),
            String(TARGET_PC_IP_ADDRESS),
            COOLDOWN_PERIOD_IN_SECONDS,
            HARD_POWER_OFF_PRESS_IN_MILLIS,
            NUMBER_OF_OPERATING_SYSTEMS,
            false
        };
    }

    static String valueOf(const Values &values, const char *key) {
        if (strcmp(key, BOOT_WAIT_MS) == 0) return String(values.bootMenuWaitMillis);
        if (strcmp(key, GRUB_POSITION) == 0) return String(values.grubSecondaryPosition);
        if (strcmp(key, STRATEGY) == 0) return values.defaultStrategy;
        if (strcmp(key, TARGET_IP) == 0) return values.targetIp;
        if (strcmp(key, COOLDOWN_S) == 0) return String(values.cooldownSeconds);
        if (strcmp(key, HARD_OFF_MS) == 0) return String(values.hardPowerOffMillis);
        if (strcmp(key, OS_COUNT) == 0) return String(values.osCount);
        if (strcmp(key, SETUP_DONE) == 0) return String(values.setupDone ? "true" : "false");
        return String();
    }

    static bool applyTo(Values &values, const char *key, const String &value, String &error) {
        long number = 0;

        if (strcmp(key, BOOT_WAIT_MS) == 0) {
            if (!parseNumber(key, value, 1000, 300000, number, error)) return false;
            values.bootMenuWaitMillis = number;
            return true;
        }
        if (strcmp(key, GRUB_POSITION) == 0) {
            if (!parseNumber(key, value, 1, 30, number, error)) return false;
            values.grubSecondaryPosition = (int) number;
            return true;
        }
        if (strcmp(key, STRATEGY) == 0) {
            if (!BootStrategy::isKnown(value.c_str())) {
                error = String(key) + " must be one of the strategies listed by /strategies";
                return false;
            }
            values.defaultStrategy = value;
            return true;
        }
        if (strcmp(key, TARGET_IP) == 0) {
            if (!isIpv4Address(value.c_str())) {
                error = String(key) + " must be an IPv4 address such as 192.168.0.10";
                return false;
            }
            values.targetIp = value;
            return true;
        }
        if (strcmp(key, COOLDOWN_S) == 0) {
            if (!parseNumber(key, value, 0, 3600, number, error)) return false;
            values.cooldownSeconds = number;
            return true;
        }
        if (strcmp(key, HARD_OFF_MS) == 0) {
            if (!parseNumber(key, value, 4000, 15000, number, error)) return false;
            values.hardPowerOffMillis = number;
            return true;
        }
        if (strcmp(key, OS_COUNT) == 0) {
            if (!parseNumber(key, value, 1, 2, number, error)) return false;
            values.osCount = (int) number;
            return true;
        }
        if (strcmp(key, SETUP_DONE) == 0) {
            if (value != "true" && value != "false") {
                error = String(key) + " must be true or false";
                return false;
            }
            values.setupDone = (value == "true");
            return true;
        }

        error = String("Unknown setting: ") + key;
        return false;
    }

    static bool parseNumber(const char *key, const String &value, long minimum, long maximum, long &number,
                            String &error) {
        const char *text = value.c_str();
        bool digitsOnly = value.length() > 0 && value.length() <= 9;
        for (const char *c = text; *c && digitsOnly; c++) {
            if (*c < '0' || *c > '9') digitsOnly = false;
        }

        if (digitsOnly) number = strtol(text, nullptr, 10);
        if (!digitsOnly || number < minimum || number > maximum) {
            error = String(key) + " must be a whole number between " + String(minimum) + " and " + String(maximum);
            return false;
        }
        return true;
    }

    static bool isIpv4Address(const char *text) {
        int parts = 0;
        const char *c = text;

        while (true) {
            int digits = 0;
            int octet = 0;
            while (*c >= '0' && *c <= '9') {
                octet = octet * 10 + (*c - '0');
                digits++;
                c++;
                if (digits > 3) return false;
            }
            if (digits == 0 || octet > 255) return false;
            parts++;

            if (*c == '\0') return parts == 4;
            if (*c != '.' || parts == 4) return false;
            c++;
        }
    }
};

inline Settings settings;

#endif //SETTINGS_H
