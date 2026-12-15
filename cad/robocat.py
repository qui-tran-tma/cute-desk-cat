"""Robo Cat: an original robot-cat desk figure, about 130 mm tall, FDM printed in PLA (two colours optional).

A round TFT is the whole face, pat the flat hatch on top of the head, it talks from a speaker in the back of the head.
Original design: rounded drum-front head with cat ears, flat touch hatch, egg body with chest buttons.

Electronics (MEASURED unless noted)
  GC9A01 1.28" round TFT, 7 pin (no BL): PCB 38.5, tab 24 x 12 with two M2 holes (hole spots ESTIMATED)
  TTP223 touch module glued under the hatch (1.2 mm of PLA above it)
  2535 speaker 25 x 35 x 6 in head_back, cone to the back grille, lead out its -X short side (3 mm notch)
  ESP32-C3 board 24.5 x 18 x 4, upright in the pedestal, USB-C pointing down: lid off to plug in
  TP4056 USB-C charger 18 x 11 x 4, back-left, its USB-C is the only port outside (left side)
  LiPo 40 x 30 x 6 taped under the pedestal's top plate, lead out a 6 mm corner gap (ASSUMED size)
  MAX98357A amp on edge, SS12D00 slide switch (front-left)

World frame: +Z up, face looks to -Y, desk at z = 0. Stick-on rubber feet (3 mm) under the lid.

Joints
  head_front -> head_back  tongue (0.2 mm clearance) + snap hook through the touch cage's front wall at the top
                           + one M2 x 8 up through head_front's floor into head_back's tab (hidden by the body)
  head -> body             collar in the neck hole + one M2 x 10 driven up from inside the body (before the body
                           goes on the base), into a post in head_back's floor: hidden
  body -> base             2x ST2.9 up through the top plate from inside the pedestal
  lid -> base              3x ST2.9 (the lid carries nothing)

Check: cad model dfm "$ID" --process printing --technology fdm --material pla
"""

import math

import build123d as bd
from cad import model

from enclosure import BOSS_HOLE_R, FIT, SCREW_CLEAR_R, TTP_L, TTP_T, TTP_W, box, pla

BLUE = "#3d7fd1"
HEAD_C = "#f4efe6"     # cream
ACCENT = "#e8743b"     # orange: ears + body
DARK = "#333a44"

# ------------------------------------------------------------------ head: rounded front drum + egg back
HX, HY, HZ = 34.0, 30.0, 28.0      # 68 wide, 56 tall; back is an ellipsoid 30 deep, front an elliptic drum
HC = 98.0                          # head centre height: head spans z 70 .. 126
T = 2.0                            # wall
FACE_Y = -21.0                     # flat face plane
FACE_R = 5.0                       # round-over where the face meets the drum
SPLIT_Y = -10.0                    # head_front | head_back
LAP = 2.0                          # tongue of head_front into head_back
HATCH_Z = 124.6                    # flat touch hatch on top of the head
HATCH_T = 1.2                      # PLA over the TTP223

# GC9A01 1.28" module, measured: round PCB 38.5, tab 24 wide reaching 12 below the circle (MEASURE glass/holes)
WIN_D = 33.4                       # window (active area 32.4)
RECESS, RECESS_R = 1.5, 18.2       # shallow bezel recess in front of the lip
LIP = 1.2                          # face wall in front of the glass
GLASS_D, GLASS_T = 37.0, 2.2
PCB_D, PCB_T = 38.5, 1.6
TAB_W = 24.0
TAB_END = 27.0                     # tab's far edge from the display centre
TAB_HOLES = [(21.0, -10.0), (21.0, 10.0)]   # M2 holes in the tab, (along tab, across) from the centre (ESTIMATED)
FACE_ZC = HC                       # window centre; the tab points to +X (viewer's right): rotate 90 deg in firmware
LIP_Y = FACE_Y + RECESS
GLASS_Y = LIP_Y + LIP
PCB_Y = GLASS_Y + GLASS_T
PCB_BACK = PCB_Y + PCB_T

# neck
NECK_R = 8.0                       # body collar outer radius
NECK_HOLE_R = NECK_R + 0.25
BORE_R = 5.5                       # wire bore through body and collar
COLLAR_TOP = 79.0

# ears
EAR_X, EAR_Y = 17.0, 2.0
EAR_TILT = 20.0
EAR_W, EAR_H, EAR_T, EAR_TIP_R = 20.0, 14.0, 5.0, 3.0
PEG = (7.0, 3.0, 7.0)              # along ear x, along y, length down

