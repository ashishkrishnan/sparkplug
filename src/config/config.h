#ifndef CONFIG_H
#define CONFIG_H
#include <Arduino.h>
#include "wifi.h"

// --------- User settings --------

// Configure your host name
static const char* HOSTNAME = "sparkplug";

// Set your locale
static const char* TIME_ZONE     = "IST-5:30"; // Asia/Kolkata TODO write/find a library to convert standard timezones into this format.

// Set your Wifi
static const char* WIFI_SSID = LOCAL_WIFI_SSID;
static const char* WIFI_PASS = SECRET_WIFI_PASSWORD;

// Your target PC Config
static constexpr int NUMBER_OF_OPERATING_SYSTEMS = 2; // (*) 1 = power control only, no boot menu keystrokes
// (*) = default only; changeable at runtime on the homepage or with POST /config.
static const char* OS_NAME_PRIMARY = "ubuntu";
static const char* OS_NAME_SECONDARY = "windows";
static constexpr int TIME_TAKEN_TO_REACH_BOOT_MENU_IN_MILLIS = 19000; // (*)
static constexpr int GRUB_SECONDARY_OS_POSITION = 5; // (*)
static const char* TARGET_PC_IP_ADDRESS = "192.168.0.10"; // (*)

// ---- Advanced Configuration ----
static constexpr uint8_t VIRTUAL_MAC_HEX_PRIMARY = 0xAA;
static constexpr uint8_t VIRTUAL_MAC_HEX_SECONDARY = 0xBB;

static constexpr int REFRESH_INTERVAL_FOR_HEALTH_API_IN_SECONDS = 30;
constexpr unsigned long COOLDOWN_PERIOD_IN_SECONDS = 60; // (*)
// One of the strategies in src/boot/BootStrategy.h ("standard", "aggressive", "hold").
// http://<sparkplug>/strategies lists them with descriptions.
static const char* DEFAULT_BOOT_STRATEGY = "standard"; // (*)

// How long the power button is held for a hard power-off (/shutdown?hard=true).
// ATX boards cut power after roughly 4 seconds.
static constexpr unsigned long HARD_POWER_OFF_PRESS_IN_MILLIS = 6000; // (*)

// Restart (/restart): shut down, wait until the target is off, then wake.
static constexpr unsigned long RESTART_POWER_OFF_TIMEOUT_IN_SECONDS = 120;
static constexpr unsigned long RESTART_CHECK_INTERVAL_IN_SECONDS = 5;
// With ping the network stops before the power does, so wait longer before pressing the button again.
static constexpr unsigned long RESTART_OFF_SETTLE_IN_SECONDS = 15;
static constexpr unsigned long RESTART_OFF_SETTLE_WITH_POWER_SENSE_IN_SECONDS = 3;

// ESP Configuration
static constexpr uint8_t PIN_RELAY = 4;
static const float MAX_TEMP_C = 85.0;

// Target PC state detection
// Optional GPIO that is at its active level while the target PC is powered
// (e.g. motherboard PWR_LED+ or USB 5V, level-shifted to 3.3V - never feed 5V into a GPIO).
// -1 disables it and falls back to pinging TARGET_PC_IP_ADDRESS.
static constexpr int PIN_POWER_SENSE = -1;
static constexpr bool POWER_SENSE_ACTIVE_HIGH = true;
static constexpr int POWER_SENSE_SAMPLES = 5;
static constexpr int POWER_SENSE_SAMPLE_INTERVAL_IN_MILLIS = 10;
// /status reuses a target reading for this long, so frequent polling does not ping every time.
static constexpr unsigned long TARGET_STATE_MAX_AGE_IN_SECONDS = 10;
// Each failed ping attempt blocks for ~1 second; the first reply ends the check.
static constexpr int PING_ATTEMPTS = 2;

// Wifi
// Boot continues without WiFi after this long; reconnection keeps being retried in the background.
static constexpr unsigned long WIFI_CONNECT_TIMEOUT_IN_SECONDS = 30;
static constexpr unsigned long WIFI_RECONNECT_INTERVAL_IN_SECONDS = 30;

// Web server
// Optional shared token for /wake, /shutdown, /restart, POST /config and /debug/type.
// Define SPARKPLUG_API_TOKEN in wifi.h (gitignored) to turn it on; empty means off.
#ifdef SPARKPLUG_API_TOKEN
static const char* API_TOKEN = SPARKPLUG_API_TOKEN;
#else
static const char* API_TOKEN = "";
#endif
static constexpr int HTTP_PORT = 80;

// Firmware updates over WiFi. Define SPARKPLUG_OTA_PASSWORD in wifi.h to require a password.
#ifdef SPARKPLUG_OTA_PASSWORD
static const char* OTA_PASSWORD = SPARKPLUG_OTA_PASSWORD;
#else
static const char* OTA_PASSWORD = "";
#endif

// Wake-on-Lan
static constexpr int WOL_PORT = 9;
// Optional: only accept magic packets that carry this 6-byte SecureOn password
// (most WoL apps have a "SecureOn" / "password" field). Off by default.
static constexpr bool WOL_REQUIRE_SECUREON_PASSWORD = false;
static constexpr uint8_t WOL_SECUREON_PASSWORD[6] = {0x00, 0x00, 0x00, 0x00, 0x00, 0x00};

// Time
static const char* NTP_SERVER    = "pool.ntp.org";

#endif
