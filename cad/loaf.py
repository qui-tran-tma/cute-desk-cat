"""Chubby loaf tabby, battery version. FDM printed in PLA (0.4 mm nozzle, 0.2 mm layers).

Same electronics as the cube cat (ESP32-S3 Super Mini, 1.54" ST7789, TTP223, 12 mm piezo)
plus an 800 mAh 3.7 V LiPo (802540: 8 x 25 x 40 mm), a TP4056 USB-C charger module
(about 28 x 17 mm) and a mini slide switch (SS12D00).

Frame: same as enclosure.py. Every part is modelled in its print orientation:
X = width, Y = height, Z = depth (front face on the bed at Z=0).

Inside, seen from the back:
  left   battery bay: ledge, partition wall and top lip, slides in from the back
  middle ESP32-S3 Super Mini cradle on the floor (USB-C out of the back plate)
  right  TP4056 slot on the side wall
  roof   TTP223 channel (pat the head)
  plate  hidden top hook + 1 screw, piezo cup + grille, power switch, USB-C cutout

Check: cad model dfm "$ID" --process printing --technology fdm --material pla
"""

import math

import build123d as bd
from cad import model

from enclosure import (
    DISP_BOARD_DY, DISP_BOARD_H, DISP_BOARD_W, DISP_STACK, ESP_L, ESP_LEDGE, ESP_T, ESP_W, FIT,
    PIEZO_D, PIEZO_H, TTP_L, TTP_T, TTP_W, USB_H, USB_W, WIN_H, WIN_R, WIN_W, BOSS_HOLE_R, SCREW_CLEAR_R, SCREW_DEPTH, box, hook_pocket, hook_tongue, locating_tabs, paw_holes, place_paws, pla, prism,
)

# ------------------------------------------------------------------ body
W = 80.0
H = 56.0
D = 50.0
R = 16.0
T = 2.0
PLATE_T = 2.0
EAR_CX = 24.0
EAR_HALF = 9.0
EAR_H = 11.0
EAR_TILT = 1.5
EAR_TIP_R = 3.0
EAR_SOLID_ABOVE = H + 5.0
WIN_Y = 28.0

# ------------------------------------------------------------------ battery 802540 (MEASURE YOURS)
BAT_T, BAT_H, BAT_L = 8.0, 25.0, 40.0
BAT_X1 = -26.8                       # inner face (towards the middle)
BAT_X0 = BAT_X1 - BAT_T - 2 * FIT    # outer face
BAT_Y0 = 10.0
BAT_Z0 = 3.5
PART_X = BAT_X1                      # partition wall starts here

# ------------------------------------------------------------------ TP4056 USB-C module (MEASURE YOURS)
TP_L, TP_H, TP_T = 28.0, 17.0, 1.6
TP_PCB_X = (36.2, 37.8)              # PCB flat against the right wall, parts facing in
TP_Y0 = 14.8

# ------------------------------------------------------------------ switch SS12D00
SW_L, SW_H, SW_D = 8.6, 3.6, 3.5
SW_XY = (-14.0, 12.0)
SW_LEVER = (4.6, 2.2)

PIEZO_XY = (20.0, 30.0)
PAW_X = 18.0              # paw centre from the axis (inside: pegs clear the battery ledge and ESP rails)
BOSS_R = 3.0
BOSS_LEN = 8.0
BOSS_PTS = [(14.0, T + BOSS_R - 0.3)]   # one screw beside the ESP cradle; the top is held by the hidden hook

# lid locating tabs (see enclosure.locating_tabs), clear of bosses, rails, battery bay and switch
TAB_WINDOWS = [
    (-45, -30, 18, 30), (30, 45, 18, 30),      # sides: between battery ledge and lip / TP4056 rails
    (-5, 5, 46, 62),                           # roof, between the TTP walls
    (-16.5, -11.5, -5, 10),                    # flat floor, left of the ESP rails (the screw boss locates the right)
]

