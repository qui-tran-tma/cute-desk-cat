"""Kitten Rover: a two-wheeled desk cat with an OLED face. FDM printed in PLA (wheels) and TPU (tyres).

Electronics
  ESP32-C3 Super Mini (22.5 x 18 mm, USB-C centred on one short edge, no header pins)   MEASURE YOURS
  1.3" SPI OLED, SH1106 128x64, 7-pin module (PCB about 35.4 x 33.5 mm)   MEASURE YOURS
  MX1508 dual H-bridge module (about 24.7 x 21.5 mm, two 100 uF caps)
  2x N20 gear motor (12 x 10 mm, 24 mm long with the gearbox, 3 mm D shaft), 3-6 V
  LiPo 602535 (6 x 25 x 35 mm, about 450 mAh)                             MEASURE YOURS
  TTP223 touch pad (pat the head), 12 mm passive piezo, SS12D00 slide switch

World frame (assembly): X = axle axis (left/right), -Y = front (the face), +Z up, ground at z=0.

Layout
  tub     plan-rounded box, open top. Front wall: OLED window + board pocket.
          Low: battery flat on the floor between the two motor saddles, pushed to the back.
          Front of the floor: a pocket for the front wheel (ring wall + roof); the wheel's two holder arms
          hang from the roof and print with the tub.
          Middle: N20 motors back to back on the axle line, each gearbox screwed to the side wall
          through its two M1.6 holes, shaft out through the wall.
          Upper: a drop-in tray on 45 deg ledges carries the ESP32-C3 Super Mini (USB-C out of the back wall, +X side)
          and the MX1508 (-X side). 28 mm of wiring room between the tray and the lid.
          The tub has no back wall: its side walls stop where the rear corners start to round (y = Y_CUT),
          so the boards, the tray and the battery all go in from the back as well as from the top.
          A screw boss in the middle of each side wall holds the cover.
  cover   L piece: lid + back wall (with the rounded rear corners) in one print, lid face on the bed, no supports.
          Back wall: USB-C hole, two screw bosses at its foot (ST2.9 up through the tub floor),
          two locating strips that slide inside the tub's side walls.
          Lid: 2x ST2.9 screws, one in the middle of each side. No electronics on the cover: no wires to the tub.
  inside  +X side wall: TTP223 channel (pad behind a 1.2 mm wall, above the wheel) and the power switch.
          Floor, front left: piezo cup, face down over a grille in the floor.
          Slots for the two ears and the tail (all three print separately and push in with a drop of glue).
  wheel   44 mm over the tyre, D-bore push fit on the N20 shaft. TPU tyre stretched into the rim.
  caster  10 mm wheel on a 1.75 mm filament axle. Fixed, no swivel: the axle is threaded from inside the tub
          through the pocket wall and the two holder arms. The rover stands on the two drive wheels and this wheel.
  skid    drops through the rear floor from inside, flange in a counterbore; 1.5 mm off the desk: stops it rocking back when it brakes.

Child safety (rev 3)
  No loose small part can come off a closed rover without a screwdriver:
  ears     pushed up through the lid from inside; a flange under the lid stops them pulling out.
  tail     held by an M2 screw from inside the lid into its peg.
  caster   axle threaded through closed holes in the arms and the pocket wall from inside the tub (no snap slot).
  skid     dropped through the floor from inside; its flange sits in a counterbore under the battery.
  wheels   a solid web on the outer face: no finger through the spokes to the side wall.
  Every way to the LiPo and the boards is behind four ST2.9 screws. Outside floor edge chamfered.

Check: cad model dfm "$ID" --process printing --technology fdm --material pla
"""

import math

import build123d as bd
from cad import model

from enclosure import BOSS_HOLE_R, FIT, PIEZO_D, PIEZO_H, SCREW_CLEAR_R, TTP_L, TTP_T, TTP_W, box, pla, prism

