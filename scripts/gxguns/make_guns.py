"""The guns in a played soldier's hands (GXGunModels.h): built from simple shapes, so they are this project's own work.

    python -I make_guns.py --header <GXGunModels.h>      # writes the C++ tables
    python -I make_guns.py --preview <folder> [back.jpg] # pictures as the game shows them, needs Pillow

Model space, centimetres: x ahead, y left, z up, the origin where the trigger hand holds the gun.
"""
import argparse
import math
import os

import numpy as np

# colour, shine 0..63, group: 0 as it is, 1 sleeve (coloured by the army), 2 glove, 3 glows
BLACK = ((44, 45, 49), 16, 0)
RUBBER = ((30, 30, 32), 4, 0)
METAL = ((70, 73, 79), 36, 0)
STEEL = ((128, 132, 138), 52, 0)
DARK = ((14, 14, 15), 0, 0)
WOOD = ((132, 78, 40), 24, 0)
OLIVE = ((88, 94, 62), 10, 0)
TAN = ((164, 140, 100), 10, 0)
BRASS = ((186, 146, 66), 48, 0)
ORANGE = ((168, 74, 26), 30, 0)
GREEN = ((92, 150, 54), 28, 0)
RED = ((170, 34, 28), 20, 0)
GLASS = ((70, 116, 150), 63, 0)
BOTTLE = ((60, 104, 58), 60, 0)
CLOTH = ((198, 190, 168), 2, 0)
GLOW = ((110, 210, 255), 0, 3)
GLOWRED = ((255, 60, 40), 0, 3)
SLEEVE = ((200, 200, 200), 3, 1)
GLOVE = ((200, 200, 200), 6, 2)


class Mesh:
    def __init__(self):
        self.tris, self.mats, self.parts = [], [], []
        self.part = 0

    def tri(self, a, b, c, mat):
        n = np.cross(np.subtract(b, a), np.subtract(c, a))
        if np.dot(n, n) < 1e-10:
            return
        self.tris.append((tuple(a), tuple(b), tuple(c)))
        self.mats.append(mat)
        self.parts.append(self.part)

    def quad(self, a, b, c, d, mat):
        self.tri(a, b, c, mat)
        self.tri(a, c, d, mat)


def loft(m, rings, mat, cap=True, capmat=None):
    """Rings of equally many points, one after the other. Point order: against the clock seen from the end."""
    for r0, r1 in zip(rings, rings[1:]):
        n = len(r0)
        for i in range(n):
            j = (i + 1) % n
            m.quad(r0[i], r0[j], r1[j], r1[i], mat)
    if cap:
        for ring, flip in ((rings[0], True), (rings[-1], False)):
            c = np.mean(ring, axis=0)
            for i in range(len(ring)):
                j = (i + 1) % len(ring)
                a, b = (ring[j], ring[i]) if flip else (ring[i], ring[j])
                m.tri(tuple(c), a, b, capmat or mat)


def bar(m, x0, x1, y, z, wide, tall, mat, cut=0.18, wide1=None, tall1=None, z1=None, end=0.25):
    """A bar along x with cut edges; the far end may have another size."""
    wide1, tall1, z1 = wide1 or wide, tall1 or tall, z if z1 is None else z1
    if min(wide, tall) < 1.25:       # a small part: a plain box
        box = lambda x, w, h, zz: [(x, y + a * w / 2, zz + b * h / 2) for a, b in ((1, -1), (1, 1), (-1, 1), (-1, -1))]
        return loft(m, [box(x0, wide, tall, z), box(x1, wide1, tall1, z1)], mat)

    def ring(x, w, h, zz, shrink=0.0):
        w, h = w / 2 - shrink, h / 2 - shrink
        c = min(w, h) * 2 * cut
        p = [(w, h - c), (w - c, h), (-w + c, h), (-w, h - c), (-w, -h + c), (-w + c, -h), (w - c, -h), (w, -h + c)]
        return [(x, y + a, zz + b) for a, b in p]
    e = min(end, abs(x1 - x0) * 0.3)
    loft(m, [ring(x0, wide, tall, z, e), ring(x0 + e, wide, tall, z), ring(x1 - e, wide1, tall1, z1),
             ring(x1, wide1, tall1, z1, e)], mat)


def circle(x, y, z, r, n=12, turn=0.0):
    return [(x, y + r * math.cos(turn + 2 * math.pi * i / n), z + r * math.sin(turn + 2 * math.pi * i / n)) for i in range(n)]


def turned(m, profile, y, z, mat, n=12, bore=0.0, capmat=None):
    """A round thing along x: [(x, radius), ...]; bore = a dark hole in the far end."""
    rings = [circle(x, y, z, max(r, 0.01), n) for x, r in profile]
    loft(m, rings, mat, capmat=capmat)
    if bore:
        x = profile[-1][0]
        loft(m, [circle(x + 0.03, y, z, bore, n), circle(x + 0.04, y, z, bore * 0.5, n)], DARK)


def plate(m, outline, y, thick, mat, edge=0.3):
    """A shape seen from the side [(x, z), ...] with cut edges, `thick` across."""
    pts = np.array(outline, float)
    area = 0.5 * np.sum(pts[:, 0] * np.roll(pts[:, 1], -1) - np.roll(pts[:, 0], -1) * pts[:, 1])
    if area < 0:
        pts = pts[::-1]
    n = len(pts)
    inner = []
    for i in range(n):
        a, b, c = pts[i - 1], pts[i], pts[(i + 1) % n]
        d0, d1 = (b - a) / (np.linalg.norm(b - a) or 1), (c - b) / (np.linalg.norm(c - b) or 1)
        n0, n1 = np.array([-d0[1], d0[0]]), np.array([-d1[1], d1[0]])
        mid = n0 + n1
        s = max(0.35, np.dot(mid, mid) / 2)
        inner.append(b + mid / s * edge)
    h = thick / 2
    ring = lambda q, yy: [(p[0], y + yy, p[1]) for p in q]
    rings = [ring(inner, h), ring(pts, h - edge), ring(pts, -h + edge), ring(inner, -h)]
    for r0, r1 in zip(rings, rings[1:]):
        for i in range(n):
            j = (i + 1) % n
            m.quad(r0[i], r0[j], r1[j], r1[i], mat)
    for a, b, c in ears(np.array(inner)):
        m.tri(rings[0][a], rings[0][b], rings[0][c], mat)
        m.tri(rings[3][c], rings[3][b], rings[3][a], mat)