# ------------------------------------------------------------------ base / pedestal
FOOT = 3.0                         # rubber feet under the lid
BR = 38.0                          # outer radius (76 mm)
BW = 2.0                           # wall
B_IN = BR - BW                     # 36
B_TOP = 32.0
TOP_T = 2.5
P_Z = B_TOP - TOP_T                # underside of the top plate: every board hangs from here
LID_T = 2.0
LID_R = B_IN - FIT
LID_TOP = FOOT + LID_T             # 5
BOSS_R = 3.0
LID_SCREWS = [(32.3, a) for a in (125.0, 215.0, 330.0)]   # (radius, angle deg)
BODY_SCREWS = [(-6.0, 12.5), (6.0, 12.5)]

# boards under the top plate, component side down (MEASURE YOURS)
ESP_W, ESP_L, ESP_T = 18.0, 24.5, 1.6   # MEASURED 24.5 x 18, 4 thick over its parts
ESP_PARTS = 2.4                    # parts side of the board (toward -Y)
ESP_PY = 23.0                      # board plane (PCB back face), the board stands upright, USB-C down
HANG = 1.5                         # standoff between the plate and a board's back
USB_W, USB_H = 8.94, 3.2           # USB-C receptacle
PLUG_W, PLUG_H = 12.0, 7.0         # cable overmould room in the wall
TP_L, TP_W, TP_T, TP_USB_H = 18.0, 11.0, 1.0, 3.0   # MEASURED 18 x 11 x 4 (PCB + USB-C)
TP_CY = 12.0                       # back-left, USB-C out the left wall
STACK_CY = -14.0                   # battery against the plate, speaker hung under it, firing down
BAT = (40.0, 30.0, 6.0)            # x, y, thickness
BAT_LEAD = 6.0                     # free corner for the lead
SPK = (25.0, 35.0, 9.5)            # x, y, height (turned so its ends reach past the battery)
SPK_Z1 = P_Z - BAT[2] - 0.5        # speaker top
AMP = (19.3, 17.8)                 # MAX98357A standing on edge: along y, height
AMP_X, AMP_Y0 = 25.0, 0.0          # board plane, near end
SW_L, SW_D, SW_H = 8.6, 3.6, 3.5
SW_LEVER = (4.6, 2.2)              # along the wall, height
SW_ANG = 195.0
SW_TRAVEL = 2.0

def ellipsoid(rx, ry, rz, c=(0, 0, 0)):
    return bd.Pos(*c) * bd.scale(bd.Sphere(1.0), by=(rx, ry, rz))


def cyl(r, z0, z1, x=0.0, y=0.0):
    return bd.Pos(x, y, z0) * bd.Cylinder(r, z1 - z0, align=(bd.Align.CENTER, bd.Align.CENTER, bd.Align.MIN))


def ycyl(r, y0, y1, x=0.0, z=0.0):
    """Cylinder along Y from y0 to y1."""
    y0, y1 = sorted((y0, y1))
    return bd.Pos(x, y0, z) * bd.Rot(-90, 0, 0) * bd.Cylinder(r, y1 - y0, align=(bd.Align.CENTER, bd.Align.CENTER, bd.Align.MIN))


def polar(r, a):
    return r * math.cos(math.radians(a)), r * math.sin(math.radians(a))


def solid(shape, label, color=BLUE):
    if isinstance(shape, bd.ShapeList):
        shape = bd.Compound(shape)
    shape.label = label
    shape.material = pla()
    shape.color = color          # after the material: its setter overwrites the colour
    return shape


# ================================================================== head
def ecyl(rx, rz, y0, y1, fillet=0.0):
    """Elliptic drum along Y round the head axis, front edge (y0) rounded over.
    Built round (radius rz) and filleted while it is a true circle, then stretched along X."""
    c = ycyl(rz, y0, y1)
    if fillet:
        c = c.fillet(fillet, c.edges().filter_by(lambda e: abs(e.center().Y - y0) < 0.01))
    return bd.Pos(0, 0, HC) * bd.scale(c, by=(rx / rz, 1.0, 1.0))


def head_solid(r, ry, y0, fillet):
    """Round drum (radius r, face at y0, front edge rounded) + egg back (r x ry), joined while both are solids of
    revolution about Y, then stretched along X to the head's width. Centre at (0, 0, HC)."""
    drum = ycyl(r, y0, 0.0)
    drum = drum.fillet(fillet, drum.edges().filter_by(lambda e: abs(e.center().Y - y0) < 0.01))
    quarter = bd.make_face(bd.Ellipse(r, ry).edges()[0]) & bd.Rectangle(r, ry, align=(bd.Align.MIN, bd.Align.MIN))
    back = bd.revolve(quarter, bd.Axis.Y)
    return bd.Pos(0, 0, HC) * bd.scale(drum + back, by=(HX / HZ, 1.0, 1.0))


