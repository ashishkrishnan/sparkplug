#ifndef MOCKSETTINGSSTORE_H
#define MOCKSETTINGSSTORE_H
#include <map>
#include <string>
#include "../../../src/config/Settings.h"

class MockSettingsStore : public ISettingsStore {
public:
    std::map<std::string, std::string> stored;

    bool read(const char *key, String &value) override {
        auto found = stored.find(key);
        if (found == stored.end()) return false;
        value = String(found->second.c_str());
        return true;
    }

    void write(const char *key, const String &value) override { stored[key] = value.c_str(); }

    void clear() override { stored.clear(); }
};

#endif //MOCKSETTINGSSTORE_H
