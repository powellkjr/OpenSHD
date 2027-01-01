"""Fastener-driven assembly, millimetres. Positive allowance consumes screw length."""
SCREW, ENGAGEMENT, ALLOWANCE = 25, 4, 0
MAIN = FACE = 1.6
GAP = SCREW - ENGAGEMENT - ALLOWANCE - MAIN - FACE
SOCKET, FLOAT, SETBACK, PITCH = 2.20, .65, 3.50, 1.27
EDGE = 1.5  # header shoulder to cut edge, allow for 1 mm moulding
HEIGHT = round(GAP - 2*(SOCKET + FLOAT + EDGE), 4)
WIDTH, CENTER = 24, 43.5
FIRST = SETBACK - EDGE
INNER = round(HEIGHT - 2*(FIRST+PITCH),4)
assert INNER >= 1.27, "Opposing tails too close for this stack"

# Selected XKB stack under review. Keep the legacy fit dimensions above
# until the candidate meets copper clearance and verified mating depth.
XKB_SOCKET_BODY = 4.30
XKB_MATING_POST = 4.00
XKB_FACE_TO_TAIL = 2.835
XKB_PAD_DIAMETER = 1.00
XKB_HEIGHT = round(GAP - 2 * (XKB_SOCKET_BODY + FLOAT + EDGE), 4)
XKB_INNER = round(GAP - 2 * (XKB_SOCKET_BODY + FLOAT + XKB_FACE_TO_TAIL + PITCH / 2), 4)
XKB_PAD_CLEARANCE = round(XKB_INNER - XKB_PAD_DIAMETER, 4)

# Nominal short-post coupon. Dimensions are held for sample qualification.
SHORT_POST = 3.00
SHORT_POST_SHOULDER = 4.80
SHORT_POST_EDGE = 1.20
SHORT_POST_HEIGHT = round(GAP - 2 * (SHORT_POST_SHOULDER + SHORT_POST_EDGE), 4)
SHORT_POST_INNER = round(GAP - 2 * (SHORT_POST_SHOULDER + XKB_FACE_TO_TAIL + PITCH / 2), 4)
SHORT_POST_PAD_CLEARANCE = round(SHORT_POST_INNER - XKB_PAD_DIAMETER, 4)
SHORT_POST_TIP = round(SHORT_POST_SHOULDER - SHORT_POST, 4)
