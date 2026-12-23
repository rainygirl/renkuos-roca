# -*- coding: utf-8 -*-
"""Writes the R Oca icon into src/app.rdef, and a preview PNG.

Several BeOS-style computers on the isometric axis the other R apps use,
cabled together: a small network of machines, one per project. Every
shape has a dark rim, drawn as a slightly larger dark copy behind it, the
way BeOS icons outline theirs.

The HVIF writer is R WriteRoom's (from rworldradio's tools/make_icon.py).

Run from the project root:  python3 tools/make_icon.py [preview.png]
It rewrites the `resource vector_icon` block in src/app.rdef in place.
"""

import io
import os
import re
import subprocess
import sys


# #pragma mark - HVIF

def _coord(v):
    b = int(round(v)) + 32
    if not 0 <= b <= 127:
        raise ValueError("coordinate %r outside the one-byte range" % v)
    return bytes([b])


def build_hvif(styles, paths, shapes):
    """styles: list of (r,g,b,a). paths: list of [(x,y), ...] polygons.
    shapes: list of (style_index, [path indices]) drawn in order."""
    out = bytearray(b"ncif")

    out.append(len(styles))
    for r, g, b, a in styles:
        out.append(0x01)                      # solid colour, RGBA
        out += bytes([r, g, b, a])

    out.append(len(paths))
    for points in paths:
        out.append(0x02 | 0x08)               # closed, no curves
        out.append(len(points))
        for x, y in points:
            out += _coord(x) + _coord(y)

    out.append(len(shapes))
    for style, path_indices in shapes:
        out.append(0x0A)                      # path source
        out.append(style)
        out.append(len(path_indices))
        for i in path_indices:
            out.append(i)
        out.append(0x00)                      # no transform, no flags

    return bytes(out)


def rdef(data):
    """The `vector_icon` alias rc accepts for resource(101, "BEOS:ICON")."""
    lines = ["resource vector_icon {"]
    hexstr = "".join("%02X" % b for b in data)
    for i in range(0, len(hexstr), 64):
        lines.append('\t$"%s"' % hexstr[i:i + 64])
    lines.append("};")
    return "\n".join(lines) + "\n"


# #pragma mark - isometric boxes

# Screen units per step along each axis: U runs to the lower right, V to the
# lower left, Z straight up.
U = (1.0, 0.5)
V = (-1.0, 0.5)


def iso(base, u, v, z):
    return (base[0] + u * U[0] + v * V[0], base[1] + u * U[1] + v * V[1] - z)


def shade(color, factor):
    r, g, b, a = color
    return (max(0, min(255, int(r * factor))),
            max(0, min(255, int(g * factor))),
            max(0, min(255, int(b * factor))), a)


def lighten(color, amount):
    r, g, b, a = color
    return (int(r + (255 - r) * amount), int(g + (255 - g) * amount),
            int(b + (255 - b) * amount), a)


class Icon:
    def __init__(self):
        self.styles = []
        self.paths = []
        self.shapes = []

    def style(self, color):
        if color not in self.styles:
            self.styles.append(color)
        return self.styles.index(color)

    def poly(self, color, points):
        index = len(self.paths)
        self.paths.append([(round(x, 1), round(y, 1)) for x, y in points])
        self.shapes.append((self.style(color), [index]))


OUTLINE = (24, 24, 32, 255)


def grow(points, by):
    """The polygon pushed out from its centre by `by` units at every corner,
    for the dark rim behind a shape."""
    cx = sum(p[0] for p in points) / len(points)
    cy = sum(p[1] for p in points) / len(points)
    out = []
    for x, y in points:
        dx, dy = x - cx, y - cy
        length = (dx * dx + dy * dy) ** 0.5 or 1
        out.append((x + dx / length * by, y + dy / length * by))
    return out


def box(icon, base, w, d, h, color, rim=1.0):
    """A box whose far bottom corner is `base`, w along U, d along V and h
    high. Returns its faces' corner functions for decorating them."""
    top = [iso(base, 0, 0, h), iso(base, w, 0, h), iso(base, w, d, h),
           iso(base, 0, d, h)]
    left = [iso(base, 0, d, h), iso(base, w, d, h), iso(base, w, d, 0),
            iso(base, 0, d, 0)]
    right = [iso(base, w, 0, h), iso(base, w, d, h), iso(base, w, d, 0),
             iso(base, w, 0, 0)]
    silhouette = [iso(base, 0, 0, h), iso(base, w, 0, h), iso(base, w, 0, 0),
                  iso(base, w, d, 0), iso(base, 0, d, 0), iso(base, 0, d, h)]
    if rim:
        icon.poly(OUTLINE, grow(silhouette, rim))
    icon.poly(lighten(color, 0.25), top)
    icon.poly(shade(color, 0.82), left)
    icon.poly(shade(color, 0.60), right)


