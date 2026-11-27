"""High-back office swivel chair on castors, real size, modelled from four reference photos.

The photos carry no scale, so every dimension below is a typical value for this class of
chair (leatherette executive chair, loop arms, nylon five-star base), not a measurement.
MEASURE YOURS and edit the constants.

World frame: X = left/right, -Y = front, +Z up, floor at z=0, swivel axis = Z axis.

Parts
  base          nylon five-star base, 600 mm over the castor pivots
  castor        5x twin-wheel 50 mm castor, 11 mm stem
  gas lift      50 mm column, 28 mm piston, two telescopic dust covers
  mechanism     tilt plate under the seat + height lever (right-hand side)
  seat          pan + cushion with stitched panel seams
  back          S-curved high back, reclined about 12 deg, panel seams
  arm           2x closed loop arm, bolted under the seat and into the side of the back
"""

import math

import build123d as bd
from cad import model

# ------------------------------------------------------------------ base + castors
SPOKES = 5
PIVOT_R = 300.0            # swivel axis to castor stem
HUB_R = 40.0
HUB_Z = (68.0, 130.0)
WHEEL_R = 25.0             # 50 mm castor wheel
WHEEL_W = 20.0
TRAIL = 22.0               # castor stem to wheel axle
STEM_R = 5.5               # 11 mm stem
STEM_Z = (45.0, 78.0)

# ------------------------------------------------------------------ gas lift
COLUMN_R = 25.0
COLUMN_Z = (75.0, 290.0)
PISTON_R = 14.0
MECH_Z = (357.0, 385.0)    # tilt mechanism under the seat

# ------------------------------------------------------------------ seat
SEAT_W = 510.0
SEAT_D = 490.0
SEAT_Y = -15.0             # seat centre: front edge at y=-260, rear at y=+230
PAN_T = 15.0
SEAT_TOP = 480.0           # floor to top of the cushion
SEAM_X = 95.0              # half width of the centre panel
SEAM_W, SEAM_DEPTH = 3.0, 2.5

# ------------------------------------------------------------------ back (side profile, (y, z))
BACK_FRONT = ((240, 430), (235, 540), (258, 700), (300, 880), (335, 1010), (362, 1100))
BACK_REAR = ((330, 430), (332, 540), (352, 700), (392, 880), (425, 1010), (440, 1090))
BACK_APEX = (408, 1140)
BACK_HALF_W = (246.0, 265.0)   # at the bottom, at the top
BACK_Z = (430.0, 1150.0)
HEAD_SEAM_Z = 890.0

# ------------------------------------------------------------------ arms (side profile, (y, z))
ARM_X = 256.0              # inner face of the loop
ARM_W = 45.0
ARM_T = 30.0               # section of the loop
ARM_FLARE = 4.0            # degrees the loops lean outwards
ARM_LOOP = ((-250, 368), (265, 368), (295, 700), (-250, 665))
ARM_RADII = (140.0, 40.0, 40.0, 140.0)
BACK_BOLTS = ((267, 560), (275, 640))   # arm-to-back bosses, (y, z)

LEATHER = "#1b1b1d"
PLASTIC = "#2b2b2e"
STEEL = "#16161a"


def along_x(radius, length):
    return bd.Cylinder(radius, length, rotation=(0, 90, 0))


# ------------------------------------------------------------------ parts
def base_body():
    side = bd.Plane.XZ * bd.Polygon((30, 72), (PIVOT_R, 60), (PIVOT_R, 84), (30, 126), align=None)
    plan = bd.Polygon((0, -30), (PIVOT_R, -19), (PIVOT_R, 19), (0, 30), align=None)
    spoke = bd.extrude(side, amount=40, both=True) & bd.extrude(plan, amount=200, both=True)
    spoke = spoke + bd.Pos(PIVOT_R, 0, 72) * bd.Cylinder(19, 24)
    spoke = spoke - bd.Pos(PIVOT_R, 0, 65) * bd.Cylinder(STEM_R + 0.5, 30)   # castor socket
    hub_h = HUB_Z[1] - HUB_Z[0]
    body = bd.Pos(0, 0, HUB_Z[0] + hub_h / 2) * bd.Cylinder(HUB_R, hub_h)
    for i in range(SPOKES):
        body = body + bd.Rot(0, 0, -90 + 360 / SPOKES * i) * spoke
    body = body - bd.Pos(0, 0, 100) * bd.Cylinder(COLUMN_R, 100)             # taper bore for the column
    body.label = "base"
    body.color = PLASTIC
    return body


