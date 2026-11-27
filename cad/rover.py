"""Kitten Rover: a two-wheeled desk cat with an OLED face. FDM printed in PLA (wheels) and TPU (tyres).

Electronics
  ESP32-C3 Super Mini (22.5 x 18 mm, USB-C centred on one short edge, no header pins)   MEASURE YOURS
  1.3" SPI OLED, SH1106 128x64, 7-pin module (PCB about 35.4 x 33.5 mm)   MEASURE YOURS
  MX1508 dual H-bridge module (about 24.7 x 21.5 mm, two 100 uF caps)
  2x N20 gear motor (12 x 10 mm, 24 mm long with the gearbox, 3 mm D shaft), 3-6 V
  LiPo 602035 (6 x 22 x 39 mm measured)                                 MEASURE YOURS
  TP4056 USB-C mini module (about 12.5 x 8.8 mm)                           MEASURE YOURS
  TTP223 touch pad (pat the head, between the ears), 12 mm passive piezo, SS12D00 slide switch

World frame (assembly): X = axle axis (left/right), -Y = front (the face), +Z up, ground at z=0.

Two main parts (rev 7). Only one wire runs between them: the LiPo's lead (unplug its JST to open).
  shell   top + front wall + both side walls in one print, top face on the bed, no supports.
          Open underneath and at the back (the side walls stop at y = Y_CUT, where the rear corners start).
          Everything that needs a wire hangs in it:
            under the top   TTP223 channel between the ears (pad behind 1.2 mm of PLA).
            front wall      OLED window, board channel with a stop at the top (the base holds it up).
            side walls      N20 gearboxes screwed on through their two M1.6 holes, shafts out through the walls.
                            +X: power switch. -X: piezo cup over a grille (the cat talks from its cheek).
            tray            a drawer: slides in from the back along a C rail on each side wall to a front stop;
                            the base's back wall closes it in. ESP32-C3 Super Mini (+X side; its USB-C is reached
                            by taking the base off, no hole outside) and the MX1508 (-X side).
          Four screw bosses low in the corners take the base. The top's back edge has tabs inside and a thin lip
          outside the back wall's top rabbet: the wall's top edge sits in that groove (lap joint).
  base    L piece: floor + back wall (with the rounded rear corners) in one print, floor on the bed, no supports.
          The floor sits inside the shell's walls; the back wall closes the back up to the top.
          TP4056 charger standing against the back wall in two guides, USB-C pointing down through a rounded hole
          in the floor (hidden; tip the cat over to charge); LiPo glued flat on the floor in front of it (snap lips
          at its ends), front wheel pocket and its holder arms,
          two rear skids, a U holder under each motor's gearbox and can end,
          two posts that hold the OLED board up, a rabbet along the back wall's top edge for the lap joint.
          4x ST2.9 up through the floor into the shell.
  ears + tail  separate prints, fixed from inside the shell.
  wheel   44 mm over the tyre, D-bore push fit on the N20 shaft. TPU tyre stretched into the rim.
  caster  10 mm wheel on a 1.75 mm filament axle, threaded through the pocket wall and the two holder arms.
          The rover stands on the two drive wheels and this wheel.
  skids   two, drop through the rear floor from inside, flange in a counterbore; 1.5 mm off the desk: stop it rocking back.

Assembly order (shell top-down on the bench): TTP223, ears, tail screw, motors, OLED, switch, piezo,
tray (drawer, from the back); wire up; LiPo into the base, plug it in; base on, 4 screws; wheels.

Child safety (rev 3, kept)
  No loose small part can come off a closed rover without a screwdriver:
  ears     pushed up through the top from inside; a flange under the top stops them pulling out.
  tail     held by an M2 screw from inside the top into its peg.
  caster   axle threaded through closed holes in the arms and the pocket wall from inside (no snap slot).
  skids    dropped through the floor from inside; their flanges sit in counterbores.
  wheels   a solid web on the outer face: no finger through the spokes to the side wall.
  Every way to the LiPo and the boards is behind four ST2.9 screws. Outside bottom edge chamfered.

Check: cad model dfm "$ID" --process printing --technology fdm --material pla
"""

import math

import build123d as bd
from cad import model

from enclosure import BOSS_HOLE_R, FIT, PIEZO_D, PIEZO_H, SCREW_CLEAR_R, TTP_L, TTP_T, TTP_W, box, pla, prism

# ------------------------------------------------------------------ body
W = 66.0          # across the axle
D = 44.0          # front to back
R = 8.0           # plan corner radius
T = 2.0           # wall
Z0 = 3.0          # underside of the floor (the skids reach the desk)
FLOOR = Z0 + T    # top of the floor
ZTOP = 61.0       # underside of the top
LID_T = 2.0
Y_CUT = D / 2 - R  # 14: shell side walls end here, the base's back wall (with the round corners) starts
IN_X = W / 2 - T  # 31: inner face of the side walls
IN_Y = D / 2 - T  # 20: inner face of the front/back walls

# ------------------------------------------------------------------ N20 gear motor (MEASURE YOURS)
AXLE_Z = 22.0
N20_W, N20_H = 12.0, 10.0          # across Y, across Z
N20_GEAR_L = 9.0
N20_CAN_L = 15.0
N20_CAP_L = 1.5                    # end cap with the terminals
N20_SHAFT_D, N20_SHAFT_FLAT = 3.0, 2.5
N20_SHAFT_L = 10.0                 # from the gearbox face
N20_BOSS_D = 4.0                   # bearing boss on the gearbox face
N20_HOLE_PITCH = 9.0               # the two M1.6 holes in the gearbox face, along Y
M16_CLEAR_R = 0.95
MOTOR_POST_Y = 4.0                 # base posts under each motor, half width along Y
MOTOR_HOLDERS = [(21.4, IN_X - 1.0)]   # one short U cradle per side under the gearbox and can end (|x| range), clear of the battery's end walls
MOTOR_CHEEK, MOTOR_CHEEK_UP = 1.4, 2.0   # cheek thickness, how far above the axle line they reach

# ------------------------------------------------------------------ wheel + tyre
WHEEL_GAP = 2.0                    # side wall to wheel
WHEEL_W = 9.0
RIM_R = 19.0
TYRE_T = 3.0                       # -> 44 mm over the tyre, axle at 22 mm
FLANGE = 1.2
FLANGE_W = 0.8
HUB_R = 5.5                        # room for the set screw's nut
SET_Z = 6.0                        # set screw height above the outer face (clear of the spokes, which stop at 3)
M2_NUT_AF, M2_NUT_T = 4.0, 1.6     # M2 hex nut: across flats, thickness
SPOKES = 6