def computer(icon, base, screen):
    """A BeOS-era workstation: a flat case, a monitor on it facing the
    viewer's left, its screen lit, and a keyboard in front."""
    CASE = (214, 206, 186, 255)          # the beige of the era
    box(icon, base, 15, 13, 4, CASE)
    # The monitor sits on the case, set back a little.
    mbase = iso(base, 2.5, 1.5, 4)
    box(icon, mbase, 10, 10, 10, CASE)
    # The screen, on the monitor's left face: inset, with a glint.
    m = lambda u, z: iso(mbase, u, 10, z)
    icon.poly(OUTLINE, [m(1.0, 9.0), m(9.0, 9.0), m(9.0, 1.6), m(1.0, 1.6)])
    icon.poly(screen, [m(1.6, 8.4), m(8.4, 8.4), m(8.4, 2.2), m(1.6, 2.2)])
    icon.poly(lighten(screen, 0.55),
              [m(1.6, 8.4), m(4.4, 8.4), m(1.6, 6.0)])
    # A prompt line on the screen.
    icon.poly(lighten(screen, 0.8), [m(2.4, 6.0), m(5.6, 6.0), m(5.6, 5.3),
                                     m(2.4, 5.3)])
    # The keyboard, in front of the case on the floor.
    kbase = iso(base, 2, 14.5, 0)
    box(icon, kbase, 11, 4, 1.4, (190, 182, 162, 255), rim=0.8)


def cable(icon, a, b, width=1.1):
    """A cable on the floor from a to b: a dark rim and a blue core."""
    (x0, y0), (x1, y1) = a, b
    dx, dy = x1 - x0, y1 - y0
    length = (dx * dx + dy * dy) ** 0.5
    nx, ny = -dy / length, dx / length
    def band(w):
        return [(x0 + nx * w, y0 + ny * w), (x1 + nx * w, y1 + ny * w),
                (x1 - nx * w, y1 - ny * w), (x0 - nx * w, y0 - ny * w)]
    icon.poly(OUTLINE, band(width + 0.7))
    icon.poly((70, 130, 230, 255), band(width))


def build():
    icon = Icon()
    BLUE = (40, 90, 200, 255)
    GREEN = (40, 160, 80, 255)
    ORANGE = (230, 130, 30, 255)

    # Far bottom corners of the three machines' cases.
    back_left = (18, 19)
    back_right = (46, 23)
    front = (33, 36)

    # The back machines, then the cables from them to the front one, which
    # stands on their ends.
    computer(icon, back_left, BLUE)
    computer(icon, back_right, GREEN)
    cable(icon, iso(back_left, 8, 13, 0), iso(front, 2, 12, 0))
    cable(icon, iso(back_right, 15, 7, 0), iso(front, 15, 8, 0))
    computer(icon, front, ORANGE)

    return icon


# #pragma mark - preview

def point_in(poly, x, y):
    inside = False
    j = len(poly) - 1
    for i in range(len(poly)):
        xi, yi = poly[i]
        xj, yj = poly[j]
        if (yi > y) != (yj > y) and \
                x < (xj - xi) * (y - yi) / (yj - yi) + xi:
            inside = not inside
        j = i
    return inside


def preview(icon, png, size=256, samples=2):
    """A rough rendering, for looking at it on a machine without Haiku."""
    scale = size / 64.0
    pixels = bytearray(b"\xff\xff\xff" * size * size)
    for style, indices in icon.shapes:
        r, g, b, a = icon.styles[style]
        for index in indices:
            poly = [(x * scale, y * scale) for x, y in icon.paths[index]]
            xs = [p[0] for p in poly]
            ys = [p[1] for p in poly]
            for py in range(max(0, int(min(ys))), min(size, int(max(ys)) + 1)):
                for px in range(max(0, int(min(xs))),
                                min(size, int(max(xs)) + 1)):
                    hits = 0
                    for sy in range(samples):
                        for sx in range(samples):
                            if point_in(poly, px + (sx + 0.5) / samples,
                                        py + (sy + 0.5) / samples):
                                hits += 1
                    if hits:
                        k = hits / float(samples * samples)
                        o = (py * size + px) * 3
                        pixels[o] = int(pixels[o] * (1 - k) + r * k)
                        pixels[o + 1] = int(pixels[o + 1] * (1 - k) + g * k)
                        pixels[o + 2] = int(pixels[o + 2] * (1 - k) + b * k)
    ppm = png + ".ppm"
    with open(ppm, "wb") as f:
        f.write(b"P6 %d %d 255\n" % (size, size))
        f.write(bytes(pixels))
    subprocess.check_call(["sips", "-s", "format", "png", ppm, "--out", png],
                          stdout=subprocess.DEVNULL)
    os.remove(ppm)


BLOCK = re.compile(r"^resource vector_icon \{.*?^\};\n", re.S | re.M)


if __name__ == "__main__":
    icon = build()
    data = build_hvif(icon.styles, icon.paths, icon.shapes)

    root = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..")
    path = os.path.join(root, "src", "app.rdef")
    text = io.open(path, encoding="utf-8").read()
    if len(BLOCK.findall(text)) != 1:
        raise SystemExit("src/app.rdef: expected exactly one vector_icon block")
    io.open(path, "w", encoding="utf-8").write(
        BLOCK.sub(lambda m: rdef(data), text, count=1))
    print("src/app.rdef: %d bytes, %d paths, %d styles"
          % (len(data), len(icon.paths), len(icon.styles)))
    if len(sys.argv) > 1:
        preview(icon, sys.argv[1])