def head_outer():
    return head_solid(HZ, HY, FACE_Y, FACE_R) - box(-50, 50, -50, 50, HATCH_Z, 200)


def head_cavity():
    return head_solid(HZ - T, HY - T, FACE_Y + T, FACE_R - T) - box(-50, 50, -50, 50, HATCH_Z - HATCH_T, 200)


def ear_frame(s: int):
    """Location of ear s: origin on the head surface, local +Z out of the head, tilted outward."""
    x = s * EAR_X
    z = HC + HZ * math.sqrt(1 - (EAR_X / HX) ** 2 - (EAR_Y / HY) ** 2)
    return bd.Pos(x, EAR_Y, z) * bd.Rot(0, s * EAR_TILT, 0)


def ear_socket(s: int):
    px, py, pl = PEG
    return ear_frame(s) * box(-px / 2 - FIT, px / 2 + FIT, -py / 2 - FIT, py / 2 + FIT, -pl - 1.0, 1.0)


def head_shell():
    shell = head_outer() - head_cavity()
    # display sleeve round the PCB, with a slot for its tab (+X) and two M2 posts under the tab's holes
    z = FACE_ZC
    sleeve = ycyl(PCB_D / 2 + 1.6, FACE_Y, PCB_BACK + 1.5, z=z)
    for hx, hz in TAB_HOLES:
        sleeve += ycyl(2.5, FACE_Y, PCB_Y, x=hx, z=z + hz)
    shell += sleeve & head_outer()
    shell -= ycyl(RECESS_R, FACE_Y - 1, LIP_Y, z=z)                       # bezel recess
    shell -= ycyl(WIN_D / 2, FACE_Y - 1, GLASS_Y, z=z)                    # window through the lip
    shell -= ycyl(GLASS_D / 2 + FIT, GLASS_Y, PCB_Y, z=z)                 # glass
    shell -= box(GLASS_D / 2 - 1.0, PCB_D / 2 + 2.0, GLASS_Y, PCB_Y, z - 8.0, z + 8.0)   # flex fold at the tab, through the sleeve
    shell -= ycyl(PCB_D / 2 + FIT, PCB_Y, PCB_BACK + 5, z=z)              # PCB
    shell -= box(0.0, TAB_END + 0.5, PCB_Y, PCB_BACK + 5, z - TAB_W / 2 - 0.5, z + TAB_W / 2 + 0.5)  # tab
    for hx, hz in TAB_HOLES:
        shell -= ycyl(0.8, PCB_Y - 4.0, PCB_Y + 0.1, x=hx, z=z + hz)      # M2 x 6 self-tap pilot
    # TTP223 cage under the hatch (glue the module in, pad side up)
    cw, cl = TTP_W + 2 * FIT, TTP_L + 2 * FIT
    zc = HATCH_Z - HATCH_T
    cage = box(-cw / 2 - 1.2, cw / 2 + 1.2, -cl / 2 - 1.2, cl / 2 + 1.2, zc - 3.0, zc + 0.1)
    cage -= box(-cw / 2, cw / 2, -cl / 2, cl / 2, zc - 4.0, zc)
    shell += cage & head_outer()
    shell -= box(-cw / 2, cw / 2, -cl / 2, cl / 2, zc - 4.0, zc)
    # neck hole and ear sockets
    shell -= cyl(NECK_HOLE_R, HC - HZ - 1, HC - HZ + 8)
    for s in (-1, 1):
        shell -= ear_socket(s)
    return shell


TONGUE_CLEAR = 0.2                 # per side, tongue to head_back's inner wall
# top hook: arm from head_front's ceiling, through a window in the touch cage's front wall, barb behind it
HOOK_W = 5.0
HOOK_Z0, HOOK_T = 119.5, 1.2       # arm underside, thickness
HOOK_ROOT_Y = -16.0                # post down from the ceiling
CAGE_FRONT_Y = -(TTP_L / 2 + FIT)  # inner face of the cage's front wall (-7.75)
WIN_Z0, WIN_Z1 = 119.3, 120.9      # window the arm passes through
BARB_Z1 = 121.3                    # barb top: 0.4 above the window, the catch
# bottom screw: under the head, hidden by the body once the head sits on it
HSPK = (35.0, 6.0, 25.0)            # speaker in the head: across, thick (cone to +Y), tall (MEASURED 25 x 35 x 6)
HSPK_Y0 = 13.0                     # its front face
SPK_CABLE = 3.0                    # lead exits the -X short side
NECK_SCREW = (0.0, 10.6)           # head-to-body M2 x 10, driven up from inside the body (hidden)
SCREW_Y = -11.5                    # in head_front's floor, in front of the neck hole
TAB_Z1 = 76.5                      # top of head_back's screw tab (under the display sleeve)