# ------------------------------------------------------------------ battery 602035 (MEASURE YOURS), flat on the base floor
BAT_T, BAT_W, BAT_L = 6.0, 22.0, 39.0   # LiPo as measured (39 x 22, with its protection PCB): thickness (Z), across Y, across X
BAT_Y = 3.8                             # flat on the base floor under the motors, in front of the standing TP4056
BAT_Z0 = FLOOR                          # glued to the floor; the TP4056's lead (JST plug) is the only wire to the shell
BAT_CLIP = 0.6                          # snap lip over each end of the cell

# ------------------------------------------------------------------ 1.3" SH1106 OLED module (MEASURE YOURS)
DISP_BOARD_W, DISP_BOARD_H = 35.4, 33.5
DISP_STACK = 4.0                   # glass + PCB
DISP_BOARD_DZ = 1.5                # board centre above the active area's centre (header on top)
WIN_W, WIN_H, WIN_R = 31.0, 17.0, 1.5   # active area 29.4 x 14.7
WIN_Z = 34.0
OLED_POST_X = (12.5, 15.5)         # base posts under the board, each side

# ------------------------------------------------------------------ tray (ESP32-C3 Super Mini + MX1508)
TRAY_Z = 33.5                      # underside of the tray (clears the standing TP4056)
TRAY_T = 1.6
TRAY_Y0 = -14.0                    # front edge, behind the OLED; leaves a wire gap
MCU_W, MCU_L, MCU_T = 18.0, 22.5, 1.2   # ESP32-C3 Super Mini: across X, along Y, PCB thickness
MCU_X = 12.0                       # +X side: its USB-C is on the left seen from behind
MCU_STANDOFF = 1.0
MX_W, MX_L = 21.5, 24.7            # across X, along Y
MX_X = -11.5
RAIL_D = 1.5                       # drawer rails on the side walls: how far they reach in over the tray edge
RAIL_LIP = 1.3                     # lip under the tray edge (a short flat overhang when the shell prints)
M2_PILOT_R = 0.8

# ------------------------------------------------------------------ base screws (ST2.9 up through the floor)
BASE_SCREWS = [(-24.5, -15.0), (24.5, -15.0), (-27.0, 11.0), (27.0, 11.0)]   # back pair clears the gearbox cradles
BASE_BOSS_HALF, BASE_BOSS_H = 3.0, 8.0     # square bosses webbed into the walls, 45 deg roof over them
BASE_SCREW_DEPTH = 7.0

# ------------------------------------------------------------------ top: touch, ears, tail
TTP_Y = -12.5                      # TTP223 under the top between the ears; PCB long side across X
TTP_RECESS = (11.0, 8.0, 0.8)      # thinner top over the pad: along X, along Y, depth (1.2 mm of PLA left)
EAR_X, EAR_Y = W / 2 - 13.0, -14.0    # 20: flange clears the touch channel inside and the wall outside
EAR_HALF, EAR_H, EAR_THK = 8.0, 12.0, 3.0
EAR_FLANGE = (2.0, 1.5)            # flange under the top: overhang each side along X, thickness
EAR_SLOT = (2 * EAR_HALF + 0.4, EAR_THK + 0.4)   # the whole ear passes up through it
TAIL_Y, TAIL_THK = 14.5, 5.0
TAB_H = 2.5                                   # tabs under the top that locate the back wall's rim
LAP_T, LAP_GAP = 0.8, 0.1                     # lip under the top's back edge, outside the back wall's rabbet
TAIL_W = 2.5                                  # half width of the stem along Y
TAIL_SLOT = (TAIL_THK + 0.4, 2 * TAIL_W + 0.4)   # the stem goes down through the top, flush underneath
TAIL_SCREW_DEPTH = 7.0                        # M2 x 8 self-tapping + washer from inside

# ------------------------------------------------------------------ side walls: switch (+X), piezo (-X)
SW_L, SW_H, SW_D = 8.6, 3.6, 3.5
SW_Y, SW_Z = 6.5, 50.0             # long side vertical
SW_LEVER = (4.6, 2.2)              # along Z, along Y
PIEZO_Y, PIEZO_Z = 3.0, 48.5       # face against the -X wall, above the tray rail
PIEZO_CUP_WALL, PIEZO_CUP_H = 1.0, 3.0

# ------------------------------------------------------------------ back wall
USB_W, USB_H = 12.0, 7.0
EDGE_CHAMFER = 0.8                 # outside bottom edge
WHEEL_WEB = 1.2                    # solid web on the wheel's outer face

# ------------------------------------------------------------------ skids
SKID_X, SKID_Y = 13.8, 12.0        # two rear anti-tip skids, under the battery's back corners
SKID_R = 2.5
SKID_HOLE_R = SKID_R + 0.1         # the skid drops through from inside
SKID_FLANGE_R, SKID_CB_R, SKID_CB_D = 3.6, 3.9, 1.0   # flange, counterbore in the floor top, its depth

# ------------------------------------------------------------------ TP4056 USB-C charger (MEASURE YOURS), standing on the base
# Stands against the back wall (PCB flat to it, parts facing forward), USB-C at the bottom edge pointing down
# through a rounded hole in the floor: hidden underneath, tip the cat over to charge.
TP_L, TP_W, TP_T = 12.5, 8.8, 1.6  # mini USB-C module: tall (Z), across X, PCB (MEASURE YOURS)
TP_USB_W, TP_USB_H, TP_USB_L = 8.94, 3.3, 7.3   # USB-C socket: width, height off the PCB, depth
TP_OVERHANG = 1.2                  # socket past the PCB's bottom edge (MEASURE YOURS)
TP_MOUTH_Z = Z0 + 0.3              # socket mouth, just inside the floor's underside
TP_PCB_Y1 = IN_Y - 0.05            # PCB back face, against the back wall
TP_PARTS = 2.0                     # other parts on the PCB's front face (chip, LEDs)
TP_HOLE = (9.6, 3.9)               # rounded (stadium) hole in the floor round the socket

# ------------------------------------------------------------------ front wheel (fixed, holder printed with the base)
# 10 mm wheel on a 1.75 mm filament axle. Two arms hang from the pocket roof down to the floor underside
# (so they start on the print bed).
CASTER_Y = -14.5                   # wheel centre (forward: room for the TP4056 behind the pocket)
CW_R, CW_W = 5.0, 3.6              # wheel radius, width
CW_BORE_R = 1.0                    # free on 1.75 mm filament
CAXLE_Z = CW_R                     # wheel touches the desk
CF_GAP = 0.4                       # wheel to arm, each side
CF_ARM_T = 1.4
CF_ARM_Y = 3.0                     # arm half length along Y
CF_AXLE_R = 0.85                   # press fit on 1.75 mm filament
CF_FEED_R = 1.0                    # clearance holes in the pocket wall: the axle is threaded in from inside
CF_FEED_X = 16.0                   # groove in the floor top that guides the filament in
POCKET_R = 5.8                     # wheel + clearance
POCKET_WALL = 1.2
ROOF_Z0, ROOF_T = 2 * CW_R + 0.6, 1.6

