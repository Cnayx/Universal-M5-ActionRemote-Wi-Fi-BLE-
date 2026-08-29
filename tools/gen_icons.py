# Rasterize authentic Bruce-style 48x48 1-bit PROGMEM icons.
# WiFi: 2 arcs + origin dot. BLE: rune + 3 right-side waves. Gear: 6 teeth.
import math

W = H = 48
BPR = W // 8


def seg_dist(px, py, ax, ay, bx, by):
    vx, vy = bx - ax, by - ay
    wx, wy = px - ax, py - ay
    c1 = vx * wx + vy * wy
    if c1 <= 0:
        return math.hypot(px - ax, py - ay)
    c2 = vx * vx + vy * vy
    if c2 <= c1:
        return math.hypot(px - bx, py - by)
    t = c1 / c2
    return math.hypot(px - (ax + t * vx), py - (ay + t * vy))


def wifi(x, y):
    # Origin near the bottom, two thick arcs fanning upward (+/-50 deg).
    ox, oy = 24.0, 40.0
    dx, dy = x - ox, y - oy
    d = math.hypot(dx, dy)
    if d <= 3.4:
        return True
    ang = math.degrees(math.atan2(dx, -dy))
    if abs(ang) > 50.0:
        return False
    return any(abs(d - r) <= 2.1 for r in (14.0, 26.0))


BLE_SEGS = [
    # Classic rune, 6 px inset so tips never clip the 48x48 box.
    (24, 8, 24, 40),    # stave
    (24, 8, 36, 18),    # top hook
    (36, 18, 12, 30),   # cross down
    (24, 40, 36, 30),   # bottom hook
    (36, 30, 12, 18),   # cross up
]


def ble(x, y):
    # Pure rune only — no radio waves (those overflowed the bitmap).
    return any(seg_dist(x, y, *s) <= 1.7 for s in BLE_SEGS)


def gear(x, y):
    # Bruce ConfigMenu: 6 teeth, hollow hub. 15..45 deg of each 60 deg sector.
    dx, dy = x - 24.0, y - 24.0
    d = math.hypot(dx, dy)
    if d <= 7.0:
        return False
    if 10.0 <= d <= 16.5:
        return True
    if 16.5 < d <= 22.5:
        a = (math.degrees(math.atan2(-dy, dx)) + 360.0) % 60.0
        return 15.0 <= a <= 45.0
    return False


def render(fn):
    return [[1 if fn(x + 0.5, y + 0.5) else 0 for x in range(W)]
            for y in range(H)]


def emit(name, px):
    lines = ["static const uint8_t %s[%d] PROGMEM = {" % (name, H * BPR)]
    for y in range(H):
        row = []
        for bx in range(BPR):
            b = 0
            for bit in range(8):
                if px[y][bx * 8 + bit]:
                    b |= 0x80 >> bit
            row.append("0x%02X" % b)
        lines.append("    " + ", ".join(row) + ",")
    lines.append("};")
    return "\n".join(lines)


def preview(px):
    return "\n".join("".join("#" if v else "." for v in row) for row in px)


if __name__ == "__main__":
    icons = [
        ("wifi_icon_bmp", wifi),
        ("ble_icon_bmp", ble),
        ("gear_icon_bmp", gear),
    ]
    arrays, previews = [], []
    for name, fn in icons:
        px = render(fn)
        arrays.append(emit(name, px))
        previews.append("--- %s ---\n%s" % (name, preview(px)))
    with open("tools/icons_out.txt", "w") as fh:
        fh.write("\n\n".join(arrays))
    print("\n\n".join(previews))
    print("\nC arrays written to tools/icons_out.txt")