def castor():
    axle = (0, TRAIL, WHEEL_R)
    hood = bd.Pos(*axle) * along_x(WHEEL_R + 4, 52)
    hood = hood + bd.Pos(0, 0, 47) * bd.Cylinder(11, 18)
    for s in (-1, 1):
        hood = hood - bd.Pos(s * 18, TRAIL, WHEEL_R) * along_x(WHEEL_R + 1.5, 30)
    hood = hood - bd.Pos(0, TRAIL, 0) * bd.Box(120, 120, 40)                  # open underneath
    hood = hood + bd.Pos(*axle) * along_x(4, 44)
    stem_h = STEM_Z[1] - STEM_Z[0]
    hood = hood + bd.Pos(0, 0, STEM_Z[0] + stem_h / 2) * bd.Cylinder(STEM_R, stem_h)
    hood.label = "castor_body"
    hood.color = PLASTIC
    parts = [hood]
    wheel = along_x(WHEEL_R, WHEEL_W) - along_x(4, WHEEL_W)
    for s in (-1, 1):
        placed = bd.Pos(s * (4 + WHEEL_W / 2), TRAIL, WHEEL_R) * wheel
        placed.label = "castor_wheel"
        placed.color = "#222224"
        parts.append(placed)
    return bd.Compound(children=parts, label="castor")


def tube(r_out, r_in, z0, z1, label, color):
    h = z1 - z0
    part = bd.Pos(0, 0, z0 + h / 2) * (bd.Cylinder(r_out, h) - bd.Cylinder(r_in, h))
    part.label = label
    part.color = color
    return part


def gas_lift():
    h = COLUMN_Z[1] - COLUMN_Z[0]
    column = bd.Pos(0, 0, COLUMN_Z[0] + h / 2) * bd.Cylinder(COLUMN_R, h)
    column.label = "gas_column"
    column.color = STEEL
    h = MECH_Z[0] - COLUMN_Z[1]
    piston = bd.Pos(0, 0, COLUMN_Z[1] + h / 2) * bd.Cylinder(PISTON_R, h)
    piston.label = "gas_piston"
    piston.color = "#9aa0a6"
    lower = tube(34, 29, HUB_Z[1], 240, "dust_cover_lower", PLASTIC)
    upper = tube(28.5, 25.6, 225, 320, "dust_cover_upper", PLASTIC)
    return bd.Compound(children=[column, piston, lower, upper], label="gas_lift")


def mechanism():
    h = MECH_Z[1] - MECH_Z[0]
    zc = MECH_Z[0] + h / 2
    plate = bd.Pos(0, 0, zc) * bd.Box(170, 230, h)
    plate.label = "tilt_mechanism"
    plate.color = STEEL
    lever = bd.Pos(160, -80, zc) * along_x(5, 150) + bd.Pos(218, -80, zc) * bd.Box(40, 30, 8)
    lever.label = "height_lever"
    lever.color = PLASTIC
    return [plate, lever]


def seat_outline():
    return bd.Pos(0, SEAT_Y) * bd.RectangleRounded(SEAT_W, SEAT_D, 70)


def seat_pan():
    pan = bd.Pos(0, 0, MECH_Z[1]) * bd.extrude(seat_outline(), amount=PAN_T)
    pan.label = "seat_pan"
    pan.color = PLASTIC
    return pan


def seat_cushion():
    z0 = MECH_Z[1] + PAN_T
    cushion = bd.Pos(0, 0, z0) * bd.extrude(seat_outline(), amount=SEAT_TOP - z0)
    cushion = bd.fillet(cushion.edges().group_by(bd.Axis.Z)[-1], 30)          # waterfall edge all round
    zs = SEAT_TOP - SEAM_DEPTH + 5
    for x in (-SEAM_X, SEAM_X):                                               # centre panel seams
        cushion = cushion - bd.Pos(x, SEAT_Y, zs) * bd.Box(SEAM_W, SEAT_D, 10)
    cushion = cushion - bd.Pos(0, -110, zs) * bd.Box(SEAT_W, SEAM_W, 10)      # front panel seam
    cushion.label = "seat_cushion"
    cushion.color = LEATHER
    return cushion


