#include "EventLogger.h"
#include "../system/systeminfo.h"

EventLogger Log;

void EventLogger::setup() {
    if (!LittleFS.begin(true)) {
        Serial.println("LittleFS Mount Failed");
        return;
    }

    // Log the boot reason immediately
    // We can't use the timeProvider yet if it depends on NTP, but we can log the event
    String entry = "[BOOT] System Started. Reset Reason: " + system_info.getResetReason();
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
    // 1. Remove old archive if it exists
    if (LittleFS.exists(archivePath)) {
        LittleFS.remove(archivePath);
    }
    
    // 2. Rename current active log to archive
    // This instantly "archives" the current ~50KB of logs
    LittleFS.rename(logPath, archivePath);
    
    // 3. The next writeToFlash call will automatically create a new fresh logPath file
}

void EventLogger::streamFile(const char* path, Print& output) {
    File file = LittleFS.open(path, FILE_READ);
    if (!file) return;

    // Chunked on purpose: writing byte-by-byte costs one socket send per byte
    // and stalls the main loop for the whole ~100KB of history.
    uint8_t buffer[1024];
    while (file.available()) {
        size_t bytesRead = file.read(buffer, sizeof(buffer));
        if (bytesRead == 0) break;
        output.write(buffer, bytesRead);
    }
    file.close();
}

void EventLogger::dumpLogs(Print& output) {
    bool hasArchive = LittleFS.exists(archivePath);
    bool hasCurrent = LittleFS.exists(logPath);

    if (!hasArchive && !hasCurrent) {
        output.println("No logs found.");
        return;
    }

    // Archive holds the oldest entries, so it goes first.
    if (hasArchive) streamFile(archivePath, output);
    if (hasCurrent) streamFile(logPath, output);
}
