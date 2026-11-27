"""Cute Desk Cat enclosure, FDM printed in PLA (0.4 mm nozzle, 0.2 mm layers).

Frame (every part is modelled in its print orientation, local frame):
  X = width, Y = height of the cat, Z = depth (front face on the bed at Z=0).
The `cat` assembly turns everything upright for viewing: front faces -Y, +Z up.

Parts
  shell      silhouette (head + ears) extruded front-to-back, open back,
             screen window, rails for ESP32-S3 Super Mini / TTP223, screw bosses
  back_plate inset lid: hidden top hook + 1x ST2.9 self-tapping screw, USB-C cutout, piezo cup + grille
  tail       flat curl, glued/pegged onto the back plate (accent colour)
  paw x2     beans that snap into the front bottom edge with two split pegs (accent colour)

Check: cad model dfm "$ID" --process printing --technology fdm --material pla
"""

import math

import build123d as bd
from cad import model

# ------------------------------------------------------------------ body
W = 56.0          # body width
H = 54.0          # body height (without ears)
D = 42.0          # depth
R = 11.0          # silhouette corner radius
T = 2.0           # wall
EAR_CX = 16.0     # ear centre from axis
EAR_HALF = 8.5    # half base width of ear
EAR_H = 15.0      # ear height above the head
EAR_TILT = 3.0    # tips lean outwards
EAR_TIP_R = 2.5

# ------------------------------------------------------------------ display (1.54" ST7789 240x240 module)
# MEASURE YOUR MODULE: boards differ between sellers.
DISP_BOARD_W = 31.5
DISP_BOARD_H = 39.0
DISP_STACK = 4.0          # glass + board thickness
DISP_BOARD_DY = 3.5       # board centre above the glass centre (header strip on top)
WIN_W = WIN_H = 28.5      # visible window (active area 27.7)
WIN_R = 2.0
WIN_Y = 27.0              # window centre height
FIT = 0.25                # clearance per side for slip-in parts

# ------------------------------------------------------------------ ESP32-S3 Super Mini
ESP_W = 18.0
ESP_L = 22.5
ESP_T = 1.6
ESP_LEDGE = 2.0           # board rests this high above the floor
USB_W, USB_H = 12.0, 7.0  # back plate cutout: room for the cable's overmould, not just the plug

# ------------------------------------------------------------------ TTP223 touch module
TTP_W = 11.0              # across X
TTP_L = 15.0              # along Z (depth)
TTP_T = 1.6

# ------------------------------------------------------------------ piezo (12 mm passive)
PIEZO_D = 12.0
PIEZO_H = 8.5
PIEZO_XY = (13.0, 33.0)

# ------------------------------------------------------------------ back plate
PLATE_T = 2.0
BOSS_R = 3.0
BOSS_HOLE_R = 1.2         # ST2.9 self-tapping pilot (2.4 mm in PLA)
SCREW_CLEAR_R = 1.65      # ST2.9 clearance through the back plate (3.3 mm)
SCREW_DEPTH = 8.0         # pilot depth into the boss: fits 6.5 and 9.5 mm screws
BOSS_LEN = 8.0
BOSS_PTS = [(14.0, T + BOSS_R - 0.3)]   # one screw, low and just beside the ESP cradle / USB-C hole
SCREW_X = 14.0

# hidden hook: a tongue on the plate's top edge tucks into a pocket under the roof.
# Fit the plate top-first, tilted, swing the bottom in, drive the one screw.
HOOK_W = 12.0             # pocket width (x)
HOOK_UP = 1.0             # pocket depth into the 2 mm roof (1 mm of roof stays above it)
HOOK_L = 4.0              # pocket length from the back face forwards
HOOK_FIT = 0.2            # clearance tongue-to-pocket

CREAM = "#f4efe6"
GREY = "#5b5f6b"
ORANGE = "#e8743b"
PINK = "#f2b8c6"


def pla():
    from bd_materials import plastics
    from bd_materials.processes import fdm

    return plastics.pla(process=fdm(layer_height_mm=0.2))