# ------------------------------------------------------------------ body
W = 66.0          # across the axle (was 58: +8 mm between the motor end caps for their terminals and wires)
D = 44.0          # front to back
R = 8.0           # plan corner radius
T = 2.0           # wall
Z0 = 3.0          # underside of the floor (the skids reach the desk)
FLOOR = Z0 + T    # top of the floor
ZTOP = 61.0       # rim of the tub (was 56: +5 mm of wiring room above the tray)
LID_T = 2.0
Y_CUT = D / 2 - R  # 14: tub side walls end here, the cover's back wall (with the round corners) starts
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
MOTOR_SEAT_Z = AXLE_Z - N20_H / 2 - FIT      # slot floor of the saddles = top of the centre table
TABLE_Y = 8.0                                 # half depth, same as the saddles
SADDLE_FLOOR = 2.0                            # cradle floor under each gearbox; a 45 deg gusset carries it from the wall
TABLE_Z0 = MOTOR_SEAT_Z - 2.0                 # 14.75: 2 mm table, 9.5 mm battery headroom
TABLE_LEG_X = (6.0, 7.2)                      # two thin legs in front of the battery, each side of the caster pocket
TABLE_LEG_Y = (-TABLE_Y, -6.5)

# ------------------------------------------------------------------ wheel + tyre
WHEEL_GAP = 2.0                    # side wall to wheel
WHEEL_W = 9.0
RIM_R = 19.0
TYRE_T = 3.0                       # -> 44 mm over the tyre, axle at 22 mm
FLANGE = 1.2
FLANGE_W = 0.8
HUB_R = 4.5
SPOKES = 6

# ------------------------------------------------------------------ battery 602535 (MEASURE YOURS)
BAT_T, BAT_W, BAT_L = 6.0, 25.0, 35.0   # thickness (Z), across Y, across X
BAT_Y = 18.85 - BAT_W / 2               # pushed back against the rear corners, clear of the caster pocket

# ------------------------------------------------------------------ 1.3" SH1106 OLED module (MEASURE YOURS)
DISP_BOARD_W, DISP_BOARD_H = 35.4, 33.5
DISP_STACK = 4.0                   # glass + PCB
DISP_BOARD_DZ = 1.5                # board centre above the active area's centre (header on top)
WIN_W, WIN_H, WIN_R = 31.0, 17.0, 1.5   # active area 29.4 x 14.7
WIN_Z = 34.0

# ------------------------------------------------------------------ tray (ESP32-C3 Super Mini + MX1508)
TRAY_Z = 31.0                      # top of the ledges = underside of the tray
TRAY_T = 1.6
TRAY_Y0 = -14.0                    # front edge, behind the OLED; leaves a wire gap
MCU_W, MCU_L, MCU_T = 18.0, 22.5, 1.2   # ESP32-C3 Super Mini: across X, along Y, PCB thickness
MCU_X = 12.0                       # +X side: its USB-C is on the left seen from behind
MCU_STANDOFF = 1.0
MX_W, MX_L = 21.5, 24.7            # across X, along Y
MX_X = -11.5

# ------------------------------------------------------------------ lid hardware
LID_SCREWS = [(-(W / 2 - T - 2.2), 0.0), (W / 2 - T - 2.2, 0.0)]   # middle of each side, bosses merge into the wall
BOSS_R = 3.0
BOSS_BOTTOM = TRAY_Z + TRAY_T + 0.5 + 2.4   # columns stop above the tray (cone tip 0.5 mm clear) so it slides in from the back
TRAY_STOP_Y = -10.0 - FIT          # front stops on the ledges: the tray's front-corner notches butt against them
SCREW_DEPTH = 8.0
# Touch, speaker and switch all live in the tub: the cover carries no wires and lifts straight off.
TTP_Y, TTP_Z0 = -9.0, 42.0         # TTP223 on the +X side wall, above the wheel (pat the cheek); PCB long side vertical
TTP_RECESS = (8.0, 11.0, 0.8)      # thinner wall over the pad: along Y, along Z, depth (1.2 mm of PLA left)
PIEZO_XY = (-16.0, -13.6)          # face down on the floor, front left; grille through the floor
PIEZO_CUP_WALL, PIEZO_CUP_H = 1.0, 3.0
EAR_X, EAR_Y = W / 2 - 14.0, -14.0    # 19: room for the flange inside the lid tabs
EAR_HALF, EAR_H, EAR_THK = 8.0, 12.0, 3.0
EAR_FLANGE = (2.0, 1.5)            # flange under the lid: overhang each side along X, thickness
EAR_SLOT = (2 * EAR_HALF + 0.4, EAR_THK + 0.4)   # the whole ear passes up through it
TAIL_Y, TAIL_THK = 14.5, 5.0
TAB_H = 2.5                                   # lid locating tabs hang this far below the rim
TAIL_W = 2.5                                  # half width of the stem along Y
TAIL_SLOT = (TAIL_THK + 0.4, 2 * TAIL_W + 0.4)   # the stem goes down through the lid, flush underneath
M2_PILOT_R, TAIL_SCREW_DEPTH = 0.8, 7.0       # M2 x 8 self-tapping + washer from inside
BACK_SCREWS = [(-27.0, 17.0), (27.0, 17.0)]   # cover's back wall to the tub floor, ST2.9 from underneath
BACK_BOSS_R, BACK_BOSS_H = 3.0, 8.0
BACK_SCREW_DEPTH = 7.0
STRIP_Z = (TRAY_Z + TRAY_T + 0.25, ZTOP - 5.0)  # cover locating strips; their feet hold the tray's back corners down
STRIP_L, STRIP_T = 4.0, 1.2
TRAY_POSTS = [(-26.0, -8.0), (26.0, -8.0)]    # posts under the lid hold the tray's front corners down
TRAY_POST = 3.0

