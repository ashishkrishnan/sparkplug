"""Parametric Sparkplug enclosure. Writes the STL files of every variant next to this file.

    pip install manifold3d numpy
    python3 hardware/enclosure/box.py

All sizes are millimetres. Measure your boards and change the values below if they differ.
"""
import pathlib
import struct

import numpy as np
from manifold3d import Manifold

ESP_PCB_LENGTH = 62.74
ESP_PCB_WIDTH = 25.4
ESP_PCB_THICKNESS = 1.6
ESP_ANTENNA_OVERHANG = 6.5
ESP_ANTENNA_WIDTH = 18.0
ESP_USB_KEEPOUT = 7.0
ESP_COMPONENT_HEIGHT = 3.3
ESP_HEADER_FREE_END = 3.4
ESP_SETBACK = 1.5

# Pins-up variants: the board lies upside down, this far above the floor.
ESP_PINS_UP_STANDOFF = 6.0
# Pins-down variant: room under the board for DuPont housings and the wire bend.
ESP_PINS_DOWN_WIRE_SPACE = 24.0

RELAY_LENGTH = 50.0
RELAY_WIDTH = 26.0
RELAY_PCB_THICKNESS = 1.6
RELAY_HEIGHT = 18.5
RELAY_STANDOFF = 3.0
RELAY_WIRE_SPACE = 12.0
RELAY_WIRE_SLOT_WIDTH = 10.0
RELAY_WIRE_SLOT_HEIGHT = 8.0
WIRING_BAY = 12.0

FIT = 0.4
WALL = 2.0
FLOOR = 2.0
PINS_UP_INNER_HEIGHT = 30.0
PINS_DOWN_INNER_HEIGHT = 34.0
CORNER_RADIUS = 3.0
DIVIDER_HEIGHT = 8.0

LID_THICKNESS = 2.0
LID_LIP_DEPTH = 3.0
LID_LIP_THICKNESS = 1.6
LID_FIT = 0.25
LID_PRESS_GAP = 0.6

SCREW_PILOT_DIAMETER = 2.6
SCREW_CLEARANCE_DIAMETER = 3.4
SCREW_DEPTH = 12.0
BOSS = 6.2

VENT_WIDTH = 2.0
VENT_PITCH = 5.0

# Modular variant: a captive DuPont socket in the far wall and dovetail ribs for the battery mount.
CONNECTOR_PINS = 3
CONNECTOR_PITCH = 2.54
CONNECTOR_HOUSING_LENGTH = 14.0
CONNECTOR_HEIGHT_ABOVE_FLOOR = 8.0
CONNECTOR_FACE = 0.8

DOVETAIL_SPACING = 44.0
DOVETAIL_ROOT = 5.0
DOVETAIL_TIP = 8.0
DOVETAIL_DEPTH = 2.5
DOVETAIL_HEIGHT = 20.0
DOVETAIL_FIT = 0.3

BATTERY_DIAMETER = 18.6
BATTERY_LENGTH = 70.0
BATTERY_BACK_PLATE = 4.6
BATTERY_WALL = 2.0
BATTERY_FLOOR = 3.0
BATTERY_WALL_HEIGHT = 14.0
BATTERY_STRAP_WIDTH = 13.0

EAR_WIDTH = 12.0
EAR_REACH = 10.0
EAR_THICKNESS = 3.0
EAR_HOLE_DIAMETER = 4.2

ESP_POCKET_WIDTH = ESP_PCB_WIDTH + 2 * FIT
RELAY_POCKET_WIDTH = RELAY_WIDTH + 2 * FIT
RELAY_POCKET_LENGTH = RELAY_LENGTH + 2 * FIT

INNER_LENGTH = ESP_SETBACK + ESP_PCB_LENGTH + FIT + ESP_ANTENNA_OVERHANG + 1.3 + WIRING_BAY
OUTER_LENGTH = INNER_LENGTH + 2 * WALL
OUTER_WIDTH = ESP_POCKET_WIDTH + RELAY_POCKET_WIDTH + 3 * WALL