def lap_tongue(clear):
    """Ring just inside the drum wall at the split plane: head_front's tongue into head_back."""
    k = HX / HZ                                   # the head is built round, then stretched by k along X
    ro = HZ - T - clear
    ring = ecyl(k * ro, ro, SPLIT_Y - 0.5, SPLIT_Y + LAP)
    ring -= ecyl(k * (ro - 1.2), ro - 1.2, SPLIT_Y - 1, SPLIT_Y + LAP + 1)
    ring -= box(-5.0, 5.0, -50, 50, 0, HC - 15)   # gap at the bottom for head_back's screw tab
    return ring & box(-50, 50, -50, 50, 0, HATCH_Z - HATCH_T - 4.5)


def top_hook():
    hw = HOOK_W / 2
    post = box(-hw, hw, HOOK_ROOT_Y, HOOK_ROOT_Y + 1.5, HOOK_Z0, HATCH_Z) & head_outer()
    arm = box(-hw, hw, HOOK_ROOT_Y, CAGE_FRONT_Y + 0.15, HOOK_Z0, HOOK_Z0 + HOOK_T)
    y0 = CAGE_FRONT_Y + 0.15                      # catch face, just behind the wall
    barb = bd.extrude(
        bd.Plane.YZ * bd.Polygon((y0, HOOK_Z0), (y0, BARB_Z1), (y0 + 0.4, BARB_Z1), (y0 + 1.6, HOOK_Z0), align=None),
        amount=hw, both=True)
    return post + arm + barb


def head_front_body():
    s = head_shell() & box(-50, 50, -50, SPLIT_Y, 0, 200)
    s += lap_tongue(TONGUE_CLEAR)
    # root: joins the tongue to head_front's wall just in front of the split
    k = HX / HZ
    root = ecyl(k * (HZ - T + 1.0), HZ - T + 1.0, SPLIT_Y - 1.5, SPLIT_Y - 0.3)
    root -= ecyl(k * (HZ - T - TONGUE_CLEAR - 1.2), HZ - T - TONGUE_CLEAR - 1.2, SPLIT_Y - 2, SPLIT_Y + 1)
    root -= box(-5.0, 5.0, -50, 50, 0, HC - 15)
    s += root & box(-50, 50, -50, 50, 0, HATCH_Z - HATCH_T - 4.5)
    s += top_hook()
    # M2 screw up through the floor into head_back's tab, counterbored from below
    s -= cyl(1.15, HC - HZ - 2, HC - HZ + 6, 0, SCREW_Y)
    s -= cyl(2.2, HC - HZ - 2, HC - HZ + 1.0, 0, SCREW_Y)
    return solid(s, "head_front", HEAD_C)


def head_back_body():
    s = head_shell() & box(-50, 50, SPLIT_Y, 50, 0, 200)
    # catch wall: the touch cage's front wall carried down, with the hook's window
    cw = TTP_W / 2 + FIT + 1.2
    catch = box(-cw, cw, CAGE_FRONT_Y - 1.2, CAGE_FRONT_Y, WIN_Z0 - 1.0, HATCH_Z - HATCH_T + 0.1)
    s += catch
    s -= box(-HOOK_W / 2 - 0.3, HOOK_W / 2 + 0.3, CAGE_FRONT_Y - 2, CAGE_FRONT_Y + 0.01, WIN_Z0, WIN_Z1)   # window
    # screw tab: rises from the floor between the split and the neck hole, reaches forward over head_front's floor
    floor_z = HC - (HZ - T)
    tab = box(-4.0, 4.0, SPLIT_Y, -NECK_HOLE_R - 0.3, floor_z - 1.0, TAB_Z1)
    tab += box(-4.0, 4.0, SCREW_Y - 3.0, SPLIT_Y + 0.01, floor_z + 0.5, TAB_Z1)
    s += tab - cyl(NECK_HOLE_R, 0, 200)
    s -= cyl(0.8, floor_z + 0.1, floor_z + 5.5, 0, SCREW_Y)       # M2 x 8 self-tap pilot
    # post for the head-to-body screw
    nx, ny = NECK_SCREW
    post = cyl(2.2, HC - HZ - 1, HC - HZ + 9.0, nx, ny) & head_outer()
    s += post - cyl(NECK_HOLE_R, 0, 200)
    s -= cyl(0.8, HC - HZ - 2, HC - HZ + 7.5, nx, ny)
    # speaker: stands in two side rails, cone to the back, pushed against stop lips (hot glue), grille behind it
    sx, sz = HSPK[0] / 2, HSPK[2] / 2
    y0, y1 = HSPK_Y0, HSPK_Y0 + HSPK[1]
    for k in (-1, 1):
        rail = box(k * (sx + FIT), k * 40, y0 - 1.0, y1 + 1.5, HC - sz - 1.5, HC + sz)
        rail += box(k * (sx - 2.0), k * (sx + FIT), y1 + FIT, y1 + 1.5, HC - sz - 1.5, HC + sz)      # stop lip behind
        s += rail & head_outer()
    s -= box(-sx - FIT - SPK_CABLE, -sx + 0.01, y0 - 1.5, y1 + 2.0, HC - 6.0, HC + 6.0)   # room for the lead (-X short side)
    s += box(-sx, sx, y0 - 1.0, y1 + 1.5, HC - sz - 1.5 - FIT, HC - sz - FIT)                     # ledge under it
    for i in range(-5, 6):
        for j in range(-3, 4):
            if (i * 3.0 / 15.0) ** 2 + (j * 3.0 / 10.0) ** 2 <= 1.0:
                s -= ycyl(1.0, y1 + 1.6, HY + 2, x=i * 3.0, z=HC + j * 3.0)
    return solid(s, "head_back", HEAD_C)