# ------------------------------------------------------------------ back wall
USB_W, USB_H = 12.0, 7.0
SW_L, SW_H, SW_D = 8.6, 3.6, 3.5
SW_Y, SW_Z = 6.5, 50.0             # +X side wall, between the lid screw column and the cover strip; long side vertical
SW_LEVER = (4.6, 2.2)              # along Z, along Y
EDGE_CHAMFER = 0.8                 # outside floor edge (also beats elephant foot)
WHEEL_WEB = 1.2                    # solid web on the wheel's outer face

# ------------------------------------------------------------------ skids
SKID_Y = 14.5                      # rear anti-tip skid (under the battery, so it cannot be pushed back in)
SKID_R = 3.5
SKID_HOLE_R = SKID_R + 0.1         # the skid drops through from inside
SKID_FLANGE_R, SKID_CB_R, SKID_CB_D = 5.2, 5.5, 1.0   # flange, counterbore in the floor top, its depth

# ------------------------------------------------------------------ front wheel (fixed, holder printed with the tub)
# 10 mm wheel on a 1.75 mm filament axle. Two arms hang from the pocket roof down to the floor underside
# (so they start on the print bed); the axle pushes up into a snap slot in each arm.
CASTER_Y = -13.8                   # wheel centre
CW_R, CW_W = 5.0, 3.6              # wheel radius, width
CW_BORE_R = 1.0                    # free on 1.75 mm filament
CAXLE_Z = CW_R                     # wheel touches the desk
CF_GAP = 0.4                       # wheel to arm, each side
CF_ARM_T = 1.4
CF_ARM_Y = 3.0                     # arm half length along Y
CF_AXLE_R = 0.85                   # press fit on 1.75 mm filament
CF_FEED_R = 1.0                    # clearance holes in the pocket wall: the axle is threaded in from inside
CF_FEED_X = 16.0                   # groove in the floor top that guides the filament in
POCKET_R = 6.1                     # wheel + clearance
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


def wedge_x(x_wall, s, y0, y1, ztop, depth):
    """45 deg ledge on a side wall (inner face at s*x_wall), top flat at ztop, running y0..y1."""
    pts = [(s * x_wall, ztop), (s * (x_wall - depth), ztop), (s * x_wall, ztop - depth)]
    prof = bd.Plane.XZ * bd.Polygon(*pts, align=None)
    return bd.extrude(prof, amount=200, both=True) & box(-100, 100, y0, y1, -100, 200)


def wedge_y(y_wall, s, x0, x1, ztop, depth):
    """45 deg ledge on a front/back wall (inner face at s*y_wall), running x0..x1."""
    pts = [(s * y_wall, ztop), (s * (y_wall - depth), ztop), (s * y_wall, ztop - depth)]
    prof = bd.Plane.YZ * bd.Polygon(*pts, align=None)
    return bd.extrude(prof, amount=200, both=True) & box(x0, x1, -100, 100, -100, 200)