# ================================================================== 2D
def silhouette() -> bd.Face:
    """Front outline of the cat: rounded head + two ears, base on y=0."""
    head = bd.Pos(0, H / 2) * bd.RectangleRounded(W, H, R)
    shape = head
    for s in (-1, 1):
        cx = s * EAR_CX
        ear = bd.Polygon(
            (cx - EAR_HALF, H - 7),
            (cx + EAR_HALF, H - 7),
            (cx + s * EAR_TILT, H + EAR_H),
            align=None,
        )
        shape = shape + ear
    face = shape.faces()[0] if hasattr(shape, "faces") else shape
    tips = [v for v in face.vertices() if v.Y > H + EAR_H - 0.1]
    face = face.fillet_2d(EAR_TIP_R, tips)
    # soften the notches where ears meet the head (concave corners)
    notch = [v for v in face.vertices() if H - 2 < v.Y < H + 6 and abs(v.X) < W / 2 - 1]
    if notch:
        face = face.fillet_2d(2.0, notch)
    return face


EAR_SOLID_ABOVE = H + 7.0   # ear tips are solid above this (no slivers in the lid)


def inner_outline(gap: float = 0.0) -> bd.Face:
    inner = bd.offset(silhouette(), amount=-(T + gap), kind=bd.Kind.ARC).faces()[0]
    keep = bd.Pos(0, EAR_SOLID_ABOVE / 2 - 5) * bd.Rectangle(W * 2, EAR_SOLID_ABOVE + 10)
    return (inner & keep).faces()[0]


def prism(face, z0, z1):
    return bd.Pos(0, 0, z0) * bd.extrude(face, amount=z1 - z0)


def box(x0, x1, y0, y1, z0, z1):
    x0, x1 = sorted((x0, x1))
    y0, y1 = sorted((y0, y1))
    z0, z1 = sorted((z0, z1))
    return bd.Pos((x0 + x1) / 2, (y0 + y1) / 2, (z0 + z1) / 2) * bd.Box(x1 - x0, y1 - y0, z1 - z0)


# locating tabs: short walls on the inside of the back plate that drop into the shell
# opening, so the lid sits snug and cannot slide even with no screws in
TAB_T = 1.2               # wall thickness
TAB_DEPTH = 3.5           # how far they reach into the shell
# (x0, x1, y0, y1) windows where the tabs run, kept clear of bosses, rails and the ESP cradle
TAB_WINDOWS = [
    (-30, -20, 20, 32), (20, 30, 20, 32),     # sides, between the bosses
    (-5, 5, 44, 60),                           # roof, between the TTP walls
    (-18, -13, -5, 8),                         # floor, left of the ESP rails (the screw boss locates the right)
]


def hook_pocket(h: float, d: float):
    """Pocket cut into the roof's underside at the back opening (h = body height, d = depth)."""
    return box(-HOOK_W / 2, HOOK_W / 2, h - T - 0.5, h - T + HOOK_UP, d - HOOK_L, d + 1)


def hook_tongue(h: float, d: float, gap: float = 0.2):
    """Tongue on the plate's top edge that fills the pocket with HOOK_FIT clearance."""
    w = HOOK_W / 2 - HOOK_FIT
    return box(-w, w, h - T - gap - 0.5, h - T + HOOK_UP - HOOK_FIT, d - HOOK_L + HOOK_FIT, d)


def locating_tabs(outline: bd.Face, windows, z_face: float):
    """Tabs following `outline` (the plate's edge), standing from z_face towards -z."""
    inner = bd.offset(outline, amount=-TAB_T, kind=bd.Kind.ARC).faces()[0]
    ring = prism(outline, z_face - TAB_DEPTH, z_face) - prism(inner, z_face - TAB_DEPTH - 1, z_face + 1)
    tabs = None
    for x0, x1, y0, y1 in windows:
        t = ring & box(x0, x1, y0, y1, z_face - TAB_DEPTH - 1, z_face + 1)
        tabs = t if tabs is None else tabs + t
    return tabs


