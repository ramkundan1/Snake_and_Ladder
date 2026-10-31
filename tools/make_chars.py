import math, os
from PIL import Image, ImageDraw

S = 4          # supersampling factor for smooth edges
FW = 128       # frame size in the final PNG
N = 8          # frames per walk cycle
OUT = (40, 28, 36, 255)


def sc(v):
    return int(round(v * S))


class Pen:
    def __init__(self, d):
        self.d = d

    def ell(self, cx, cy, rx, ry, fill, out=OUT, w=2):
        self.d.ellipse([sc(cx - rx), sc(cy - ry), sc(cx + rx), sc(cy + ry)],
                       fill=fill, outline=out if out else None,
                       width=max(1, sc(w)) if out else 0)

    def rr(self, x0, y0, x1, y1, r, fill, out=OUT, w=2):
        self.d.rounded_rectangle([sc(x0), sc(y0), sc(x1), sc(y1)], radius=sc(r),
                                 fill=fill, outline=out if out else None,
                                 width=max(1, sc(w)) if out else 0)

    def poly(self, pts, fill, out=OUT, w=2):
        P = [(sc(x), sc(y)) for x, y in pts]
        self.d.polygon(P, fill=fill)
        if out:
            self.d.line(P + [P[0]], fill=out, width=max(1, sc(w)), joint="curve")

    def line(self, pts, fill, w):
        self.d.line([(sc(x), sc(y)) for x, y in pts], fill=fill,
                    width=max(1, sc(w)), joint="curve")


def base(p, ring):
    # team-colored ring + soft shadow so every player is easy to tell apart
    p.ell(64, 114, 37, 9, ring + (120,), out=ring + (255,), w=2.5)
    p.ell(64, 114, 26, 6, (0, 0, 0, 70), out=None)


def lifts(s):
    return max(0, s) * 7, max(0, -s) * 7   # left foot lift, right foot lift


def swing(s, side):
    return (s if side == -1 else -s) * 5


# ------------------------------------------------------------------ FOX
def fox(p, s, b):
    O = (238, 128, 40, 255)
    C = (255, 238, 205, 255)
    D = (80, 44, 30, 255)
    PKI = (235, 140, 130, 255)
    ll, rl = lifts(s)
    p.ell(97 + s * 5, 84 - b, 14, 10, O)
    p.ell(106 + s * 6, 80 - b, 7, 6, C)
    for side, lift in ((-1, ll), (1, rl)):
        x = 64 + side * 11
        p.rr(x - 6, 96 - lift, x + 6, 111 - lift, 5, D)
    p.ell(64, 80 - b, 21, 22, O)
    p.ell(64, 85 - b, 12, 15, C, out=None)
    for side in (-1, 1):
        sw = swing(s, side)
        p.ell(64 + side * 24, 82 - b + sw, 6, 10, O)
        p.ell(64 + side * 24, 91 - b + sw, 5, 4, C, out=None)
    for m in (0, 1):
        f = (lambda x: x) if m == 0 else (lambda x: 128 - x)
        p.poly([(f(40), 38 - b), (f(44), 8 - b), (f(62), 28 - b)], O)
        p.poly([(f(45), 32 - b), (f(47), 16 - b), (f(56), 28 - b)], PKI, out=None)
    p.ell(64, 48 - b, 27, 22, O)
    p.ell(52, 57 - b, 10, 8, C, out=None)
    p.ell(76, 57 - b, 10, 8, C, out=None)
    p.ell(64, 59 - b, 9, 7, C, out=None)
    p.ell(64, 54 - b, 4, 3, (30, 20, 20, 255), out=None)
    for x in (53, 75):
        p.ell(x, 46 - b, 4, 5, D, out=None)
        p.ell(x + 1.4, 44 - b, 1.6, 1.6, (255, 255, 255, 255), out=None)
    p.line([(58, 62 - b), (64, 65 - b), (70, 62 - b)], D, 1.6)


# ---------------------------------------------------------------- ROBOT
def robot(p, s, b):
    B = (70, 130, 230, 255)
    BD = (45, 90, 180, 255)
    G = (196, 204, 216, 255)
    GD = (120, 128, 142, 255)
    Y = (255, 215, 60, 255)
    CY = (90, 235, 255, 255)
    ll, rl = lifts(s)
    for side, lift in ((-1, ll), (1, rl)):
        x = 64 + side * 11
        p.rr(x - 5, 94 - lift, x + 5, 106 - lift, 3, GD)
        p.rr(x - 9, 104 - lift, x + 9, 112 - lift, 4, (60, 64, 82, 255))
    for side in (-1, 1):
        sw = swing(s, side)
        p.rr(64 + side * 27 - 5, 68 - b + sw, 64 + side * 27 + 5, 92 - b + sw, 4, G)
        p.ell(64 + side * 27, 95 - b + sw, 6, 6, Y)
    p.rr(42, 62 - b, 86, 100 - b, 10, B)
    p.rr(50, 70 - b, 78, 90 - b, 6, BD, out=None)
    p.ell(64, 80 - b, 6, 6, Y if s >= 0 else (255, 150, 40, 255))
    p.rr(58, 56 - b, 70, 64 - b, 2, GD)
    p.rr(36, 20 - b, 92, 60 - b, 12, G)
    p.rr(43, 28 - b, 85, 50 - b, 8, (25, 30, 48, 255), out=None)
    for x in (55, 73):
        p.ell(x, 39 - b, 5, 5, CY, out=None)
        p.ell(x + 1.5, 37 - b, 1.6, 1.6, (255, 255, 255, 255), out=None)
    p.line([(64, 20 - b), (64, 10 - b)], GD, 2.5)
    p.ell(64, 8 - b, 4.5, 4.5, (255, 80, 80, 255))
    p.ell(33, 40 - b, 4, 7, GD)
    p.ell(95, 40 - b, 4, 7, GD)
    for x in (56, 60, 64, 68, 72):
        p.line([(x, 53 - b), (x, 57 - b)], GD, 1.5)