ESP_Y0 = WALL
ESP_Y1 = ESP_Y0 + ESP_POCKET_WIDTH
ESP_YC = (ESP_Y0 + ESP_Y1) / 2
ESP_X0 = WALL + ESP_SETBACK
ESP_X1 = ESP_X0 + ESP_PCB_LENGTH
ESP_SIDE_CLEAR = (ESP_POCKET_WIDTH - ESP_ANTENNA_WIDTH) / 2 - 1.0

RELAY_Y0 = ESP_Y1 + WALL
RELAY_Y1 = RELAY_Y0 + RELAY_POCKET_WIDTH
RELAY_YC = (RELAY_Y0 + RELAY_Y1) / 2
RELAY_X0 = WALL + RELAY_WIRE_SPACE
RELAY_X1 = RELAY_X0 + RELAY_POCKET_LENGTH
RELAY_XC = (RELAY_X0 + RELAY_X1) / 2
RELAY_PCB_BOTTOM = FLOOR + RELAY_STANDOFF
RELAY_TOP = RELAY_PCB_BOTTOM + RELAY_HEIGHT
WIRE_SLOT_BOTTOM = RELAY_PCB_BOTTOM + RELAY_PCB_THICKNESS + 2.4

CONNECTOR_X = OUTER_LENGTH - WALL
CONNECTOR_YC = RELAY_YC + 3
CONNECTOR_ZC = FLOOR + CONNECTOR_HEIGHT_ABOVE_FLOOR
CONNECTOR_HALF_WIDTH = (CONNECTOR_PINS * CONNECTOR_PITCH + 0.4) / 2
CONNECTOR_HALF_HEIGHT = (CONNECTOR_PITCH + 0.4) / 2
CONNECTOR_DEPTH = CONNECTOR_HOUSING_LENGTH - (WALL - CONNECTOR_FACE)

BOSSES = [
    (WALL, RELAY_Y1 - BOSS),
    (OUTER_LENGTH - WALL - BOSS, RELAY_Y0),
]


def box(x0, x1, y0, y1, z0, z1):
    return Manifold.cube([x1 - x0, y1 - y0, z1 - z0]).translate([x0, y0, z0])


def cylinder(x, y, z0, z1, diameter):
    return Manifold.cylinder(z1 - z0, diameter / 2, diameter / 2, 48).translate([x, y, z0])


def rounded_box(x0, x1, y0, y1, z0, z1, radius):
    corners = [
        cylinder(x, y, z0, z1, 2 * radius)
        for x in (x0 + radius, x1 - radius)
        for y in (y0 + radius, y1 - radius)
    ]
    return Manifold.batch_hull(corners)


def union(parts):
    result = parts[0]
    for part in parts[1:]:
        result = result + part
    return result


def ear(y_wall, direction):
    xc = OUTER_LENGTH / 2
    y_far = y_wall + direction * EAR_REACH
    y0, y1 = sorted((y_wall, y_far - direction * EAR_WIDTH / 2))
    plate = Manifold.batch_hull([
        box(xc - EAR_WIDTH / 2, xc + EAR_WIDTH / 2, y0, y1, 0, EAR_THICKNESS),
        cylinder(xc, y_far - direction * EAR_WIDTH / 2, 0, EAR_THICKNESS, EAR_WIDTH),
    ])
    hole_y = y_wall + direction * (EAR_REACH - EAR_WIDTH / 2)
    return plate - cylinder(xc, hole_y, -1, EAR_THICKNESS + 1, EAR_HOLE_DIAMETER)


def dovetail(xc, clearance, z0, z1):
    root, tip = DOVETAIL_ROOT / 2 + clearance, DOVETAIL_TIP / 2 + clearance
    return Manifold.batch_hull([
        box(xc - root, xc + root, -0.02, 0.01, z0, z1),
        box(xc - tip, xc + tip, -DOVETAIL_DEPTH - clearance, -DOVETAIL_DEPTH - clearance + 0.01, z0, z1),
    ])