# curled tail on the back plate (seen from the back it sits on the right)
TAIL_C = (-17.0, 31.0)
TAIL_R0, TAIL_R1 = 7.0, 13.0
TAIL_T = 4.0
TAIL_PEGS = [(TAIL_C[0] + 10.0, TAIL_C[1]), (TAIL_C[0], TAIL_C[1] + 10.0)]

GREY_TABBY = "#c9c1b8"
BLACK = "#1f1f22"
PLATE_GREY = "#5b5f6b"
PINK = "#f2b8c6"


# ================================================================== 2D
def silhouette() -> bd.Face:
    body = bd.Pos(0, H / 2) * bd.RectangleRounded(W, H, R)
    shape = body
    for s in (-1, 1):
        cx = s * EAR_CX
        shape = shape + bd.Polygon(
            (cx - EAR_HALF, H - 6), (cx + EAR_HALF, H - 6), (cx + s * EAR_TILT, H + EAR_H), align=None
        )
    face = shape.faces()[0]
    tips = [v for v in face.vertices() if v.Y > H + EAR_H - 0.1]
    face = face.fillet_2d(EAR_TIP_R, tips)
    notch = [v for v in face.vertices() if H - 2 < v.Y < H + 6 and abs(v.X) < W / 2 - 1]
    if notch:
        face = face.fillet_2d(2.5, notch)
    return face


def inner_outline(gap: float = 0.0) -> bd.Face:
    inner = bd.offset(silhouette(), amount=-(T + gap), kind=bd.Kind.ARC).faces()[0]
    keep = bd.Pos(0, EAR_SOLID_ABOVE / 2 - 5) * bd.Rectangle(W * 2, EAR_SOLID_ABOVE + 10)
    return (inner & keep).faces()[0]


# ================================================================== tabby stripes
STRIPE_DEPTH = 0.7


def stripe_boxes():
    """Three grooves across the top of the back, the middle one longest."""
    out = []
    for i, z in enumerate((D - 22, D - 15, D - 8)):
        length = 16 - 3 * abs(i - 1)
        out.append(box(-15 - length / 2, -15 + length / 2, H - STRIPE_DEPTH, H + 1, z - 1.3, z + 1.3))
    return out


def stripes_body():
    """Black inlays, flush with the skin: print as a second colour (AMS / filament swap) or glue in."""
    envelope = prism(silhouette(), 0, D)
    parts = []
    for i, groove in enumerate(stripe_boxes()):
        s = groove & envelope
        s = s.solids()[0] if len(s.solids()) == 1 else s
        s.label = f"stripe.{i + 1}"
        s.material = pla()
        s.color = BLACK
        parts.append(s)
    return parts


