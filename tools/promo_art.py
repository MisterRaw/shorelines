"""Shorelines promo art: a night shore in the instrument's palette. Usage: python tools/promo_art.py OUTDIR [card cardt social banner story]"""
import math, os, random, sys
from PIL import Image, ImageDraw, ImageFilter, ImageFont, ImageChops

FONTS = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "base", "assets", "fonts") + "/"
BG = (13, 23, 32); TEXT = (232, 236, 226)
ACC = (238, 164, 82); BELL = (138, 200, 218); PAD = (104, 188, 158)
BASS = (156, 134, 188); FOAM = (214, 232, 236)
SKY_TOP, SKY_LOW = (5, 10, 18), (24, 50, 62)


def lerp(a, b, t):
    t = max(0.0, min(1.0, t))
    return tuple(int(a[i] + (b[i] - a[i]) * t) for i in range(3))


def smooth(t):
    t = max(0.0, min(1.0, t))
    return t * t * (3 - 2 * t)


def add(im, layer):
    return ImageChops.add(im, layer)


def curlew(d, cx, cy, s, col, down=False, flip=False):
    """A curlew in flight, side on: long down-curved bill, pointed swept wings."""
    def P(pts):
        return [(cx + (-x if flip else x) * s, cy + y * s) for x, y in pts]
    # far wing first (a touch darker)
    far = lerp(col, BG, 0.35)
    if down:
        d.polygon(P([(0.10, -0.02), (0.02, 0.20), (-0.12, 0.42), (-0.10, 0.18), (-0.06, 0.0)]), fill=far)
    else:
        d.polygon(P([(0.10, -0.04), (0.06, -0.30), (-0.04, -0.52), (-0.06, -0.24), (-0.04, -0.04)]), fill=far)
    # body and head
    body = [(0.32 * math.cos(a), 0.085 * math.sin(a)) for a in [i * math.pi / 18 for i in range(36)]]
    d.polygon(P(body), fill=col)
    hx, hy, hr = 0.33, -0.035, 0.068
    d.polygon(P([(hx + hr * math.cos(a), hy + hr * math.sin(a)) for a in [i * math.pi / 12 for i in range(24)]]), fill=col)
    # tail
    d.polygon(P([(-0.27, -0.05), (-0.46, -0.01), (-0.44, 0.04), (-0.27, 0.05)]), fill=col)
    # bill: a long tapering down-curve
    top, bot = [], []
    for i in range(21):
        t = i / 20
        x = 0.38 + 0.50 * t
        y = -0.045 + 0.30 * t ** 2.2
        th = 0.026 * (1 - t) + 0.006
        top.append((x, y - th / 2)); bot.append((x, y + th / 2))
    d.polygon(P(top + bot[::-1]), fill=col)
    # legs trailing
    d.line(P([(-0.18, 0.06), (-0.50, 0.12)]), fill=far, width=max(2, int(s * 0.018)))
    # near wing
    if down:
        d.polygon(P([(0.14, 0.0), (0.04, 0.26), (-0.22, 0.56), (-0.14, 0.24), (-0.10, 0.02)]), fill=col)
    else:
        d.polygon(P([(0.14, -0.05), (0.06, -0.36), (-0.26, -0.72), (-0.14, -0.32), (-0.12, -0.05)]), fill=col)


