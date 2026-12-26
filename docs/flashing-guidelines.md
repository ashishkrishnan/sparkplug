## 📦 Installation & Deployment

Note: A script to flash via CLI is WIP.

### Step 1: Wifi Configuration

Copy `src/config/wifi.h.example` to `src/config/wifi.h` and edit it to match your network (`wifi.h` is gitignored):
```cpp
static const char* LOCAL_WIFI_SSID = "<Your Wifi SSID>";
static const char* SECRET_WIFI_PASSWORD = "<Your Wifi Password>";
```

### Step 2: Configure & review your User & Advanced configurations
Edit `src/config/config.h` to match your network:

##### User Defined
```cpp
// Configure your host name if you would like
static const char* HOSTNAME = "sparkplug";

// Set your locale
static const char* TIME_ZONE     = "IST-5:30"; // POSIX timezone for Asia/Kolkata

// Your target PC Config
static const char* OS_NAME_PRIMARY = "ubuntu";
static const char* OS_NAME_SECONDARY = "windows";
static constexpr int TIME_TAKEN_TO_REACH_BOOT_MENU_IN_MILLIS = 19000;
static constexpr int GRUB_SECONDARY_OS_POSITION = 5;
static const char* TARGET_PC_IP_ADDRESS = "192.168.0.10";
```