# ================================================================== tub
def disp_board_z():
    return WIN_Z + DISP_BOARD_DZ


def tub_body():
    assert CW_R + 0.6 <= POCKET_R, "front wheel rubs the pocket"
    assert ROOF_Z0 + ROOF_T <= TABLE_Z0, "pocket roof runs into the motor table"
    assert CAXLE_Z - CF_AXLE_R - Z0 >= 1.0, "no room for the snap lips under the axle"
    assert CASTER_Y + POCKET_R + POCKET_WALL < BAT_Y - BAT_W / 2, "caster pocket hits the battery"
    env = prism(outline(), Z0, ZTOP)
    env = bd.chamfer(env.edges().group_by(bd.Axis.Z)[0], EDGE_CHAMFER)
    body = env - prism(outline(T), FLOOR, ZTOP + 1)

    feats = []
    # motor saddles: blocks off the side walls under each gearbox, U slot on top
    for s in (-1, 1):
        x_in = IN_X - N20_GEAR_L + 0.3
        z_cr = MOTOR_SEAT_Z - SADDLE_FLOOR
        blk = box(s * x_in, s * (IN_X + 0.5), -N20_W / 2 - 2.0, N20_W / 2 + 2.0, z_cr, AXLE_Z)
        drop = IN_X + 0.5 - x_in
        gus = bd.Plane.XZ * bd.Polygon((s * x_in, z_cr), (s * (IN_X + 0.5), z_cr), (s * (IN_X + 0.5), z_cr - drop),
                                       align=None)
        blk += bd.extrude(gus, amount=N20_W / 2 + 2.0, both=True)
        blk -= box(s * (x_in - 1), s * (IN_X + 0.1), -N20_W / 2 - FIT, N20_W / 2 + FIT,
                   MOTOR_SEAT_Z, AXLE_Z + 1)
        feats.append(blk)
    # centre table: bridges saddle to saddle under the motor cans, top level with the saddle slots;
    # the battery slides in underneath from the back, two legs stand in front of it
    assert TABLE_Z0 - (FLOOR + 0.2 + BAT_T) >= 1.5, "table sits on the battery"
    assert TABLE_LEG_Y[1] < BAT_Y - BAT_W / 2, "table legs hit the battery"
    x_in = IN_X - N20_GEAR_L + 0.3
    feats.append(box(-x_in - 0.5, x_in + 0.5, -TABLE_Y, TABLE_Y, TABLE_Z0, MOTOR_SEAT_Z))
    for s in (-1, 1):
        feats.append(box(s * TABLE_LEG_X[0], s * TABLE_LEG_X[1], *TABLE_LEG_Y, FLOOR - 0.5, TABLE_Z0 + 0.5))
    # front wheel pocket: a ring wall up from the floor and a roof (also the battery's front stop)
    ring = bd.Pos(0, CASTER_Y, (Z0 + ROOF_Z0 + ROOF_T) / 2) * (
        bd.Cylinder(POCKET_R + POCKET_WALL, ROOF_Z0 + ROOF_T - Z0) - bd.Cylinder(POCKET_R, ROOF_Z0 + ROOF_T - Z0 + 1))
    ring += bd.Pos(0, CASTER_Y, ROOF_Z0 + ROOF_T / 2) * bd.Cylinder(POCKET_R + 0.1, ROOF_T)
    feats.append(ring)
    # tray ledges
    for s in (-1, 1):
        feats.append(wedge_x(IN_X + 0.5, s, -12, 14, TRAY_Z, 2.0))
        # front stop: tray slides in from the open back until its corner notch meets this block
        feats.append(box(s * (IN_X - 2.0), s * (IN_X + 0.5), TRAY_STOP_Y - 1.5, TRAY_STOP_Y, TRAY_Z - 1.0, TRAY_Z + TRAY_T + 0.5))
    # OLED pocket: side ribs + a 45 deg shelf under the board
    bw, bh = DISP_BOARD_W + 2 * FIT, DISP_BOARD_H + 2 * FIT
    bz = disp_board_z()
    for s in (-1, 1):
        feats.append(box(s * bw / 2, s * (bw / 2 + 1.2), -IN_Y - 0.5, -IN_Y + DISP_STACK,
                         bz - bh / 2 + 3, bz + bh / 2 - 3))
    feats.append(wedge_y(IN_Y + 0.5, -1, -bw / 2 + 3, bw / 2 - 3, bz - bh / 2, DISP_STACK + 0.5))
    # lid screw bosses in the back corners, 45 deg cones under them
    for x, y in LID_SCREWS:
        feats.append(bd.Pos(x, y, (BOSS_BOTTOM + ZTOP) / 2) * bd.Cylinder(BOSS_R, ZTOP - BOSS_BOTTOM))
        feats.append(bd.Pos(x, y, BOSS_BOTTOM) * bd.Cone(
            0.6, BOSS_R, 2.4, align=(bd.Align.CENTER, bd.Align.CENTER, bd.Align.MAX)))

    # TTP223 channel on the +X wall: two rails with lips, PCB slides down from the top, pad against the wall;
    # 45 deg stop underneath
    gap = TTP_T + 0.3
    tz1 = TTP_Z0 + TTP_L + 0.5
    for d in (-1, 1):
        y_in = TTP_W / 2 + FIT
        feats.append(box(IN_X - gap - 1.0, IN_X + 0.5, TTP_Y + d * y_in, TTP_Y + d * (y_in + 1.2), TTP_Z0 - 1.5, tz1))
        feats.append(box(IN_X - gap - 1.0, IN_X - gap, TTP_Y + d * (y_in - 1.3), TTP_Y + d * y_in, TTP_Z0 - 1.5, tz1))
    feats.append(wedge_x(IN_X + 0.5, 1, TTP_Y - TTP_W / 2 - 1.45, TTP_Y + TTP_W / 2 + 1.45, TTP_Z0, gap + 1.5))
    # switch frame on the +X wall, 45 deg under its bottom bar
    fl, fh = SW_L + 2 * FIT, SW_H + 2 * FIT
    frame = box(IN_X - 2.5, IN_X + 0.5, SW_Y - fh / 2 - 1.0, SW_Y + fh / 2 + 1.0, SW_Z - fl / 2 - 1.0, SW_Z + fl / 2 + 1.0)
    frame -= box(IN_X - 3, IN_X + 1, SW_Y - fh / 2, SW_Y + fh / 2, SW_Z - fl / 2, SW_Z + fl / 2)
    feats.append(frame)
    feats.append(wedge_x(IN_X + 0.5, 1, SW_Y - fh / 2 - 1.0, SW_Y + fh / 2 + 1.0, SW_Z - fl / 2 - 1.0, 3.0))
    # piezo cup on the floor
    px, py = PIEZO_XY
    pr = PIEZO_D / 2 + FIT
    feats.append(bd.Pos(px, py, FLOOR - 0.5) * (
        bd.Cylinder(pr + PIEZO_CUP_WALL, PIEZO_CUP_H + 0.5, align=(bd.Align.CENTER, bd.Align.CENTER, bd.Align.MIN)) -
        bd.Cylinder(pr, PIEZO_CUP_H + 2, align=(bd.Align.CENTER, bd.Align.CENTER, bd.Align.MIN))))

    for f in feats:
        body += f & env

    # TTP pad recess, switch lever slot, piezo grille
    rw, rh, rd = TTP_RECESS
    body -= box(IN_X - 0.1, IN_X + rd, TTP_Y - rw / 2, TTP_Y + rw / 2, TTP_Z0 + 2, TTP_Z0 + 2 + rh)
    body -= box(IN_X - 1, W / 2 + 1, SW_Y - SW_LEVER[1] / 2, SW_Y + SW_LEVER[1] / 2,
                SW_Z - SW_LEVER[0] / 2, SW_Z + SW_LEVER[0] / 2)
    for hx, hy in [(0, 0)] + [(3.3 * math.cos(math.radians(a)), 3.3 * math.sin(math.radians(a))) for a in range(0, 360, 60)]:
        body -= bd.Pos(px + hx, py + hy, Z0 + T / 2) * bd.Cylinder(0.75, T + 2)

    # OLED window + 45 deg bevel on the outside
    win = bd.RectangleRounded(WIN_W, WIN_H, WIN_R)
    body -= bd.Pos(0, -D / 2, WIN_Z) * bd.Rot(90, 0, 0) * bd.extrude(win, amount=T + 2, both=True)
    body -= bd.Pos(0, -D / 2, WIN_Z) * bd.Rot(-90, 0, 0) * bd.loft([
        bd.Plane.XY.offset(-0.01) * bd.RectangleRounded(WIN_W + 2.0, WIN_H + 2.0, WIN_R + 1.0),
        bd.Plane.XY.offset(1.0) * bd.RectangleRounded(WIN_W, WIN_H, WIN_R),
    ])
    # shaft + mounting holes through the side walls
    for s in (-1, 1):
        body -= bd.Pos(s * (W / 2), 0, AXLE_Z) * bd.Rot(0, 90, 0) * bd.Cylinder(N20_BOSS_D / 2 + 0.5, 3 * T)
        for d in (-1, 1):
            body -= bd.Pos(s * (W / 2), d * N20_HOLE_PITCH / 2, AXLE_Z) * bd.Rot(0, 90, 0) * bd.Cylinder(M16_CLEAR_R, 3 * T)
    # open back: the walls behind Y_CUT belong to the cover; the floor stays whole
    body -= box(-W, W, Y_CUT, D, FLOOR, ZTOP + 1)
    # cover screws: clearance up through the floor, countersunk underneath
    for x, y in BACK_SCREWS:
        body -= bd.Pos(x, y, Z0 - 1) * bd.Cylinder(SCREW_CLEAR_R, T + 2, align=(bd.Align.CENTER, bd.Align.CENTER, bd.Align.MIN))
        body -= bd.Pos(x, y, Z0 - 0.01) * bd.Cone(
            2.9, SCREW_CLEAR_R, 1.25, align=(bd.Align.CENTER, bd.Align.CENTER, bd.Align.MIN))
    # lid screw pilots, skid holes
    for x, y in LID_SCREWS:
        body -= bd.Pos(x, y, ZTOP - SCREW_DEPTH) * bd.Cylinder(
            BOSS_HOLE_R, SCREW_DEPTH + 1, align=(bd.Align.CENTER, bd.Align.CENTER, bd.Align.MIN))
    body -= bd.Pos(0, SKID_Y, Z0 + T / 2) * bd.Cylinder(SKID_HOLE_R, T + 2)
    body -= bd.Pos(0, SKID_Y, FLOOR - SKID_CB_D) * bd.Cylinder(
        SKID_CB_R, SKID_CB_D + 1, align=(bd.Align.CENTER, bd.Align.CENTER, bd.Align.MIN))
    body -= bd.Pos(0, CASTER_Y, (Z0 - 1 + ROOF_Z0) / 2) * bd.Cylinder(POCKET_R, ROOF_Z0 - Z0 + 1)   # up to the roof underside
    # wheel holder: two arms from the roof down to the floor underside, axle seat + snap slot + spring slit
    x_in = CW_W / 2 + CF_GAP
    for s in (-1, 1):
        arm = box(s * x_in, s * (x_in + CF_ARM_T), CASTER_Y - CF_ARM_Y, CASTER_Y + CF_ARM_Y, Z0, ROOF_Z0 + 0.1)
        arm -= bd.Pos(s * (x_in + CF_ARM_T / 2), CASTER_Y, CAXLE_Z) * bd.Rot(0, 90, 0) * bd.Cylinder(CF_AXLE_R, CF_ARM_T + 2)
        body += arm
    # axle feed: through the pocket wall on both sides, and a groove in the floor top on +X to guide it in
    body -= bd.Pos(0, CASTER_Y, CAXLE_Z) * bd.Rot(0, 90, 0) * bd.Cylinder(CF_FEED_R, 2 * (POCKET_R + POCKET_WALL) + 1)
    body -= bd.Pos((POCKET_R + CF_FEED_X) / 2, CASTER_Y, CAXLE_Z) * bd.Rot(0, 90, 0) * bd.Cylinder(
        CF_FEED_R, CF_FEED_X - POCKET_R)
    assert len(body.solids()) == 1, "wheel holder arms are not joined to the tub"
    return solid(body, "tub", CREAM)