# ================================================================== parts
def shell_body():
    outer = prism(silhouette(), 0, D)
    cavity = prism(inner_outline(), T, D + 1)
    body = outer - cavity

    # screen window, chamfered 45 deg on the bed side
    win = bd.Pos(0, WIN_Y, T / 2) * bd.extrude(bd.RectangleRounded(WIN_W, WIN_H, WIN_R), amount=T + 2, both=True)
    body -= win
    bevel = bd.Pos(0, WIN_Y, 0) * bd.loft(
        [
            bd.Plane.XY.offset(-0.01) * bd.RectangleRounded(WIN_W + 2.0, WIN_H + 2.0, WIN_R + 1.0),
            bd.Plane.XY.offset(1.0) * bd.RectangleRounded(WIN_W, WIN_H, WIN_R),
        ]
    )
    body -= bevel

    # display pocket: four rails around the module board, standing on the front wall
    bw, bh = DISP_BOARD_W + 2 * FIT, DISP_BOARD_H + 2 * FIT
    by = WIN_Y + DISP_BOARD_DY
    rim_h = DISP_STACK
    z0, z1 = T, T + rim_h
    for s in (-1, 1):
        body += box(s * bw / 2, s * (bw / 2 + 1.2), by - bh / 2 + 4, by + bh / 2 - 4, z0, z1)
    body += box(-bw / 2 + 4, bw / 2 - 4, by - bh / 2 - 1.2, by - bh / 2, z0, z1)

    # ESP32-S3 Super Mini cradle on the floor, USB-C facing the back plate
    ez1 = D - PLATE_T
    ez0 = ez1 - ESP_L - 0.6
    for s in (-1, 1):
        x_in = ESP_W / 2 + FIT
        # run from the front wall so nothing starts in mid-air when printed face down
        body += box(s * x_in, s * (x_in + 1.2), T - 0.5, T + ESP_LEDGE + ESP_T + 1.2, T - 0.5, ez1)  # guide
        body += box(s * (x_in - 2.5), s * x_in, T - 0.5, T + ESP_LEDGE, T - 0.5, ez1)                # ledge
    body += box(-ESP_W / 2 - 1.45, ESP_W / 2 + 1.45, T - 0.5, T + ESP_LEDGE, T - 0.5, ez0)          # stop

    # TTP223 channel under the roof between the ears: slides in from the back,
    # pad side against the roof (2 mm plastic over the electrode)
    roof = H - T
    gap = TTP_T + 0.3
    tz0 = D - PLATE_T - 6.0 - TTP_L - 0.5
    tz1 = D - PLATE_T - 6.0
    for s in (-1, 1):
        x_in = TTP_W / 2 + FIT
        body += box(s * x_in, s * (x_in + 1.2), roof - gap - 1.0, roof + 0.5, tz0, tz1)          # wall
        body += box(s * (x_in - 1.3), s * x_in, roof - gap - 1.0, roof - gap, tz0, tz1)          # lip
    body += box(-TTP_W / 2 - 1.45, TTP_W / 2 + 1.45, roof - gap - 1.0, roof + 0.5, tz0 - 1.5, tz0)  # stop

    # screw bosses for the back plate
    for x, y in BOSS_PTS:
        boss = bd.Pos(x, y, D - PLATE_T - BOSS_LEN / 2) * bd.Cylinder(BOSS_R, BOSS_LEN)
        body += boss
        # 45 deg gusset under the boss so it is not a floating start in the print
        body += bd.Pos(x, y, D - PLATE_T - BOSS_LEN) * bd.Cone(0.6, BOSS_R, 2.4, align=(bd.Align.CENTER, bd.Align.CENTER, bd.Align.MAX))
    for x, y in BOSS_PTS:
        body -= bd.Pos(x, y, D - PLATE_T - SCREW_DEPTH) * bd.Cylinder(BOSS_HOLE_R, SCREW_DEPTH + 6.01, align=(bd.Align.CENTER, bd.Align.CENTER, bd.Align.MIN))

    for h in paw_holes(PAW_X):
        body -= h
    body -= hook_pocket(H, D)

    body = body.solids()[0] if len(body.solids()) == 1 else body
    body.label = "shell"
    body.material = pla()
    body.color = CREAM
    return body


def back_plate_body():
    """Modelled in shell coordinates (z = D-2 .. D); print it outer face down."""
    face = inner_outline(gap=0.2)
    plate = prism(face, D - PLATE_T, D)

    for x, y in BOSS_PTS:
        plate -= bd.Pos(x, y, D - 1) * bd.Cylinder(SCREW_CLEAR_R, 4)

    # USB-C, centred on the connector of the cradled board
    usb_y = T + ESP_LEDGE + ESP_T + 1.6
    plate -= bd.Pos(0, usb_y, D - 1) * bd.extrude(bd.RectangleRounded(USB_W, USB_H, 1.6), amount=3, both=True)

    # piezo cup on the inside + grille
    px, py = PIEZO_XY
    cup_h = 4.0
    cup = bd.Pos(px, py, D - PLATE_T - cup_h / 2) * (
        bd.Cylinder(PIEZO_D / 2 + FIT + 1.2, cup_h) - bd.Cylinder(PIEZO_D / 2 + FIT, cup_h)
    )
    plate += cup
    holes = [(0, 0)] + [(3.3 * math.cos(math.radians(a)), 3.3 * math.sin(math.radians(a))) for a in range(0, 360, 60)]
    for hx, hy in holes:
        plate -= bd.Pos(px + hx, py + hy, D - 1) * bd.Cylinder(0.75, 4)

    # tail peg holes
    for hx, hy in TAIL_PEGS:
        plate -= bd.Pos(hx, hy, D - 1) * bd.Cylinder(1.65, 4)

    plate += locating_tabs(face, TAB_WINDOWS, D - PLATE_T)
    plate += hook_tongue(H, D)
    plate = plate.solids()[0] if len(plate.solids()) == 1 else plate

    plate.label = "back_plate"
    plate.material = pla()
    plate.color = GREY
    return plate


