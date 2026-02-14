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
    const char* logPath = "/crash.log";
    const char* tempPath = "/crash.tmp";
    const size_t MAX_LOG_SIZE = 5120; // 5KB

    void writeToFlash(String entry);
    void rotateLogs();

public:
    void setup();

    void setTimeProvider(std::function<String()> provider) {
        timeProvider = provider;
    }

    void log(String msg, String timeStr);
    void log(String message);

    String getCrashLogs();
};

extern EventLogger Log;
#endif