def ears(p):
    idx, out = list(range(len(p))), []
    cross = lambda o, a, b: (a[0] - o[0]) * (b[1] - o[1]) - (a[1] - o[1]) * (b[0] - o[0])
    guard = 0
    while len(idx) > 3 and guard < 500:
        guard += 1
        for k in range(len(idx)):
            a, b, c = idx[k - 1], idx[k], idx[(k + 1) % len(idx)]
            if cross(p[a], p[b], p[c]) <= 1e-9:
                continue
            if any(cross(p[a], p[b], p[q]) >= 0 and cross(p[b], p[c], p[q]) >= 0 and cross(p[c], p[a], p[q]) >= 0
                   for q in idx if q not in (a, b, c)):
                continue
            out.append((a, b, c))
            idx.pop(k)
            break
        else:
            break
    if len(idx) == 3:
        out.append(tuple(idx))
    return out


def sweep(m, points, radii, mat, n=7, flat=1.0, side=None):
    """A bent round thing through points (a finger, a sleeve, a hose)."""
    pts = [np.array(p, float) for p in points]
    rings, last = [], np.array(side if side is not None else (0.31, 0.17, 0.93), float)
    for i, p in enumerate(pts):
        d = (pts[min(i + 1, len(pts) - 1)] - pts[max(i - 1, 0)])
        d /= np.linalg.norm(d)
        u = last - d * np.dot(last, d)
        u /= np.linalg.norm(u)
        last = u
        v = np.cross(d, u)
        r = radii[i]
        rings.append([tuple(p + u * r * math.cos(2 * math.pi * k / n) * flat + v * r * math.sin(2 * math.pi * k / n)) for k in range(n)])
    loft(m, rings, mat)


def hand(m, at, axis, size, palm, elbow, thumb=True, index=None, spread=1.95, wrist=5.6):
    """A gloved hand round a grip: `at` its middle, `axis` along the grip from the little finger to the first finger, `size`
    the grip's radius, `palm` where the palm lies from the grip's middle, `elbow` where the arm goes. `index`: a point the
    first finger is stretched to (the trigger)."""
    at, axis, palm = np.array(at, float), np.array(axis, float), np.array(palm, float)
    axis /= np.linalg.norm(axis)
    palm -= axis * np.dot(palm, axis)
    palm /= np.linalg.norm(palm)
    ahead = np.cross(axis, palm)
    if np.dot(ahead, np.array([1.0, 0, 0])) < 0 and abs(ahead[0]) > 0.3:
        ahead = -ahead
    round_ = lambda angle, r: palm * math.cos(angle) * r + ahead * math.sin(angle) * r
    rf = 0.98
    for k in range(4):
        c = at + axis * (k - 1.5) * spread
        thick = rf * (0.88 if k == 0 else 1.0)
        if index is not None and k == 3:
            knuckle = c + round_(0.75, size + 1.2)
            tip = np.array(index, float)
            mid = (knuckle + tip) / 2 + round_(0.9, 0.8)
            sweep(m, [knuckle, mid, tip], [thick * 1.08, thick, thick * 0.78], GLOVE, 7)
            continue
        path = [c + round_(a, size + thick * 0.95) for a in (0.55, 1.15, 1.8, 2.45, 3.05)]
        sweep(m, path, [thick * 1.12, thick * 1.1, thick, thick * 0.95, thick * 0.7], GLOVE, 7)
    if thumb:
        c = at + axis * 1.7 * spread * 0.62
        path = [c + round_(-0.5, size + 1.3), c + axis * 0.6 + round_(-1.1, size + 1.1), c + axis * 1.0 + round_(-1.8, size + 0.95),
                c + axis * 1.1 + round_(-2.35, size + 0.85)]
        sweep(m, path, [1.35, 1.2, 1.05, 0.72], GLOVE, 7)
    elbow = np.array(elbow, float)
    back = at + palm * (size + 1.35)
    away = elbow - back
    away /= np.linalg.norm(away)
    w = back + away * wrist + palm * 0.6
    side = axis
    sweep(m, [back + ahead * 1.6, back - ahead * 0.4 + away * 1.0, back + away * 3.2 + palm * 0.3, w], [2.5, 3.9, 3.3, 2.6], GLOVE, 9, 1.0, side)
    # the cuff, then the sleeve
    sweep(m, [w - away * 0.9, w + away * 0.5, w + away * 1.9], [3.0, 3.35, 3.2], GLOVE, 10, 1.0, side)
    arm = elbow - w
    sweep(m, [w + away * 1.4, w + away * 2.4, w + arm * 0.45, elbow], [3.0, 3.9, 4.7, 5.6], SLEEVE, 10, 1.0, side)


def rail(m, x0, x1, y, z, wide=2.1, mat=BLACK, step=2.6):
    bar(m, x0, x1, y, z + 0.25, wide * 0.8, 0.5, mat, 0.1)
    x = x0 + 0.3
    while x + 1.4 < x1:
        bar(m, x, x + 1.3, y, z + 0.75, wide, 0.55, mat, 0.15, end=0.1)
        x += step


def guard(m, x0=1.2, x1=8.2, top=-0.2, drop=3.0, mat=BLACK):
    sweep(m, [(x1, 0, top), (x1 - 0.2, 0, top - drop * 0.8), (x1 - 1.6, 0, top - drop), (x0 + 1.4, 0, top - drop), (x0, 0, top - drop * 0.55)],
          [0.42] * 5, mat, 6)
    sweep(m, [(x0 + 3.0, 0, top), (x0 + 3.5, 0, top - 1.1), (x0 + 3.1, 0, top - 2.2)], [0.35, 0.32, 0.28], METAL, 6)


def pistolgrip(m, mat=BLACK, lean=-2.4, long=9.0, wide=3.0):
    plate(m, [(-2.2, 0.4), (2.2, 0.4), (1.7 + lean * 0.55, -long * 0.5), (2.4 + lean, -long), (-2.0 + lean, -long - 0.4), (-2.4 + lean * 0.5, -long * 0.5)],
          0, wide, mat, 0.6)


RIGHT_ELBOW = (-34, -15, -22)
LEFT_ELBOW = (-8, 24, -30)


def righthand(m, trigger=(5.0, -1.2, -1.4), lean=-2.4, z=-4.2):
    """Round a pistol grip, the first finger at the trigger."""
    hand(m, (lean * 0.42 - 0.2, 0, z), (0.25, 0, 1), 1.75, (-1.0, -0.55, 0), RIGHT_ELBOW, index=trigger)


def lefthand(m, x, z, r=2.6, elbow=LEFT_ELBOW, y=0.0):
    """Under a barrel, from the left."""
    hand(m, (x, y, z), (1, 0.12, 0.05), r, (0, 0.62, -0.95), elbow, index=None)


def pipe(m, x0, x1, y, z, r, inner, mat, n=16):
    """A round thing to look through."""
    loft(m, [circle(x, y, z, q, n) for x, q in ((x0 + 0.05, inner), (x0, inner + 0.08), (x0, r - 0.12), (x0 + 0.15, r), (x1 - 0.15, r), (x1, r - 0.12),
                                            (x1, inner + 0.08), (x1 - 0.05, inner), (x0 + 0.05, inner))], mat, cap=False)