# tail: a curl on the back, lower-left (seen from the back it is on the right)
TAIL_C = (-12.0, 29.0)
TAIL_R0, TAIL_R1 = 6.0, 11.0
TAIL_T = 4.0
TAIL_PEGS = [(TAIL_C[0] + 8.5, TAIL_C[1]), (TAIL_C[0], TAIL_C[1] + 8.5)]


def tail_body():
    """Flat curl, printed flat (z 0..TAIL_T) with two pegs sticking down into the plate."""
    cx, cy = TAIL_C
    ring = bd.Circle(TAIL_R1) - bd.Circle(TAIL_R0)
    # keep 3/4 of the ring, then a straight run up the back
    cut = bd.Pos(-TAIL_R1 / 2 - 0.5, -TAIL_R1 / 2 - 0.5) * bd.Rectangle(TAIL_R1 + 1, TAIL_R1 + 1)
    curl = ring - cut
    tip = bd.Pos(-(TAIL_R0 + TAIL_R1) / 2, 0) * bd.Circle((TAIL_R1 - TAIL_R0) / 2)
    end = bd.Pos(0, -(TAIL_R0 + TAIL_R1) / 2) * bd.Circle((TAIL_R1 - TAIL_R0) / 2)
    shape = bd.Pos(cx, cy) * (curl + tip + end)
    tail = bd.extrude(shape, amount=TAIL_T)
    try:
        tail = bd.fillet(tail.edges().group_by(bd.Axis.Z)[-1], 1.2)
    except Exception:
        pass
    for px, py in TAIL_PEGS:
        tail += bd.Pos(px, py, 0) * bd.Cylinder(1.45, 2.0, align=(bd.Align.CENTER, bd.Align.CENTER, bd.Align.MAX))
    tail.label = "tail"
    tail.material = pla()
    tail.color = ORANGE
    return tail


# paw snap pegs: split barbed pins on the paw's back, through holes in the front wall
PAW_Y = 3.6               # paw centre height on the front face
PAW_PEG_DX = 3.5          # pegs at +-this from the paw centre
PAW_PEG_DY = 1.0          # pegs sit this far above the paw centre (clear of the floor inside)
PEG_R = 1.6               # shaft radius
PEG_HOLE_R = 1.75         # hole in the front wall (0.15 clearance on the shaft)
PEG_BARB_R = 2.0          # barb lip, 0.25 over the hole: the split legs flex past and click behind the wall
PEG_BARB_L = 1.4          # barb length (tapered lead-in)
PEG_SLOT = 0.9            # split width
PAW_X = 16.0              # paw centre from the axis (cube cat)


def paw_body():
    """Bean-shaped paw; flat back at z=0 against the shell, pegs pointing -z through the front wall."""
    bean = bd.SlotOverall(13.0, 7.0)
    paw = bd.extrude(bean, amount=5.0)
    paw = bd.fillet(paw.edges().group_by(bd.Axis.Z)[-1], 2.0)
    for dx in (-3.5, 0.0, 3.5):
        paw -= bd.Pos(dx, 1.2, 5.0) * bd.Sphere(1.0)  # toe dimples
    shaft_l = T + 0.1
    for sx in (-1, 1):
        px, py = sx * PAW_PEG_DX, PAW_PEG_DY
        peg = bd.Pos(px, py, 0) * bd.Cylinder(PEG_R, shaft_l, align=(bd.Align.CENTER, bd.Align.CENTER, bd.Align.MAX))
        # narrow at the tip (lead-in), widest where it meets the shaft (the lip that hooks behind the wall)
        barb = bd.Pos(px, py, -shaft_l) * bd.Cone(
            PEG_R - 0.2, PEG_BARB_R, PEG_BARB_L, align=(bd.Align.CENTER, bd.Align.CENTER, bd.Align.MAX))
        peg += barb
        # split so the two legs squeeze together going in
        peg -= bd.Pos(px, py, -shaft_l - PEG_BARB_L + 1.25) * bd.Box(PEG_SLOT, 2 * PEG_BARB_R + 1, 2.5 + 0.01)
        paw += peg
    paw = paw.solids()[0] if len(paw.solids()) == 1 else paw
    paw.label = "paw"
    paw.material = pla()
    paw.color = PINK
    return paw


