"""A compact wireless mouse, modelled from reference photos (appearance model).

Overall envelope 105 x 68 x 38 mm (assumed: the photos carry no usable scale).
+Y is the front (buttons, wheel), +Z up, the desk is z = 0.
"""

import math

import build123d as bd
from cad import model

LENGTH = 105.0
WIDTH = 68.0
HEIGHT = 38.0

# Stations rear to front: y, half width, crest height, bottom lift.
STATIONS = [
    (-51.0, 10.0, 13.0, 4.0),
    (-47.0, 20.0, 21.0, 1.5),
    (-40.0, 27.5, 28.5, 0.3),
    (-28.0, 32.5, 35.0, 0.0),
    (-14.0, 34.0, 38.0, 0.0),
    (0.0, 33.5, 36.5, 0.0),
    (15.0, 31.5, 31.5, 0.0),
    (30.0, 29.0, 25.0, 0.0),
    (42.0, 25.5, 19.5, 0.5),
    (49.0, 19.0, 15.5, 2.0),
    (51.5, 10.0, 12.5, 4.5),
]
REAR_TIP = (0.0, -LENGTH / 2, 8.0)
FRONT_TIP = (0.0, LENGTH / 2, 8.5)

SPLINE_FIT = 68.0 / 72.93   # the side spline bulges past its control points
SHELL_SCALE = 0.94         # inner body, for the cover and grip thickness
COVER_RX, COVER_RY, COVER_Y = 29.0, 50.0, 5.0
SEAM = 0.5

WHEEL_Y = 27.0
WHEEL_R = 11.5
WHEEL_W = 7.0
WHEEL_PROUD = 2.5
SLOT_W, SLOT_L = 9.0, 25.0

FOOT_T = 0.6


def section(y, a, h, z0):
    rise = h - z0
    a = a * SPLINE_FIT
    pts = [
        (0.8 * a, y, z0),
        (a, y, z0 + 0.30 * rise),
        (0.78 * a, y, z0 + 0.80 * rise),
        (0.0, y, h),
        (-0.78 * a, y, z0 + 0.80 * rise),
        (-a, y, z0 + 0.30 * rise),
        (-0.8 * a, y, z0),
    ]
    top = bd.Spline(*pts, tangents=[(1, 0, 0.7), (1, 0, -0.7)])
    return bd.Wire([top, bd.Line(pts[-1], pts[0])])


def crest_height(y):
    for (y0, _, h0, _), (y1, _, h1, _) in zip(STATIONS, STATIONS[1:]):
        if y0 <= y <= y1:
            return h0 + (h1 - h0) * (y - y0) / (y1 - y0)
    raise ValueError(y)


def body_solid():
    wires = [section(*s) for s in STATIONS]
    return bd.Solid.make_loft([bd.Vertex(*REAR_TIP), *wires, bd.Vertex(*FRONT_TIP)])


def cover_prism(grow=0.0):
    face = bd.Pos(0, COVER_Y, 6) * bd.Ellipse(COVER_RX + grow, COVER_RY + grow)
    return bd.extrude(face, 60)


def wheel_part(zc):
    wheel = bd.Cylinder(WHEEL_R, WHEEL_W).rotate(bd.Axis.Y, 90)
    groove = bd.Cylinder(WHEEL_R + 1, 0.8).rotate(bd.Axis.Y, 90) - bd.Cylinder(
        WHEEL_R - 0.6, 0.8
    ).rotate(bd.Axis.Y, 90)
    notches = []
    count = 36
    for i in range(count):
        ang = 360.0 * i / count
        notch = bd.Pos(0, WHEEL_R, 0) * bd.Box(WHEEL_W + 1, 1.2, 0.9)
        notches.append(notch.rotate(bd.Axis.X, ang))
    wheel = wheel - groove - notches
    return bd.Pos(0, WHEEL_Y, zc) * wheel


def under_pad(outline, body):
    """A glide pad: the part of a prism that hangs below the body."""
    prism = bd.extrude(bd.Pos(0, 0, -FOOT_T) * outline, FOOT_T + 6)
    pad = prism - body
    return min(pad.solids(), key=lambda s: s.center().Z)


def build_mouse():
    body = body_solid()
    inner = body.scale(SHELL_SCALE)
    skin = body - inner

    # Top cover: both buttons and the palm rest in one panel.
    cover = (body & cover_prism()) - inner
    pocket = cover_prism(SEAM) - inner

    # Rubber side grips.
    grip_prism = bd.extrude(
        bd.Plane.YZ.offset(-45) * bd.Pos(-8, 12) * bd.Ellipse(30, 8.5), 90
    )
    grips_all = (skin & grip_prism) - bd.Pos(0, 0, 20) * bd.Box(44, 120, 60) - pocket
    grip_solids = sorted(grips_all.solids(), key=lambda s: s.center().X)
    grip_left, grip_right = grip_solids[0], grip_solids[-1]

    # Scroll wheel and its slot; the button split runs through it.
    wheel_zc = crest_height(WHEEL_Y) + WHEEL_PROUD - WHEEL_R
    slot = bd.Pos(0, WHEEL_Y, 30) * bd.Box(SLOT_W, SLOT_L, 50)
    split = bd.Pos(0, 28, 30) * bd.Box(SEAM, 60, 50)
    cover = cover - slot - split
    wheel = wheel_part(wheel_zc)

    # Underside: glide pads, sensor window, power switch, battery door seam.
    feet = [
        under_pad(bd.Pos(-15, 37) * bd.Circle(4.5), body),
        under_pad(bd.Pos(15, 37) * bd.Circle(4.5), body),
        under_pad(
            bd.Pos(0, -29) * bd.Ellipse(23, 13) - bd.Pos(0, -22) * bd.Ellipse(30, 13),
            body,
        ),
    ]
    sensor = bd.extrude(bd.Pos(5, -4, -1) * bd.SlotOverall(8, 5, rotation=90), 4)
    switch_slot = bd.extrude(bd.Pos(5, -16, -1) * bd.SlotOverall(11, 4.5), 2.2)
    knob = bd.Pos(7, -16, 0.7) * bd.Box(4, 3, 1.0)
    door = bd.Pos(-13, -12) * bd.RectangleRounded(22, 30, 2.5)
    door_seam = bd.extrude(
        bd.Pos(0, 0, -1) * (door - bd.offset(door, -0.4)), 1.5
    )

    base = (
        body - pocket - grip_left - grip_right
        - (bd.Pos(0, WHEEL_Y, 30) * bd.Box(SLOT_W, SLOT_L, 50))
        - sensor - switch_slot - door_seam
    )
    base = max(base.solids(), key=lambda s: s.volume)

    parts = {
        "base": (base, "#1b1b1d"),
        "top_cover": (cover, "#2b2b2e"),
        "grip_left": (grip_left, "#111112"),
        "grip_right": (grip_right, "#111112"),
        "wheel": (wheel, "#0c0c0c"),
        "switch": (knob, "#3c3c40"),
        "foot_front_left": (feet[0], "#444448"),
        "foot_front_right": (feet[1], "#444448"),
        "foot_rear": (feet[2], "#444448"),
    }
    children = []
    for label, (shape, color) in parts.items():
        shape.label = label
        shape.color = color
        children.append(shape)

    size = body.bounding_box().size
    assert abs(size.Y - LENGTH) < 1.0, size
    assert abs(size.X - WIDTH) < 1.5, size
    assert abs(size.Z - HEIGHT) < 1.0, size

    return bd.Compound(label="mouse", children=children)


@model
def mouse():
    return build_mouse()


if __name__ == "__main__":
    mouse()