def ear_local():
    """Right ear in its own frame (base on the head, +Z up the ear)."""
    return ear_frame(1).inverse() * ear_body(1)


def ear_body(s: int):
    tri = bd.Polygon((-EAR_W / 2, -6.0), (EAR_W / 2, -6.0), (EAR_W / 2, 0.0), (0.0, EAR_H), (-EAR_W / 2, 0.0), align=None)
    face = tri.faces()[0]
    tip = [v for v in face.vertices() if v.Y > EAR_H - 0.1]
    face = face.fillet_2d(EAR_TIP_R, tip)
    # face is in XY; stand it up into the ear's XZ plane, EAR_T thick along Y
    prism = bd.Rot(90, 0, 0) * bd.extrude(face, amount=EAR_T / 2, both=True)
    px, py, pl = PEG
    peg = box(-px / 2, px / 2, -py / 2, py / 2, -pl, 0.5)
    ear = ear_frame(s) * prism - head_outer()
    ear += ear_frame(s) * peg
    return solid(ear, f"ear.{'L' if s < 0 else 'R'}", ACCENT)


# ================================================================== body
BODY_PTS = [(19.0, B_TOP), (21.5, 38.0), (22.0, 46.0), (20.0, 56.0), (15.5, 66.0), (13.5, 73.0)]


def revolve_profile(pts):
    sk = bd.Polyline((0, pts[0][1]), pts[0]) + bd.Spline(*pts) + bd.Polyline(pts[-1], (0, pts[-1][1]), (0, pts[0][1]))
    face = bd.make_face(bd.Wire(sk.edges()) if hasattr(sk, "edges") else sk)
    return bd.revolve(bd.Plane.XZ * face, bd.Axis.Z)


def body_r_at(z):
    """Approximate outer radius at height z (linear between profile points)."""
    for (r0, z0), (r1, z1) in zip(BODY_PTS, BODY_PTS[1:]):
        if z0 <= z <= z1:
            return r0 + (r1 - r0) * (z - z0) / (z1 - z0)
    raise ValueError(z)


def body_body():
    outer = revolve_profile(BODY_PTS)
    # feet: rounded toes poking out the front
    for s in (-1, 1):
        outer += ellipsoid(8.0, 11.0, 6.0, (s * 10.0, -10.0, B_TOP)) & box(-40, 40, -40, 40, B_TOP, 60)
    # stubby arms
    for s in (-1, 1):
        outer += bd.Pos(s * 19.5, -2.0, 50.0) * bd.Rot(0, s * -28.0, 0) * ellipsoid(5.0, 5.5, 10.0)
    # chest buttons (robot, no pocket)
    for x in (-4.5, 4.5):
        outer += bd.Pos(x, -(body_r_at(52.0) - 1.0), 52.0) * bd.Sphere(2.4)
    outer -= head_outer()                               # top conforms to the head
    outer += cyl(NECK_R, 66.0, COLLAR_TOP)
    inner = revolve_profile([(17.0, B_TOP), (19.5, 38.0), (20.0, 46.0), (18.0, 54.0), (14.0, 61.0), (9.0, 67.0), (BORE_R, 68.5)])
    inner = inner + cyl(BORE_R, 60.0, COLLAR_TOP + 1)   # sloped ceiling, no flat bridge
    body = outer - inner
    # head-to-body screw: clearance up through the shoulder, counterbore from inside
    nx, ny = NECK_SCREW
    body -= cyl(1.15, 55.0, 80.0, nx, ny)
    body -= cyl(2.3, 50.0, 66.5, nx, ny)
    # screw bosses inside the foot for the pedestal screws (from below, inside the base)
    for x, y in BODY_SCREWS:
        boss = cyl(BOSS_R, B_TOP, B_TOP + 9.0, x, y) + box(x - 1.2, x + 1.2, y, y + 12.0, B_TOP, B_TOP + 9.0)   # rib to the wall
        boss = boss & revolve_profile(BODY_PTS)
        body += boss
        body -= cyl(BOSS_HOLE_R, B_TOP - 1, B_TOP + 8.0, x, y)
    return solid(body, "body", ACCENT)