def dovetail_centres():
    return [OUTER_LENGTH / 2 - DOVETAIL_SPACING / 2, OUTER_LENGTH / 2 + DOVETAIL_SPACING / 2]


def battery_mount():
    length = BATTERY_LENGTH + 1 + 2 * BATTERY_WALL
    x0 = OUTER_LENGTH / 2 - length / 2
    x1 = x0 + length
    back = -0.2
    channel_back = back - BATTERY_BACK_PLATE
    channel_front = channel_back - (BATTERY_DIAMETER + 0.8)
    front = channel_front - BATTERY_WALL
    wall_top = BATTERY_FLOOR + BATTERY_WALL_HEIGHT
    yc = (channel_back + channel_front) / 2

    solid = union([
        box(x0, x1, front, back, 0, BATTERY_FLOOR),
        box(x0, x1, channel_back, back, 0, DOVETAIL_HEIGHT + 4),
        box(x0, x1, front, channel_front, 0, wall_top),
        box(x0, x0 + BATTERY_WALL, front, back, 0, wall_top),
        box(x1 - BATTERY_WALL, x1, front, back, 0, wall_top),
    ])

    cuts = [dovetail(xc, DOVETAIL_FIT, -1, DOVETAIL_HEIGHT + DOVETAIL_FIT) for xc in dovetail_centres()]
    cuts.append(box(x0 - 1, x1 + 1, yc - 3, yc + 3, BATTERY_FLOOR + 4, wall_top + 1))
    for xc in (x0 + length * 0.28, x0 + length * 0.72):
        sx0, sx1 = xc - BATTERY_STRAP_WIDTH / 2, xc + BATTERY_STRAP_WIDTH / 2
        cuts.append(box(sx0, sx1, front - 1, channel_back + 0.01, -1, 1.2))
        cuts.append(box(sx0, sx1, channel_back - 2.5, channel_back, -1, BATTERY_FLOOR + 1))
        cuts.append(box(sx0, sx1, front - 1, channel_front + 2.5, -1, BATTERY_FLOOR + 1))
        cuts.append(box(sx0, sx1, front - 1, channel_front + 0.01, BATTERY_FLOOR - 0.01, wall_top + 1))
    return solid - union(cuts)


