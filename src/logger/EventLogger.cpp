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

void EventLogger::dumpLogs(Print& output) {
    if (!LittleFS.exists(logPath) && !LittleFS.exists(archivePath)) {
        output.println("No logs found.");
        return;
    }

    // 1. Stream the Archive (Oldest logs) first
    if (LittleFS.exists(archivePath)) {
        File archive = LittleFS.open(archivePath, FILE_READ);
        if (archive) {
            while (archive.available()) {
                output.write(archive.read());
            }
            archive.close();
        }
    }

    // 2. Stream the Active Log (Newest logs) second
    if (LittleFS.exists(logPath)) {
        File current = LittleFS.open(logPath, FILE_READ);
        if (current) {
            while (current.available()) {
                output.write(current.read());
            }
            current.close();
        }
    }
}