# ================================================================== base (pedestal)
# Everything hangs under the top plate (component side down); the lid is a plain cover with the speaker grille.
ESP_Z1 = P_Z + 0.4                           # board top sits in a 0.5 mm pocket in the plate
ESP_Z0 = ESP_Z1 - ESP_L                      # USB-C end, just above the lid
TP_PCB_Z0 = P_Z - HANG - TP_T
TP_USB_Z = TP_PCB_Z0 - TP_USB_H / 2
SW_Z1 = P_Z - 1.0                            # switch body top
SW_Z = SW_Z1 - SW_H / 2
TP_X0 = -math.sqrt(B_IN ** 2 - (TP_CY + USB_W / 2) ** 2) + 0.6   # TP4056 USB edge, just inside the wall


def wall_hole(angle, w, h, zc):
    """Stadium hole through the wall, centred on angle and height zc."""
    slot = bd.extrude(bd.SlotCenterToCenter(max(w - h, 0.01), h), amount=BW + 4)
    return bd.Rot(0, 0, angle) * bd.Pos(B_IN - 2, 0, zc) * bd.Rot(0, 90, 0) * bd.Rot(0, 0, 90) * slot


def hang_rails(x0, x1, y0, y1, pcb_z0, along, pcb_t=ESP_T):
    """Two rails hanging from the plate with lips under a board's long edges; the board slides in along `along`."""
    out = []
    lo, hi = pcb_z0 - 0.2 - 1.0, P_Z + 0.1
    if along == "y":
        for s, xe in ((-1, x0), (1, x1)):
            wall = box(xe + s * FIT, xe + s * (FIT + 1.2), y0, y1, lo, hi)
            lip = box(xe - s * 0.8, xe + s * (FIT + 1.2), y0, y1, lo, pcb_z0 - 0.2)
            stop = box(xe - s * 1.2, xe + s * FIT, y0, y1, pcb_z0 + ESP_T, hi)          # standoff strip
            out += [wall, lip, stop]
    else:
        for s, ye in ((-1, y0), (1, y1)):
            wall = box(x0, x1, ye + s * FIT, ye + s * (FIT + 1.2), lo, hi)
            lip = box(x0, x1, ye - s * 0.8, ye + s * (FIT + 1.2), lo, pcb_z0 - 0.2)
            stop = box(x0, x1, ye - s * 1.2, ye + s * FIT, pcb_z0 + pcb_t, hi)
            out += [wall, lip, stop]
    return out


