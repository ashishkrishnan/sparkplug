#ifndef SYSTEM_INFO_H
#define SYSTEM_INFO_H

#include <Arduino.h>

class SystemInfo {
public:
    String getUptime() {
        long totalSec = millis() / 1000;
        int days = totalSec / 86400;
        int hours = (totalSec % 86400) / 3600;
        int mins = (totalSec % 3600) / 60;
        int secs = totalSec % 60;

        String uptime = "";
        if(days > 0) uptime += String(days) + "d ";
        uptime += String(hours) + "h " + String(mins) + "m " + String(secs) + "s";
        return uptime;
    }

    long getUptimeSeconds() {
        return millis() / 1000;
    }

    uint32_t getFreeHeap() {
        return ESP.getFreeHeap();
    }
    uint32_t getTotalHeap() {
        return ESP.getHeapSize();
    }

    float getInternalTemp() {
        return temperatureRead();
    }

    String getChipModel() {
        return String(ESP.getChipModel()) + " Rev " + String(ESP.getChipRevision());
    }

    String getResetReason() {
        esp_reset_reason_t reason = esp_reset_reason();
        switch (reason) {
            case ESP_RST_POWERON: return "Power On";
            case ESP_RST_EXT: return "External Pin";
            case ESP_RST_SW: return "Software Reset";
            case ESP_RST_PANIC: return "Exception/Panic";
            case ESP_RST_INT_WDT: return "Interrupt WDT";
            case ESP_RST_TASK_WDT: return "Task WDT";
            case ESP_RST_WDT: return "Other WDT";
            case ESP_RST_DEEPSLEEP: return "Deep Sleep Exit";
            case ESP_RST_BROWNOUT: return "Brownout";
            case ESP_RST_SDIO: return "SDIO";
            default: return "Unknown";
        }
    }
};

extern SystemInfo system_info;

#endif