def reddot(m, x, z):
    """The sight's middle is 2.7 over z."""
    bar(m, x, x + 5.0, 0, z + 0.5, 2.4, 1.0, BLACK)
    pipe(m, x + 0.2, x + 4.8, 0, z + 2.7, 1.9, 1.62, BLACK)
    bar(m, x + 1.6, x + 3.4, -1.9, z + 2.7, 0.9, 1.2, METAL)
    x += 4.4
    loft(m, [circle(x, 0, z + 2.7, 0.07, 8), circle(x + 0.02, 0, z + 2.7, 0.03, 8)], GLOWRED)


# ---------------------------------------------------------------------------------------------------------------- the guns

def carbine():
    m = Mesh()
    pistolgrip(m)
    plate(m, [(-9, 0.6), (-9, 3.6), (13, 3.6), (13, 0.4), (9.4, -0.4), (9.4, -1.4), (3.6, -1.4), (2, 0.2)], 0, 3.0, METAL, 0.45)
    bar(m, -9.5, 13.4, 0, 5.0, 3.1, 3.4, METAL, 0.28)
    bar(m, 1.0, 8.2, -1.58, 5.2, 0.35, 1.9, DARK, 0.1)
    bar(m, -9.8, -6.2, 0, 6.6, 3.6, 0.7, BLACK)
    rail(m, -7, 13, 0, 6.7)
    guard(m)
    plate(m, [(4.0, -0.8), (9.0, -0.8), (9.6, -7), (11.2, -13.6), (6.6, -14.8), (4.6, -8)], 0, 2.3, BLACK, 0.35)
    bar(m, 13.2, 35, 0, 4.6, 4.7, 5.0, BLACK, 0.3)
    rail(m, 14, 34.4, 0, 7.0)
    for x in (16, 20, 24, 28):
        for s in (-1, 1):
            bar(m, x, x + 2.6, s * 2.36, 4.7, 0.2, 1.1, DARK, 0.1, end=0.05)
    turned(m, [(35, 1.05), (52, 0.95), (52.1, 1.35), (57.5, 1.35), (57.8, 1.1)], 0, 4.7, METAL, 10, 0.6)
    plate(m, [(37, 5), (41.5, 5), (40, 9.4), (38.8, 9.4)], 0, 1.0, BLACK, 0.2)
    reddot(m, 0.5, 7.6)
    turned(m, [(-24, 1.55), (-9.4, 1.55)], 0, 4.6, METAL, 10)
    plate(m, [(-29, 6), (-15, 6.3), (-15, 2.8), (-19, 2.0), (-26, -6.5), (-29, -6.5)], 0, 3.2, BLACK, 0.5)
    righthand(m)
    lefthand(m, 23, 4.2, 2.9)
    return m, dict(hip=(22, -8.8, -13.6), aim=(17, 0, -10.3), muzzle=(58, 0, 4.7), kick=0.8)


def ak():
    m = Mesh()
    pistolgrip(m, WOOD, -2.8, 9)
    plate(m, [(-10, 0.2), (-10, 4.0), (15, 4.0), (15, 0.6), (3, 0.0)], 0, 3.1, METAL, 0.35)
    bar(m, -9.5, 10, 0, 4.9, 2.9, 2.4, BLACK, 0.42)
    bar(m, 1.5, 8.5, -1.6, 4.4, 0.3, 1.0, STEEL, 0.1)
    sweep(m, [(6.6, -1.4, 4.5), (6.9, -3.1, 4.9)], [0.45, 0.5], STEEL, 7)
    guard(m, 1.0, 8.0, 0.0)
    plate(m, [(8.2, 0.6), (12.6, 0.6), (14.0, -4), (17.4, -9), (22.0, -13.0), (19.2, -16.2), (13.8, -12.2), (10.0, -6.6)], 0, 2.3, METAL, 0.4)
    plate(m, [(8.6, 6.0), (15, 6.0), (15.4, 7.6), (9.5, 6.9)], 0, 1.7, BLACK, 0.2)
    bar(m, 15, 33, 0, 3.0, 4.6, 3.8, WOOD, 0.34, 3.9, 3.3)
    bar(m, 15.5, 32, 0, 6.0, 3.2, 2.3, WOOD, 0.4)
    turned(m, [(32, 1.0), (40, 0.95)], 0, 6.1, METAL, 9)
    turned(m, [(33, 0.95), (58, 0.85), (58.1, 1.15), (61.5, 1.05)], 0, 3.6, METAL, 10, 0.55)
    plate(m, [(38.5, 3.4), (42, 3.4), (41.0, 7.4), (39.4, 7.4)], 0, 1.9, METAL, 0.2)
    plate(m, [(52, 4), (55, 4), (54.2, 9.2), (53.0, 9.2)], 0, 1.1, METAL, 0.15)
    sweep(m, [(34, 0, 1.7), (56, 0, 2.0)], [0.35, 0.3], STEEL, 6)
    plate(m, [(-10, 3.8), (-10, 0.4), (-20, -2.0), (-35, -7.6), (-35, 2.6), (-20, 2.8)], 0, 3.4, WOOD, 0.7)
    righthand(m, lean=-2.8)
    lefthand(m, 24, 3.6, 2.7)
    return m, dict(hip=(21, -8.6, -12.0), aim=(15, 0, -9.2), muzzle=(61.5, 0, 3.6), kick=1.0)


