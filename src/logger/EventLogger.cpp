#include "EventLogger.h"

EventLogger Log;

void EventLogger::setup() {
    if (!LittleFS.begin(true)) {
        Serial.println("LittleFS Mount Failed");
        return;
    }

    // Log the boot reason immediately
    esp_reset_reason_t reason = esp_reset_reason();
    String reasonStr;
    switch (reason) {
        case ESP_RST_POWERON: reasonStr = "Power On"; break;
        case ESP_RST_EXT: reasonStr = "External Pin"; break;
        case ESP_RST_SW: reasonStr = "Software Reset"; break;
        case ESP_RST_PANIC: reasonStr = "Exception/Panic"; break;
        case ESP_RST_INT_WDT: reasonStr = "Interrupt WDT"; break;
        case ESP_RST_TASK_WDT: reasonStr = "Task WDT"; break;
        case ESP_RST_WDT: reasonStr = "Other WDT"; break;
        case ESP_RST_DEEPSLEEP: reasonStr = "Deep Sleep Exit"; break;
        case ESP_RST_BROWNOUT: reasonStr = "Brownout"; break;
        case ESP_RST_SDIO: reasonStr = "SDIO"; break;
        default: reasonStr = "Unknown"; break;
    }
    
    // We can't use the timeProvider yet if it depends on NTP, but we can log the event
    String entry = "[BOOT] System Started. Reset Reason: " + reasonStr;
    Serial.println(entry);
    writeToFlash(entry);
}

void EventLogger::log(String msg, String timeStr) {
    String entry = "[" + timeStr + "] " + msg;
    Serial.println(entry);
    writeToFlash(entry);
}

void EventLogger::log(String message) {
    String timeString = timeProvider();
    log(message, timeString);
}

void EventLogger::writeToFlash(String entry) {
    File file = LittleFS.open(logPath, FILE_APPEND);
    if (!file) {
        Serial.println("Failed to open log file for appending");
        return;
    }
    file.println(entry);
    size_t fileSize = file.size();
    file.close();

    if (fileSize > MAX_LOG_SIZE) {
        rotateLogs();
    }
}

void EventLogger::rotateLogs() {
    // 1. Rename current to temp
    if (LittleFS.exists(tempPath)) {
        LittleFS.remove(tempPath);
    }
    LittleFS.rename(logPath, tempPath);

    File tempFile = LittleFS.open(tempPath, FILE_READ);
    File newFile = LittleFS.open(logPath, FILE_WRITE);

    if (!tempFile || !newFile) {
        Serial.println("Error rotating logs");
        if (tempFile) tempFile.close();
        if (newFile) newFile.close();
        return;
    }

    // 2. Skip the oldest ~20% (1KB) to reduce size
    size_t toSkip = 1024;
    while (tempFile.available() && tempFile.position() < toSkip) {
        tempFile.read(); // Discard bytes
    }
    // Read until next newline to avoid partial lines
    if (tempFile.available()) {
        tempFile.readStringUntil('\n');
    }

    // 3. Copy the rest
    while (tempFile.available()) {
        newFile.write(tempFile.read());
    }

    tempFile.close();
    newFile.close();
    LittleFS.remove(tempPath);
}

String EventLogger::getCrashLogs() {
    if (!LittleFS.exists(logPath)) {
        return "No logs found.";
    }

    File file = LittleFS.open(logPath, FILE_READ);
    if (!file) {
        return "Failed to open logs.";
    }

    String content = file.readString();
    file.close();
    return content;
}