# ================================================================== tray
def tray_body():
    z0, z1 = TRAY_Z, TRAY_Z + TRAY_T
    tray = prism(outline(T + 0.3), z0, z1) & box(-W, W, TRAY_Y0, D, z0 - 1, z1 + 1)
    # wire notches: front corners and front centre
    for s in (-1, 1):
        tray -= box(s * (IN_X - 6), s * IN_X, TRAY_Y0 - 1, TRAY_Y0 + 4, z0 - 1, z1 + 1)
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


# ================================================================== cover (lid + back wall, one L piece)
def back_wall():
    """The tub's rear wall with its two rounded corners, floor top to rim, plus everything that mounts on it."""
    env = prism(outline(), FLOOR, ZTOP + 0.5)
    wall = (env - prism(outline(T), FLOOR - 1, ZTOP + 1)) & box(-W, W, Y_CUT, D, FLOOR, ZTOP + 0.5)
    feats = []
    # screw bosses at the foot, merged into the round corners
    for x, y in BACK_SCREWS:
        feats.append(bd.Pos(x, y, FLOOR) * bd.Cylinder(
            BACK_BOSS_R, BACK_BOSS_H, align=(bd.Align.CENTER, bd.Align.CENTER, bd.Align.MIN)))
    for f in feats:
        wall += f & env
    # locating strips: run forward past the cut, inside the tub's side walls
    for s in (-1, 1):
        strip = box(s * (IN_X - FIT - STRIP_T), s * (IN_X - FIT), Y_CUT - STRIP_L, Y_CUT + 2.0, *STRIP_Z)
        strip += box(s * (IN_X - FIT - STRIP_T), s * (IN_X + 0.5), Y_CUT + 0.3, Y_CUT + 2.0, *STRIP_Z)   # web to the wall
        wall = wall.fuse(strip).clean()
    # USB-C (ESP32-C3 Super Mini) and switch lever
    usb_z = TRAY_Z + TRAY_T + MCU_STANDOFF + MCU_T + 1.6
    wall -= bd.Pos(MCU_X, D / 2, usb_z) * bd.Rot(90, 0, 0) * bd.extrude(
        bd.RectangleRounded(USB_W, USB_H, 1.6), amount=T + 2, both=True)
    for x, y in BACK_SCREWS:
        wall -= bd.Pos(x, y, FLOOR - 0.01) * bd.Cylinder(
            BOSS_HOLE_R, BACK_SCREW_DEPTH, align=(bd.Align.CENTER, bd.Align.CENTER, bd.Align.MIN))
    return wall