class Enclosure:
    def __init__(self, pins_down=False, airy=False, modular=False):
        self.pins_down = pins_down
        self.airy = airy
        self.modular = modular
        self.inner_height = PINS_DOWN_INNER_HEIGHT if pins_down else PINS_UP_INNER_HEIGHT
        self.top = FLOOR + self.inner_height
        standoff = ESP_PINS_DOWN_WIRE_SPACE if pins_down else ESP_PINS_UP_STANDOFF
        self.esp_pcb_bottom = FLOOR + standoff
        self.esp_pcb_top = self.esp_pcb_bottom + ESP_PCB_THICKNESS
        self.stop_top = self.esp_pcb_top + 2

    def esp_supports(self):
        if self.pins_down:
            under = self.esp_pcb_bottom
            shelf = ESP_HEADER_FREE_END - 0.8
            pillar = 8.0
            return [
                box(WALL, ESP_X0 + shelf, ESP_Y0, ESP_Y1, FLOOR, under),
                box(ESP_X1 - shelf, ESP_X1 + FIT, ESP_Y0, ESP_Y0 + pillar, FLOOR, under),
                box(ESP_X1 - shelf, ESP_X1 + FIT, ESP_Y1 - pillar, ESP_Y1, FLOOR, under),
                box(WALL, ESP_X0 + shelf, ESP_Y1, RELAY_Y0, FLOOR, self.stop_top),
                box(ESP_X1 - shelf, ESP_X1 + FIT + 3, ESP_Y1, RELAY_Y0, FLOOR, self.stop_top),
            ]
        rail_top = self.esp_pcb_bottom - 0.8
        rail_x0 = ESP_X0 + ESP_USB_KEEPOUT
        return [
            box(rail_x0, ESP_X1, ESP_Y0, ESP_Y0 + 1.6, FLOOR, rail_top),
            box(rail_x0, ESP_X1, ESP_Y1 - 1.6, ESP_Y1, FLOOR, rail_top),
        ]

    def esp_stops(self):
        return [
            box(ESP_X1 + FIT, ESP_X1 + FIT + 3, ESP_Y0, ESP_Y0 + ESP_SIDE_CLEAR, FLOOR, self.stop_top),
            box(ESP_X1 + FIT, ESP_X1 + FIT + 3, ESP_Y1 - ESP_SIDE_CLEAR, ESP_Y1, FLOOR, self.stop_top),
            box(WALL, ESP_X0, ESP_YC - 1.75, ESP_YC + 1.75, FLOOR, self.stop_top),
        ]

    def usb_ports(self):
        if self.pins_down:
            z0, z1 = self.esp_pcb_top - 2.2, self.esp_pcb_top + 5.4
        else:
            z0, z1 = FLOOR + 0.6, self.esp_pcb_bottom + 0.6
        return [
            box(-1, WALL + 0.01, ESP_Y0 + 0.1, ESP_YC - 1.75, z0, z1),
            box(-1, WALL + 0.01, ESP_YC + 1.75, ESP_Y1 - 0.1, z0, z1),
        ]

    def relay_supports(self):
        pad = 4.5
        fence_top = RELAY_PCB_BOTTOM + RELAY_PCB_THICKNESS + 2
        parts = []
        for y0 in (RELAY_Y0, RELAY_Y1 - pad):
            parts.append(box(RELAY_X0, RELAY_X0 + pad, y0, y0 + pad, FLOOR, RELAY_PCB_BOTTOM))
            parts.append(box(RELAY_X1 - pad, RELAY_X1, y0, y0 + pad, FLOOR, RELAY_PCB_BOTTOM))
            parts.append(box(RELAY_X0 - 1.6, RELAY_X0, y0, y0 + pad, FLOOR, fence_top))
            parts.append(box(RELAY_X1, RELAY_X1 + 1.6, y0, y0 + pad, FLOOR, fence_top))
        return parts

    def connector_socket(self):
        hw, hh = CONNECTOR_HALF_WIDTH, CONNECTOR_HALF_HEIGHT
        back = CONNECTOR_X - CONNECTOR_DEPTH
        body = box(back - 1.2, CONNECTOR_X, CONNECTOR_YC - hw - 1.4, CONNECTOR_YC + hw + 1.4,
                   FLOOR, CONNECTOR_ZC + hh)
        channel = box(back, OUTER_LENGTH - CONNECTOR_FACE, CONNECTOR_YC - hw, CONNECTOR_YC + hw,
                      CONNECTOR_ZC - hh, CONNECTOR_ZC + hh + 0.01)
        wire_exit = box(back - 1.3, back + 0.01, CONNECTOR_YC - hw, CONNECTOR_YC + hw,
                        CONNECTOR_ZC - hh + 0.7, CONNECTOR_ZC + hh + 0.01)
        pins = CONNECTOR_PINS * CONNECTOR_PITCH / 2 - 0.4
        opening = box(OUTER_LENGTH - CONNECTOR_FACE - 0.01, OUTER_LENGTH + 1, CONNECTOR_YC - pins, CONNECTOR_YC + pins,
                      CONNECTOR_ZC - 0.6, CONNECTOR_ZC + 0.6)
        return body, [channel, wire_exit, opening]

    def base_vents(self):
        cuts = []
        for i in range(4):
            y = ESP_YC - 9 + i * 5.3
            cuts.append(box(OUTER_LENGTH - WALL - 0.01, OUTER_LENGTH + 1, y, y + VENT_WIDTH, FLOOR + 4, FLOOR + 16))
        if not self.airy:
            return cuts
        z0, z1 = FLOOR + 11, self.top - LID_LIP_DEPTH - 3
        x = 10.0
        while x + VENT_WIDTH <= OUTER_LENGTH - 10:
            cuts.append(box(x, x + VENT_WIDTH, -1, WALL + 0.01, z0, z1))
            cuts.append(box(x, x + VENT_WIDTH, OUTER_WIDTH - WALL - 0.01, OUTER_WIDTH + 1, z0, z1))
            x += VENT_PITCH
        y = RELAY_Y0 + BOSS + 2
        while y + VENT_WIDTH <= RELAY_Y1 - 2:
            cuts.append(box(OUTER_LENGTH - WALL - 0.01, OUTER_LENGTH + 1, y, y + VENT_WIDTH, FLOOR + 4, z1))
            y += VENT_PITCH
        return cuts

    def base(self):
        shell = rounded_box(0, OUTER_LENGTH, 0, OUTER_WIDTH, 0, self.top, CORNER_RADIUS)
        cavity = box(WALL, OUTER_LENGTH - WALL, WALL, OUTER_WIDTH - WALL, FLOOR, self.top + 1)
        divider = box(WALL, OUTER_LENGTH - WALL, ESP_Y1, RELAY_Y0, FLOOR, FLOOR + DIVIDER_HEIGHT)
        bosses = [box(x, x + BOSS, y, y + BOSS, FLOOR, self.top) for x, y in BOSSES]
        ears = [ear(OUTER_WIDTH, 1)]
        extras = []
        cuts = self.usb_ports() + self.base_vents()
        if self.modular:
            socket, socket_cuts = self.connector_socket()
            extras.append(socket)
            cuts += socket_cuts
            extras += [dovetail(xc, 0, 0, DOVETAIL_HEIGHT) for xc in dovetail_centres()]
        else:
            ears.append(ear(0, -1))

        solid = union([shell - cavity, divider] + self.esp_supports() + self.esp_stops()
                      + self.relay_supports() + bosses + ears + extras)

        cuts.append(box(-1, WALL + 0.01, RELAY_YC - RELAY_WIRE_SLOT_WIDTH / 2, RELAY_YC + RELAY_WIRE_SLOT_WIDTH / 2,
                        WIRE_SLOT_BOTTOM, self.top + 1))
        for x, y in BOSSES:
            cuts.append(cylinder(x + BOSS / 2, y + BOSS / 2, self.top - SCREW_DEPTH, self.top + 1,
                                 SCREW_PILOT_DIAMETER))
        return solid - union(cuts)

    def lid_pressers(self, lip_inner):
        top = self.top
        relay = box(RELAY_XC - 4, RELAY_XC + 4, RELAY_YC - 4, RELAY_YC + 4, RELAY_TOP + LID_PRESS_GAP, top)
        if self.modular:
            relay = relay + box(CONNECTOR_X - 10, CONNECTOR_X - 4, CONNECTOR_YC - 3, CONNECTOR_YC + 3,
                                CONNECTOR_ZC + CONNECTOR_HALF_HEIGHT + 0.3, top)
        if self.pins_down:
            z = self.esp_pcb_top + ESP_COMPONENT_HEIGHT + LID_PRESS_GAP
            return [
                relay,
                box(lip_inner - 0.01, ESP_X0 + 4, ESP_YC - 11, ESP_YC + 11, z, top),
                box(ESP_X1 - 16, ESP_X1 - 8, ESP_YC - 5, ESP_YC + 5, z, top),
            ]
        z = self.esp_pcb_top + LID_PRESS_GAP
        return [
            relay,
            box(lip_inner - 0.01, ESP_X0 + 2.4, ESP_YC - 8, ESP_YC + 8, z, top),
            box(ESP_X1 - 2.4, ESP_X1 - 0.8, ESP_YC - 8, ESP_YC + 8, z, top),
        ]

    def lid_vents(self):
        top = self.top
        z0, z1 = top - 1, top + LID_THICKNESS + 1
        if not self.airy:
            return [box(ESP_X0 + 14 + i * 7, ESP_X0 + 16 + i * 7, ESP_YC - 6, ESP_YC + 6, z0, z1) for i in range(5)]
        esp_x1 = ESP_X1 - (18 if self.pins_down else 6)
        cuts = []
        x = ESP_X0 + 6
        while x + VENT_WIDTH <= OUTER_LENGTH - WALL - BOSS - 2:
            if x + VENT_WIDTH <= esp_x1:
                cuts.append(box(x, x + VENT_WIDTH, ESP_YC - 9, ESP_YC + 9, z0, z1))
            if x >= RELAY_X0 + 2 and not (RELAY_XC - 5 < x + VENT_WIDTH and x < RELAY_XC + 5):
                cuts.append(box(x, x + VENT_WIDTH, RELAY_YC - 9, RELAY_YC + 9, z0, z1))
            x += VENT_PITCH
        return cuts

    def lid(self):
        top = self.top
        plate = rounded_box(0, OUTER_LENGTH, 0, OUTER_WIDTH, top, top + LID_THICKNESS, CORNER_RADIUS)

        a = WALL + LID_FIT
        b = a + LID_LIP_THICKNESS
        lip = (box(a, OUTER_LENGTH - a, a, OUTER_WIDTH - a, top - LID_LIP_DEPTH, top)
               - box(b, OUTER_LENGTH - b, b, OUTER_WIDTH - b, top - LID_LIP_DEPTH - 1, top + 1))
        for x, y in BOSSES:
            lip = lip - box(x - 0.4, x + BOSS + 0.4, y - 0.4, y + BOSS + 0.4, top - LID_LIP_DEPTH - 1, top)

        tongue = box(0, WALL, RELAY_YC - RELAY_WIRE_SLOT_WIDTH / 2 + LID_FIT,
                     RELAY_YC + RELAY_WIRE_SLOT_WIDTH / 2 - LID_FIT, WIRE_SLOT_BOTTOM + RELAY_WIRE_SLOT_HEIGHT, top)

        solid = union([plate, lip, tongue] + self.lid_pressers(b))

        cuts = [cylinder(x + BOSS / 2, y + BOSS / 2, top - 1, top + LID_THICKNESS + 1, SCREW_CLEARANCE_DIAMETER)
                for x, y in BOSSES]
        return solid - union(cuts + self.lid_vents())

    def printable_lid(self):
        return self.lid().rotate([180, 0, 0]).translate([0, OUTER_WIDTH, self.top + LID_THICKNESS])