def machinegun():
    m = Mesh()
    pistolgrip(m)
    plate(m, [(-12, 0), (-12, 4.4), (20, 4.4), (20, 0.4), (3, 0.0)], 0, 4.4, METAL, 0.4)
    bar(m, -10, 14, 0, 5.8, 4.0, 2.8, BLACK, 0.3)
    bar(m, -2, 10, 0, 7.5, 3.0, 0.8, METAL, 0.2)
    guard(m)
    bar(m, 5, 17, 0.4, -6.0, 7.2, 9.6, OLIVE, 0.12, end=0.5)
    bar(m, 5.6, 16.4, 0.4, -1.0, 6.6, 0.8, BLACK, 0.2)
    for i in range(7):
        a = i / 6
        y, z = 2.4 + 2.0 * math.sin(a * math.pi * 0.9), 4.6 - 5.2 * a
        turned(m, [(5.4, 0.62), (10.0, 0.62), (10.6, 0.4), (12.2, 0.12)], y, z, BRASS, 7)
    bar(m, 20, 36, 0, 3.6, 5.0, 5.0, BLACK, 0.3)
    for x in (22, 26, 30):
        bar(m, x, x + 2.4, 0, 6.05, 2.4, 0.2, DARK, 0.1, end=0.05)
    turned(m, [(34, 1.5), (56, 1.3), (56.1, 1.9), (62, 1.7)], 0, 4.4, METAL, 10, 0.75)
    turned(m, [(36, 0.8), (50, 0.8)], 0, 1.8, METAL, 8)
    sweep(m, [(16, 1.6, 6.0), (17, 4.0, 8.0), (24, 4.0, 8.2), (25.5, 1.8, 5.6)], [0.55, 0.75, 0.75, 0.55], BLACK, 7)
    plate(m, [(48, 5), (51.5, 5), (50.6, 9.8), (49.2, 9.8)], 0, 1.0, BLACK, 0.2)
    for s in (-1, 1):
        bar(m, 5.0, 6.4, s * 1.0, 8.9, 0.6, 2.2, BLACK)
    bar(m, 5.0, 6.4, 0, 8.2, 2.4, 0.9, BLACK)
    for s in (-1, 1):
        sweep(m, [(47, s * 1.2, 2.6), (30, s * 2.7, 0.2)], [0.55, 0.5], METAL, 6)
    plate(m, [(-12, 4.2), (-12, 0.2), (-20, -1), (-33, -6.5), (-33, 3.6)], 0, 3.6, BLACK, 0.6)
    righthand(m)
    lefthand(m, 26, 2.6, 3.0)
    return m, dict(hip=(23, -9.6, -13.8), aim=(20, 0, -9.9), muzzle=(62, 0, 4.4), kick=0.7)


def minigun():
    m = Mesh()
    turned(m, [(-6, 5.2), (-5, 6.0), (9, 6.0), (10, 5.4), (16, 5.2)], 0, 2, METAL, 14)
    turned(m, [(-12, 3.0), (-11.4, 3.5), (-6, 3.5)], 0, 2, BLACK, 12)
    bar(m, -10, 12, 0, 7.8, 3.2, 1.8, BLACK, 0.25)
    sweep(m, [(0, 5.0, 5.4), (0.5, 9.4, 6.6), (3, 10.0, 6.6), (12, 10.0, 6.0), (13.5, 9.4, 5.8), (14, 4.6, 4.8)], [1.0, 1.1, 1.1, 1.1, 1.1, 1.0], BLACK, 8)
    bar(m, -3, 9, -6.6, 0.4, 5.0, 7.2, OLIVE, 0.14)
    m.part = 1
    for i in range(6):
        a = 2 * math.pi * i / 6
        turned(m, [(15, 1.15), (56, 1.05), (56.2, 1.35), (60, 1.3)], 3.0 * math.cos(a), 2 + 3.0 * math.sin(a), METAL, 8, 0.75)
    for x in (22, 40, 54):
        turned(m, [(x, 4.4), (x + 0.3, 4.7), (x + 1.5, 4.7), (x + 1.8, 4.4)], 0, 2, STEEL, 14)
    m.part = 0
    plate(m, [(-12, 0), (-8, 0), (-10.5, -10), (-15, -10)], 0, 3.0, BLACK, 0.6)
    hand(m, (-11.4, 0, -4.6), (0.25, 0, 1), 1.8, (-1.0, -0.55, 0), (-40, -16, -20), index=(-6, -1.0, -1.2))
    hand(m, (7.4, 10.0, 6.3), (1, 0.03, 0), 1.1, (0, 0.95, -0.35), (-20, 25, -24), thumb=True)
    return m, dict(hip=(27, -12.0, -17.5), aim=(26, -8.0, -16.0), muzzle=(60, 0, 2), kick=0.35, spin=(0, 2))


def sniper():
    m = Mesh()
    plate(m, [(-9, 3.6), (-9, 0.4), (-3.2, -1.2), (-5.4, -8.4), (-1.2, -9.0), (1.8, -1.4), (13, 0.0), (34, 1.6), (34, 4.0)], 0, 3.6, OLIVE, 0.8)
    plate(m, [(-9, 3.6), (-9, 0.4), (-14, -1.6), (-34, -7.4), (-35, 3.2), (-28, 5.4), (-15, 5.2)], 0, 3.6, OLIVE, 0.8)
    bar(m, -36.5, -34.8, 0, -2.0, 3.6, 10.6, RUBBER, 0.2)
    turned(m, [(-10, 1.5), (-9.6, 1.75), (15, 1.75), (15.4, 1.5)], 0, 4.8, METAL, 12)
    bar(m, 1.5, 8.0, -1.6, 5.2, 0.4, 1.5, STEEL, 0.1)
    turned(m, [(15, 1.6), (22, 1.25), (74, 1.0), (74.2, 1.6), (81, 1.6)], 0, 4.8, METAL, 12, 0.65)
    sweep(m, [(-6.4, -1.6, 4.7), (-6.6, -4.2, 3.0)], [0.5, 0.55], STEEL, 7)
    sweep(m, [(-6.5, -4.0, 3.1), (-6.7, -5.4, 2.1)], [0.95, 0.8], STEEL, 8)
    guard(m, 1.0, 7.6, -0.8, 2.6)
    bar(m, 5.0, 12.5, 0, -1.6, 2.6, 3.4, METAL, 0.15)
    for x in (-1.5, 9.5):
        bar(m, x, x + 2.4, 0, 6.9, 2.4, 1.6, BLACK, 0.2)
        turned(m, [(x, 1.95), (x + 2.4, 1.95)], 0, 9.2, BLACK, 14)
    turned(m, [(-12, 2.35), (-11.5, 2.5), (-7, 2.5), (-5, 1.6), (15, 1.6), (19, 2.8), (26, 2.9), (26.4, 2.7)], 0, 9.2, BLACK, 16)
    loft(m, [circle(-12.06, 0, 9.2, 2.05, 16), circle(-12.1, 0, 9.2, 1.0, 16)], GLASS)
    turned(m, [(4, 1.2), (5.6, 1.2)], 0, 11.6, METAL, 10)
    bar(m, 3.8, 6.0, 0, 11.4, 2.2, 1.8, METAL, 0.35)
    bar(m, 3.8, 6.0, -2.1, 9.2, 1.4, 2.0, METAL, 0.3)
    for s in (-1, 1):
        sweep(m, [(34, s * 0.8, 1.8), (18, s * 2.4, 0.0)], [0.5, 0.45], METAL, 6)
    hand(m, (-1.4, 0, -4.4), (0.35, 0, 1), 2.0, (-1.0, -0.55, 0), RIGHT_ELBOW, index=(4.4, -1.2, -1.9))
    lefthand(m, 23, 2.2, 2.4)
    return m, dict(hip=(27, -9.6, -14.8), aim=(24, 0, -10.4), muzzle=(81, 0, 4.8), kick=2.2)


