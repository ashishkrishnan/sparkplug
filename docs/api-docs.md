## APIs docs:

<br>*Homepage* : <br>`http://<sparkplug>/`

A small page with the device status, wake and shutdown buttons, and a form for the runtime settings below. It uses no scripts or images and is streamed in small pieces, so it costs the device very little memory.

<br>*First-time setup* : <br>`http://<sparkplug>/setup`

Until setup has been completed, the homepage sends you here. It asks three things: how many operating systems the PC boots, the PC's IP address, and (for two operating systems) the boot menu position and timing. You can open it again at any time; resetting the settings brings it back.

<br>*Settings* : <br>`http://<sparkplug>/config`

`GET` shows the runtime settings and their defaults (the values compiled in from `config.h`):

```json
{
  "settings": { "boot_wait_ms": 21000, "grub_position": 5, "strategy": "standard", "target_ip": "192.168.0.10", "cooldown_s": 60, "hard_off_ms": 6000 },
  "defaults": { "boot_wait_ms": 19000, "grub_position": 5, "strategy": "standard", "target_ip": "192.168.0.10", "cooldown_s": 60, "hard_off_ms": 6000 }
}
```

`POST` changes one or more settings. They take effect immediately and are kept across restarts and firmware updates.

```bash
curl -d "boot_wait_ms=21000" "http://<sparkplug>/config"
curl -d "grub_position=3" -d "strategy=hold" "http://<sparkplug>/config"
curl -d "reset=true" "http://<sparkplug>/config"   # back to the config.h defaults
```

| Setting | Meaning | Allowed values |
|:--------|:--------|:---------------|
| `boot_wait_ms` | Wait after power-on before selecting the OS | 1000 to 300000 |
| `grub_position` | Position of the secondary OS in the boot menu (top entry is 1) | 1 to 30 |
| `strategy` | Boot strategy used when a request names none | any name from `/strategies` |
| `target_ip` | IP address pinged to tell whether the PC is on | an IPv4 address |
| `cooldown_s` | Cooldown after a wake or shutdown | 0 to 3600 |
| `hard_off_ms` | How long the power button is held for `hard=true` | 4000 to 15000 |
| `os_count` | Operating systems on the target PC. With `1`, Sparkplug only presses the power button and sends no keystrokes | 1 or 2 |
| `setup_done` | Whether first-time setup has been completed | `true` or `false` |

If any value is invalid, nothing is changed and the response is `400` with the reason.

<br>*Status* : <br>`http://<sparkplug>/status`

The state of the target PC and of Sparkplug's current sequence, as JSON for scripts. Cheap to poll every few seconds.

```json
{
  "target": { "power": "on", "source": "ping", "reliable": false, "age_s": 3 },
  "sequence": { "state": "ready", "action": null, "cooldown_remaining_s": 0 },
  "last_boot": { "os": "ubuntu", "seconds_ago": 1820 },
  "restart": { "state": "none", "reason": null },
  "os_count": 2,
  "dual_boot": true
}
```

| Field | Meaning |
|:------|:--------|
| `target.power` | `on` or `off`. |
| `target.source`, `target.reliable` | `gpio` and `true` when a power-sense pin is wired; otherwise `ping` and `false`, which is a guess: a PC that is on but does not answer ping, is still booting, or is suspended reads as `off`. |
| `target.age_s` | Age of the reading. A reading is reused for up to 10 seconds, and is never refreshed while a sequence is busy, so polling does not delay boot-menu keystrokes. |
| `sequence.state` | `ready`, `busy` or `cooling_down`. |
| `sequence.action` | `wake`, `shutdown` or `restart` while busy or cooling down, otherwise `null`. |
| `sequence.cooldown_remaining_s` | Seconds of cooldown left, `0` when not cooling down. |
| `last_boot` | The OS Sparkplug last booted the PC into and how long ago. `null` until Sparkplug has woken the PC since its own last restart; it does not know about a PC switched on by hand. |
| `restart.state` | `none`, `in_progress`, `ok` or `failed`, for the most recent `/restart`. `reason` is set when it failed. |

<br>*Restart into an OS* : <br>`http://<sparkplug>/restart?os=ubuntu`

Shuts the PC down, waits until it is really off, then runs the normal wake sequence for the chosen OS. Use it to move a running PC to the other OS. **Unsaved work on the PC is lost if the OS does not save it on shutdown.** `/wake` never does this; it still answers `409` for a running PC.

- Parameters: `os`, `strategy` and `force`, with the same meaning as for `/wake`.
- The request returns as soon as the shutdown press is sent. Follow progress in `/status`: `sequence.action` is `restart` and `restart.state` goes from `in_progress` to `ok` or `failed`.
- It waits up to 120 seconds for the PC to power off. With ping it then waits a further 15 seconds, because the network stops before the power does; with a power-sense pin, 3 seconds.
- It fails with reason `target did not power off` if the PC is still on after 120 seconds, or `thermal limit exceeded` if Sparkplug is too hot when it is time to wake.
- If the PC is already off, it simply wakes it.
- While a restart is in progress, `/wake`, `/shutdown` and `/restart` answer `429`.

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

#### Responses for `/wake`, `/shutdown` and `/restart`

| Status | Meaning |
|:-------|:--------|
| `200`  | Sequence started. |
| `409`  | Nothing to do: the target PC is already online (wake) or already offline (shutdown). |
| `429`  | A sequence is in progress, or the cooldown period is active. |
| `401`  | An API token is configured and the request did not carry it. |
| `503`  | Sparkplug is above its thermal limit (wake and restart). |

<br>*Debug*: <br>`http://<sparkplug>/debug/type?key=a`

Supported Special keys

`enter`, `esc`, `back`, `right`, `left`, `up`, `down`, `shift` and `win` (windows key)

Note: Use this if you want to test if the Sparkplug is getting detected as a keyboard.
#### API token (optional)

Off by default. To turn it on, add this line to `src/config/wifi.h` and reflash:

```cpp
#define SPARKPLUG_API_TOKEN "a-long-random-string"
```

`/wake`, `/shutdown`, `/restart`, `POST /config` and `/debug/type` then answer `401` unless the request carries the token, either way:

```bash
curl -H "Authorization: Bearer a-long-random-string" "http://<sparkplug>/wake?os=ubuntu"
curl "http://<sparkplug>/wake?os=ubuntu&token=a-long-random-string"
```

The header is preferred, because a token in a URL can end up in logs and browser history. The read-only pages (`/`, `/status`, `/health`, `/logs`, `/strategies`, `GET /config`) and Wake-on-LAN packets do not need the token; magic packets have their own SecureOn password. The homepage and setup page show a token field when a token is configured. Requests travel over plain HTTP, so the token only keeps out casual access on a network you already trust.

#### Suspended PCs

Sparkplug cannot tell a suspended (sleeping) PC from one that is off. A suspended PC does not answer ping, and a power LED that blinks during sleep reads as on or off depending on the moment it is sampled. A `/wake` sent to a suspended PC therefore presses the power button, which resumes it, and then types the boot-menu keystrokes into the resumed session. If the PC may be suspended, disable suspend on it, or use `os_count=1` so no keystrokes are sent.