VARIANTS = {
    "": Enclosure(),
    "-airy": Enclosure(airy=True),
    "-pins-down": Enclosure(pins_down=True),
    "-modular": Enclosure(modular=True),
}


def write_stl(solid, path):
    mesh = solid.to_mesh()
    vertices = np.asarray(mesh.vert_properties, dtype=np.float32)[:, :3]
    triangles = vertices[np.asarray(mesh.tri_verts)]
    normals = np.cross(triangles[:, 1] - triangles[:, 0], triangles[:, 2] - triangles[:, 0])
    lengths = np.linalg.norm(normals, axis=1, keepdims=True)
    normals = normals / np.where(lengths == 0, 1, lengths)
    with open(path, "wb") as out:
        out.write(b"Sparkplug enclosure".ljust(80, b" "))
        out.write(struct.pack("<I", len(triangles)))
        for normal, triangle in zip(normals, triangles):
            out.write(struct.pack("<12fH", *normal, *triangle.reshape(-1), 0))


if __name__ == "__main__":
    here = pathlib.Path(__file__).parent
    for suffix, enclosure in VARIANTS.items():
        write_stl(enclosure.base(), here / f"base{suffix}.stl")
        write_stl(enclosure.printable_lid(), here / f"lid{suffix}.stl")
    write_stl(battery_mount(), here / "battery-mount.stl")
    for suffix, enclosure in VARIANTS.items():
        height = enclosure.top + LID_THICKNESS
        print(f"{'standard' if not suffix else suffix[1:]}: {OUTER_LENGTH:.1f} x {OUTER_WIDTH:.1f} x {height:.1f} mm")