CREAM = "#f4efe6"
ORANGE = "#e8743b"
GREY = "#5b5f6b"
TYRE = "#26272b"
PINK = "#f2b8c6"


def tpu():
    from bd_materials import plastics
    from bd_materials.processes import fdm

    return plastics.tpu(process=fdm(layer_height_mm=0.2))


def solid(shape, label, color, material=None):
    s = shape.solids()[0] if len(shape.solids()) == 1 else shape
    s.material = material or pla()
    s.label, s.color = label, color
    return s


# ================================================================== 2D
def outline(gap: float = 0.0) -> bd.Face:
    face = bd.RectangleRounded(W, D, R).faces()[0]
    if gap:
        face = bd.offset(face, amount=-gap, kind=bd.Kind.ARC).faces()[0]
    return face


def _xz_prism(pts, y0, y1):
    prof = bd.Plane.XZ * bd.Polygon(*pts, align=None)
    return bd.extrude(prof, amount=200, both=True) & box(-100, 100, y0, y1, -100, 200)


def wedge_x_down(x_wall, s, y0, y1, zbot, depth):
    """45 deg block on a side wall (inner face at s*x_wall): flat underneath at zbot, sloping up into the wall.
    The shell prints upside down, so this is the self-supporting shape there."""
    return _xz_prism([(s * x_wall, zbot), (s * (x_wall - depth), zbot), (s * x_wall, zbot + depth)], y0, y1)


def wedge_y_down(y_wall, s, x0, x1, zbot, depth):
    """Same on the front/back wall (inner face at s*y_wall), running x0..x1."""
    pts = [(s * y_wall, zbot), (s * (y_wall - depth), zbot), (s * y_wall, zbot + depth)]
    prof = bd.Plane.YZ * bd.Polygon(*pts, align=None)
    return bd.extrude(prof, amount=200, both=True) & box(x0, x1, -100, 100, -100, 200)


def envelope():
    env = prism(outline(), Z0, ZTOP)
    return bd.chamfer(env.edges().group_by(bd.Axis.Z)[0], EDGE_CHAMFER)


def disp_board_z():
    return WIN_Z + DISP_BOARD_DZ


