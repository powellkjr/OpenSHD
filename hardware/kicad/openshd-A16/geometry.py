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
