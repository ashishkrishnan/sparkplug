#ifndef STATUS_JSON_H
#define STATUS_JSON_H

#include <Arduino.h>
#include "systemmanager.h"

class StatusJson {
public:
    static String render(const SystemStatus &status) {
        String json = "{\"target\": {";
        json += "\"power\": \"" + String(status.targetOnline ? "on" : "off") + "\", ";
        json += "\"source\": \"" + String(status.targetReliable ? "gpio" : "ping") + "\", ";
        json += "\"reliable\": " + String(status.targetReliable ? "true" : "false") + ", ";
        json += "\"age_s\": " + String(status.targetAgeSeconds);

        json += "}, \"sequence\": {";
        json += "\"state\": \"" + String(status.sequenceState) + "\", ";
        json += "\"action\": " + quotedOrNull(status.action != nullptr, status.action) + ", ";
        json += "\"cooldown_remaining_s\": " + String(status.cooldownRemainingSeconds);

        json += "}, \"last_boot\": {";
        json += "\"os\": " + quotedOrNull(status.lastBootKnown, status.lastBootOs.c_str()) + ", ";
        json += "\"seconds_ago\": " + (status.lastBootKnown ? String(status.lastBootSecondsAgo) : String("null"));

        json += "}, \"restart\": {";
        json += "\"state\": \"" + String(status.restartState) + "\", ";
        json += "\"reason\": " + quotedOrNull(status.restartReason.length() > 0, status.restartReason.c_str());

        json += "}, \"os_count\": " + String(status.dualBoot ? 2 : 1) + ", ";
        json += "\"dual_boot\": " + String(status.dualBoot ? "true" : "false");
        json += "}";
        return json;
    }

private:
    static String quotedOrNull(bool present, const char *text) {
        return present ? "\"" + String(text) + "\"" : String("null");
    }
};

#endif //STATUS_JSON_H
