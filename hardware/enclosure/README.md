# Sparkplug enclosure

A printable box for the ESP32-S3-DevKitC-1 and the 1-channel relay module, in four variants. Footprint 88 x 59 mm, plus mounting ears.

| Variant | Files | Height | What is different |
|:--------|:------|:-------|:------------------|
| Standard | `base.stl`, `lid.stl` | 34 mm | ESP32 lies upside down (pins up); wires plug in from the top. |
| Airy | `base-airy.stl`, `lid-airy.stl` | 34 mm | Standard with vent slots along both long walls, the far wall and the whole lid. |
| Pins down | `base-pins-down.stl`, `lid-pins-down.stl` | 38 mm | ESP32 sits the right way up on two supports, with 24 mm under it for the DuPont plugs and wire bend. The onboard LED shows through the lid slots. |
| Modular | `base-modular.stl`, `lid-modular.stl`, `battery-mount.stl` | 34 mm | Standard plus a detachable 3-pin socket in the far wall and two ribs that the battery mount slides onto. |

Standard and airy parts are interchangeable. `box.py` is the parametric source for all of them.

![Standard variant](preview.png)

![Airy variant](preview-airy.png)

![Pins-down variant](preview-pins-down.png)

![Modular variant](preview-modular.png)

## Before you print

The sizes come from the Espressif drawing (62.74 x 25.4 mm board) and the usual relay module listing (50 x 26 x 18.5 mm). Clone boards differ by a millimetre or two. Measure yours, and if they differ, edit the values at the top of `box.py` and run:

```bash
pip install manifold3d numpy
python3 hardware/enclosure/box.py
```

## Printing

- PLA or PETG, 0.2 mm layers, 3 walls, 15% infill.
- No supports. The lids are already flipped so the flat side is on the bed.

## Assembly

1. Flash the board over USB first. In the pins-up variants the BOOT and RESET buttons are not reachable once it is in the box.
2. Set the relay jumper to **H**.
3. Put the ESP32 in the long pocket, USB ports facing the two openings. Pins up for standard, airy and modular; pins down for the pins-down variant, with the wires already plugged in underneath.
4. Put the relay in the other pocket. Lead the two power-switch wires out through the slot in the same wall.
5. Wire 5V, GND and GPIO 4 from the ESP32 pins to the relay terminals at the far end. The empty bay behind the boards is there for the slack.
6. Close the lid. Its ribs keep both boards from lifting. Two M3 screws (6 to 8 mm) hold it down; the holes are sized for the screws to cut their own thread.
7. Fix the box in the case with the ears (M3, 6-32 or zip ties) or double-sided tape.

## The 3-pin socket (modular)

The far wall holds a 3-pin DuPont housing (2.54 mm pitch) so that something outside the box can be plugged in and pulled off without opening it. Drop the housing into the channel front first; the lid holds it down.

- **External 3-pin fan:** put three male DuPont ends in the channel so the pins stick out through the wall, wired to 5V, GND and nothing (or a GPIO for the tach wire). The fan plug pushes onto them. A 12 V PC fan runs slowly on 5 V and some will not start; a 5 V fan is the safe choice.
- **External USB fan:** use a USB-A socket pigtail on the 5V and GND pins.
- **Anything else:** a female housing in the channel takes a male plug from outside, for example for power-sense or the battery.

Change `CONNECTOR_PINS` in `box.py` for a 2- or 4-pin socket.

## The battery mount (modular)

`battery-mount.stl` is a cradle for one 18650 cell. It slides down onto the two dovetail ribs on the long wall and lifts off again. Two slots take a velcro strap or zip ties around the cell; the end walls are slotted for the wires.

An 18650 gives 3.7 V, not 5 V. It needs a charge-and-boost board (a small "5 V UPS" module) between the cell and the ESP32's 5V pin; the wiring bay has room for a small one. Use a protected cell, and keep it away from the hot side of the case. Change `BATTERY_DIAMETER` and `BATTERY_LENGTH` for other cells.

## Cooling

The ESP32-S3 draws well under a watt, so the box needs no fan of its own; the lid and the far wall have vent slots, and the airy variant has many more. An external fan can be powered from the ESP32's **5V** pin through the 3-pin socket. Do not power a fan from the 3.3 V pin.