# ================================================================== shell
def shell_body():
    envelope = prism(silhouette(), 0, D)
    body = envelope - prism(inner_outline(), T, D + 1)

    # screen window + 45 deg bevel on the bed side
    body -= bd.Pos(0, WIN_Y, T / 2) * bd.extrude(bd.RectangleRounded(WIN_W, WIN_H, WIN_R), amount=T + 2, both=True)
    body -= bd.Pos(0, WIN_Y, 0) * bd.loft([
        bd.Plane.XY.offset(-0.01) * bd.RectangleRounded(WIN_W + 2.0, WIN_H + 2.0, WIN_R + 1.0),
        bd.Plane.XY.offset(1.0) * bd.RectangleRounded(WIN_W, WIN_H, WIN_R),
    ])

    feats = []
    # display pocket
    bw, bh = DISP_BOARD_W + 2 * FIT, DISP_BOARD_H + 2 * FIT
    by = WIN_Y + DISP_BOARD_DY
    for s in (-1, 1):
        feats.append(box(s * bw / 2, s * (bw / 2 + 1.2), by - bh / 2 + 4, by + bh / 2 - 4, T, T + DISP_STACK))
    feats.append(box(-bw / 2 + 4, bw / 2 - 4, by - bh / 2 - 1.2, by - bh / 2, T, T + DISP_STACK))

    # ESP32-S3 Super Mini cradle (all rails start on the front wall)
    ez1 = D - PLATE_T
    ez0 = ez1 - ESP_L - 0.6
    for s in (-1, 1):
        x_in = ESP_W / 2 + FIT
        feats.append(box(s * x_in, s * (x_in + 1.2), T - 0.5, T + ESP_LEDGE + ESP_T + 1.2, T - 0.5, ez1))
        feats.append(box(s * (x_in - 2.5), s * x_in, T - 0.5, T + ESP_LEDGE, T - 0.5, ez1))
    feats.append(box(-ESP_W / 2 - 1.45, ESP_W / 2 + 1.45, T - 0.5, T + ESP_LEDGE, T - 0.5, ez0))

    # TTP223 channel under the roof
    roof = H - T
    gap = TTP_T + 0.3
    tz1 = D - PLATE_T - 6.0
    tz0 = tz1 - TTP_L - 0.5
    for s in (-1, 1):
        x_in = TTP_W / 2 + FIT
        feats.append(box(s * x_in, s * (x_in + 1.2), roof - gap - 1.0, roof + 0.5, tz0, tz1))
        feats.append(box(s * (x_in - 1.3), s * x_in, roof - gap - 1.0, roof - gap, tz0, tz1))
    feats.append(box(-TTP_W / 2 - 1.45, TTP_W / 2 + 1.45, roof - gap - 1.0, roof + 0.5, tz0 - 1.5, tz0))

    # battery bay (left): ledge, partition, top lip; front wall is the stop
    bz1 = BAT_Z0 + BAT_L + 0.5
    feats.append(box(BAT_X0 - 3, PART_X + 1.2, T - 0.5, BAT_Y0 - FIT, T - 0.5, bz1))          # ledge
    feats.append(box(PART_X, PART_X + 1.2, T - 0.5, BAT_Y0 + BAT_H + FIT + 1.2, T - 0.5, bz1))  # partition
    feats.append(box(BAT_X0 - 3, PART_X + 1.2, BAT_Y0 + BAT_H + FIT, BAT_Y0 + BAT_H + FIT + 1.2, T - 0.5, bz1))  # lip

    # TP4056 slot (right wall): two rails, board slides in from the back
    tpz1 = T + TP_L + 0.5
    for y0, y1 in ((TP_Y0 - 1.2, TP_Y0), (TP_Y0 + TP_H + 2 * FIT, TP_Y0 + TP_H + 2 * FIT + 1.2)):
        feats.append(box(TP_PCB_X[0] - 4.0, W / 2, y0, y1, T - 0.5, tpz1))

    # screw bosses (floor and roof), with 45 deg cones under them
    for x, y in BOSS_PTS:
        feats.append(bd.Pos(x, y, D - PLATE_T - BOSS_LEN / 2) * bd.Cylinder(BOSS_R, BOSS_LEN))
        feats.append(bd.Pos(x, y, D - PLATE_T - BOSS_LEN) * bd.Cone(
            0.6, BOSS_R, 2.4, align=(bd.Align.CENTER, bd.Align.CENTER, bd.Align.MAX)))

    for f in feats:
        body += f & envelope  # nothing pokes out of the skin

    for x, y in BOSS_PTS:
        body -= bd.Pos(x, y, D - PLATE_T - SCREW_DEPTH) * bd.Cylinder(
            BOSS_HOLE_R, SCREW_DEPTH + 6.01, align=(bd.Align.CENTER, bd.Align.CENTER, bd.Align.MIN))
    for h in paw_holes(PAW_X):
        body -= h
    body -= hook_pocket(H, D)

    # tabby stripes: shallow grooves across the top of the back, filled by the black inlays
    for groove in stripe_boxes():
        body -= groove

    body = body.solids()[0] if len(body.solids()) == 1 else body
    body.label = "loaf_shell"
    body.material = pla()
    body.color = GREY_TABBY
    return body