def base_body():
    b = cyl(BR, FOOT, B_TOP) - cyl(B_IN, FOOT - 1, P_Z)
    b = b.fillet(2.0, b.edges().filter_by(bd.GeomType.CIRCLE).sort_by(bd.Axis.Z)[-1:])
    inside = cyl(B_IN + 0.5, 0, 50)
    feats = []
    for r, a in LID_SCREWS:
        x, y = polar(r, a)
        feats.append(cyl(BOSS_R, LID_TOP, P_Z + 0.1, x, y))
    # ESP32-C3 upright in two edge guides, USB-C pointing down at the lid: lid off, plug in from below
    for k in (-1, 1):
        g = box(k * (ESP_W / 2 - 1.5), k * (ESP_W / 2 + FIT + 1.5), ESP_PY - ESP_T - FIT - 1.5, ESP_PY + FIT + 1.5, ESP_Z0 + 6.0, P_Z + 0.1)
        g -= box(k * (ESP_W / 2 - 2.0), k * (ESP_W / 2 + FIT), ESP_PY - ESP_T - FIT, ESP_PY + FIT, ESP_Z0, P_Z + 1)   # edge slot
        feats.append(g)
    # TP4056: rails along X, USB-C out the left
    feats += hang_rails(TP_X0 + 7.8, TP_X0 + TP_L, TP_CY - TP_W / 2, TP_CY + TP_W / 2, TP_PCB_Z0, "x", TP_T)   # clear of the USB-C shell
    # battery fence (tape the cell to the plate inside it)
    bx, by = BAT[0] / 2 + 0.3, BAT[1] / 2 + 0.3
    fence = box(-bx - 1.2, bx + 1.2, STACK_CY - by - 1.2, STACK_CY + by + 1.2, P_Z - 3.0, P_Z + 0.1)
    fence -= box(-bx, bx, STACK_CY - by, STACK_CY + by, P_Z - 4.0, P_Z + 1)
    # 6 mm gap at the -X small side's back corner for the LiPo lead (runs to the TP4056)
    cx, cy = -BAT[0] / 2, STACK_CY + BAT[1] / 2
    fence -= box(cx - 2.0, cx + BAT_LEAD, cy - BAT_LEAD, cy + 2.0, P_Z - 4.0, P_Z + 1)
    feats.append(fence)
    # MAX98357A standing on edge in two slotted guides
    for ye, s in ((AMP_Y0, -1), (AMP_Y0 + AMP[0], 1)):
        g = box(AMP_X - 0.8 - FIT - 1.4, AMP_X + 0.8 + FIT + 1.4, ye - s * 2.0, ye + s * 1.4, P_Z - 12.0, P_Z + 0.1)
        g -= box(AMP_X - 0.8 - FIT, AMP_X + 0.8 + FIT, ye - s * 2.5, ye + s * FIT, P_Z - 13.0, P_Z - 0.0)
        feats.append(g)
    # switch frame
    fl, fd = SW_L + 2 * FIT, SW_D + 2 * FIT
    sw = box(-fd / 2 - 1.2, fd / 2 + 1.2, -fl / 2 - 1.2, fl / 2 + 1.2, SW_Z1 - SW_H - 1.0, P_Z + 0.1)
    sw -= box(-fd / 2, fd / 2 + 3.0, -fl / 2, fl / 2, SW_Z1 - SW_H - 2.0, SW_Z1)
    feats.append(bd.Rot(0, 0, SW_ANG) * bd.Pos(B_IN - SW_D / 2 - 0.3, 0, 0) * sw)
    for f in feats:
        b += f & inside
    for r, a in LID_SCREWS:
        x, y = polar(r, a)
        b -= cyl(BOSS_HOLE_R, LID_TOP - 1, LID_TOP + 8.0, x, y)
    # ESP32's USB-C stays hidden: no hole (lid off + slide the board out of its rails to flash, or OTA)
    slot = bd.extrude(bd.SlotCenterToCenter(PLUG_W - PLUG_H, PLUG_H), amount=8.0)
    b -= bd.Pos(TP_X0 + 1.0, TP_CY, TP_USB_Z) * bd.Rot(0, -90, 0) * bd.Rot(0, 0, 90) * slot   # charger USB-C, along -X
    b -= bd.Rot(0, 0, SW_ANG) * box(B_IN - 3.0, BR + 1, -(SW_LEVER[0] / 2 + SW_TRAVEL + 0.3), SW_LEVER[0] / 2 + SW_TRAVEL + 0.3,
                                    SW_Z - SW_LEVER[1] / 2 - 0.3, SW_Z + SW_LEVER[1] / 2 + 0.3)
    b -= box(-ESP_W / 2 - FIT, ESP_W / 2 + FIT, ESP_PY - ESP_T - FIT, ESP_PY + FIT, P_Z - 1, ESP_Z1 + 0.1)   # board pocket
    b -= cyl(BORE_R, P_Z - 1, B_TOP + 1)                     # wires to the head
    for x, y in BODY_SCREWS:
        b -= cyl(SCREW_CLEAR_R, P_Z - 1, B_TOP + 1, x, y)
    return solid(b, "base", DARK)


def lid_body():
    lid = cyl(LID_R, FOOT, LID_TOP)
    for r, a in LID_SCREWS:
        x, y = polar(r, a)
        lid -= cyl(SCREW_CLEAR_R, FOOT - 1, LID_TOP + 1, x, y)
    return solid(lid, "lid", DARK)