def launcher():
    m = Mesh()
    turned(m, [(-52, 7.6), (-46, 5.4), (-44, 5.0), (36, 5.0), (36.4, 5.7), (43, 5.9), (43.3, 5.5)], 0, 10, OLIVE, 18, 4.7)
    for x in (-8, 14, 30):
        turned(m, [(x, 5.2), (x + 0.3, 5.45), (x + 2.2, 5.45), (x + 2.5, 5.2)], 0, 10, BLACK, 18)
    m.part = 1
    turned(m, [(43.3, 4.0), (49, 3.6), (55, 2.0), (57.5, 0.5)], 0, 10, TAN, 14)
    turned(m, [(44.5, 4.02), (46, 3.95)], 0, 10, RED, 14)
    m.part = 0
    bar(m, -4, 13, 0, 4.4, 3.4, 2.6, BLACK)
    plate(m, [(-2.2, 3.6), (2.4, 3.6), (0.2, -8.5), (-4.4, -8.5)], 0, 3.0, BLACK, 0.6)
    plate(m, [(17, 5.6), (21, 5.6), (20.4, -5), (17.0, -5)], 0, 3.0, BLACK, 0.6)
    sweep(m, [(7.5, 0, 3.4), (7.0, 0, 0.4), (3.0, 0, 0.2)], [0.4, 0.4, 0.4], BLACK, 6)
    pipe(m, 4, 13, 7.4, 13.4, 2.3, 1.9, BLACK)
    bar(m, 5, 12, 6.4, 10.4, 2.4, 1.6, BLACK, 0.2)
    bar(m, 7, 10.5, 5.2, 15.0, 2.2, 1.8, METAL, 0.3)
    hand(m, (-1.2, 0, -2.2), (0.18, 0, 1), 1.9, (-1.0, -0.55, 0), (-36, -12, -24), index=(4.6, -1.1, 1.4))
    hand(m, (18.8, 0, -0.2), (0.1, 0, 1), 1.9, (-0.55, 0.9, 0), (-8, 22, -28))
    return m, dict(hip=(24, -15.0, -18.6), aim=(24, -7.4, -13.4), muzzle=(57, 0, 10), kick=3.0)


def sprayer():
    m = Mesh()
    pistolgrip(m)
    plate(m, [(-10, 0.2), (-10, 5), (14, 5), (14, 0.2)], 0, 4.0, METAL, 0.5)
    guard(m)
    turned(m, [(-6, 0.6), (-5, 2.6), (12, 2.6), (13.4, 1.6), (14.4, 0.8)], 0, 7.8, ORANGE, 14)
    for x in (-2, 8):
        turned(m, [(x, 2.75), (x + 1.4, 2.75)], 0, 7.8, BLACK, 14)
    turned(m, [(14, 1.9), (36, 1.9), (36.3, 2.7), (39, 2.9), (47, 3.3), (47.4, 3.1)], 0, 3.6, METAL, 14, 2.6)
    for x in (39.5, 42, 44.5):
        turned(m, [(x, 3.35), (x + 0.9, 3.45)], 0, 3.6, BLACK, 14)
    turned(m, [(12, 0.8), (40, 0.8), (44, 0.6)], 0, 0.6, STEEL, 9, 0.4)
    sweep(m, [(44, 0, 0.6), (46.5, 0, 0.9), (48.5, 0, 1.4)], [0.55, 0.5, 0.4], BRASS, 7)
    bar(m, 14, 27, 0, 0.6, 3.6, 3.2, BLACK, 0.3)
    sweep(m, [(-9.6, 0.4, 2.4), (-14, 1.0, 1.0), (-19, 0, -6), (-20, -4, -18), (-18, -6, -34)], [1.2, 1.3, 1.3, 1.3, 1.3], RUBBER, 8)
    bar(m, -4, 3, 2.2, 3.0, 0.8, 2.2, STEEL, 0.4)
    righthand(m)
    lefthand(m, 20.5, 0.8, 2.6)
    return m, dict(hip=(25, -9.4, -14.2), aim=(23, -5.0, -13.6), muzzle=(48, 0, 3.6), kick=0.25)


def laser():
    m = Mesh()
    pistolgrip(m)
    plate(m, [(-12, 0.6), (-13, 5.2), (-6, 7.6), (18, 7.4), (30, 5.6), (30, 1.0), (13, -1.2), (2, 0.0)], 0, 4.2, TAN, 0.9)
    guard(m)
    bar(m, -4, 24, 0, 7.6, 2.2, 1.0, BLACK, 0.2)
    for s in (-1, 1):
        bar(m, 1, 21, s * 2.14, 4.6, 0.3, 0.9, GLOW, 0.2, end=0.1)
        bar(m, 0, 22, s * 2.1, 3.2, 0.3, 0.6, BLACK, 0.2, end=0.1)
    turned(m, [(29, 2.3), (32, 2.6), (44, 2.2), (44.4, 1.5)], 0, 3.6, BLACK, 12)
    for x in (33, 36, 39):
        turned(m, [(x, 2.5), (x + 0.3, 2.85), (x + 1.3, 2.8), (x + 1.6, 2.45)], 0, 3.6, STEEL, 12)
    turned(m, [(44, 1.2), (51, 1.0), (51.2, 1.3), (53, 1.2)], 0, 3.6, METAL, 10)
    loft(m, [circle(53.05, 0, 3.6, 0.9, 10), circle(53.1, 0, 3.6, 0.4, 10)], GLOW)
    bar(m, 5, 11, 0, -3.0, 3.0, 5.0, METAL, 0.2)
    bar(m, 6, 10, 1.55, -3.2, 0.2, 2.6, GLOW, 0.2, end=0.05)
    reddot(m, 3, 7.9)
    plate(m, [(-12, 5.0), (-12, 1.0), (-19, -0.6), (-30, -5.5), (-32, 4.4), (-20, 5.4)], 0, 3.4, BLACK, 0.7)
    righthand(m)
    lefthand(m, 23, 2.4, 3.0)
    return m, dict(hip=(23, -9.0, -13.4), aim=(17, 0, -10.6), muzzle=(53, 0, 3.6), kick=0.5)


def shotgun():
    m = Mesh()
    plate(m, [(-8, 4.6), (-8, 0.6), (12, -0.4), (14, 0.8), (14, 5.0)], 0, 3.4, METAL, 0.6)
    plate(m, [(-7.5, 4.4), (-7.5, 0.6), (-11, -1.6), (-16, -3.4), (-34, -9.4), (-35, 1.6), (-16, 2.4)], 0, 3.4, WOOD, 0.9)
    guard(m, 0.4, 7.4, 0.2, 2.8)
    for s in (-1, 1):
        turned(m, [(13.5, 1.35), (50, 1.2), (50.3, 1.1)], s * 1.22, 4.2, METAL, 12, 0.9)
    bar(m, 14, 49, 0, 5.4, 0.9, 0.5, BLACK, 0.2)
    bar(m, 16, 34, 0, 2.2, 5.0, 3.6, WOOD, 0.36, 4.2, 3.0)
    bar(m, 48, 49, 0, 6.0, 0.6, 0.9, BRASS, 0.3)
    bar(m, -3, 6, -1.75, 3.4, 0.2, 1.2, STEEL, 0.2, end=0.05)
    hand(m, (-9.4, 0, -1.4), (0.9, 0, 0.75), 2.0, (-0.6, -0.6, 0.55), RIGHT_ELBOW, index=(3.2, -1.2, -1.0))
    lefthand(m, 25, 2.6, 2.7)
    return m, dict(hip=(20, -8.6, -11.4), aim=(19, 0, -8.3), muzzle=(50.5, 0, 4.2), kick=2.6)


