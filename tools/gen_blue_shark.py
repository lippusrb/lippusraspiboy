#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""Sfondo e sprite di Blue Shark -> games/blue_shark/sprites.h.

Lo sfondo e' un canyon dipinto per il display a colori (nell'arcade del 1978
i sprite bianchi galleggiavano su una scena illuminata nel cabinet).
Gli sprite sono silhouette bianche, con l'occhio ritagliato di nero.
Il magenta 0xF81F e' il colore trasparente.
"""

from __future__ import annotations

import math
import random
from pathlib import Path

from PIL import Image, ImageDraw

ROOT = Path(__file__).resolve().parents[1]
GAME = ROOT / "games" / "blue_shark"
HDR = GAME / "sprites.h"
PREVIEW = Path("/tmp/blue_shark_preview")

W = 320
H = 240
KEY = (255, 0, 255)
WHITE = (244, 248, 255)
BLACK = (8, 10, 16)

# '#' bianco, '@' nero (occhio o maschera), '.' trasparente.
# Ogni riga della stessa sagoma ha la stessa lunghezza.
# I due fotogrammi hanno la stessa misura, cosi' la coda o le pinne
# si muovono senza far saltare lo sprite.

# Pesce spada, rostro a sinistra.
SWORD_A = """
.......................................................
......................................................#
..................................#..................#.
.................................###...............##..
................................#####............###...
..............................########..........####...
.............................##########.......#####....
........................#################...######.....
....#################.##@########################......
############################################....#......
......................###########################......
........................#################...######.....
...............................#####..........#####....
...............................####.............####...
................................##................###..
................................#...................##.
......................................................#
.......................................................
"""

SWORD_B = """
......................................................#
.....................................................#.
..................................#................##..
.................................###..............###..
................................#####...........####...
..............................########.........####....
.............................##########......######....
........................#################...######.....
....#################.##@########################......
############################################....#......
......................###########################......
........................#################...#####......
...............................#####..........####.....
...............................####.............###....
................................##...............###...
................................#..................##..
................................#....................#.
......................................................#
"""

# Squalo orizzontale, muso a destra.
SHARK_A = """
..........................................
#........................#................
........................##................
...#...................####...............
....##................######..............
......##.............########.............
.......###..........#########.............
........####......###############.........
..........####..###################.......
...........########################@@#....
............##############################
.............#.#######################....
..............#####################.......
.............###..###############.........
...........###........######..............
..........##...........####...............
.........#.............##.................
.......#...............#..................
..........................................
"""

SHARK_B = """
#.........................................
.........................#................
...#....................##................
....##.................####...............
.....##...............######..............
......###............########.............
........###.........#########.............
.........###......###############.........
..........####..###################.......
...........########################@@#....
............##############################
.............#.#######################....
..............#####################.......
.............###..###############.........
............##........######..............
...........##.........#####...............
..........#............###................
.......................##.................
.......#...............#..................
"""

# Squalo in diagonale, muso in alto a destra: la risalita sul bordo.
DIAG_A = """
........................##..
......................####..
....................######..
..................######@#..
................##########..
..............############..
............####..########..
..........######..######....
........####....########....
......####....######........
....####....####............
..####....##................
####....##..................
..##..##....................
....##......................
..##........................
##..........................
"""

DIAG_B = """
........................##..
......................####..
....................######..
..................######@#..
................##########..
..............############..
............####..########..
..........######..######....
........####....########....
......####....######........
....####....##..............
..####....##................
####........................
....##..##..................
......##....................
........##..................
..........##................
"""

OCTO_A = """
......######....
....##########..
...############.
...###@@##@@###.
...############.
....##########..
.....########...
....##..##..##..
...#..##..##..#.
..#..##..##..#..
.#..##..##..##..
#..##..##..##...
"""

OCTO_B = """
......######....
....##########..
...############.
...###@@##@@###.
...############.
....##########..
.....########...
...##..##..##...
..#..##..##..#..
.#..##..##..##..
#..##..##..##...
.##..##..##..#..
"""

# Sub verso destra. Le pinne scalciano. Colpirlo toglie punti.
DIVER_A = """
...............................#.#....
.............................#...#....
..............##............######....
..............##..........########....
..............##........##########....
..............##......############....
............######..##############@@..
..........############################
........########..################....
......######......##########..........
....####..........######..............
..##..............##..................
##....................................
..##..............##..................
....####..........######..............
......######......##########..........
......................................
"""

DIVER_B = """
..............................#.#.....
...............................#.#....
..............##............######....
..............##..........########....
..............##........##########....
..............##......############....
............######..##############@@..
..........############################
........########..################....
......######......##########..........
....####..........######..............
..##..............##..................
......................................
....##............##..................
......####........######..............
........######....##########..........
..........####....####................
"""

def rgb565(r: int, g: int, b: int) -> int:
    return ((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3)


def parse(art: str) -> tuple[int, int, list[tuple[int, int, int]]]:
    rows = [ln for ln in art.strip("\n").split("\n")]
    w = len(rows[0])
    if any(len(r) != w for r in rows):
        raise SystemExit("righe di lunghezza diversa:\n" + "\n".join(f"{len(r)} {r}" for r in rows))
    pix: list[tuple[int, int, int]] = []
    for row in rows:
        for ch in row:
            if ch == "#":
                pix.append(WHITE)
            elif ch == "@":
                pix.append(BLACK)
            elif ch == ".":
                pix.append(KEY)
            else:
                raise SystemExit(f"carattere {ch!r}")
    return w, len(rows), pix


def mirror(w: int, h: int, pix: list[tuple[int, int, int]]) -> list[tuple[int, int, int]]:
    out: list[tuple[int, int, int]] = []
    for y in range(h):
        row = pix[y * w : (y + 1) * w]
        out.extend(reversed(row))
    return out


def clamp(v: int) -> int:
    return 0 if v < 0 else 255 if v > 255 else v


def paint_bg() -> Image.Image:
    rng = random.Random(1978)
    im = Image.new("RGB", (W, H))
    px = im.load()
    for y in range(H):
        t = y / (H - 1)
        for x in range(W):
            dx = (x - 156) / 156.0
            if dx > 1:
                dx = 1
            if dx < -1:
                dx = -1
            light = 1.0 - abs(dx) * 0.78
            light *= 1.0 - t * 0.42
            r = int(10 + 34 * light)
            g = int(36 + 128 * light)
            b = int(34 + 62 * light)
            n = rng.randint(-14, 10)
            px[x, y] = (clamp(r + n), clamp(g + n), clamp(b + n // 2))

    def left_w(y: int) -> int:
        s = 42 + 16 * math.sin(y * 0.045) + 9 * math.sin(y * 0.12 + 0.6)
        if 88 < y < 150:
            s += 26 * math.sin((y - 88) / 62 * math.pi)
        if y > 186:
            s = max(s, 28 + (y - 186) * 1.15)
        return int(s)

    def right_w(y: int) -> int:
        s = 48 + 14 * math.sin(y * 0.041 + 1.2) + 11 * math.sin(y * 0.1)
        if 78 < y < 148:
            s += 30 * math.sin((y - 78) / 70 * math.pi)
        if y > 178:
            s = max(s, 24 + (y - 178) * 1.25)
        return int(s)

    rock = (7, 24, 14)
    rim = (52, 118, 54)
    for y in range(H):
        lw = left_w(y)
        rw = right_w(y)
        floor = y > 196 + int(8 * math.sin(y * 0.0 + (0)))
        # Il fondo e' una curva morbida, non una riga dritta.
        floor_y = 198 + int(7 * math.sin(0))
        for x in range(W):
            floor_y = 196 + int(9 * math.sin(x * 0.07))
            on_left = x < lw
            on_right = x >= W - rw
            shelf = 104 <= y <= 132 and (x < 96 or x > 224)
            on_floor = y > floor_y
            if not (on_left or on_right or shelf or on_floor):
                continue
            edge = (on_left and lw - 4 <= x < lw) or (on_right and W - rw <= x < W - rw + 4)
            edge = edge or (shelf and 104 <= y <= 107)
            base = rim if edge else rock
            n = rng.randint(-6, 16)
            px[x, y] = (clamp(base[0] + n // 2), clamp(base[1] + n), clamp(base[2] + n // 3))

    dr = ImageDraw.Draw(im)
    # Buchi scuri nella roccia, pochi.
    for box in (
        (18, 40, 36, 58),
        (8, 150, 28, 172),
        (276, 48, 298, 70),
        (286, 150, 308, 174),
        (40, 210, 62, 228),
    ):
        dr.ellipse(box, fill=(3, 12, 8))

    # Corallo a ciuffi, in basso ai due lati.
    coral = ((168, 42, 36), (210, 78, 32), (140, 28, 28))
    for cx, cy in ((278, 188), (298, 206), (258, 210), (28, 200), (48, 214), (16, 186)):
        for k in range(5):
            rad = 4 + (k % 3)
            ox = cx + (k - 2) * 5
            oy = cy - k * 3
            dr.ellipse((ox - rad, oy - rad, ox + rad, oy + rad // 2), fill=coral[k % 3])

    for x0, y0 in ((30, 128), (52, 136), (70, 124), (250, 130), (274, 122), (298, 134)):
        x, y = x0, y0
        while y < 228:
            dr.line((x, y, x + (2 if (y // 8) % 2 == 0 else -2), y + 9), fill=(10, 42, 20), width=2)
            y += 9
            x += 2 if (y // 8) % 2 == 0 else -2
    return im


def c_array(name: str, w: int, h: int, pix: list[tuple[int, int, int]]) -> str:
    vals = [f"0x{rgb565(*p):04X}" for p in pix]
    lines = [f"static const uint16_t {name}[{w * h}] = {{"]
    for i in range(0, len(vals), 12):
        lines.append("    " + ", ".join(vals[i : i + 12]) + ",")
    lines.append("};")
    return "\n".join(lines)


def sheet(images: list[tuple[str, Image.Image]]) -> Image.Image:
    pad = 8
    scale = 3
    w = max(im.width for _, im in images) * scale + pad * 2
    h = pad
    heights = []
    for _, im in images:
        heights.append(im.height * scale + 14)
        h += heights[-1] + pad
    out = Image.new("RGB", (max(w, 80), h), (12, 40, 48))
    dr = ImageDraw.Draw(out)
    y = pad
    for (name, im), block in zip(images, heights):
        big = im.resize((im.width * scale, im.height * scale), Image.NEAREST)
        dr.text((pad, y), name, fill=(230, 240, 230))
        out.paste(big, (pad, y + 12))
        y += block + pad
    return out


def main() -> None:
    GAME.mkdir(parents=True, exist_ok=True)
    bg = paint_bg()
    sprites: list[tuple[str, int, int, list[tuple[int, int, int]]]] = []

    def add(name: str, art: str, also_mirror: bool) -> None:
        w, h, pix = parse(art)
        sprites.append((name, w, h, pix))
        if also_mirror:
            sprites.append((name + "_l", w, h, mirror(w, h, pix)))

    add("shark_a", SHARK_A, True)
    add("shark_b", SHARK_B, True)
    add("diag_a", DIAG_A, True)
    add("diag_b", DIAG_B, True)
    add("sword_a", SWORD_A, True)
    add("sword_b", SWORD_B, True)
    add("octo_a", OCTO_A, False)
    add("octo_b", OCTO_B, False)
    add("diver_a", DIVER_A, True)
    add("diver_b", DIVER_B, True)

    parts = [
        "/* Generato da tools/gen_blue_shark.py — non editare a mano. */",
        "#pragma once",
        "#include <stdint.h>",
        "",
        f"#define SEA_W {W}",
        f"#define SEA_H {H}",
        "",
    ]
    bg_pix = [px for px in bg.get_flattened_data()]
    parts.append(c_array("k_sea", W, H, [(p[0], p[1], p[2]) for p in bg_pix]))
    parts.append("")
    for name, w, h, pix in sprites:
        macro = name.upper()
        parts.append(f"#define {macro}_W {w}")
        parts.append(f"#define {macro}_H {h}")
        parts.append(c_array(f"k_{name}", w, h, pix))
        parts.append("")
    HDR.write_text("\n".join(parts) + "\n", encoding="utf-8")

    PREVIEW.mkdir(parents=True, exist_ok=True)
    bg.save(PREVIEW / "sea.png")
    cells = []
    for name, w, h, pix in sprites:
        im = Image.new("RGB", (w, h), (20, 90, 70))
        im.putdata([(20, 90, 70) if c == KEY else c for c in pix])
        cells.append((name, im))
    sheet(cells).save(PREVIEW / "sprites.png")
    print(f"scritto {HDR} ({HDR.stat().st_size} byte)")


if __name__ == "__main__":
    main()
