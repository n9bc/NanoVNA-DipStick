#!/usr/bin/env python3
"""Draw the N9BC power-on logo and write it as vna_modules/dtl_splash.h.

    python3 tools/splash.py > vna_modules/dtl_splash.h

Every shape is a line or arc with round ends, so its edge shading comes
straight from the distance to it: no font or image library needed.

Output bytes, pixels left to right, top to bottom (runs cross row ends):
  0x00-0x3F  1-64 background pixels
  0x40-0x7F  1-64 full colour pixels
  0x80-0x8F  one edge pixel, shade in the low 4 bits
"""
import math

W, H, SPLIT = 224, 214, 150          # rows above SPLIT are the mast, below it the callsign
CX, TOP = W / 2, 46.0                # tip of the mast


def line(x0, y0, x1, y1, w):
    def d(x, y):
        dx, dy = x1 - x0, y1 - y0
        t = max(0.0, min(1.0, ((x - x0) * dx + (y - y0) * dy) / ((dx * dx + dy * dy) or 1)))
        return math.hypot(x - x0 - t * dx, y - y0 - t * dy) - w / 2
    return d


def arc(cx, cy, rx, ry, a0, a1, w):
    """Arc from a0 to a1 degrees, clockwise on screen from 3 o'clock, as short lines."""
    n = 40
    p = [(cx + rx * math.cos(math.radians(a0 + (a1 - a0) * i / n)),
          cy + ry * math.sin(math.radians(a0 + (a1 - a0) * i / n))) for i in range(n + 1)]
    parts = [line(*p[i], *p[i + 1], w) for i in range(n)]
    return lambda x, y: min(f(x, y) for f in parts)


def mast():
    base, half = 142.0, 34.0
    side = lambda y: half * (y - TOP) / (base - TOP)
    s = [line(CX, TOP, CX - half, base, 5), line(CX, TOP, CX + half, base, 5), line(CX, TOP, CX, TOP, 17)]
    ys = [74.0, 96.0, 119.0, base]
    for y in ys[:-1]:
        s.append(line(CX - side(y), y, CX + side(y), y, 3))
    for a, b in zip(ys, ys[1:]):
        s += [line(CX - side(a), a, CX + side(b), b, 3), line(CX + side(a), a, CX - side(b), b, 3)]
    for r in (24, 42, 60):                                   # radio waves, both sides
        s += [arc(CX, TOP, r, r, -42, 42, 6), arc(CX, TOP, r, r, 138, 222, 6)]
    return s


def callsign():
    w, gap, pen, y = 37.0, 20.0, 9.0, 157.0
    x = [(W - 4 * w - 3 * gap) / 2 + i * (w + gap) for i in range(4)]
    mid, b = y + 25.0, y + 50.0
    s = [line(x[0], b, x[0], y, pen), line(x[0], y, x[0] + w, b, pen), line(x[0] + w, b, x[0] + w, y, pen)]   # N
    c, r = x[1] + w / 2, w / 2                                                                                # 9
    s += [arc(c, y + 16, r, 16, 0, 360, pen), line(c + r, y + 16, c + r, y + 28, pen),
          arc(c, y + 28, r, 22, 0, 130, pen)]
    k = x[2] + w - 13                                                                                         # B
    s += [line(x[2], y, x[2], b, pen), line(x[2], y, k - 2, y, pen), line(x[2], mid, k, mid, pen),
          line(x[2], b, k, b, pen), arc(k - 2, y + 12.5, 12.5, 12.5, -90, 90, pen), arc(k, b - 12.5, 13, 12.5, -90, 90, pen)]
    s.append(arc(x[3] + 22, mid, 22, 25, 48, 312, pen))                                                       # C
    return s


def main():
    up, low = mast(), callsign()
    px = []
    for y in range(H):
        for x in range(W):
            d = min(f(x + 0.5, y + 0.5) for f in (up if y < SPLIT else low))
            px.append(round(15 * max(0.0, min(1.0, 0.5 - d))))
    edge = [px[i] for i in range(W * H) if i < W or i >= W * (H - 1) or i % W in (0, W - 1)]
    assert not any(edge), "the drawing touches the edge of its box"
    assert not any(px[W * (SPLIT - 1):W * (SPLIT + 1)]), "the drawing crosses the colour change"
    out, i = [], 0
    while i < len(px):
        v, n = px[i], 1
        if v in (0, 15):
            while n < 64 and i + n < len(px) and px[i + n] == v:
                n += 1
            out.append((0x40 if v else 0) | (n - 1))
        else:
            out.append(0x80 | v)
        i += n
    print("// N9BC power-on logo. Made by tools/splash.py: change it there, not here.")
    print(f"#define L_SPLASH_W     {W}\n#define L_SPLASH_H     {H}")
    print(f"#define L_SPLASH_SPLIT {SPLIT}   // first row of the callsign")
    print(f"static const uint8_t l_splash_bits[{len(out)}] = {{")
    for i in range(0, len(out), 20):
        print("  " + ",".join(f"0x{b:02x}" for b in out[i:i + 20]) + ",")
    print("};")


main()