def pistol():
    m = Mesh()
    plate(m, [(-2.6, 1.4), (13.5, 1.4), (13.5, -0.4), (7.6, -0.8), (2.2, -0.8), (0.4, -9.2), (-4.2, -9.6), (-2.4, -1.2)], 0, 2.7, BLACK, 0.45)
    bar(m, -3.4, 14.6, 0, 2.7, 2.7, 2.9, METAL, 0.2)
    for x in (-2.8, -2.1, -1.4, -0.7):
        for s in (-1, 1):
            bar(m, x, x + 0.3, s * 1.36, 2.9, 0.12, 1.9, DARK, 0.1, end=0.02)
    bar(m, 4.4, 7.8, -0.95, 3.6, 0.9, 1.0, STEEL, 0.2, end=0.1)
    turned(m, [(14, 0.75), (15.0, 0.75)], 0, 2.9, STEEL, 10, 0.5)
    guard(m, 1.8, 7.8, -0.6, 2.7)
    bar(m, 13.2, 14.0, 0, 4.4, 0.5, 0.8, STEEL, 0.2, end=0.1)
    for s in (-1, 1):
        bar(m, -3.0, -2.2, s * 0.75, 4.4, 0.7, 0.9, BLACK, 0.2, end=0.1)
    hand(m, (-1.6, 0, -4.0), (0.2, 0, 1), 1.75, (-1.0, -0.5, 0), (-36, -17, -20), index=(5.0, -1.1, -1.6), spread=1.85)
    hand(m, (-1.4, 0.2, -4.8), (0.2, 0, 1), 2.9, (-0.35, 1.0, 0), (-30, 22, -20), thumb=True, spread=1.8)
    return m, dict(hip=(33, -7.0, -9.6), aim=(33, 0, -5.0), muzzle=(15, 0, 2.9), kick=1.8)


def bottle():
    m = Mesh()

    def up(profile, mat, n=12):
        rings = [[(r * math.cos(2 * math.pi * i / n), r * math.sin(2 * math.pi * i / n), z) for i in range(n)] for z, r in profile]
        loft(m, rings, mat)
    up([(-6.6, 2.7), (-6, 3.1), (4.6, 3.1), (7.4, 2.4), (9.6, 1.25), (13.4, 1.1), (13.6, 1.45), (14.4, 1.4)], BOTTLE, 14)
    up([(-3.6, 3.16), (3.6, 3.16)], CLOTH, 14)
    sweep(m, [(0, 0, 13.4), (0.2, 0.2, 16.0), (1.4, 0.8, 17.8), (2.6, 1.6, 16.6), (3.0, 2.0, 14.0)], [0.9, 1.2, 1.1, 0.9, 0.5], CLOTH, 7)
    sweep(m, [(0.4, 0.4, 17.4), (0.6, 0.4, 19.4), (0.2, 0.2, 22.0)], [1.0, 1.25, 0.1], ((255, 170, 60), 0, 3), 7)
    hand(m, (0, 0, -1.0), (0.1, 0.1, 1), 3.1, (-0.75, -0.75, 0), (-36, -14, -22), thumb=True)
    return m, dict(hip=(46, -15.0, -17.0), aim=(46, -13.0, -15.0), muzzle=(0, 0, 20), kick=1.2)


GUNS = [("CARBINE", carbine), ("AK", ak), ("MACHINEGUN", machinegun), ("MINIGUN", minigun), ("SNIPER", sniper), ("LAUNCHER", launcher),
        ("SPRAYER", sprayer), ("LASER", laser), ("SHOTGUN", shotgun), ("PISTOL", pistol), ("BOTTLE", bottle)]


# ------------------------------------------------------------------------------------------------------ from shapes to a table

def split_long(tris, mats, parts, longest):
    out = [], [], []
    stack = [(np.array(t, float), a, p) for t, a, p in zip(tris, mats, parts)]
    while stack:
        t, a, p = stack.pop()
        d = [np.linalg.norm(t[(i + 1) % 3] - t[i]) for i in range(3)]
        i = int(np.argmax(d))
        if d[i] > longest:
            mid = (t[i] + t[(i + 1) % 3]) / 2
            o = t[(i + 2) % 3]
            stack.append((np.array([t[i], mid, o]), a, p))
            stack.append((np.array([mid, t[(i + 1) % 3], o]), a, p))
        else:
            out[0].append(t), out[1].append(a), out[2].append(p)
    return np.array(out[0]), out[1], out[2]


def finish(m, longest=13.0, soft=42.0):
    """Vertices with smoothed normals and baked shade."""
    tris, mats, parts = split_long(m.tris, m.mats, m.parts, longest)
    n = np.cross(tris[:, 1] - tris[:, 0], tris[:, 2] - tris[:, 0])
    area = np.linalg.norm(n, axis=1)
    keep = area > 1e-6
    tris, n, area = tris[keep], n[keep], area[keep]
    mats = [a for a, k in zip(mats, keep) if k]
    parts = [a for a, k in zip(parts, keep) if k]
    fn = n / area[:, None]
    near = {}
    for t in range(len(tris)):
        for k in range(3):
            near.setdefault(tuple(np.round(tris[t, k], 2)) + (parts[t],), []).append((t, k))
    limit = math.cos(math.radians(soft))
    verts, index, table = [], np.zeros((len(tris), 3), int), {}
    for t in range(len(tris)):
        for k in range(3):
            key = tuple(np.round(tris[t, k], 2)) + (parts[t],)
            s = np.zeros(3)
            for u, _ in near[key]:
                if mats[u] is mats[t] or mats[u] == mats[t]:
                    if np.dot(fn[u], fn[t]) > limit:
                        s += fn[u] * area[u]
            s /= np.linalg.norm(s) or 1
            vk = key + tuple(np.round(s, 1)) + (mats[t][0], mats[t][1], mats[t][2])
            if vk not in table:
                table[vk] = len(verts)
                verts.append((tris[t, k], s, mats[t], parts[t]))
            index[t, k] = table[vk]
    pos = np.array([v[0] for v in verts])
    nor = np.array([v[1] for v in verts])
    shade = baked(pos, nor, tris)
    return pos, nor, [v[2] for v in verts], np.array([v[3] for v in verts]), index, shade