# ================================================================== shell (top + front + sides)
def shell_body():
    env = envelope()
    body = (env - prism(outline(T), Z0 - 1, ZTOP + 1)) - box(-W, W, Y_CUT, D, Z0 - 1, ZTOP + 1)
    top = prism(outline(), ZTOP, ZTOP + LID_T)
    top = bd.fillet(top.edges().group_by(bd.Axis.Z)[-1], 1.2)
    body += top

    feats = []
    # base screw bosses, low in the corners, webbed into the side wall, 45 deg roof (prints upside down)
    for x, y in BASE_SCREWS:
        s = 1 if x > 0 else -1
        xa = x - s * BASE_BOSS_HALF
        xw = s * (IN_X + 0.5)
        zr = FLOOR + BASE_BOSS_H
        feats.append(_xz_prism([(xa, FLOOR), (xw, FLOOR), (xw, zr + abs(xw - xa)), (xa, zr)],
                               y - BASE_BOSS_HALF, y + BASE_BOSS_HALF))
    # OLED channel: side ribs with lips behind the board, stop above it (the base's posts hold it up)
    bw, bh = DISP_BOARD_W + 2 * FIT, DISP_BOARD_H + 2 * FIT
    bz = disp_board_z()
    yb = -IN_Y + DISP_STACK + FIT
    z0r, z1r = bz - bh / 2 + 3, bz + bh / 2 - 3
    y0r, y1r = -IN_Y - 0.5, yb + 1.2
    rib_yz = bd.Plane.YZ * bd.Polygon((y0r, z0r), (y1r, z0r), (y1r, z1r), (y0r, z1r + (y1r - y0r)), align=None)
    rib_yz = bd.extrude(rib_yz, amount=100, both=True)   # top end sloped 45 deg into the front wall
    for s in (-1, 1):
        feats.append(rib_yz & box(s * bw / 2, s * (bw / 2 + 1.2), -D, D, 0, 100))
        feats.append(rib_yz & box(s * (bw / 2 - 1.5), s * (bw / 2 + 1.2), yb, D, 0, 100))
    feats.append(wedge_y_down(IN_Y + 0.5, -1, -bw / 2 + 3, bw / 2 - 3, bz + bh / 2, DISP_STACK + 0.5))
    # tray drawer: a C rail on each side wall (lip under the tray edge, rail over it with a 45 deg top),
    # front stop at the front end; the tray slides in from the open back, the base's back wall closes it in
    zt = TRAY_Z + TRAY_T + 0.25
    for s in (-1, 1):
        feats.append(box(s * (IN_X - RAIL_LIP), s * (IN_X + 0.5), TRAY_Y0 - 1.2, Y_CUT, TRAY_Z - 1.2, TRAY_Z - 0.25))
        feats.append(box(s * (IN_X - RAIL_D), s * (IN_X + 0.5), TRAY_Y0 - 1.2, Y_CUT, zt, zt + 1.5))
        feats.append(wedge_x_down(IN_X + 0.5, s, TRAY_Y0 - 1.2, Y_CUT, zt + 1.5, RAIL_D + 0.5))
        feats.append(box(s * (IN_X - RAIL_D), s * (IN_X + 0.5), TRAY_Y0 - 1.2 - FIT, TRAY_Y0 - FIT, TRAY_Z - 1.2, zt + 1.5))
    # TTP223 channel under the top: two rails along Y with lips, stop at the front; PCB slides in from the back
    gap = TTP_T + 0.3
    zl = ZTOP - gap
    xr = TTP_L / 2 + FIT
    ty0, ty1 = TTP_Y - TTP_W / 2 - FIT, TTP_Y + TTP_W / 2 + FIT
    for s in (-1, 1):
        feats.append(box(s * xr, s * (xr + 1.2), -IN_Y - 0.5, ty1, zl - 1.2, ZTOP + 0.5))
        feats.append(box(s * (xr - 1.3), s * xr, ty0, ty1, zl - 1.2, zl))
    feats.append(box(-xr - 1.2, xr + 1.2, -IN_Y - 0.5, ty0, zl - 1.2, ZTOP + 0.5))   # front stop, into the wall
    # lap joint with the base's back wall: a ring of tabs inside it and a thin lip outside its top rabbet,
    # all the way round the back, so the wall's top edge is trapped in a groove (no bowing in or out)
    ring = prism(outline(T + 0.2), ZTOP - TAB_H, ZTOP + 0.5) - prism(outline(T + 1.4), ZTOP - 3, ZTOP + 1)
    feats.append(ring & box(-W, W, Y_CUT, D, 0, 100))
    lip = prism(outline(), ZTOP - TAB_H, ZTOP + 0.5) - prism(outline(LAP_T), ZTOP - 3, ZTOP + 1)
    feats.append(lip & box(-W, W, Y_CUT, D, 0, 100))
    # switch frame on the +X wall, 45 deg over its top bar
    fl, fh = SW_L + 2 * FIT, SW_H + 2 * FIT
    frame = box(IN_X - 2.5, IN_X + 0.5, SW_Y - fh / 2 - 1.0, SW_Y + fh / 2 + 1.0, SW_Z - fl / 2 - 1.0, SW_Z + fl / 2 + 1.0)
    frame -= box(IN_X - 3, IN_X + 1, SW_Y - fh / 2, SW_Y + fh / 2, SW_Z - fl / 2, SW_Z + fl / 2)
    feats.append(frame)
    feats.append(wedge_x_down(IN_X + 0.5, 1, SW_Y - fh / 2 - 1.0, SW_Y + fh / 2 + 1.0, SW_Z + fl / 2 + 1.0, 3.0))
    # piezo cup on the -X wall
    pr = PIEZO_D / 2 + FIT
    cup = bd.Cylinder(pr + PIEZO_CUP_WALL, PIEZO_CUP_H + 0.5, align=(bd.Align.CENTER, bd.Align.CENTER, bd.Align.MIN)) - \
        bd.Cylinder(pr, PIEZO_CUP_H + 2, align=(bd.Align.CENTER, bd.Align.CENTER, bd.Align.MIN))
    feats.append(bd.Pos(-IN_X - 0.5, PIEZO_Y, PIEZO_Z) * bd.Rot(0, 90, 0) * cup)

    for f in feats:
        body += f & (env + top)

    # cuts: touch recess, ear + tail slots, switch lever, piezo grille
    rx, ry, rd = TTP_RECESS
    body -= box(-rx / 2, rx / 2, TTP_Y - ry / 2, TTP_Y + ry / 2, ZTOP - 0.5, ZTOP + rd)
    for s in (-1, 1):
        body -= bd.Pos(s * EAR_X, EAR_Y, ZTOP + 1) * bd.Box(EAR_SLOT[0], EAR_SLOT[1], 4)
    body -= bd.Pos(0, TAIL_Y, ZTOP + 1) * bd.Box(TAIL_SLOT[0], TAIL_SLOT[1], 4)
    body -= box(IN_X - 1, W / 2 + 1, SW_Y - SW_LEVER[1] / 2, SW_Y + SW_LEVER[1] / 2,
                SW_Z - SW_LEVER[0] / 2, SW_Z + SW_LEVER[0] / 2)
    for hy, hz in [(0, 0)] + [(3.3 * math.cos(math.radians(a)), 3.3 * math.sin(math.radians(a))) for a in range(0, 360, 60)]:
        body -= bd.Pos(-W / 2 + T / 2, PIEZO_Y + hy, PIEZO_Z + hz) * bd.Rot(0, 90, 0) * bd.Cylinder(0.75, T + 2)
    # OLED window + 45 deg bevel on the outside
    win = bd.RectangleRounded(WIN_W, WIN_H, WIN_R)
    body -= bd.Pos(0, -D / 2, WIN_Z) * bd.Rot(90, 0, 0) * bd.extrude(win, amount=T + 2, both=True)
    body -= bd.Pos(0, -D / 2, WIN_Z) * bd.Rot(-90, 0, 0) * bd.loft([
        bd.Plane.XY.offset(-0.01) * bd.RectangleRounded(WIN_W + 2.0, WIN_H + 2.0, WIN_R + 1.0),
        bd.Plane.XY.offset(1.0) * bd.RectangleRounded(WIN_W, WIN_H, WIN_R),
    ])
    # shaft + motor screw holes through the side walls
    for s in (-1, 1):
        body -= bd.Pos(s * (W / 2), 0, AXLE_Z) * bd.Rot(0, 90, 0) * bd.Cylinder(N20_BOSS_D / 2 + 0.5, 3 * T)
        for d in (-1, 1):
            body -= bd.Pos(s * (W / 2), d * N20_HOLE_PITCH / 2, AXLE_Z) * bd.Rot(0, 90, 0) * bd.Cylinder(M16_CLEAR_R, 3 * T)
    # pilots: base screws up into the bosses, tray screws up into the posts
    for x, y in BASE_SCREWS:
        body -= bd.Pos(x, y, FLOOR - 0.01) * bd.Cylinder(
            BOSS_HOLE_R, BASE_SCREW_DEPTH, align=(bd.Align.CENTER, bd.Align.CENTER, bd.Align.MIN))
    assert EAR_X - EAR_HALF - EAR_FLANGE[0] > xr + 1.2 + 0.5, "ear flange hits the touch channel"
    assert EAR_X + EAR_HALF + EAR_FLANGE[0] < IN_X - 0.5, "ear flange runs into the side wall"
    assert len(body.solids()) == 1, "a shell feature is floating"
    return solid(body, "shell", ORANGE)