def scene(W, H, seed=11, horizon=0.47, wave_x=0.40, wave_h=0.20, moon=(0.76, 0.16),
          birds=((0.25, 0.20, 1.0, False), (0.44, 0.29, 0.72, True)), title=None, sub=None, url=None,
          title_y=None, align="c", tx=0, pools=((0.74, 0.86, 0.13), (0.20, 0.93, 0.09))):
    S = 3
    w, h = W * S, H * S
    m = min(w, h)
    random.seed(seed)
    im = Image.new("RGB", (w, h), BG)
    d = ImageDraw.Draw(im)
    hy = int(h * horizon)
    for y in range(hy):
        d.line([(0, y), (w, y)], fill=lerp(SKY_TOP, SKY_LOW, (y / hy) ** 1.8))
    for _ in range(int(w * h / 14000)):
        x, y = random.randrange(w), random.randrange(int(hy * 0.9))
        r = random.choice((1, 1, 2, 2, 3))
        d.ellipse([x - r, y - r, x + r, y + r], fill=lerp(BG, TEXT, random.uniform(0.2, 0.75) * (1 - y / hy * 0.6)))

    mx, my, mr = int(w * moon[0]), int(h * moon[1]), int(m * 0.042)
    # glows: moon halo, the pad's afterglow along the horizon
    glow = Image.new("RGB", (w, h), (0, 0, 0))
    g = ImageDraw.Draw(glow)
    g.ellipse([mx - mr * 4, my - mr * 4, mx + mr * 4, my + mr * 4], fill=(34, 38, 36))
    for cx, col, sc in ((0.12, PAD, 1.0), (0.52, PAD, 0.65), (0.90, BELL, 0.8), (0.33, ACC, 0.3)):
        rx, ry = int(w * (0.07 + 0.14 * sc)), int(m * (0.02 + 0.035 * sc))
        x = int(w * cx)
        g.ellipse([x - rx, hy - ry, x + rx, hy + ry // 3], fill=tuple(int(v * 0.5) for v in col))
    im = add(im, glow.filter(ImageFilter.GaussianBlur(m * 0.03)))
    d = ImageDraw.Draw(im)
    # crescent by mask
    mask = Image.new("L", (w, h), 0)
    md = ImageDraw.Draw(mask)
    md.ellipse([mx - mr, my - mr, mx + mr, my + mr], fill=255)
    o = int(mr * 0.62)
    md.ellipse([mx - mr + o, my - mr - o // 3, mx + mr + o, my + mr - o // 3], fill=0)
    im.paste((242, 236, 212), mask=mask)
    d = ImageDraw.Draw(im)

    # sea body
    for y in range(hy, h):
        d.line([(0, y), (w, y)], fill=lerp((30, 60, 74), (10, 24, 34), (y - hy) / (h * 0.25)))
    d.line([(0, hy), (w, hy)], fill=(70, 110, 124), width=S)
    # distant swells near the horizon
    for k in range(5):
        y0 = hy + m * (0.012 + 0.016 * k)
        pts = [(x, y0 - m * 0.004 * (1 + k * 0.4) * (1 + math.sin(x / w * (9 - k) * math.pi + k * 1.7))) for x in range(0, w + 9, 9)]
        d.line(pts, fill=lerp((40, 76, 92), (70, 116, 132), k / 5), width=S)
    # moon path: broken horizontal glints under the moon
    for k in range(70):
        y = hy + m * 0.008 + (k / 70) ** 1.3 * h * 0.16
        spread = w * (0.02 + 0.08 * k / 70)
        x = mx + random.gauss(0, spread)
        ln = random.uniform(0.01, 0.035) * w
        d.line([(x - ln / 2, y), (x + ln / 2, y)], fill=lerp((236, 230, 204), (30, 60, 74), 0.3 + k / 120), width=S)

    # a wave breaking: its whitewater bursting up, and foam running in ahead
    base = hy + h * 0.13
    A = h * wave_h
    px = w * wave_x
    back = w * 0.50

    def bez(p0, p1, p2, p3, n=30):
        return [((1-t)**3*p0[0]+3*(1-t)**2*t*p1[0]+3*(1-t)*t*t*p2[0]+t**3*p3[0],
                 (1-t)**3*p0[1]+3*(1-t)**2*t*p1[1]+3*(1-t)*t*t*p2[1]+t**3*p3[1]) for t in [i/n for i in range(n+1)]]
    C = (px, base - A)                                   # the crest
    T = (px + A * 0.62, base - A * 0.42)                 # the lip's tip, pointing down
    slope = bez((px - back, base), (px - back * 0.5, base), (px - A * 0.55, base - A * 0.62), C, 70)
    lip_out = bez(C, (px + A * 0.30, base - A * 1.06), (px + A * 0.62, base - A * 0.86), T, 30)
    lip_in = bez(T, (px + A * 0.52, base - A * 0.70), (px + A * 0.36, base - A * 0.80), (px + A * 0.20, base - A * 0.74), 20)
    face = bez((px + A * 0.20, base - A * 0.74), (px + A * 0.08, base - A * 0.45), (px + A * 0.22, base - A * 0.06), (px + A * 0.95, base), 30)
    # (the wave itself is left out: only its whitewater and foam remain)
    # a wave seen head on, breaking towards the shore: whitewater tallest where it
    # peaks in the middle, tapering along the wave's line to either side, with
    # foam bowing in ahead of it
    wc = w * 0.5
    span = A * 1.5
    def tall(x):
        return A * 0.34 * math.exp(-((x - wc) / span) ** 2)
    # the wave's line: a faint lighter band where it hasn't broken yet
    for k in range(3):
        pts = [(x, base - tall(x) * 0.15 - m * 0.004 * k) for x in range(0, w + 6, 6)]
        d.line(pts, fill=lerp((84, 136, 150), (30, 60, 74), 0.3 + 0.25 * k), width=S)
    for _ in range(2600):
        x = random.gauss(wc, span * 0.75)
        hx = tall(x)
        y = base - abs(random.gauss(0, 0.55)) * hx + random.gauss(0, m * 0.003)
        r = random.choice((2, 3, 4, 5)) * S / 2 * (0.6 + 0.6 * hx / (A * 0.34))
        d.ellipse([x - r, y - r, x + r, y + r], fill=lerp(FOAM, (30, 62, 76), random.uniform(0.0, 0.75)))
    for k in range(3):
        reach = span * (1.5 - 0.35 * k)
        for x in range(int(wc - reach), int(wc + reach), 5):
            bow = math.exp(-((x - wc) / (span * 1.6)) ** 2)
            fade = math.exp(-((x - wc) / (reach * 0.6)) ** 2)
            y = base + m * (0.006 + 0.008 * k) + bow * m * 0.010 * (k + 1) + math.sin(x / A * 9 + k) * m * 0.0015
            d.line([(x, y), (x + 5, y)], fill=lerp((24, 50, 62), FOAM, fade * (0.7 - 0.2 * k)), width=int(S * (2 - k * 0.4)))

    # wet sand and the strand
    sand = int(base + m * 0.04)
    for y in range(sand, h):
        d.line([(0, y), (w, y)], fill=lerp((22, 40, 50), (8, 16, 24), (y - sand) / (h - sand + 1) * 1.4))
    d.line([(0, sand), (w, sand)], fill=(80, 120, 134), width=S)
    # undertow: the bass
    pts = [(x, sand + m * 0.02 + math.sin(x / w * 6.5 * math.pi) * m * 0.008) for x in range(0, w + 6, 6)]
    d.line(pts, fill=BASS, width=int(m * 0.0028), joint="curve")
    # groyne posts with short reflections
    n = 11
    for i in range(n):
        x = int(w * (0.05 + 0.9 * i / (n - 1)))
        tall = m * (0.035 + 0.02 * ((i * 7) % 3) / 2)
        col = PAD if i % 4 != 1 else (110, 124, 132)
        pw = max(6, int(m * 0.010))
        d.rounded_rectangle([x - pw // 2, sand - tall, x + pw // 2, sand], radius=pw // 2, fill=col)
        d.rounded_rectangle([x - pw // 2, sand + 2, x + pw // 2, sand + tall * 0.5], radius=pw // 2, fill=lerp(col, (22, 40, 50), 0.7))
        if i == 3:
            d.ellipse([x - pw * 0.7, sand - tall - pw * 1.1, x + pw * 0.7, sand - tall + pw * 0.3], fill=ACC)
    # rock pools: a dark pool with drip rings and a falling drop
    for (ppx, ppy, rr) in pools:
        cx, cy = w * ppx, h * ppy
        rx, ry = m * rr, m * rr * 0.28
        d.ellipse([cx - rx * 1.25, cy - ry * 1.25, cx + rx * 1.25, cy + ry * 1.25], fill=(6, 13, 20))
        for j in range(4):
            qx = rx * (0.25 + 0.25 * j); qy = qx * 0.28
            steps = max(12, int(qx / (3.2 * S)))
            for st in range(steps):
                a = 2 * math.pi * st / steps
                x, y = cx + qx * math.cos(a), cy + qy * math.sin(a)
                r = (4 if j == 0 else 3) * S / 3 * 1.2
                d.ellipse([x - r, y - r, x + r, y + r], fill=lerp(BELL, (6, 13, 20), 0.1 + j * 0.22))
        dy = cy - m * 0.07
        d.ellipse([cx - m * 0.005, dy - m * 0.009, cx + m * 0.005, dy + m * 0.009], fill=BELL)
    # pebbles along the strandline
    for row in range(3):
        y0 = sand + m * (0.055 + row * 0.04)
        for _ in range(int(w / 40)):
            x = random.uniform(0, w)
            y = y0 + random.gauss(0, m * 0.006)
            r = random.choice((2, 3, 3, 4)) * S / 2
            d.ellipse([x - r, y - r, x + r, y + r], fill=lerp((54, 84, 98), BELL, random.uniform(0, 0.55)))

    # curlews
    for bx, by, sc, down in birds:
        curlew(d, w * bx, h * by, m * 0.085 * sc, ACC if sc >= 0.9 else lerp(ACC, SKY_LOW, 0.2), down=down)

    # type
    if title:
        f = ImageFont.truetype(FONTS + "BarlowSemiCondensed-Bold.ttf", int(title[1] * S))
        tw = d.textlength(title[0], font=f)
        x = (w - tw) / 2 if align == "c" else tx * S
        y = title_y * S
        # soft shadow for legibility
        sh = Image.new("L", (w, h), 0)
        ImageDraw.Draw(sh).text((x, y), title[0], font=f, fill=200)
        im.paste((4, 9, 14), mask=sh.filter(ImageFilter.GaussianBlur(m * 0.012)))
        d = ImageDraw.Draw(im)
        d.text((x, y), title[0], font=f, fill=TEXT)
        if sub:
            f2 = ImageFont.truetype(FONTS + "BarlowSemiCondensed-SemiBold.ttf", int(sub[1] * S))
            for n, line in enumerate(sub[0].split("\n")):
                sw = d.textlength(line, font=f2)
                sx = (w - sw) / 2 if align == "c" else x + title[1] * S * 0.04
                d.text((sx, y + title[1] * S * 1.10 + n * sub[1] * S * 1.25), line, font=f2, fill=ACC)
    if url:
        f3 = ImageFont.truetype(FONTS + "BarlowSemiCondensed-SemiBold.ttf", int(url[1] * S))
        uw = d.textlength(url[0], font=f3)
        d.text(((w - uw) / 2, h - url[1] * S * 1.9), url[0], font=f3, fill=FOAM)
        if len(url) > 2:
            f4 = ImageFont.truetype(FONTS + "BarlowSemiCondensed-Bold.ttf", int(url[1] * 1.5 * S))
            pw = d.textlength(url[2], font=f4)
            d.text(((w - pw) / 2, h - url[1] * S * 4.0), url[2], font=f4, fill=TEXT)
    return im.resize((W, H), Image.LANCZOS)


if __name__ == "__main__":
    out = sys.argv[1]
    which = sys.argv[2:] or ["card", "cardt", "social", "banner", "story"]
    if "card" in which:
        scene(1024, 1024).save(f"{out}/card-art-1024.png")
    if "cardt" in which:
        scene(1024, 1024, horizon=0.40, moon=(0.78, 0.13), birds=((0.24, 0.15, 0.9, False), (0.42, 0.22, 0.65, True)),
              title=("SHORELINES", 150), sub=("Ambient waves, birds and rock pools\nfor the M-VAVE FM-1", 52), title_y=640, pools=((0.90, 0.97, 0.07),)).save(f"{out}/card-art-title-1024.png")
    if "social" in which:
        scene(1080, 1080, horizon=0.40, moon=(0.78, 0.13), birds=((0.24, 0.15, 0.9, False), (0.42, 0.22, 0.65, True)),
              title=("SHORELINES", 150), sub=("Ambient waves, birds and rock pools\nfor the M-VAVE FM-1", 46), title_y=620, pools=((0.88, 0.95, 0.07),),
              url=("misterraw.github.io/shorelines", 34)).save(f"{out}/social-square-1080.png")
    if "banner" in which:
        scene(1280, 640, horizon=0.42, wave_x=0.70, wave_h=0.20, moon=(0.90, 0.17),
              birds=((0.62, 0.12, 0.6, False), (0.73, 0.22, 0.45, True)), pools=((0.25, 0.88, 0.17), (0.80, 0.92, 0.12)),
              title=("SHORELINES", 120), sub=("Ambient waves, birds and rock pools for the M-VAVE FM-1", 34),
              title_y=48, align="l", tx=64).save(f"{out}/banner-1280x640.png")
    if "story" in which:
        scene(1080, 1920, horizon=0.42, wave_x=0.42, wave_h=0.13, moon=(0.76, 0.12),
              birds=((0.26, 0.16, 0.9, False), (0.48, 0.22, 0.65, True)),
              title=("SHORELINES", 170), sub=("Ambient waves, birds and rock pools\nfor the M-VAVE FM-1", 58), title_y=1180, pools=((0.78, 0.80, 0.12), (0.20, 0.83, 0.08)),
              url=("misterraw.github.io/shorelines", 46, "Play it in your browser")).save(f"{out}/story-1080x1920.png")