def seen(m, data, info):
    """Leaves out the faces that look away from the eye or lie behind it, wherever the gun is held (it also rolls on a reload)."""
    pos, nor, mats, parts, index, shade = data
    keep = np.zeros(len(index), bool)
    for hold in (info["hip"], info["aim"]):
        for roll, pitch in ((0, 0), (0.6, 0), (-0.3, 0), (0, 0.35), (0, -0.35)):
            c, s, e, f = math.cos(roll), math.sin(roll), math.cos(pitch), math.sin(pitch)
            turn = np.array([[e, 0, -f], [0, 1, 0], [f, 0, e]]) @ np.array([[1, 0, 0], [0, c, -s], [0, s, c]])
            p = pos @ turn.T + np.array(hold)
            t = p[index]
            fn = np.cross(t[:, 1] - t[:, 0], t[:, 2] - t[:, 0])
            fn /= np.maximum(np.linalg.norm(fn, axis=1), 1e-9)[:, None]
            mid = t.mean(axis=1)
            facing = np.einsum('ij,ij->i', fn, mid) / np.maximum(np.linalg.norm(mid, axis=1), 1e-9)
            keep |= (facing < 0.12) & (t[:, :, 0].max(axis=1) > -1.0)
    keep |= parts[index[:, 0]] != 0
    index = index[keep]
    used = np.unique(index)
    back = np.zeros(len(pos), int)
    back[used] = np.arange(len(used))
    return pos[used], nor[used], [mats[i] for i in used], parts[used], back[index], shade[used]