To require a token on requests that control the PC or change settings, also add `#define SPARKPLUG_API_TOKEN "a-long-random-string"` to `wifi.h`. See the [API docs](api-docs.md#api-token-optional).

> [!NOTE]
> The boot menu wait, GRUB position, target IP, default strategy, cooldown and hard power-off hold time are defaults.
> After flashing you can change them on the homepage (`http://<sparkplug>/`) or with `POST /config`. See the [API docs](api-docs.md).

> [!IMPORTANT]
> Routers have an option to permanently reserve DHCP local IP to your devices. Use to ensure that the target PC does have a new ip after the lease expiry.

##### Advanced
```cpp
static constexpr uint8_t VIRTUAL_MAC_HEX_PRIMARY = 0xAA; // Used for WoL OS selector for KVM-over-ip interface or general purposes
static constexpr uint8_t VIRTUAL_MAC_HEX_SECONDARY = 0xBB; // Used for WoL OS selector for KVM-over-ip interface or general purposes

static const char* DEFAULT_BOOT_STRATEGY = "standard"; // or aggressive, or hold
static constexpr unsigned long HARD_POWER_OFF_PRESS_IN_MILLIS = 6000; // power button hold time for /shutdown?hard=true

// ESP Configuration
static constexpr uint8_t PIN_RELAY = 4; // GPIO PIN on ESP32 for data
static const float MAX_TEMP_C = 85.0;

// Target PC state detection
static constexpr int PIN_POWER_SENSE = -1; // GPIO that is active while the PC is powered. -1 = use ping instead
static constexpr bool POWER_SENSE_ACTIVE_HIGH = true;
static constexpr int PING_ATTEMPTS = 2; // each failed attempt blocks for ~1 second

// Wifi
static constexpr unsigned long WIFI_CONNECT_TIMEOUT_IN_SECONDS = 30; // boot continues without WiFi after this
static constexpr unsigned long WIFI_RECONNECT_INTERVAL_IN_SECONDS = 30;

// Web server
static constexpr int HTTP_PORT = 80;
static constexpr int WOL_PORT = 9;

// Optional SecureOn password for magic packets (off by default)
static constexpr bool WOL_REQUIRE_SECUREON_PASSWORD = false;
static constexpr uint8_t WOL_SECUREON_PASSWORD[6] = {0x00, 0x00, 0x00, 0x00, 0x00, 0x00};

static const char* NTP_SERVER    = "pool.ntp.org";

static constexpr int REFRESH_INTERVAL_FOR_HEALTH_API_IN_SECONDS = 30;
constexpr unsigned long COOLDOWN_PERIOD_IN_SECONDS = 60;
```
> [!IMPORTANT]
> Defining Virtual Mac address enables the trick where the WoL implemented in Sparkplug listens to all the broadcasted magic packets in your subnet network via UDP on port 9. 
> In-case of a rare situation, where the virtual mac address matches the real device mac on your network, use the config to play around with a new suffix.
> https://github.com/ashishkrishnan/sparkplug/pull/18


> [!IMPORTANT]
> **How Sparkplug knows whether the PC is on.** By default it pings `TARGET_PC_IP_ADDRESS`. A PC that is on but does not answer ping
> (Windows blocks ping by default, the OS is still booting, or the IP changed) looks "offline", and a `/wake` would then press the power button of a running PC.
> Either make sure the target answers ping, or wire a power-sense signal and set `PIN_POWER_SENSE` (see the README wiring section).

### Step 3: Manual Flashing via Arduino IDE

#### 1\. Setup Arduino IDE

1.  **Install ESP32 Board Support:**

*   Go to **File** -> **Preferences**.

*   In "Additional Board Manager URLs", add:https://espressif.github.io/arduino-esp32/package\_esp32\_index.json

*   Go to **Tools** -> **Board** -> **Boards Manager**.

*   Search for **"esp32"** (by Espressif Systems) and install the latest version (3.0.x or higher recommended).

2.  **Install Dependencies:**

*   Go to **Tools** -> **Manage Libraries**.

*   Search for and install: **ESPping** (by dvarrel).


#### 2\. Board Configuration (Critical)

Because you are using the **N8R8** (8MB Flash / 8MB OPI PSRAM) version of the S3, these settings are mandatory to prevent boot loops.

##### ESP32-S3 Arduino IDE Configuration
> [!IMPORTANT]
>These settings are specifically tuned for an **ESP32-S3 N8R8** (8MB Flash, 8MB PSRAM) using the native USB port for Serial and Keyboard features. Please change these settings based on your board.

| Setting Menu | Select This Option | Reason / Notes |
| --- | --- | --- |
| **Board** | ESP32S3 Dev Module | The base definition for S3. |
| **USB CDC On Boot** | **Enabled** | **Crucial.** Allows Serial Monitor to work over the native USB port. |
| **CPU Frequency** | 240MHz (WiFi) | Max speed. |
| **Core Debug Level** | None | Keeps logs clean. |
| **USB DFU On Boot** | Disabled | Standard setting. |
| **Erase All Flash** | Disabled | Keep enabled only if you want to wipe Wi-Fi credentials. |
| **Events Run On** | Core 1 | Standard. |
| **Flash Mode** | QIO 80MHz | Fast flash speed. |
| **Flash Size** | 8MB (64Mb) | Matches your **N8** spec. |
| **JTAG Adapter** | Disabled | Unless you are using a debugger probe. |
| **Arduino Runs On** | Core 1 | Standard. |
| **USB Firmware MSC** | Disabled | Standard. |
| **Partition Scheme** | 8M with SPIFFS | Uses your full 8MB of storage. |
| **PSRAM** | **OPI PSRAM** | **CRITICAL.** Matches your **R8** spec. |
| **Upload Mode** | UART0 / Hardware CDC | Ensures upload works over the cable. |
| **USB Mode** | **Hardware CDC and JTAG** | **CRITICAL.** Enables the Keyboard/HID features. |

---

#### 3\. Edit Configuration

1.  Open the project file (e.g., Sparkplug.ino) in Arduino IDE.

2.  Make sure `src/config/wifi.h` and `src/config/config.h` are updated as per the details above (edit them in any text editor; the Arduino IDE does not show files under `src/` as tabs).


#### 4\. Upload

1. Connect your Sparkplug module to your PC using the port labeled **UART**.

2. Hold the **BOOT** button on the ESP32-S3.

3. Press and release the **RESET** button (while still holding BOOT).

4. Release the **BOOT** button. _This forces the board into "Download Mode"._

5. Click on Compile

6. start uploading


### Alternative: PlatformIO

`platformio.ini` pins the same Arduino-ESP32 core (3.3.7) and the N8R8 board settings:

```bash
pio run -e esp32-s3-devkitc-1
pio run -e esp32-s3-devkitc-1 -t upload
pio device monitor
```

### Updating over WiFi

After the first flash over USB, Sparkplug accepts firmware updates over WiFi as `sparkplug.local`.

**PlatformIO:**
```bash
pio run -e ota -t upload
```

**Arduino IDE:** pick the network port named `sparkplug` under **Tools → Port**, then upload as usual.

When an update starts, Sparkplug releases the power button so the PC is never left with it held down. Settings and logs are kept.

By default anyone on your network can update the firmware. To require a password, add this to `src/config/wifi.h` and flash once over USB:

```cpp
#define SPARKPLUG_OTA_PASSWORD "change-me"
```

Then pass it when uploading:

```bash
pio run -e ota -t upload --upload-flags=--auth=change-me
```

If an update fails and the board no longer answers, flash it over USB again.
