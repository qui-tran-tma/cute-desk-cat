"""Glasses temple cover: snap-on C sleeve over a cracked temple arm, FDM printed in black PETG.

Arm section (MEASURED): 3.72 mm thick x 6.0 mm tall. Cover length 20 mm.
The sleeve wraps the arm's top edge and both faces; a slot along the bottom edge lets it be pressed on
from below (PETG flexes open), so it never has to slide over the hinge or the ear tip.

Frame: arm runs along +Z (print upright, no supports), thickness along X, height along Y, slot at -Y.

Check: cad model dfm "$ID" --process printing --technology fdm --material petg
"""

import build123d as bd
from cad import model

ARM_T = model.param("arm_thickness", 3.72)   # mm, measured
ARM_H = model.param("arm_height", 6.0)       # mm, measured
LENGTH = model.param("length", 20.0)
FIT = model.param("fit_clearance", 0.12)     # per side; PETG holes print a touch small
WALL = model.param("wall", 1.2)
SLOT = model.param("slot_width", 2.4)        # < ARM_T so the lips hold the arm


def cover_body(arm_t, arm_h, length, fit, wall, slot):
    in_w, in_h = arm_t + 2 * fit, arm_h + 2 * fit
    out_w, out_h = in_w + 2 * wall, in_h + 2 * wall

    # outer envelope with its end edges broken, so nothing sharp touches skin or the frame
    envelope = bd.extrude(bd.RectangleRounded(out_w, out_h, 1.2), length)
    envelope = bd.chamfer(envelope.edges().group_by(bd.Axis.Z)[0] + envelope.edges().group_by(bd.Axis.Z)[-1], 0.3)

    # bore plus slot, lip corners rounded in 2D, cut through the full length
    inner = bd.RectangleRounded(in_w, in_h, 0.3)
    slot_cut = bd.Pos(0, -(in_h / 2 + wall / 2 + 0.5)) * bd.Rectangle(slot, wall + 1.0)
    opening = inner + slot_cut
    lip_corners = [v for v in opening.vertices() if abs(abs(v.X) - slot / 2) < 1e-3 and abs(v.Y + in_h / 2) < 1e-3]
    opening = bd.fillet(lip_corners, 0.25)
    body = envelope - bd.Pos(0, 0, -1) * bd.extrude(opening, length + 2)

    body.label = "temple_cover"
    body.color = "#1a1a1a"
    bb = body.bounding_box()
    assert abs(bb.size.Z - length) < 1e-6
    return body


@model
def glasses_cover():
    return cover_body(ARM_T, ARM_H, LENGTH, FIT, WALL, SLOT)


if __name__ == "__main__":
    glasses_cover()