def baked(pos, nor, tris, rays=28, reach=9.0):
    rng = np.random.default_rng(7)
    d = rng.normal(size=(rays, 3))
    d /= np.linalg.norm(d, axis=1)[:, None]
    v0, e1, e2 = tris[:, 0], tris[:, 1] - tris[:, 0], tris[:, 2] - tris[:, 0]
    open_ = np.zeros(len(pos))
    total = np.zeros(len(pos))
    for r in d:
        cosine = nor @ r
        use = np.where(cosine > 0.05)[0]
        h = np.cross(r, e2)
        a = np.einsum('ij,ij->i', e1, h)
        ok = np.abs(a) > 1e-9
        f = np.where(ok, 1 / np.where(ok, a, 1), 0)
        for part in np.array_split(use, max(1, len(use) // 600)):
            o = pos[part] + nor[part] * 0.05
            s = o[:, None, :] - v0[None]
            u = f * np.einsum('ijk,jk->ij', s, h)
            q = np.cross(s, e1[None])
            v = f * np.einsum('ijk,k->ij', q, r)
            t = f * np.einsum('ijk,jk->ij', q, e2)
            hit = ok & (u >= 0) & (v >= 0) & (u + v <= 1) & (t > 0.02) & (t < reach)
            near = np.where(hit, t, reach).min(axis=1) / reach
            open_[part] += cosine[part] * near
            total[part] += cosine[part]
    return np.clip(open_ / np.maximum(total, 1e-6), 0, 1) ** 0.85


def build(name):
    m, info = dict(GUNS)[name]()
    return name, seen(m, finish(m), info), info


def built():
    from concurrent.futures import ProcessPoolExecutor
    with ProcessPoolExecutor(4) as pool:
        yield from pool.map(build, [n for n, _ in GUNS])


SCALE = 256.0


def header(path):
    out = ["// GXGunModels.h", "// GeneralsX @feature The guns in a soldier's hands. Written by scripts/gxguns/make_guns.py: change that, not this.",
           "// Own work, built from simple shapes; no model of the game or of anyone else is in it.", "",
           "#pragma once", "", "#include <cstdint>", "", "namespace GXGunModels", "{", "",
           "/// A corner: place in 1/256 cm (x ahead, y left, z up), way it faces in 1/127, colour with the baked shade in it, shine 0..63 and",
           "/// group << 6 (0 as it is, 1 sleeve, 2 glove, 3 glows).",
           "struct Corner { int16_t x, y, z; int8_t nx, ny, nz; uint8_t r, g, b, shine; };", "",
           "struct Gun", "{", "\tconst Corner *corners;", "\tint cornerCount;", "\tint spinFrom;\t\t\t\t\t///< corners from here on turn round the axis (the minigun's barrels), or are the loaded rocket",
           "\tconst uint16_t *index;", "\tint indexCount;", "\tint indexSpinFrom;", "\tfloat hip[3], aim[3];\t\t///< where the hand holds it, from the eye: ahead, left, up",
           "\tfloat muzzle[3];", "\tfloat kick;", "\tfloat spinY, spinZ;", "};", ""]
    rows = []
    for name, (pos, nor, mats, parts, index, shade), info in built():
        order = np.argsort(parts, kind='stable')
        back = np.empty_like(order)
        back[order] = np.arange(len(order))
        spin = int(np.sum(parts == 0))
        cells = []
        for i in order:
            (r, g, b), shine, group = mats[i]
            s = 1.0 if group == 3 else 0.30 + 0.70 * shade[i]
            p = [int(round(c * SCALE)) for c in pos[i]]
            assert max(map(abs, p)) < 32768, name
            cells.append("{%d,%d,%d,%d,%d,%d,%d,%d,%d,%d}" % (*p, *[int(round(c * 127)) for c in nor[i]],
                                                            *[min(255, int(c * s)) for c in (r, g, b)], shine | group << 6))
        out.append("static const Corner CORNERS_%s[] = {" % name)
        for k in range(0, len(cells), 6):
            out.append(",".join(cells[k:k + 6]) + ",")
        out += ["};", "static const uint16_t INDEX_%s[] = {" % name]
        index = index[np.argsort(parts[index[:, 0]], kind='stable')]
        flat = back[index].reshape(-1)
        cut = 3 * int(np.sum(parts[index[:, 0]] == 0))
        assert len(cells) < 65536
        for k in range(0, len(flat), 40):
            out.append(",".join(str(v) for v in flat[k:k + 40]) + ",")
        out.append("};")
        f = lambda t: "{ " + ", ".join("%.2ff" % c for c in t) + " }"
        sy, sz = info.get("spin", (0, 0))
        rows.append("\t{ CORNERS_%s, %d, %d, INDEX_%s, %d, %d, %s, %s, %s, %.2ff, %.2ff, %.2ff }," % (
            name, len(cells), spin, name, len(flat), cut, f(info["hip"]), f(info["aim"]), f(info["muzzle"]), info["kick"], sy, sz))
        print(f"{name}: {len(cells)} corners, {len(flat) // 3} triangles")
    out += ["", "/// In the order of GXGunRule::Kind, without NONE.", "static const Gun GUNS[] = {"] + rows + ["};", "", "}  // namespace GXGunModels", ""]
    with open(path, "w", encoding="ascii", newline="\n") as fh:
        fh.write("\n".join(out))
    print(os.path.getsize(path), "bytes")


# ------------------------------------------------------------------------------------------------------------------- pictures

def picture(data, info, aim=0.0, size=(960, 600), back=None, sleeve=(120, 118, 92), glove=(74, 66, 54), over=1, fov=62.0):
    from PIL import Image
    pos, nor, mats, parts, index, shade = data
    w, h = size[0] * over, size[1] * over
    img = np.zeros((h, w, 3)) + (120, 130, 140)
    if back is not None:
        img = np.asarray(back.resize((w, h)), float).copy()
    depth = np.full((h, w), 1e9)
    offset = np.array(info["hip"]) * (1 - aim) + np.array(info["aim"]) * aim
    yaw = math.radians(2.6) * (1 - aim)          # a little to the middle
    c, s = math.cos(yaw), math.sin(yaw)
    turn = np.array([[c, -s, 0], [s, c, 0], [0, 0, 1]])
    p = pos @ turn.T + offset
    n = nor @ turn.T
    sun = np.array([-0.35, 0.45, 0.82])
    sun /= np.linalg.norm(sun)
    base = np.array([a[0] for a in mats], float)
    group = np.array([a[2] for a in mats])
    shine = np.array([a[1] for a in mats]) / 63.0
    base[group == 1] = base[group == 1] / 200 * sleeve
    base[group == 2] = base[group == 2] / 200 * glove
    base *= np.where(group == 3, 1.0, 0.30 + 0.70 * shade)[:, None]
    view = -p / np.linalg.norm(p, axis=1)[:, None]
    half = view + sun
    half /= np.linalg.norm(half, axis=1)[:, None]
    light = 0.46 + 0.16 * n[:, 2] + 0.62 * np.maximum(0, n @ sun)
    spec = shine * np.maximum(0, np.einsum('ij,ij->i', n, half)) ** 24 * 150 * shade
    rim = shine * (1 - np.abs(np.einsum('ij,ij->i', n, view))) ** 3 * 46 * shade
    col = np.where((group == 3)[:, None], base, base * light[:, None] + spec[:, None] + rim[:, None])
    k = (w / 2) / math.tan(math.radians(fov) / 2)
    near = 1.0
    for t in index:
        q, cc = p[t], col[t]
        if (q[:, 0] < near).all():
            continue
        poly = clip(q, cc, near)
        for a in range(1, len(poly) - 1):
            draw([poly[0], poly[a], poly[a + 1]], k, w, h, img, depth)
    out = Image.fromarray(np.clip(img, 0, 255).astype(np.uint8))
    return out.resize(size, Image.LANCZOS)


def clip(q, c, near):
    out = []
    for i in range(3):
        j = (i + 1) % 3
        a, b = q[i], q[j]
        if a[0] >= near:
            out.append((a, c[i]))
        if (a[0] >= near) != (b[0] >= near):
            f = (near - a[0]) / (b[0] - a[0])
            out.append((a + (b - a) * f, c[i] + (c[j] - c[i]) * f))
    return out


def draw(tri, k, w, h, img, depth):
    xs = [w / 2 - v[0][1] / v[0][0] * k for v in tri]
    ys = [h / 2 - v[0][2] / v[0][0] * k for v in tri]
    x0, x1 = max(0, int(min(xs))), min(w - 1, int(max(xs)) + 1)
    y0, y1 = max(0, int(min(ys))), min(h - 1, int(max(ys)) + 1)
    if x0 > x1 or y0 > y1:
        return
    d = (ys[1] - ys[2]) * (xs[0] - xs[2]) + (xs[2] - xs[1]) * (ys[0] - ys[2])
    if abs(d) < 1e-9:
        return
    gx, gy = np.meshgrid(np.arange(x0, x1 + 1) + 0.5, np.arange(y0, y1 + 1) + 0.5)
    a = ((ys[1] - ys[2]) * (gx - xs[2]) + (xs[2] - xs[1]) * (gy - ys[2])) / d
    b = ((ys[2] - ys[0]) * (gx - xs[2]) + (xs[0] - xs[2]) * (gy - ys[2])) / d
    c = 1 - a - b
    inside = (a >= 0) & (b >= 0) & (c >= 0)
    if not inside.any():
        return
    iz = a / tri[0][0][0] + b / tri[1][0][0] + c / tri[2][0][0]
    z = 1 / np.where(inside, iz, 1)
    dd = depth[y0:y1 + 1, x0:x1 + 1]
    ok = inside & (z < dd)
    dd[ok] = z[ok]
    col = (a[..., None] * tri[0][1] / tri[0][0][0] + b[..., None] * tri[1][1] / tri[1][0][0] + c[..., None] * tri[2][1] / tri[2][0][0]) * z[..., None]
    img[y0:y1 + 1, x0:x1 + 1][ok] = col[ok]


def one(job):
    name, folder, backfile, size = job
    from PIL import Image
    back = Image.open(backfile).convert("RGB") if backfile else None
    m, info = dict(GUNS)[name]()
    data = seen(m, finish(m), info)
    for tag, aim in (("hip", 0.0), ("aim", 1.0)):
        picture(data, info, aim, size, back).save(os.path.join(folder, f"{name}-{tag}.png"))
    return f"{name}: {len(data[0])} corners, {len(data[4])} triangles"


def preview(folder, back, only):
    from concurrent.futures import ProcessPoolExecutor
    from PIL import Image, ImageDraw
    os.makedirs(folder, exist_ok=True)
    size = (640, 400)
    names = [n for n, _ in GUNS if not only or n in only]
    with ProcessPoolExecutor(4) as pool:
        for line in pool.map(one, [(n, folder, back, size) for n in names]):
            print(line)
    for tag in ("hip", "aim"):
        cols = 3 if len(names) > 4 else 2
        rows = (len(names) + cols - 1) // cols
        sheet = Image.new("RGB", (cols * size[0], rows * size[1]))
        for i, n in enumerate(names):
            pic = Image.open(os.path.join(folder, f"{n}-{tag}.png"))
            ImageDraw.Draw(pic).text((10, 10), n, fill=(255, 255, 0))
            sheet.paste(pic, (i % cols * size[0], i // cols * size[1]))
        sheet.save(os.path.join(folder, f"sheet-{tag}.png"))


if __name__ == "__main__":
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--header")
    ap.add_argument("--preview")
    ap.add_argument("--back")
    ap.add_argument("--only", nargs="*")
    args = ap.parse_args()
    if args.header:
        header(args.header)
    if args.preview:
        preview(args.preview, args.back, args.only)
