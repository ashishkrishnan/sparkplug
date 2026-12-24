#ifndef NVSSETTINGSSTORE_H
#define NVSSETTINGSSTORE_H

#include <Preferences.h>
#include "Settings.h"

class NvsSettingsStore : public ISettingsStore {
private:
    static constexpr const char *NAMESPACE = "sparkplug";

public:
    bool read(const char *key, String &value) override {
        Preferences preferences;
        if (!preferences.begin(NAMESPACE, true)) return false;

        bool found = preferences.isKey(key);
        if (found) value = preferences.getString(key, "");
        preferences.end();
        return found;
    }

    void write(const char *key, const String &value) override {
        Preferences preferences;
        if (!preferences.begin(NAMESPACE, false)) return;
        preferences.putString(key, value);
        preferences.end();
    }

    void clear() override {
        Preferences preferences;
        if (!preferences.begin(NAMESPACE, false)) return;
        preferences.clear();
        preferences.end();
    }
};

#endif //NVSSETTINGSSTORE_H