# ================================================================== base (floor + back wall, one L piece)
def base_body():
    assert CW_R + 0.6 <= POCKET_R, "front wheel rubs the pocket"
    assert CAXLE_Z - CF_AXLE_R - Z0 >= 1.0, "no room under the axle"
    env = envelope()
    body = prism(outline(T + FIT), Z0, FLOOR)
    body += (env - prism(outline(T), FLOOR, ZTOP + 1)) & box(-W, W, Y_CUT, D, Z0 - 1, ZTOP + 1)

    feats = []
    # motor holders: a U cradle under each gearbox and each can. The post in the middle pushes the motor up
    # against its screws; the two cheeks close round its sides as the base goes on
    for s in (-1, 1):
        for xa, xb in MOTOR_HOLDERS:
            feats.append(box(s * xa, s * xb, -MOTOR_POST_Y, MOTOR_POST_Y, FLOOR - 0.5, AXLE_Z - N20_H / 2 - 0.1))
            for d in (-1, 1):
                y0 = d * (N20_W / 2 + FIT)
                feats.append(box(s * xa, s * xb, y0, y0 + d * MOTOR_CHEEK, FLOOR - 0.5, AXLE_Z + MOTOR_CHEEK_UP))
    # LiPo bay on the floor: an end wall at each side with a snap lip over the cell, low stops front and back
    assert BAT_Y - BAT_W / 2 - (CASTER_Y + POCKET_R + POCKET_WALL) >= 0.2, "battery hits the front wheel pocket"
    assert BAT_Z0 + BAT_T + 1.5 < AXLE_Z - N20_H / 2, "battery hits the motors"
    tp_front = TP_PCB_Y1 - TP_T - TP_USB_H
    assert tp_front - (BAT_Y + BAT_W / 2) >= 0.2, "battery hits the TP4056's socket"
    assert TP_MOUTH_Z + TP_OVERHANG + TP_L < TRAY_Z - 0.5, "TP4056 hits the tray"
    bx = BAT_L / 2 + FIT
    by0, by1 = BAT_Y - BAT_W / 2 - FIT, BAT_Y + BAT_W / 2 + FIT
    zc = BAT_Z0 + BAT_T + 0.15
    for s in (-1, 1):
        feats.append(box(s * bx, s * (bx + 1.2), by0 + 3, by1 - 3, FLOOR - 0.5, zc + 1.4))
        feats.append(_xz_prism([(s * bx, zc), (s * (bx - BAT_CLIP), zc), (s * (bx - BAT_CLIP), zc + 0.4),
                                       (s * bx, zc + 1.2)], by0 + 3, by1 - 3))   # lead-in on top
        feats.append(box(s * 9.0, s * 16.0, by0 - 1.2, by0, FLOOR - 0.5, BAT_Z0 + 3.0))
        feats.append(box(s * 5.5, s * 9.4, by1, by1 + 1.2, FLOOR - 0.5, BAT_Z0 + 3.0))   # between the socket and the skid counterbore
    # TP4056 guides: a channel each side of the PCB against the back wall, a lip in front of each edge
    tw = TP_W / 2 + FIT
    pcb_y0 = TP_PCB_Y1 - TP_T
    # the socket is as wide as the board, so no front lips (the socket would hit them on the way in): two side
    # walls locate the edges, the socket sits in the floor hole, hot glue holds the PCB to the back wall
    g_top = TP_MOUTH_Z + TP_OVERHANG + TP_L + 1.0
    for s in (-1, 1):
        feats.append(box(s * tw, s * (tw + 1.2), pcb_y0 - FIT, IN_Y + 0.5, FLOOR - 0.5, g_top))
    # posts under the OLED board
    bz = disp_board_z()
    for s in (-1, 1):
        feats.append(box(s * OLED_POST_X[0], s * OLED_POST_X[1], -IN_Y + 0.3, -IN_Y + DISP_STACK - 0.3,
                         FLOOR - 0.5, bz - DISP_BOARD_H / 2 - 0.1))
    # front wheel pocket: a ring wall up from the floor and a roof
    ring = bd.Pos(0, CASTER_Y, (Z0 + ROOF_Z0 + ROOF_T) / 2) * (
        bd.Cylinder(POCKET_R + POCKET_WALL, ROOF_Z0 + ROOF_T - Z0) - bd.Cylinder(POCKET_R, ROOF_Z0 + ROOF_T - Z0 + 1))
    ring += bd.Pos(0, CASTER_Y, ROOF_Z0 + ROOF_T / 2) * bd.Cylinder(POCKET_R + 0.1, ROOF_T)
    feats.append(ring & prism(outline(T + FIT), Z0, ZTOP))   # flat where it meets the shell's front wall
    for f in feats:
        body += f

    # rabbet on the outside of the back wall's top edge: the shell's lip covers it, flush outside
    body -= (prism(outline(), ZTOP - TAB_H - LAP_GAP, ZTOP + 1) - prism(outline(LAP_T + LAP_GAP), ZTOP - 4, ZTOP + 2)) & \
        box(-W, W, Y_CUT - 0.01, D, 0, 100)
    # TP4056: groove in the floor top for the PCB's bottom edge, rounded hole down through the floor for the socket
    pcb_z0 = TP_MOUTH_Z + TP_OVERHANG
    body -= box(-tw, tw, pcb_y0 - FIT, IN_Y + 0.01, pcb_z0 - 0.3, FLOOR + 0.1)
    hw, hh = TP_HOLE
    body -= bd.Pos(0, pcb_y0 - TP_USB_H / 2, Z0 - 1) * bd.extrude(
        bd.SlotCenterToCenter(hw - hh, hh), amount=T + 2)
    assert pcb_z0 - 0.3 - Z0 >= 0.8, "floor under the PCB groove too thin"
    # base screws: clearance up through the floor, countersunk underneath
    for x, y in BASE_SCREWS:
        body -= bd.Pos(x, y, Z0 - 1) * bd.Cylinder(SCREW_CLEAR_R, T + 2, align=(bd.Align.CENTER, bd.Align.CENTER, bd.Align.MIN))
        body -= bd.Pos(x, y, Z0 - 0.01) * bd.Cone(
            2.9, SCREW_CLEAR_R, 1.25, align=(bd.Align.CENTER, bd.Align.CENTER, bd.Align.MIN))
    # skid holes + counterbores, wheel pocket
    for sx in (-SKID_X, SKID_X):
        body -= bd.Pos(sx, SKID_Y, Z0 + T / 2) * bd.Cylinder(SKID_HOLE_R, T + 2)
        body -= bd.Pos(sx, SKID_Y, FLOOR - SKID_CB_D) * bd.Cylinder(
            SKID_CB_R, SKID_CB_D + 1, align=(bd.Align.CENTER, bd.Align.CENTER, bd.Align.MIN))
    body -= bd.Pos(0, CASTER_Y, (Z0 - 1 + ROOF_Z0) / 2) * bd.Cylinder(POCKET_R, ROOF_Z0 - Z0 + 1)
    # wheel holder: two arms from the roof down to the floor underside, closed axle holes
    x_in = CW_W / 2 + CF_GAP
    for s in (-1, 1):
        arm = box(s * x_in, s * (x_in + CF_ARM_T), CASTER_Y - CF_ARM_Y, CASTER_Y + CF_ARM_Y, Z0, ROOF_Z0 + 0.1)
        arm -= bd.Pos(s * (x_in + CF_ARM_T / 2), CASTER_Y, CAXLE_Z) * bd.Rot(0, 90, 0) * bd.Cylinder(CF_AXLE_R, CF_ARM_T + 2)
        body += arm
    # axle feed: through the pocket wall on both sides, and a groove in the floor top on +X to guide it in
    body -= bd.Pos(0, CASTER_Y, CAXLE_Z) * bd.Rot(0, 90, 0) * bd.Cylinder(CF_FEED_R, 2 * (POCKET_R + POCKET_WALL) + 1)
    body -= bd.Pos((POCKET_R + CF_FEED_X) / 2, CASTER_Y, CAXLE_Z) * bd.Rot(0, 90, 0) * bd.Cylinder(
        CF_FEED_R, CF_FEED_X - POCKET_R)
    assert len(body.solids()) == 1, "a base feature is floating"
    return solid(body, "base", CREAM)


