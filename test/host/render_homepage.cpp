#include <Arduino.h>
#include <cstdio>
#include "../../src/webservice/HomePage.h"
#include "../../src/webservice/SetupPage.h"

int main(int argc, char **) {
    if (argc > 1) {
        SetupPage::render([](const char *chunk) { fputs(chunk, stdout); });
        return 0;
    }

    HomePageStatus status;
    status.state = "READY";
    status.uptime = "3d 4h 12m 9s";
    status.temperature = "41.3 C";
    status.wifiSignal = "-58 dBm";
    status.ipAddress = "192.168.0.25";
    status.time = "25-12-2026 09:41:07 PM";

    HomePage::render(status, [](const char *chunk) { fputs(chunk, stdout); });
    return 0;
}
