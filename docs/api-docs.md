## APIs docs:

<br>*Wake up*
<br> `http://<sparkplug>/wake` (default os)

<br>*<br> if you have a dual boot*
<br> `http://<sparkplug>/wake?os=windows`
<br> `http://<sparkplug>/wake?os=ubuntu`
<br> `http://<sparkplug>/wake?os=windows&strategy=standard`
<br> `http://<sparkplug>/wake?os=windows&strategy=standard&force=true`

- Use `strategy=aggressive` if HID is disabled or ignoring key stokes during POST (power on self test) for some motherboards.
- Use `strategy=hold` if the boot menu timing varies or GRUB remembers the last booted entry. It still waits the configured time (`TIME_TAKEN_TO_REACH_BOOT_MENU_IN_MILLIS`) before selecting, but taps Home every 2 seconds while waiting so the menu countdown stops as soon as the menu appears, then presses Home once more and selects from the top entry. Because the countdown is stopped, you can safely raise the configured wait for slow boots.
- Use `force=true` to wake up during the cooldown period (configurable time period after a recent wake/shutdown)

<br>*Strategies* : <br>`http://<sparkplug>/strategies`

Lists the boot strategies you can pass to `/wake?strategy=...`, and which one is the default.

```json
{
  "default": "standard",
  "wait_before_selecting_ms": 19000,
  "strategies": [
    { "name": "standard", "description": "Waits for the boot menu, then selects the OS." },
    { "name": "aggressive", "description": "Like standard, but taps Shift every 2 seconds while waiting. For motherboards that ignore the keyboard during POST." },
    { "name": "hold", "description": "Like standard, but taps Home every 2 seconds while waiting, so the boot menu countdown stops as soon as the menu appears, then selects from the top entry. For boot menus with varying timing or a remembered last entry." }
  ]
}
```

<br>*Shutdown* : <br>`http://<sparkplug>/shutdown`
<br> `http://<sparkplug>/shutdown?force=true`
<br> `http://<sparkplug>/shutdown?hard=true`

- A normal shutdown is a short press of the power button; the OS shuts itself down.
- Use `force=true` to shut down during the cooldown period.
- Use `hard=true` for a frozen PC: the power button is held for about 6 seconds (`HARD_POWER_OFF_PRESS_IN_MILLIS`) until the motherboard cuts power. **Unsaved work is lost.** It ignores the cooldown, and it ignores a ping that says "offline" (a frozen PC does not answer ping). With a power-sense pin configured, it is skipped when the PC is really off.
- Shutdown is not blocked by the thermal limit.

<br>*Health* :<br>`http://<sparkplug>/health`

Note: API auto-refreshes every 30 seconds configurable or call with query parameter `refresh=50`

```json
{
  "system": {
    "status": "online",
    "uptime_s": 91,
    "uptime_str": "0h 1m 31s",
    "server_time": "22-12-2025 10:20:53 PM"
  },
  "hardware": {
    "chip": "ESP32-S3 Rev 2",
    "free_ram_kb": 223,
    "total_ram_kb": 317,
    "temp_c": 36.8
  },
  "network": {
    "ip": "192.168.0.25",
    "mac": "<mac-address>",
    "signal_dbm": -60,
    "virtual_mac": {
      "ubuntu": "<first-5-bytes-of-mac>:AA",
      "windows": "<first-5-bytes-of-mac>:BB"
    }
  },
  "last_reset": "Power On"
}
```

- `virtual_mac` lists the MAC addresses to use in your WoL app to pick an OS (keys are your configured OS names).
- `last_reset` is why the Sparkplug last restarted (`Power On`, `Software Reset`, `Exception/Panic`, `Brownout`, ...).

<br>*Logs* :<br>`http://<sparkplug>/logs`

Plain-text event history (about the last 100KB), oldest first. It is stored on flash, so it survives restarts.

```
[BOOT] System Started. Reset Reason: Power On
[Syncing with NTP time ] Starting system
[22-12-2025 10:19:31 PM] [Webservice] WebService Starting
[22-12-2025 10:19:31 PM] [Sparkplug] Boot Complete - All systems go!
```

#### Responses for `/wake` and `/shutdown`

| Status | Meaning |
|:-------|:--------|
| `200`  | Sequence started. |
| `409`  | Nothing to do: the target PC is already online (wake) or already offline (shutdown). |
| `429`  | A sequence is in progress, or the cooldown period is active. |
| `503`  | Sparkplug is above its thermal limit (wake only). |

<br>*Debug*: <br>`http://<sparkplug>/debug/type?key=a`

Supported Special keys

`enter`, `esc`, `back`, `right`, `left`, `up`, `down`, `shift` and `win` (windows key)

Note: Use this if you want to test if the Sparkplug is getting detected as a keyboard.