# ================================================================== tray
def tray_body():
    z0, z1 = TRAY_Z, TRAY_Z + TRAY_T
    tray = prism(outline(T + 0.3), z0, z1) & box(-W, W, TRAY_Y0, D, z0 - 1, z1 + 1)
    # wire slots near the front corners (the edge strip outside them runs in the drawer rails), front-centre gap
    for s in (-1, 1):
        tray -= box(s * 23.0, s * (IN_X - RAIL_D - 1.0), TRAY_Y0 - 1, -10.0, z0 - 1, z1 + 1)
    tray -= box(-4, 4, TRAY_Y0 - 1, TRAY_Y0 + 4, z0 - 1, z1 + 1)
    # ESP32 pocket: standoff pads + a low fence on three sides, open at the back (USB-C)
    xy1 = IN_Y - 0.4
    xy0 = xy1 - MCU_L
    xw = MCU_W / 2 + FIT
    for s in (-1, 1):
        tray += box(MCU_X + s * xw, MCU_X + s * (xw + 1.2), xy0 - 1.2, xy1 - 3, z1, z1 + MCU_STANDOFF + MCU_T + 1.0)
        tray += box(MCU_X + s * (xw - 1.5), MCU_X + s * xw, xy0, xy1 - 3, z1, z1 + MCU_STANDOFF)
    tray += box(MCU_X - xw - 1.2, MCU_X + xw + 1.2, xy0 - FIT - 1.2, xy0 - FIT, z1, z1 + MCU_STANDOFF + MCU_T + 1.0)
    # MX1508 fence (corners only, the board drops in; a dab of glue or foam tape)
    my1 = IN_Y - 1.5
    my0 = my1 - MX_L - 2 * FIT
    mw = MX_W / 2 + FIT
    for sx in (-1, 1):
        for y in (my0, my1):
            sy = -1 if y == my0 else 1
            cx, cy = MX_X + sx * mw, y
            tray += box(cx, cx + sx * 1.2, cy, cy - sy * 4, z1, z1 + 2.0) & box(-W, W, -D, IN_Y - 0.4, 0, 100)
            tray += box(cx, cx - sx * 4, cy, cy + sy * 1.2, z1, z1 + 2.0) & box(-W, W, -D, IN_Y - 0.4, 0, 100)
    return solid(tray, "tray", GREY)


# ================================================================== ears, tail (world frame)
def ear_body(s: int):
    """Ear standing on the top: profile in XZ, EAR_THK thick along Y, tenon into the lid slot."""
    cx, top = s * EAR_X, ZTOP + LID_T
    prof = bd.Polygon((cx - EAR_HALF, top), (cx + EAR_HALF, top), (cx + s * 2.0, top + EAR_H), align=None)
    face = prof.faces()[0]
    tip = [v for v in face.vertices() if v.Y > top + EAR_H - 0.1]
    face = face.fillet_2d(2.0, tip)
    ear = bd.extrude(bd.Plane.XZ * face, amount=EAR_THK / 2, both=True)
    ear = bd.Pos(0, EAR_Y, 0) * ear
    # pink inner ear: shallow recess on the front face
    inner = bd.Polygon((cx - EAR_HALF + 3.2, top + 1.6), (cx + EAR_HALF - 3.2, top + 1.6),
                       (cx + s * 1.5, top + EAR_H - 3.2), align=None)
    ear -= bd.Pos(0, EAR_Y - EAR_THK / 2 + 0.6, 0) * bd.extrude(bd.Plane.XZ * inner, amount=1.0)
    # neck through the lid, flange underneath
    ear += box(cx - EAR_HALF, cx + EAR_HALF, EAR_Y - EAR_THK / 2, EAR_Y + EAR_THK / 2, ZTOP - 0.05, top + 0.01)
    ear += box(cx - EAR_HALF - EAR_FLANGE[0], cx + EAR_HALF + EAR_FLANGE[0], EAR_Y - EAR_THK / 2, EAR_Y + EAR_THK / 2,
               ZTOP - 0.05 - EAR_FLANGE[1], ZTOP - 0.05)
    return ear


def tail_body():
    """Hook-shaped tail standing on the lid's back edge, curling out behind.
    Profile in YZ, TAIL_THK along X. Separate print: a peg goes down through the top slot."""
    top = ZTOP + LID_T
    stem_h = 9.0
    rm, w = 6.5, TAIL_W
    cz = top + stem_h
    cy = TAIL_Y + rm
    stem = bd.Pos(TAIL_Y, top + stem_h / 2) * bd.Rectangle(2 * w, stem_h)
    ring = (bd.Pos(cy, cz) * (bd.Circle(rm + w) - bd.Circle(rm - w))) & (bd.Pos(cy, cz + 10) * bd.Rectangle(40, 20))
    tip = bd.Pos(cy + rm, cz) * bd.Circle(w)
    face = (stem + ring + tip).faces()[0]
    tail = bd.extrude(bd.Plane.YZ * face, amount=TAIL_THK / 2, both=True)
    tail += box(-TAIL_THK / 2, TAIL_THK / 2, TAIL_Y - w, TAIL_Y + w, ZTOP + 0.05, top + 0.1)   # flush under the top
    tail -= bd.Pos(0, TAIL_Y, ZTOP) * bd.Cylinder(
        M2_PILOT_R, TAIL_SCREW_DEPTH, align=(bd.Align.CENTER, bd.Align.CENTER, bd.Align.MIN))
    return tail