def lid_body():
    lid = prism(outline(), ZTOP, ZTOP + LID_T)
    lid = bd.fillet(lid.edges().group_by(bd.Axis.Z)[-1], 1.2)
    lid += back_wall()
    # tray hold-down posts
    for x, y in TRAY_POSTS:
        lid += box(x - TRAY_POST / 2, x + TRAY_POST / 2, y - TRAY_POST / 2, y + TRAY_POST / 2, STRIP_Z[0], ZTOP + 0.5)
    # locating tabs inside the rim
    ring = prism(outline(T + 0.2), ZTOP - TAB_H, ZTOP) - prism(outline(T + 1.4), ZTOP - 3, ZTOP + 1)
    # two tabs on each side, either side of the screw boss; one at the back, one at the front
    for win in (box(-W, -IN_X + 4, -14, -5, 0, 100), box(-W, -IN_X + 4, 5, 14, 0, 100),
                box(IN_X - 4, W, -14, -5, 0, 100), box(IN_X - 4, W, 5, 14, 0, 100),
                box(-10, 10, -D, -IN_Y + 4, 0, 100)):
        lid += ring & win
    roof = ZTOP
    # screws (countersunk for ST2.9)
    for x, y in LID_SCREWS:
        lid -= bd.Pos(x, y, roof + 1) * bd.Cylinder(SCREW_CLEAR_R, 4)
        lid -= bd.Pos(x, y, roof + LID_T + 0.01) * bd.Cone(
            SCREW_CLEAR_R, 2.9, 1.25, align=(bd.Align.CENTER, bd.Align.CENTER, bd.Align.MAX))
    for s in (-1, 1):
        lid -= bd.Pos(s * EAR_X, EAR_Y, roof + 1) * bd.Box(EAR_SLOT[0], EAR_SLOT[1], 4)
    # ear + tail slots
    lid -= bd.Pos(0, TAIL_Y, roof + 1) * bd.Box(TAIL_SLOT[0], TAIL_SLOT[1], 4)
    assert EAR_X + EAR_HALF + EAR_FLANGE[0] < IN_X - 1.4 - 0.5, "ear flange hits the lid tabs"
    assert len(lid.solids()) == 1, "back wall is not joined to the lid"
    return solid(lid, "cover", ORANGE)


