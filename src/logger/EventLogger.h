#ifndef EVENT_LOGGER_H
#define EVENT_LOGGER_H

#include <Arduino.h>
#include <functional>
#include <LittleFS.h>
#include "../config/config.h"

class EventLogger {
private:
    std::function<String()> timeProvider = []() { return String("Sparkplug"); };

    // File system settings
    const char* logPath = "/events.log";
    const char* archivePath = "/events.archive";
    const size_t MAX_LOG_SIZE = 51200; // 50KB

    void writeToFlash(String entry);
    void rotateLogs();

public:
    void setup();

    void setTimeProvider(std::function<String()> provider) {
        timeProvider = provider;
    }

    void log(String msg, String timeStr);
    void log(String message);

    void dumpLogs(Print& output);
};

extern EventLogger Log;
#endif