# ================================================================== wheel, tyre (local: outer face on z=0, axis Z)
def wheel_local():
    rim = bd.Cylinder(RIM_R, WHEEL_W, align=(bd.Align.CENTER, bd.Align.CENTER, bd.Align.MIN)) - \
        bd.Cylinder(RIM_R - 1.6, WHEEL_W + 2, align=(bd.Align.CENTER, bd.Align.CENTER, bd.Align.MIN))
    for z in (0, WHEEL_W - FLANGE_W):
        rim += bd.Pos(0, 0, z) * (
            bd.Cylinder(RIM_R + FLANGE, FLANGE_W, align=(bd.Align.CENTER, bd.Align.CENTER, bd.Align.MIN)) -
            bd.Cylinder(RIM_R - 0.5, FLANGE_W + 1, align=(bd.Align.CENTER, bd.Align.CENTER, bd.Align.MIN)))
    hub = bd.Cylinder(HUB_R, WHEEL_W, align=(bd.Align.CENTER, bd.Align.CENTER, bd.Align.MIN))
    spokes = None
    for i in range(SPOKES):
        a = 360 / SPOKES * i
        sp = bd.Rot(0, 0, a) * bd.Pos((HUB_R + RIM_R) / 2 - 0.5, 0, 0) * bd.Box(RIM_R - HUB_R, 2.6, 3.0, align=(
            bd.Align.CENTER, bd.Align.CENTER, bd.Align.MIN))
        spokes = sp if spokes is None else spokes + sp
    w = rim + hub + spokes
    w += bd.Cylinder(RIM_R - 0.8, WHEEL_WEB, align=(bd.Align.CENTER, bd.Align.CENTER, bd.Align.MIN))   # finger guard
    # D bore from the inner face, blind 2.5 mm short of the outer face
    bore = bd.Circle(N20_SHAFT_D / 2 + 0.05) & bd.Pos(0, -0.6) * bd.Rectangle(4, N20_SHAFT_FLAT + 0.05 + 1.2)
    depth = WHEEL_W - 2.5
    w -= bd.Pos(0, 0, WHEEL_W - depth) * bd.extrude(bore, amount=depth + 1)
    # set screw: M2 x 4 grub screw onto the shaft flat (+Y), in a captive M2 nut that drops into a slot from the
    # inner face; turned with a 0.9 mm hex key through a hole in the rim, which the tyre then covers
    flat_y = -0.6 + (N20_SHAFT_FLAT + 0.05 + 1.2) / 2
    ny0 = flat_y + 1.0
    w -= box(-(M2_NUT_AF / 2 + 0.1), M2_NUT_AF / 2 + 0.1, ny0, ny0 + M2_NUT_T + 0.25, SET_Z - 2.45, WHEEL_W + 1)
    w -= bd.Pos(0, (RIM_R + 1) / 2, SET_Z) * bd.Rot(90, 0, 0) * bd.Cylinder(1.1, RIM_R + 1)
    w -= bd.Pos(0, RIM_R - 0.8, SET_Z) * bd.Rot(90, 0, 0) * bd.Cylinder(1.4, 3.0)   # key access through the rim
    assert ny0 + M2_NUT_T + 0.25 < HUB_R - 0.8, "nut slot breaks out of the hub"
    return w


def tyre_local():
    t = bd.Cylinder(RIM_R + TYRE_T, WHEEL_W - 2 * FLANGE_W - 0.2, align=(bd.Align.CENTER, bd.Align.CENTER, bd.Align.MIN))
    t -= bd.Cylinder(RIM_R - 0.4, WHEEL_W, align=(bd.Align.CENTER, bd.Align.CENTER, bd.Align.MIN))
    # tread: shallow grooves across
    for i in range(24):
        t -= bd.Rot(0, 0, 360 / 24 * i) * bd.Pos(RIM_R + TYRE_T, 0, 0) * bd.Box(1.2, 1.4, 20)
    return t


def wheel_x0():
    return W / 2 + WHEEL_GAP


def place_wheel(shape, s: int, z_shift: float = 0.0):
    """Local outer face (z=0) goes to x = s*(wheel_x0 + WHEEL_W), inner face to s*wheel_x0."""
    outer = wheel_x0() + WHEEL_W
    rot = bd.Rot(0, 90, 0) if s < 0 else bd.Rot(0, -90, 0)
    return bd.Pos(s * outer - s * z_shift, 0, AXLE_Z) * rot * shape


# ================================================================== skid (local: contact face on z=0)
def skid_local(height: float):
    """Flat 3 mm contact pad, 45 deg flank, body up through the floor, flange in the floor-top counterbore."""
    cone_h = min(height, SKID_R - 1.5)
    s = bd.Cone(1.5 if height > cone_h else SKID_R - height, SKID_R, cone_h,
                align=(bd.Align.CENTER, bd.Align.CENTER, bd.Align.MIN))
    if height > cone_h:
        s += bd.Pos(0, 0, cone_h) * bd.Cylinder(SKID_R, height - cone_h, align=(bd.Align.CENTER, bd.Align.CENTER, bd.Align.MIN))
    s += bd.Pos(0, 0, height) * bd.Cylinder(SKID_R, T - SKID_CB_D, align=(bd.Align.CENTER, bd.Align.CENTER, bd.Align.MIN))
    s += bd.Pos(0, 0, height + T - SKID_CB_D) * bd.Cylinder(
        SKID_FLANGE_R, SKID_CB_D - 0.1, align=(bd.Align.CENTER, bd.Align.CENTER, bd.Align.MIN))
    return s


SKID_REAR_H = Z0 - 1.5     # 1.5 mm up: the rover rests on the wheels and the front caster


# ================================================================== front wheel (world frame)
def caster_wheel():
    w = bd.Pos(0, CASTER_Y, CAXLE_Z) * bd.Rot(0, 90, 0) * (
        bd.Cylinder(CW_R, CW_W) - bd.Cylinder(CW_BORE_R, CW_W + 2))
    return w