# ================================================================== ears, tail (world frame)
def ear_body(s: int):
    """Ear standing on the lid: profile in XZ, EAR_THK thick along Y, tenon into the lid slot."""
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
    Profile in YZ, TAIL_THK along X. Separate print: a peg goes down through the lid slot."""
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
    tail += box(-TAIL_THK / 2, TAIL_THK / 2, TAIL_Y - w, TAIL_Y + w, ZTOP + 0.05, top + 0.1)   # flush under the lid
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
    add(box(-BAT_L / 2, BAT_L / 2, BAT_Y - BAT_W / 2, BAT_Y + BAT_W / 2, FLOOR + 0.2, FLOOR + 0.2 + BAT_T), "lipo_602535", "#8fa3b8")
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
    add(box(IN_X - TTP_T, IN_X - 0.05, TTP_Y - TTP_W / 2, TTP_Y + TTP_W / 2, TTP_Z0 + 0.05, TTP_Z0 + TTP_L), "ttp223", "#c53030")
    px, py = PIEZO_XY
    add(bd.Pos(px, py, FLOOR + PIEZO_H / 2 + 0.05) * bd.Cylinder(PIEZO_D / 2, PIEZO_H), "piezo", "#222222")
    add(box(IN_X - SW_D, IN_X - 0.05, SW_Y - SW_H / 2, SW_Y + SW_H / 2, SW_Z - SW_L / 2, SW_Z + SW_L / 2), "switch", "#444444")
    return parts


# ================================================================== print-orientation models
@model
def rover_tub():
    """Floor on the bed."""
    return solid(bd.Pos(0, 0, -Z0) * tub_body(), "rover_tub", CREAM)


@model
def rover_tray():
    return solid(bd.Pos(0, 0, -TRAY_Z) * tray_body(), "rover_tray", GREY)


@model
def rover_cover():
    """Lid face on the bed, back wall standing up: tabs, strips, bosses, TTP223 channel and piezo cup all point up.
    No supports."""
    c = bd.Rot(180, 0, 0) * lid_body()
    return solid(bd.Pos(0, 0, -c.bounding_box().min.Z) * c, "rover_cover", ORANGE)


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
    """Flange on the bed."""
    sk = bd.Rot(180, 0, 0) * skid_local(SKID_REAR_H)
    return solid(bd.Pos(0, 0, -sk.bounding_box().min.Z) * sk, "rover_skid_rear", GREY)


@model
def rover():
    """Assembled, upright, front (face) towards -Y."""
    parts = [tub_body(), tray_body(), lid_body(), solid(tail_body(), "tail", ORANGE)]
    for i, s in enumerate((-1, 1)):
        parts.append(solid(ear_body(s), f"ear.{i + 1}", PINK))
        parts.append(solid(place_wheel(wheel_local(), s), f"wheel.{i + 1}", GREY))
        parts.append(solid(place_wheel(bd.Pos(0, 0, FLANGE_W + 0.1) * tyre_local(), s), f"tyre.{i + 1}", TYRE, tpu()))
    parts.append(solid(caster_wheel(), "caster_wheel", TYRE))
    r = bd.Pos(0, SKID_Y, Z0 - SKID_REAR_H) * skid_local(SKID_REAR_H)
    parts.append(solid(r, "skid_rear", GREY))
    parts += electronics()
    asm = bd.Compound(children=parts)
    asm.label = "rover"
    return asm


if __name__ == "__main__":
    rover_tub()
    rover_tray()
    rover_cover()
    rover_tail()
    rover_ear()
    rover_ear_right()
    rover_wheel()
    rover_tyre()
    rover_caster_wheel()
    rover_skid_rear()
    rover()