def paw_holes(paw_x: float):
    """Holes through the front wall for the two paws at +-paw_x."""
    holes = []
    for s in (-1, 1):
        for d in (-1, 1):
            holes.append(bd.Pos(s * paw_x + d * PAW_PEG_DX, PAW_Y + PAW_PEG_DY, T / 2) * bd.Cylinder(PEG_HOLE_R, T + 2))
    return holes


def place_paws(paw_x: float):
    out = []
    for i, s in enumerate((-1, 1)):
        p = bd.Pos(s * paw_x, PAW_Y, 0) * bd.Rot(0, 180, 0) * paw_body()  # flat back on the front face, pegs into the shell
        p.label, p.color = f"paw.{i + 1}", PINK
        out.append(p)
    return out


# ================================================================== stand-in electronics (for fit checks)
def electronics():
    by = WIN_Y + DISP_BOARD_DY
    disp = box(-DISP_BOARD_W / 2, DISP_BOARD_W / 2, by - DISP_BOARD_H / 2, by + DISP_BOARD_H / 2, T, T + DISP_STACK)
    disp.label, disp.color = "display_1in54", "#1d1f24"
    ez1 = D - PLATE_T
    esp = box(-ESP_W / 2, ESP_W / 2, T + ESP_LEDGE, T + ESP_LEDGE + ESP_T, ez1 - ESP_L, ez1 - 0.1)
    esp += box(-4.5, 4.5, T + ESP_LEDGE + ESP_T, T + ESP_LEDGE + ESP_T + 3.2, ez1 - 7.3, ez1 - 0.1)  # USB-C
    esp.label, esp.color = "esp32s3_supermini", "#2b6cb0"
    roof = H - T
    ttp = box(-TTP_W / 2, TTP_W / 2, roof - TTP_T, roof - 0.05, D - PLATE_T - 6.0 - TTP_L, D - PLATE_T - 6.0)
    ttp.label, ttp.color = "ttp223", "#c53030"
    px, py = PIEZO_XY
    pz = bd.Pos(px, py, D - PLATE_T - PIEZO_H / 2 - 0.05) * bd.Cylinder(PIEZO_D / 2, PIEZO_H)
    pz.label, pz.color = "piezo", "#222222"
    return [disp, esp, ttp, pz]


# ================================================================== models
@model
def shell():
    return shell_body()


@model
def back_plate():
    """Print orientation: outer face down."""
    p = back_plate_body()
    p = bd.Pos(0, 0, D) * bd.Rot(180, 0, 0) * p
    p.label, p.color = "back_plate", GREY
    p.material = pla()
    p.color = GREY
    return p


@model
def tail():
    t = bd.Rot(180, 0, 0) * tail_body()  # pegs up, flat face on the bed
    t = bd.Pos(0, 0, TAIL_T) * t
    t.label = "tail"
    t.material = pla()
    t.color = ORANGE
    return t


@model
def paw():
    """Print orientation: dimpled face down, pegs up (strong along the pegs' length)."""
    p = bd.Pos(0, 0, 5.0) * bd.Rot(180, 0, 0) * paw_body()
    p.label, p.material, p.color = "paw", pla(), PINK
    return p


@model
def cat():
    """Upright view of the assembled cat (front faces -Y)."""
    parts = [shell_body(), back_plate_body()]
    t = tail_body()
    # tail lies on the plate's outer face (z = D), pegs pointing -z into the plate
    t = bd.Pos(0, 0, D) * t
    t.label, t.color = "tail", ORANGE
    parts.append(t)
    parts += place_paws(PAW_X)
    parts += electronics()
    asm = bd.Compound(children=parts)
    upright = bd.Rot(0, 0, 180) * bd.Rot(90, 0, 0) * asm
    upright = bd.Pos(0, 0, 0) * upright
    upright.label = "cat"
    return upright


if __name__ == "__main__":
    shell()
    back_plate()
    tail()
    paw()
    cat()