# ================================================================== stand-ins
def electronics():
    parts = []

    def add(shape, label, color):
        shape.label, shape.color = label, color
        parts.append(shape)

    for i, s in enumerate((-1, 1)):
        gx1 = s * IN_X
        gx0 = s * (IN_X - N20_GEAR_L)
        m = box(gx0, gx1, -N20_W / 2, N20_W / 2, AXLE_Z - N20_H / 2, AXLE_Z + N20_H / 2)
        cx0 = s * (IN_X - N20_GEAR_L - N20_CAN_L)
        m += box(cx0, gx0, -N20_W / 2, N20_W / 2, AXLE_Z - N20_H / 2, AXLE_Z + N20_H / 2)
        m += box(s * (IN_X - N20_GEAR_L - N20_CAN_L - N20_CAP_L), cx0, -4.5, 4.5, AXLE_Z - 4, AXLE_Z + 4)
        m += bd.Pos(s * (IN_X + N20_SHAFT_L / 2), 0, AXLE_Z) * bd.Rot(0, 90, 0) * bd.Cylinder(N20_SHAFT_D / 2 - 0.05, N20_SHAFT_L)
        add(m, f"n20.{i + 1}", "#b8b8b8")
    add(box(-BAT_L / 2, BAT_L / 2, BAT_Y - BAT_W / 2, BAT_Y + BAT_W / 2, BAT_Z0 + 0.02, BAT_Z0 + BAT_T), "lipo_602035", "#8fa3b8")
    add(bd.Pos(0, CASTER_Y, CAXLE_Z) * bd.Rot(0, 90, 0) * bd.Cylinder(0.875, 2 * (POCKET_R + POCKET_WALL) - 0.2),
        "axle_filament", "#e0e0e0")
    bz = disp_board_z()
    add(box(-DISP_BOARD_W / 2, DISP_BOARD_W / 2, -IN_Y, -IN_Y + DISP_STACK, bz - DISP_BOARD_H / 2, bz + DISP_BOARD_H / 2),
        "oled_1in3", "#1d3b6e")
    z1 = TRAY_Z + TRAY_T
    xy1 = IN_Y - 0.4
    xb = z1 + MCU_STANDOFF
    x = box(MCU_X - MCU_W / 2, MCU_X + MCU_W / 2, xy1 - MCU_L, xy1, xb, xb + MCU_T)
    x += box(MCU_X - 4.5, MCU_X + 4.5, xy1 - 7.3, xy1, xb + MCU_T, xb + MCU_T + 3.2)
    add(x, "esp32c3_supermini", "#222222")
    my1 = IN_Y - 1.5 - FIT
    mx = box(MX_X - MX_W / 2, MX_X + MX_W / 2, my1 - MX_L, my1, z1 + 0.05, z1 + 1.65)
    for cy in (my1 - 6, my1 - 15):
        mx += bd.Pos(MX_X - 5, cy, z1 + 1.65 + 4) * bd.Cylinder(3.15, 8)
    add(mx, "mx1508", "#c53030")
    add(box(-TTP_L / 2, TTP_L / 2, TTP_Y - TTP_W / 2, TTP_Y + TTP_W / 2, ZTOP - TTP_T - 0.05, ZTOP - 0.05), "ttp223", "#c53030")
    add(bd.Pos(-IN_X + PIEZO_H / 2 + 0.05, PIEZO_Y, PIEZO_Z) * bd.Rot(0, 90, 0) * bd.Cylinder(PIEZO_D / 2, PIEZO_H), "piezo", "#222222")
    pz0 = TP_MOUTH_Z + TP_OVERHANG
    py0 = TP_PCB_Y1 - TP_T
    tp = box(-TP_W / 2, TP_W / 2, py0, TP_PCB_Y1, pz0, pz0 + TP_L)
    tp += bd.Pos(0, py0 - TP_USB_H / 2, TP_MOUTH_Z) * bd.extrude(
        bd.SlotCenterToCenter(TP_USB_W - TP_USB_H, TP_USB_H), amount=TP_USB_L)   # USB-C socket, rounded ends
    tp += box(-3.0, 3.0, py0 - TP_PARTS, py0, TP_MOUTH_Z + TP_USB_L + 0.2, pz0 + TP_L - 0.5)   # charger chip
    add(tp, "tp4056_usbc", "#1f4fa0")
    add(box(IN_X - SW_D, IN_X - 0.05, SW_Y - SW_H / 2, SW_Y + SW_H / 2, SW_Z - SW_L / 2, SW_Z + SW_L / 2), "switch", "#444444")
    return parts


# ================================================================== print-orientation models
@model
def rover_shell():
    """Top face on the bed, open bottom up: bosses, posts, rails and stops all build up from the top. No supports."""
    c = bd.Rot(180, 0, 0) * shell_body()
    return solid(bd.Pos(0, 0, -c.bounding_box().min.Z) * c, "rover_shell", ORANGE)


@model
def rover_base():
    """Floor on the bed, back wall standing up. No supports."""
    return solid(bd.Pos(0, 0, -Z0) * base_body(), "rover_base", CREAM)


@model
def rover_tray():
    return solid(bd.Pos(0, 0, -TRAY_Z) * tray_body(), "rover_tray", GREY)


@model
def rover_tail():
    """On its side (profile on the bed)."""
    t = bd.Rot(0, 90, 0) * tail_body()
    bb = t.bounding_box()
    return solid(bd.Pos(-bb.center().X, -bb.center().Y, -bb.min.Z) * t, "rover_tail", ORANGE)


def ear_print(s: int, label: str):
    """Back face on the bed, pink recess up."""
    e = bd.Rot(-90, 0, 0) * bd.Pos(-s * EAR_X, -EAR_Y - EAR_THK / 2, -(ZTOP + LID_T)) * ear_body(s)
    bb = e.bounding_box()
    return solid(bd.Pos(0, 0, -bb.min.Z) * e, label, PINK)


@model
def rover_ear():
    """The cat's left ear (+X). Print one."""
    return ear_print(1, "rover_ear")


@model
def rover_ear_right():
    """The cat's right ear (-X), mirror of rover_ear. Print one."""
    return ear_print(-1, "rover_ear_right")


@model
def rover_wheel():
    """Outer face on the bed. Print two."""
    return solid(wheel_local(), "rover_wheel", GREY)


@model
def rover_tyre():
    """TPU 95A. Print two."""
    return solid(tyre_local(), "rover_tyre", TYRE, tpu())


@model
def rover_caster_wheel():
    """Side on the bed."""
    w = bd.Rot(0, -90, 0) * bd.Pos(0, -CASTER_Y, -CAXLE_Z) * caster_wheel()
    bb = w.bounding_box()
    return solid(bd.Pos(0, 0, -bb.min.Z) * w, "rover_caster_wheel", TYRE)


@model
def rover_skid_rear():
    """Flange on the bed. Print two."""
    sk = bd.Rot(180, 0, 0) * skid_local(SKID_REAR_H)
    return solid(bd.Pos(0, 0, -sk.bounding_box().min.Z) * sk, "rover_skid_rear", GREY)


@model
def rover():
    """Assembled, upright, front (face) towards -Y."""
    parts = [shell_body(), base_body(), tray_body(), solid(tail_body(), "tail", ORANGE)]
    for i, s in enumerate((-1, 1)):
        parts.append(solid(ear_body(s), f"ear.{i + 1}", PINK))
        parts.append(solid(place_wheel(wheel_local(), s), f"wheel.{i + 1}", GREY))
        parts.append(solid(place_wheel(bd.Pos(0, 0, FLANGE_W + 0.1) * tyre_local(), s), f"tyre.{i + 1}", TYRE, tpu()))
    parts.append(solid(caster_wheel(), "caster_wheel", TYRE))
    for i, sx in enumerate((-SKID_X, SKID_X)):
        r = bd.Pos(sx, SKID_Y, Z0 - SKID_REAR_H) * skid_local(SKID_REAR_H)
        parts.append(solid(r, f"skid_rear.{i + 1}", GREY))
    parts += electronics()
    asm = bd.Compound(children=parts)
    asm.label = "rover"
    return asm


if __name__ == "__main__":
    rover_shell()
    rover_base()
    rover_tray()
    rover_tail()
    rover_ear()
    rover_ear_right()
    rover_wheel()
    rover_tyre()
    rover_caster_wheel()
    rover_skid_rear()
    rover()