# ================================================================== reference electronics (not printed)
def electronics():
    out = []

    def add(shape, label, color):
        shape.label, shape.color = label, color
        out.append(shape)

    z = FACE_ZC
    add(ycyl(GLASS_D / 2, GLASS_Y, PCB_Y, z=z), "display_glass", "#111111")
    pcb = ycyl(PCB_D / 2, PCB_Y, PCB_BACK, z=z) + box(0, TAB_END, PCB_Y, PCB_BACK, z - TAB_W / 2, z + TAB_W / 2)
    for hx, hz in TAB_HOLES:
        pcb -= ycyl(1.1, PCB_Y - 1, PCB_BACK + 1, x=hx, z=z + hz)
    add(pcb, "display_pcb", "#1a3a8a")
    zc = HATCH_Z - HATCH_T
    add(box(-TTP_W / 2, TTP_W / 2, -TTP_L / 2, TTP_L / 2, zc - TTP_T, zc), "ttp223", "#c62828")
    add(box(-ESP_W / 2, ESP_W / 2, ESP_PY - ESP_T, ESP_PY - ESP_T + ESP_T, ESP_Z0, ESP_Z1), "esp32c3", "#222222")
    add(box(-USB_W / 2, USB_W / 2, ESP_PY - ESP_T - USB_H, ESP_PY - ESP_T, ESP_Z0 - 0.0, ESP_Z0 + 7.3), "esp_usb", "#bbbbbb")
    add(box(TP_X0, TP_X0 + TP_L, TP_CY - TP_W / 2, TP_CY + TP_W / 2, TP_PCB_Z0, TP_PCB_Z0 + TP_T), "tp4056", "#1565c0")
    add(box(TP_X0 - 0.5, TP_X0 + 7.3, TP_CY - USB_W / 2, TP_CY + USB_W / 2, TP_PCB_Z0 - TP_USB_H, TP_PCB_Z0), "tp_usb", "#bbbbbb")
    add(box(-BAT[0] / 2, BAT[0] / 2, STACK_CY - BAT[1] / 2, STACK_CY + BAT[1] / 2, P_Z - BAT[2], P_Z), "lipo", "#9e9e9e")
    add(box(-HSPK[0] / 2, HSPK[0] / 2, HSPK_Y0, HSPK_Y0 + HSPK[1], HC - HSPK[2] / 2, HC + HSPK[2] / 2), "speaker", "#444444")
    add(box(AMP_X - 0.8, AMP_X + 0.8, AMP_Y0, AMP_Y0 + AMP[0], P_Z - 0.3 - AMP[1], P_Z - 0.3), "max98357a", "#6a1b9a")
    sw = box(-SW_D / 2, SW_D / 2, -SW_L / 2, SW_L / 2, SW_Z1 - SW_H, SW_Z1)
    sw += box(SW_D / 2, SW_D / 2 + 4.0, -SW_LEVER[0] / 4, SW_LEVER[0] / 4, SW_Z - 0.75, SW_Z + 0.75)
    add(bd.Rot(0, 0, SW_ANG) * bd.Pos(B_IN - SW_D / 2 - 0.3, 0, 0) * sw, "switch", "#444444")
    return out


# ================================================================== models
@model
def robocat_head_front():
    return head_front_body()


@model
def robocat_head_back():
    return head_back_body()


@model
def robocat_ear():
    return ear_body(1)


@model
def robocat_body():
    return body_body()


@model
def robocat_base():
    return base_body()


@model
def robocat_lid():
    return lid_body()


@model
def robocat():
    parts = [
        robocat_head_front().shape,
        robocat_head_back().shape,
        ear_body(-1),
        ear_body(1),
        robocat_body().shape,
        robocat_base().shape,
        robocat_lid().shape,
    ]
    return bd.Compound(children=parts + electronics())


# ------------------------------------------------------------------ print orientations
def print_part(shape, rot, label):
    p = rot * shape
    bb = p.bounding_box()
    p = bd.Pos(-(bb.min.X + bb.max.X) / 2, -(bb.min.Y + bb.max.Y) / 2, -bb.min.Z) * p
    return solid(p, label, BLUE)


@model
def robocat_head_front_print():
    """Face down on the bed."""
    return print_part(head_front_body(), bd.Rot(90, 0, 0), "head_front")


@model
def robocat_head_back_print():
    """Split face down on the bed."""
    return print_part(head_back_body(), bd.Rot(-90, 0, 0), "head_back")


@model
def robocat_ear_print():
    """Flat on the bed; print two."""
    return print_part(ear_local(), bd.Rot(90, 0, 0), "ear")


@model
def robocat_base_print():
    """Top plate down on the bed."""
    return print_part(base_body(), bd.Rot(180, 0, 0), "base")


@model
def robocat_plate_2colour():
    """Head, ears and body on one plate, coloured per part: the slicer maps cream / orange to two filaments."""
    def put(shape, rot, x, y, label, color):
        p = print_part(shape, rot, label)
        p = bd.Pos(x, y, 0) * p
        p.label, p.color = label, color
        return p
    parts = [
        put(head_back_body(), bd.Rot(-90, 0, 0), -40, 35, "head_back", HEAD_C),
        put(head_front_body(), bd.Rot(90, 0, 0), 40, 35, "head_front", HEAD_C),
        put(body_body(), bd.Rot(0, 0, 0), -40, -35, "body", ACCENT),
        put(ear_local(), bd.Rot(90, 0, 0), 25, -25, "ear.L", ACCENT),
        put(ear_local(), bd.Rot(90, 0, 0), 55, -25, "ear.R", ACCENT),
    ]
    return bd.Compound(children=parts)


if __name__ == "__main__":
    robocat_plate_2colour()
    for f in (robocat_head_front_print, robocat_head_back_print, robocat_ear_print, robocat_base_print):
        f()
    robocat()
