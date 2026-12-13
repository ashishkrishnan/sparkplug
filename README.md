<div align="center">

  <img src="sparkplug.png" alt="Sparkplug Logo" width="200" />

  <h1>Sparkplug</h1>

  <p>
    <strong>An internal PC controller built on the ESP32-S3 for your homelab.</strong>
  </p>

  <p>
    <a href="#why">Why?</a> •
    <a href="#capabilities">Capabilities</a> •
    <a href="#wol">Universal WoL</a> •
    <a href="#api">API</a> •
    <a href="#hardware">Hardware</a> •
    <a href="#wiring">Wiring</a> •
    <a href="#installation">Installation</a>
  </p>

[![Ask DeepWiki](https://deepwiki.com/badge.svg)](https://deepwiki.com/ashishkrishnan/sparkplug)


</div>

<br />

Sparkplug sits inside your computer case, connected to the motherboard's USB and power headers, allowing you to remotely Wake, navigate BIOS/Dual-Boot menus, and safely shutdown, all via simple REST APIs or standard WoL packets.

Unlike traditional Wake-on-LAN solutions, which are often unreliable due to driver/OS conflicts and hardware restrictions, Sparkplug hooks directly into the motherboard. It provides state awareness, thermal safety (overheat protection), and hardware-level keyboard emulation for navigating GRUB/Boot Managers independently of the OS.

---

<a id="capabilities"></a>
## 🚀 Capabilities

* **Universal & reliable Wake-on-LAN (WoL):** Remotely power on your PC and select your target OS using standard WoL on the terminal or even KVM-over-IP interfaces. Sparkplug intercepts magic packets and selects which OS to boot. <a href="#wol">More details</a>.
* **Reliable OS selector:** Use predefined keyboard input to navigate your primary or secondary os (e.g., ubuntu or windows)
* **Shutdown:** Safely shuts down your PC, or forces a frozen one off with a long press of the power button (`hard=true`).
* **Thermal Guard:** Monitors internal temperature. If the Sparkplug exceeds **85°C**, it refuses to wake the PC. Shutdown stays available.
* **Safety protocols:** Prevents any accidental shutdown or wake-ups if Sparkplug detects an ongoing sequence or is in cooldown period.
* **Realtime Health Monitoring**: Provides observability for hardware state and software sequences.
* **Debug Mode**: Has a debug mode for testing if your motherboard or OS settings are HID compliant.

> [!IMPORTANT] 
> The OS selector capability requires ESP32-S3 with Native USB OTG (On-The-Go) support. 
> This makes it an ideal case for emulating as an HID keyboard to choose OS. In a later milestone, we will make this modular to flash capabilities based on the board.

---
<a id="wol"></a>
## 📡 How the Universal WoL Selector Works
Sparkplug has a neat track to enable universal OS selector even via Wake-on-lan packets.
<br>Add your Sparkplug/ESP32 (mac address) to your favorite WoL app these with modified MAC addresses.

| Boot Target           | Target MAC Address | Action                                        |
|:----------------------| :--- |:----------------------------------------------|
| **Your primary OS**   | `XX:XX:XX:XX:XX:AA` | Powers on & selects Primary (e.g., Ubuntu)    |
| **Your secondary OS** | `XX:XX:XX:XX:XX:BB` | Powers on & selects Secondary (e.g., Windows) |
| **Default**           | `XX:XX:XX:XX:XX:XX` | Powers on selecting all default settings.     |

<br>You can find these mac addresses in your ``http://<sparkplug>/health`` under `virtual_mac` on first setup.

Notes:
- The mac address is of the ESP32 hardware and not your target PC.
- If you don't have a dual-boot, just keep using the standard wake-on-lan packets.

---
<a id="api"></a>
## APIs:
#### Wake Up
`http://<sparkplug>/wake` (default os)
<br><br> if you have a dual boot
<br> `http://<sparkplug>/wake?os=windows`
<br> `http://<sparkplug>/wake?os=ubuntu`

- Use `strategy=aggressive` if HID is disabled during POST (power on self test) for some motherboards.
- Use `strategy=hold` if the boot menu timing varies or GRUB remembers the last booted entry. It taps Home while waiting, so the menu countdown stops as soon as the menu appears, then selects from the top entry.
- Use `force=true` to wake up during the cooldown period (configurable time period after a recent wake/shutdown)
- `http://<sparkplug>/strategies` lists all strategies with a description of each.

#### Shutdown
`http://<sparkplug>/shutdown`
<br> `http://<sparkplug>/shutdown?force=true` (skip the cooldown period)
<br> `http://<sparkplug>/shutdown?hard=true` (hold the power button ~6 seconds to cut power to a frozen PC. Unsaved work is lost.)

#### Health:
`http://<sparkplug>/health`

Note: API auto-refreshes every 30 seconds configurable or call with query parameter `refresh=50`

<br>*Debug*: <br>`http://<sparkplug>/debug/type?key=a`

Note: Use this if you want to test if the Sparkplug is getting detected as a keyboard.

#### Logs:
`http://<sparkplug>/logs`

> [!IMPORTANT]
> Check [API Documentation](/docs/api-docs.md) for more information
****


<a id="hardware"></a>
## 🛠️ Hardware

| Component                 | Specification                                                                                                                                                                                                            | Critical Nuance |
|:--------------------------|:-------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------| :--- |
| **Microcontroller**       | ESP32-S3-DevKitC-1-N8R8 <br><br> *Use any ESP32-S3 variant. Remember to update the firmware settings for Flash/RAM sizes (like N16R8). <br><br> **S3 variant is recommended if you want to emulate keyboard behaviour*** | **N8** (8MB Flash) + **R8** (8MB OPI PSRAM). <br> *Note: "OPI PSRAM" setting is mandatory.* |
| **Relay Module**          | 5V Relay (SRD-05VDC-SL-C)                                                                                                                                                                                                | Must support **High-Level Trigger**. <br> *Set the jumper to H.* |
| **Data Cable (optional)** | 9-Pin Header (F) → USB-C/USB-MICRO                                                                                                                                                                                       | Connects to the ESP32's **USB** port (Not UART). |
| **Wiring**                | DuPont Wires                                                                                                                                                                                                             | Female-to-Male (Motherboard) & Female-to-Female (Internal). |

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
| *Any free GPIO (optional)* | Power-sense signal | A signal that is high while the PC is on, e.g. **PWR_LED (+)** or USB 5V. Set `PIN_POWER_SENSE` in `config.h`. |

> [!IMPORTANT]
> **Power sense is optional but recommended.** Without it, Sparkplug decides whether the PC is on by pinging it. A running PC that does not answer ping
> (Windows blocks ping by default) looks "offline", so a wake request would press its power button.
> ESP32 GPIOs are **3.3V only**: bring a 5V signal down with a resistor divider or an optocoupler before connecting it.

### 3. USB Connection
Connect the 9-pin internal cable to the ESP32 port labeled **USB** (or OTG).
* **Do not** use the UART port, as it cannot emulate a keyboard.

---

## 💻 Software Prerequisites

* Arduino IDE with ESP32 board support **3.x** (or PlatformIO, which reads `platformio.ini`)
* **Arduino Libraries:**
  * `ESPping` by dvarrel (Install via Arduino Library Manager)
  * *Note: ESP32, WiFi, and ESPmDNS are built-in.*

---

<a id="installation"></a>
## 📦 Installation & Deployment

Note: A script to flash via CLI is WIP.

### Step 1: Your Wifi Name & Password
Copy `src/config/wifi.h.example` to `src/config/wifi.h` and edit it to match your network:

```cpp
static const char* LOCAL_WIFI_SSID = "<Your Wifi SSID>";
static const char* SECRET_WIFI_PASSWORD = "<Your Wifi Password>";
```

### Step 2: Configure & review your User & Advanced configurations
Edit `src/config/config.h` to match your network:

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

### Step 3: Manual Flashing via Arduino IDE
Download Arduino IDE and follow [Instructions](/docs/flashing-guidelines.md) here.

## 🧪 Tests

The hardware-independent logic (boot state machine, wake/shutdown safety checks, magic-packet parsing) has unit tests that run on your computer. No board needed:

```bash
make -C test/host
```

<a id="why"></a>
## Why? ##
-----------------------

For my HomeLabs, I was exploring Wake-on-LAN capability to wake up a Custom built PC (running ubuntu/windows). Idea was to wake it up, do some heavy computation (local models or image processing) and shutdown safely. It is a critical step on my homelab setup to conserve energy for all my future goals.
 
Even for KVM over IP use-cases, a reliable WOL is a necessity.

When I started diving in, it turned out to be a black hole of endless issues.

Based on my personal "exhausting" troubleshooting experience with the ASUS AM5 board (custom configuration) and Linux, here is why standard Wake-on-LAN (WoL) is fundamentally unreliable and pushed me to towards a hardware solution:

#### My Experience:

*   **OS Dependency**: WoL would fail because the Linux driver and ASUS BIOS could not agree on power states during shutdown. It consistently went to D3Cold state, even when some of the scripts asked not to. If the OS does not perfectly arm the hardware, the feature fails completely. To my surprise, Windows drivers worked well.

*   **Blind Operation**: When WoL failed, there was zero feedback or error messaging. The Magic Packet is a strictly one-way signal, making remote diagnosis impossible.


#### General Limitations

*   **No Crash Recovery**: WoL can only wake a system from a clean shutdown. It is useless if the operating system is frozen or hung.

*   **Fragile Prerequisites**: It requires a specific chain of BIOS settings (ErP, Native Power Management) and driver configurations. These are easily reset or broken by firmware updates and dual-boot conflicts.


#### Hence, Hardware Relay

*   **OS Independence**: It physically triggers the motherboard power headers, bypassing drivers, BIOS tables, and kernel versions entirely.

*   **State Verification**: Unlike WoL, it can actively verify if the machine is actually on or off (via ping or a power-sense pin) before attempting an action.

*   **Force Reset**: It can simulate a long-press on the power button to hard power-off a frozen machine—something software-based methods simply cannot do.