# ================================================================== back plate
def back_plate_body():
    outline = inner_outline(gap=0.2)
    plate = prism(outline, D - PLATE_T, D)
    for x, y in BOSS_PTS:
        plate -= bd.Pos(x, y, D - 1) * bd.Cylinder(SCREW_CLEAR_R, 4)

    usb_y = T + ESP_LEDGE + ESP_T + 1.6
    plate -= bd.Pos(0, usb_y, D - 1) * bd.extrude(bd.RectangleRounded(USB_W, USB_H, 1.6), amount=3, both=True)

    px, py = PIEZO_XY
    cup_h = 4.0
    plate += bd.Pos(px, py, D - PLATE_T - cup_h / 2) * (
        bd.Cylinder(PIEZO_D / 2 + FIT + 1.2, cup_h) - bd.Cylinder(PIEZO_D / 2 + FIT, cup_h))
    holes = [(0, 0)] + [(3.3 * math.cos(math.radians(a)), 3.3 * math.sin(math.radians(a))) for a in range(0, 360, 60)]
    for hx, hy in holes:
        plate -= bd.Pos(px + hx, py + hy, D - 1) * bd.Cylinder(0.75, 4)

    # slide switch: lever slot + a locating frame for the body (glue it in)
    sx, sy = SW_XY
    fw, fh = SW_L + 2 * FIT, SW_H + 2 * FIT
    frame = box(sx - fw / 2 - 1.0, sx + fw / 2 + 1.0, sy - fh / 2 - 1.0, sy + fh / 2 + 1.0, D - PLATE_T - 2.5, D - PLATE_T)
    frame -= box(sx - fw / 2, sx + fw / 2, sy - fh / 2, sy + fh / 2, D - PLATE_T - 3, D - PLATE_T)
    plate += frame
    plate -= box(sx - SW_LEVER[0] / 2, sx + SW_LEVER[0] / 2, sy - SW_LEVER[1] / 2, sy + SW_LEVER[1] / 2, D - 3, D + 1)

    for hx, hy in TAIL_PEGS:
        plate -= bd.Pos(hx, hy, D - 1) * bd.Cylinder(1.65, 4)

    plate += locating_tabs(outline, TAB_WINDOWS, D - PLATE_T)
    plate += hook_tongue(H, D)
    plate = plate.solids()[0] if len(plate.solids()) == 1 else plate

    plate.label = "loaf_back_plate"
    plate.material = pla()
    plate.color = PLATE_GREY
    return plate


# ================================================================== tail
def tail_body():
    """Flat 3/4 curl, flat face at z=0 with two pegs pointing -z (into the back plate)."""
    cx, cy = TAIL_C
    ring = bd.Circle(TAIL_R1) - bd.Circle(TAIL_R0)
    cut = bd.Pos(-TAIL_R1 / 2 - 0.5, -TAIL_R1 / 2 - 0.5) * bd.Rectangle(TAIL_R1 + 1, TAIL_R1 + 1)
    w = (TAIL_R1 - TAIL_R0) / 2
    tip = bd.Pos(-(TAIL_R0 + TAIL_R1) / 2, 0) * bd.Circle(w)
    end = bd.Pos(0, -(TAIL_R0 + TAIL_R1) / 2) * bd.Circle(w)
    shape = bd.Pos(cx, cy) * ((ring - cut) + tip + end)
    tail = bd.extrude(shape, amount=TAIL_T)
    tail = bd.fillet(tail.edges().group_by(bd.Axis.Z)[-1], 1.5)
    for px, py in TAIL_PEGS:
        tail += bd.Pos(px, py, 0) * bd.Cylinder(1.45, 2.0, align=(bd.Align.CENTER, bd.Align.CENTER, bd.Align.MAX))
    tail.label = "loaf_tail"
    tail.material = pla()
    tail.color = BLACK
    return tail


def tail_placed():
    t = bd.Pos(0, 0, D) * tail_body()
    t.label, t.color = "tail", BLACK
    return t