def back_blank():
    with bd.BuildSketch(bd.Plane.YZ) as side:
        with bd.BuildLine():
            bd.Spline(*BACK_FRONT)
            bd.ThreePointArc(BACK_FRONT[-1], BACK_APEX, BACK_REAR[-1])
            bd.Spline(*reversed(BACK_REAR))
            bd.Line(BACK_REAR[0], BACK_FRONT[0])
        bd.make_face()
    with bd.BuildSketch(bd.Plane.XZ) as front:
        (wb, wt), (zb, zt) = BACK_HALF_W, BACK_Z
        bd.Polygon((-wb, zb), (wb, zb), (wt, zt), (-wt, zt), align=None)
        rows = front.vertices().group_by(bd.Axis.Z)
        bd.fillet(rows[-1], 120)                                              # round shoulders
        bd.fillet(rows[0], 40)
    blank = bd.extrude(side.sketch, amount=300, both=True) & bd.extrude(front.sketch, amount=700, both=True)
    return bd.fillet(blank.edges(), 22)                                       # piped cushion edge


def back_cushion(pockets):
    back = back_blank()
    # Seams: a 3 mm skin taken off the front face inside thin slabs.
    slabs = [bd.Pos(x, 300, (470 + HEAD_SEAM_Z) / 2) * bd.Box(SEAM_W, 400, HEAD_SEAM_Z - 470) for x in (-SEAM_X, SEAM_X)]
    slabs.append(bd.Pos(0, 300, HEAD_SEAM_Z) * bd.Box(600, 400, SEAM_W))
    for slab in slabs:
        strip = back & slab
        back = back - (strip - bd.Pos(0, SEAM_DEPTH, 0) * strip)
    for pocket in pockets:
        back = back - pocket
    back.label = "back_cushion"
    back.color = LEATHER
    return back


def arm_right():
    outline = bd.Polygon(*ARM_LOOP, align=None)
    for (y, z), radius in zip(ARM_LOOP, ARM_RADII):
        corner = min(outline.vertices(), key=lambda v: (v.X - y) ** 2 + (v.Y - z) ** 2)
        outline = bd.fillet(corner, radius)
    ring = outline - bd.offset(outline, amount=-ARM_T)
    arm = bd.extrude(bd.Plane.YZ * ring, amount=ARM_W, dir=(1, 0, 0))
    arm = bd.Pos(ARM_X, 0, 0) * bd.fillet(arm.edges(), 9)                      # soft moulded section
    arm = arm.rotate(bd.Axis((ARM_X + 2, 0, MECH_Z[1]), (0, 1, 0)), ARM_FLARE)
    arm = arm + bd.Pos(238.5, 70, 377.5) * bd.Box(47, 140, 15)                # tab bolted under the seat pan
    for y, z in BACK_BOLTS:                                                   # bosses into the side of the back
        arm = arm + bd.Pos(254, y, z) * along_x(11, 36)
    return arm


def arm_pockets():
    pockets = []
    for s in (-1, 1):
        for y, z in BACK_BOLTS:
            pockets.append(bd.Pos(s * 254, y, z) * along_x(11, 36))
    return pockets


# ------------------------------------------------------------------ assembly
@model
def office_chair():
    children = [base_body()]
    wheelset = castor()
    for i in range(SPOKES):
        a = math.radians(-90 + 360 / SPOKES * i)
        placed = bd.Pos(PIVOT_R * math.cos(a), PIVOT_R * math.sin(a), 0) * bd.Rot(0, 0, 40 + 67 * i) * wheelset
        placed.label = "castor"
        children.append(placed)
    children.append(gas_lift())
    lower = bd.Compound(children=children, label="base_assembly")

    right = arm_right()
    left = bd.mirror(right, bd.Plane.YZ)
    right.label, left.label = "arm_right", "arm_left"
    right.color = left.color = PLASTIC
    cushion = seat_cushion()
    back = back_cushion(arm_pockets())
    upper = bd.Compound(children=[*mechanism(), seat_pan(), cushion, back, right, left], label="seat_assembly")

    chair = bd.Compound(children=[lower, upper], label="office_chair")
    box = chair.bounding_box()
    assert abs(box.min.Z) < 0.01, box.min.Z                                   # wheels on the floor
    assert abs(cushion.bounding_box().max.Z - SEAT_TOP) < 0.01                # seat height as specified
    assert 1100 < box.max.Z < 1160, box.max.Z                                 # overall height
    return chair


if __name__ == "__main__":
    office_chair()