# ---------------------------------------------------------------- PANDA
def panda(p, s, b):
    W = (248, 248, 250, 255)
    K = (38, 38, 48, 255)
    PK = (255, 150, 170, 255)
    GR = (70, 190, 95, 255)
    ll, rl = lifts(s)
    for side, lift in ((-1, ll), (1, rl)):
        p.ell(64 + side * 13, 103 - lift, 9, 9, K)
    p.ell(64, 80 - b, 25, 24, W)
    for side in (-1, 1):
        sw = swing(s, side)
        p.ell(64 + side * 27, 82 - b + sw, 7, 12, K)
    p.rr(41, 64 - b, 87, 77 - b, 5, GR)
    p.poly([(72, 74 - b), (83, 74 - b), (85 + s * 3, 92 - b), (75 + s * 3, 92 - b)], GR)
    p.ell(40, 26 - b, 9, 9, K)
    p.ell(88, 26 - b, 9, 9, K)
    p.ell(64, 46 - b, 28, 24, W)
    for x in (51, 77):
        p.ell(x, 46 - b, 8, 10, K, out=None)
        p.ell(x, 45 - b, 3.6, 4.2, W, out=None)
        p.ell(x + 0.5, 45.5 - b, 1.9, 2.3, K, out=None)
    p.ell(64, 56 - b, 4, 3, K, out=None)
    p.ell(41, 58 - b, 4, 2.5, PK, out=None)
    p.ell(87, 58 - b, 4, 2.5, PK, out=None)
    p.line([(59, 61 - b), (64, 64 - b), (69, 61 - b)], K, 1.6)


# ------------------------------------------------------------- OWL WIZARD
def owl(p, s, b):
    PU = (120, 70, 190, 255)
    PUD = (85, 45, 150, 255)
    BR = (166, 114, 72, 255)
    BRD = (120, 80, 48, 255)
    CR = (250, 236, 212, 255)
    YE = (255, 208, 50, 255)
    OR = (255, 150, 40, 255)
    ll, rl = lifts(s)
    # staff with glowing orb
    p.line([(99, 40 - b), (99, 108)], (130, 90, 50, 255), 4)
    p.ell(99, 35 - b, 7, 7, (120, 230, 255, 255))
    p.ell(97, 33 - b, 2, 2, (255, 255, 255, 255), out=None)
    for side, lift in ((-1, ll), (1, rl)):
        p.ell(64 + side * 10, 108 - lift, 8, 4, OR)
    p.poly([(44, 62 - b), (84, 62 - b), (94, 106), (34, 106)], PU)
    p.poly([(35, 100), (93, 100), (94, 106), (34, 106)], PUD, out=None)
    for x, y in ((52, 84), (74, 92), (62, 76), (80, 78), (48, 96)):
        p.ell(x, y - b * 0.5, 2, 2, YE, out=None)
    for side in (-1, 1):
        sw = swing(s, side)
        p.ell(64 + side * 27, 82 - b + sw, 7, 15, BR)
    p.ell(64, 50 - b, 25, 20, BR)
    p.ell(53, 50 - b, 11, 11, CR, out=None)
    p.ell(75, 50 - b, 11, 11, CR, out=None)
    for x in (53, 75):
        p.ell(x, 50 - b, 7, 7, YE, out=BRD, w=1.5)
        p.ell(x + 0.5, 50.5 - b, 3.5, 3.5, (30, 20, 30, 255), out=None)
        p.ell(x - 1, 48.5 - b, 1.3, 1.3, (255, 255, 255, 255), out=None)
    p.poly([(60, 56 - b), (68, 56 - b), (64, 65 - b)], OR, w=1.5)
    # wizard hat
    p.poly([(46, 36 - b), (82, 36 - b), (70, 5 - b)], PU)
    p.ell(70, 5 - b, 3, 3, PU)
    p.poly([(46, 32 - b), (82, 32 - b), (82, 36 - b), (46, 36 - b)], YE, out=None)
    p.ell(66, 20 - b, 3.5, 3.5, YE, out=None)
    p.ell(64, 36 - b, 32, 6, PUD)


CHARS = [
    ("char1", fox, (255, 120, 40)),      # orange ring
    ("char2", robot, (60, 200, 255)),    # cyan ring
    ("char3", panda, (90, 210, 110)),    # green ring
    ("char4", owl, (180, 100, 240)),     # purple ring
]


def frame(fn, ring, i):
    img = Image.new("RGBA", (FW * S, FW * S), (0, 0, 0, 0))
    d = ImageDraw.Draw(img, "RGBA")
    p = Pen(d)
    ph = 2 * math.pi * i / N
    s = math.sin(ph)
    b = abs(math.sin(ph)) * 3.0
    base(p, ring)
    fn(p, s, b)
    return img.resize((FW, FW), Image.LANCZOS)


os.makedirs("out", exist_ok=True)
sheets = []
for name, fn, ring in CHARS:
    sheet = Image.new("RGBA", (FW * N, FW), (0, 0, 0, 0))
    for i in range(N):
        sheet.paste(frame(fn, ring, i), (i * FW, 0))
    sheet.save(f"out/{name}.png")
    sheets.append(sheet)

# preview on tile-colored background, 2x
prev = Image.new("RGBA", (FW * N, FW * 4), (45, 55, 80, 255))
for r, sh in enumerate(sheets):
    prev.alpha_composite(sh, (0, r * FW))
prev = prev.resize((prev.width * 1, prev.height * 1))
prev.save("out/preview.png")
print("done")