# ================================================================== stand-ins
def electronics():
    by = WIN_Y + DISP_BOARD_DY
    parts = []
    disp = box(-DISP_BOARD_W / 2, DISP_BOARD_W / 2, by - DISP_BOARD_H / 2, by + DISP_BOARD_H / 2, T, T + DISP_STACK)
    disp.label, disp.color = "display_1in54", "#1d1f24"
    ez1 = D - PLATE_T
    esp = box(-ESP_W / 2, ESP_W / 2, T + ESP_LEDGE, T + ESP_LEDGE + ESP_T, ez1 - ESP_L, ez1 - 0.1)
    esp += box(-4.5, 4.5, T + ESP_LEDGE + ESP_T, T + ESP_LEDGE + ESP_T + 3.2, ez1 - 7.3, ez1 - 0.1)
    esp.label, esp.color = "esp32s3_supermini", "#2b6cb0"
    roof = H - T
    tz1 = D - PLATE_T - 6.0
    ttp = box(-TTP_W / 2, TTP_W / 2, roof - TTP_T, roof - 0.05, tz1 - TTP_L, tz1)
    ttp.label, ttp.color = "ttp223", "#c53030"
    px, py = PIEZO_XY
    pz = bd.Pos(px, py, D - PLATE_T - PIEZO_H / 2 - 0.05) * bd.Cylinder(PIEZO_D / 2, PIEZO_H)
    pz.label, pz.color = "piezo", "#222222"
    bat = box(BAT_X0 + FIT, BAT_X1 - FIT, BAT_Y0, BAT_Y0 + BAT_H, BAT_Z0, BAT_Z0 + BAT_L)
    bat.label, bat.color = "lipo_802540", "#8fa3b8"
    tp = box(TP_PCB_X[0], TP_PCB_X[1], TP_Y0 + FIT, TP_Y0 + FIT + TP_H, T + 0.1, T + TP_L)
    tp += box(TP_PCB_X[0] - 3.2, TP_PCB_X[0], TP_Y0 + FIT + 4.5, TP_Y0 + FIT + 13.5, T + 0.1, T + 7.5)  # USB-C
    tp.label, tp.color = "tp4056", "#2f855a"
    sx, sy = SW_XY
    sw = box(sx - SW_L / 2, sx + SW_L / 2, sy - SW_H / 2, sy + SW_H / 2, D - PLATE_T - SW_D, D - PLATE_T - 0.05)
    sw.label, sw.color = "switch", "#444444"
    return [disp, esp, ttp, pz, bat, tp, sw]


# ================================================================== models
@model
def loaf_shell():
    return shell_body()


@model
def loaf_back_plate():
    p = bd.Pos(0, 0, D) * bd.Rot(180, 0, 0) * back_plate_body()
    p.label = "loaf_back_plate"
    p.material = pla()
    p.color = PLATE_GREY
    return p


@model
def loaf_tail():
    """Print orientation: flat face on the bed, pegs up."""
    t = bd.Pos(0, 0, TAIL_T) * bd.Rot(180, 0, 0) * tail_body()
    t.label = "loaf_tail"
    t.material = pla()
    t.color = BLACK
    return t


@model
def loaf_stripes():
    """Black stripe inlays in shell coordinates (same frame as loaf_shell, for a multi-colour print)."""
    c = bd.Compound(children=stripes_body())
    c.label = "loaf_stripes"
    return c


@model
def loaf_shell_multicolour():
    """Print orientation: shell (front face on the bed) with the black stripe inlays as separate bodies."""
    c = bd.Compound(children=[shell_body()] + stripes_body())
    c.label = "loaf_shell_multicolour"
    return c


@model
def loaf_cat():
    """Upright view of the assembled loaf (front faces -Y)."""
    parts = [shell_body(), back_plate_body(), tail_placed()] + stripes_body()
    parts += place_paws(PAW_X)
    parts += electronics()
    asm = bd.Rot(0, 0, 180) * bd.Rot(90, 0, 0) * bd.Compound(children=parts)
    asm.label = "loaf_cat"
    return asm


if __name__ == "__main__":
    loaf_shell()
    loaf_back_plate()
    loaf_tail()
    loaf_stripes()
    loaf_shell_multicolour()
    loaf_cat()
