<div align="center">

  <img src="sparkplug.png" alt="Sparkplug Logo" width="120" />

  <h1>Sparkplug</h1>

  <p>
    <strong>An internal PC controller built on the ESP32-S3 for your homelab.</strong>
  </p>

  <img src="docs/how-it-works.gif" alt="A wake request reaches the ESP32-S3, which presses the power button through a relay and picks the OS as a USB keyboard" width="720" />

  <p>
    <a href="#why">Why?</a> •
    <a href="#quick-start">Quick start</a> •
    <a href="#capabilities">Capabilities</a> •
    <a href="#wol">Universal WoL</a> •
    <a href="#api">API</a> •
    <a href="#hardware">Hardware</a> •
    <a href="#wiring">Wiring</a> •
    <a href="#installation">Installation</a> •
    <a href="#troubleshooting">Troubleshooting</a>
  </p>

[![CI](https://github.com/ashishkrishnan/sparkplug/actions/workflows/ci.yml/badge.svg)](https://github.com/ashishkrishnan/sparkplug/actions/workflows/ci.yml)
[![License](https://img.shields.io/badge/license-Apache%202.0-blue.svg)](LICENSE)
[![Ask DeepWiki](https://deepwiki.com/badge.svg)](https://deepwiki.com/ashishkrishnan/sparkplug)

</div>

<br />

Sparkplug sits inside your computer case, connected to the motherboard's USB and power-switch headers. It lets you remotely power on your PC, pick which OS to boot from the boot menu, and shut it down, all via simple REST APIs or standard Wake-on-LAN packets.

It presses the power button through a relay and types on the boot menu as a USB keyboard, so waking does not depend on the OS, network drivers or the BIOS Wake-on-LAN settings.

<div align="center">
  <img src="docs/screenshots/homepage.png" alt="Sparkplug homepage with status, wake and shutdown actions and settings" width="420" />
  &nbsp;
  <img src="docs/screenshots/setup.png" alt="Sparkplug first-time setup page with three questions" width="420" />
  <br />
  <sub>The homepage and the first-time setup, served by the ESP32 at <code>http://sparkplug.local/</code>.</sub>
</div>

<a id="why"></a>
## Why?

Standard Wake-on-LAN depends on the OS, the network driver and the BIOS all agreeing on power states. On my ASUS AM5 board with Linux it failed silently, with no feedback at all, and it can never recover a frozen machine or choose an OS on a dual-boot.

A relay on the power header has none of those dependencies, and Sparkplug can check whether the PC is actually on before acting. [Read the full story](docs/why.md).

---

<a id="quick-start"></a>
## ⚡ Quick start

1. Wire the relay to the ESP32-S3 and the motherboard power-switch header, and connect the ESP32's **USB** port to an internal USB header. See [Wiring](#wiring).
2. Copy `src/config/wifi.h.example` to `src/config/wifi.h` and fill in your WiFi.
3. Edit `src/config/config.h`: target PC IP address, OS names and boot menu position.
4. Flash it with the Arduino IDE or PlatformIO. See [Installation](#installation).
5. Open `http://sparkplug.local/` and answer the three setup questions. Then shut the PC down and try `http://sparkplug.local/wake`.

> [!WARNING]
> **Sparkplug has no authentication by default.** Anyone on your network can wake or shut down the PC, send keystrokes to it and update the firmware over WiFi.
> Keep it on a network you trust and never expose it to the internet (no port forwarding).
> You can require a shared [API token](docs/api-docs.md#api-token-optional) for the control and settings requests, and a [password for firmware updates](docs/flashing-guidelines.md#updating-over-wifi).

---

<a id="capabilities"></a>
## 🚀 Capabilities

* **Universal Wake-on-LAN (WoL):** Power on your PC and select the OS using standard WoL packets, from a terminal, a phone app or a KVM-over-IP interface. [More details](#wol).
* **OS selector:** Types on the boot menu as a USB keyboard to choose your primary or secondary OS (e.g. Ubuntu or Windows).
* **Shutdown:** Presses the power button so the OS shuts itself down, or holds it to force a frozen PC off (`hard=true`).
* **State awareness:** Checks whether the PC is on (ping, or an optional power-sense pin) before pressing the power button, so a wake is not sent to a running PC or a shutdown to one that is off.
* **Safety protocols:** Rejects commands while a sequence is in progress or during the cooldown period that follows one.
* **Thermal guard:** Refuses to wake the PC if the Sparkplug itself exceeds **85°C**. Shutdown stays available.
* **Health and logs:** `/health` reports device state; `/logs` keeps an event history that survives restarts.
* **Homepage and live settings:** `http://<sparkplug>/` shows status and lets you tune the boot timing, boot menu position, target IP and more without reflashing.
* **Debug mode:** Send single keystrokes to test whether your motherboard accepts the Sparkplug as a keyboard.

> [!IMPORTANT]
> The OS selector requires an ESP32-S3, because it has native USB and can act as a HID keyboard.

---
<a id="wol"></a>
## 📡 How the Universal WoL Selector Works

Sparkplug has a neat trick to select the OS even from a plain Wake-on-LAN packet: it listens for magic packets (UDP port 9) addressed to its own MAC address, and the last byte of that address chooses the OS.

Add these MAC addresses to your favorite WoL app:

| Boot Target           | Target MAC Address  | Action                                        |
|:----------------------|:--------------------|:----------------------------------------------|
| **Your primary OS**   | `XX:XX:XX:XX:XX:AA` | Powers on & selects Primary (e.g., Ubuntu)    |
| **Your secondary OS** | `XX:XX:XX:XX:XX:BB` | Powers on & selects Secondary (e.g., Windows) |
| **Default**           | `XX:XX:XX:XX:XX:XX` | Powers on & selects Primary.                  |

You can copy the exact addresses from `http://<sparkplug>/health` under `virtual_mac`.

Notes:
- The MAC address is the ESP32's, not your target PC's.
- Your WoL app must send to UDP port **9** (some default to port 7) on the same network as the Sparkplug.
- If you don't dual-boot, choose "one" operating system during setup and send a standard WoL packet to the ESP32's real MAC address. Sparkplug then only presses the power button and sends no keystrokes, so the USB cable is optional.
- You can require a SecureOn password on magic packets (`WOL_REQUIRE_SECUREON_PASSWORD` in `config.h`).

---
<a id="api"></a>
## 🌐 API

All endpoints answer plain HTTP GET requests, so they work from a browser or `curl`. `<sparkplug>` is the device's IP address or `sparkplug.local`.

| Endpoint | Parameters | What it does |
|:---------|:-----------|:-------------|
| `/` | | Homepage: status, wake/shutdown buttons and a settings form. |
| `/setup` | | First-time setup: one or two operating systems, target IP, boot menu. |
| `/config` | setting names | Shows the runtime settings (GET) or changes them (POST). |
| `/status` | | Target PC on/off, sequence state and last booted OS as JSON, for scripts. |
| `/restart` | `os`, `strategy`, `force` | Shuts the PC down, waits until it is off, then boots the chosen OS. |
| `/wake` | `os`, `strategy`, `force` | Powers on the PC and selects the OS. |
| `/shutdown` | `force`, `hard` | Shuts the PC down. |
| `/health` | `refresh` | Device status as JSON, including the virtual MAC addresses. |
| `/strategies` | | Lists the boot strategies with a description of each. |
| `/logs` | | Event history as plain text. |
| `/debug/type` | `key` | Types one key, to test keyboard detection. |

```bash
curl "http://sparkplug.local/wake"                           # default OS
curl "http://sparkplug.local/wake?os=windows"                # pick an OS on a dual-boot
curl "http://sparkplug.local/wake?os=windows&strategy=hold"  # pick a boot strategy
curl "http://sparkplug.local/shutdown"                       # clean shutdown
curl "http://sparkplug.local/shutdown?hard=true"             # force off a frozen PC (unsaved work is lost)
curl -d "boot_wait_ms=21000" "http://sparkplug.local/config" # change a setting without reflashing
```

- `force=true` skips the cooldown period after a recent wake or shutdown.
- `strategy=aggressive` helps when the motherboard ignores the keyboard during POST; `strategy=hold` helps when the boot menu timing varies.

See the [API documentation](docs/api-docs.md) for every parameter, response code and example output.

---
<a id="hardware"></a>
## 🛠️ Hardware

| Component           | Specification                      | Critical Nuance |
|:--------------------|:-----------------------------------|:----------------|
| **Microcontroller** | ESP32-S3-DevKitC-1-N8R8            | **N8** (8MB Flash) + **R8** (8MB OPI PSRAM). The "OPI PSRAM" setting is mandatory. |
| **Relay Module**    | 5V Relay (SRD-05VDC-SL-C)          | Must support **High-Level Trigger**. Set the jumper to **H**. |
| **Data Cable**      | 9-Pin Header (F) → USB-C/USB-Micro | Connects to the ESP32's **USB** port (not UART). Needed for OS selection; optional if you only want power control. |
| **Wiring**          | DuPont Wires                       | Female-to-Male (Motherboard) & Female-to-Female (Internal). |

Any ESP32-S3 board works. If yours has a different flash or PSRAM size (like N16R8), update the board settings to match.

<p align="center">
  <img src="docs/ESP32-S3.png" alt="ESP32-S3 DevKitC-1 with its UART and USB ports" height="320" />
  &nbsp;&nbsp;&nbsp;
  <img src="docs/Relay.png" alt="5V relay module with high/low level trigger jumper" height="320" />
</p>

---
<a id="wiring"></a>
## 🔌 Wiring & Assembly

### 1. Relay Configuration
> [!IMPORTANT]
> **CRITICAL:** You must set the jumper on the relay module to **H (High)**.
> Standard "Low" triggers can cause the PC to boot-loop during ESP32 resets. "High" ensures stability.

### 2. Pin Map

| ESP32 Pin | Relay / Motherboard Pin | Description |
| :--- |:------------------------| :--- |
| **5V** | Relay VCC or DC+        | Power for coil. Do not use 3.3V. |
| **GND** | Relay GND or DC-        | Common Ground. |
| **GPIO 4** | Relay IN                | Signal Pin. |
| *(None)* | Relay COM               | Connect to Motherboard **PWR_SW (+)** |
| *(None)* | Relay NO                | Connect to Motherboard **PWR_SW (-)** |
| *A free GPIO (optional)* | Power-sense signal | A signal that is high while the PC is on, e.g. **PWR_LED (+)** or USB 5V. Set `PIN_POWER_SENSE` in `config.h`. Avoid GPIO 0, 3, 45, 46 (boot strapping), 19, 20 (USB) and 35-37 (used by the PSRAM on N8R8). |

> [!IMPORTANT]
> **Power sense is optional but recommended.** Without it, Sparkplug decides whether the PC is on by pinging it. A running PC that does not answer ping
> (Windows blocks ping by default) looks "offline", so a wake request would press its power button.
> ESP32 GPIOs are **3.3V only**: bring a 5V signal down with a resistor divider or an optocoupler before connecting it.

### 3. USB Connection
Connect the 9-pin internal cable to the ESP32 port labeled **USB** (or OTG).
* **Do not** use the UART port, as it cannot emulate a keyboard.

### 4. Power while the PC is off
Sparkplug must stay powered while the PC is off, otherwise it cannot wake it.

If it is powered from the motherboard's USB header, that header has to keep supplying 5V when the PC is shut down. On most boards this means **disabling ErP** (or enabling "USB power in S5" / "USB standby power") in the BIOS. To check, shut the PC down and confirm `/health` still answers.

---

<a id="installation"></a>
## 📦 Installation & Deployment

### Prerequisites

* Arduino IDE with ESP32 board support **3.x**, or PlatformIO (which reads `platformio.ini`)
* The `ESPping` library by dvarrel (Arduino Library Manager; PlatformIO installs it automatically)

### Step 1: Your WiFi name & password
Copy `src/config/wifi.h.example` to `src/config/wifi.h` and edit it to match your network:

```cpp
static const char* LOCAL_WIFI_SSID = "<Your Wifi SSID>";
static const char* SECRET_WIFI_PASSWORD = "<Your Wifi Password>";
```

### Step 2: Configure your target PC
Edit `src/config/config.h`:

```cpp
// Configure your host name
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

- `TIME_ZONE` is a POSIX timezone string. Find yours in the [timezone list](docs/timezones.md).
- `TIME_TAKEN_TO_REACH_BOOT_MENU_IN_MILLIS` is how long your PC takes from power-on until the boot menu is on screen. Time it with a stopwatch.
- `GRUB_SECONDARY_OS_POSITION` is the position of your secondary OS in the boot menu, counting the top entry as 1.
- Reserve a fixed IP address for the target PC in your router, so `TARGET_PC_IP_ADDRESS` stays valid.

The boot menu wait, boot menu position and target IP are only defaults: once flashed, you can change them on the homepage (`http://<sparkplug>/`) or with `POST /config`, and they are kept across restarts and firmware updates.

The [flashing guide](docs/flashing-guidelines.md) lists the advanced settings.

### Step 3: Flash

**Arduino IDE:** follow the [flashing guide](docs/flashing-guidelines.md) for the board settings and upload steps.

**PlatformIO:**
```bash
pio run -e esp32-s3-devkitc-1 -t upload
```

**Later updates over WiFi:** once Sparkplug is on your network, `pio run -e ota -t upload` flashes it without a cable. See [Updating over WiFi](docs/flashing-guidelines.md#updating-over-wifi).

---

<a id="troubleshooting"></a>
## 🩺 Troubleshooting

`http://<sparkplug>/logs` shows what Sparkplug did and, in most cases, why it rejected a request. Start there.

| Symptom | Likely cause and fix |
|:--------|:---------------------|
| **Sparkplug is unreachable when the PC is off** | The USB header loses power on shutdown. See [Power while the PC is off](#wiring). |
| **PC powers on but boots the wrong OS** | The keystrokes arrived too early or too late. Adjust the boot menu wait and the secondary OS position on the homepage, or try `strategy=hold`. |
| **No keystrokes arrive at all** | Check the cable is in the ESP32's **USB** port, not UART. Test with `/debug/type?key=down` while the boot menu is showing. If the board ignores keyboards during POST, try `strategy=aggressive` and enable USB legacy support in the BIOS. |
| **`/wake` answers "already Online" while the PC is off, or `/shutdown` answers "already Offline" while it is on** | The on/off check is wrong. Make sure `TARGET_PC_IP_ADDRESS` is correct and the PC answers ping (Windows blocks it by default), or wire the power-sense pin. |
| **PC turns on or boot-loops when the ESP32 restarts** | The relay jumper is set to L. Set it to **H**. |
| **`/shutdown` answers "Shutdown Sequence Started" but the PC stays on** | The OS decides what a power-button press does. Set the power button action to "Shut down" in the OS power settings. For a frozen PC use `hard=true`. |
| **Keystrokes are typed into a PC that was asleep** | Sparkplug cannot tell a suspended PC from one that is off. Disable suspend on the PC. |
| **Requests answer "cooldown period"** | A wake or shutdown just ran. Wait, or add `force=true`. |
| **`sparkplug.local` does not resolve** | Your device does not support mDNS. Use the IP address from your router instead. |

---

## 🧪 Tests

The hardware-independent logic (boot state machine, wake/shutdown safety checks, magic-packet parsing) has unit tests that run on your computer. No board needed:

```bash
make -C test/host
```

CI runs these tests with GCC and Clang on Linux, and builds the firmware with both the Arduino CLI and PlatformIO, on every push and pull request.

## 📄 License

[Apache License 2.0](LICENSE)
