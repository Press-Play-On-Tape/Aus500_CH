#!/usr/bin/env python3
"""Makes art/Titles/Title_Fan.png: smoothed edges for the title's hand of
cards, fanned open.

On the title the cards rise and fan open, turned by the CHGame library
(rotRaw). Once open they stand still, and the game draws them as before and
then this picture over them: only the pixels along the cards' edges, where
the smoothed hand differs from what the library drew. The smoothed hand is
drawn here 4 x 4 times over and averaged into each pixel, in the title's
colours (TITLE_PAL in scripts/palette.py, which has in-between shades for
this). Smoothed are the cards' edges and wherever black meets another
colour (their borders, ranks and black suits); the red pips are left as they
are, which would cost more flash than there is.

    python3 scripts/make_title_fan.py && python3 scripts/make_art.py

Run it again after changing the cards (art/Cards/Cards_Bottom_18x24.png) or
the hand's places (Title:: in src/game/Title.hpp, read from there). It is
128 x 128, drawn at (0, 0); the clear around the edges costs nothing.
"""
import math
import re
import sys
from pathlib import Path

from PIL import Image

sys.path.insert(0, str(Path(__file__).resolve().parent))
from palette import PAL, TITLE_PAL, CLEAR  # noqa: E402

ROOT = Path(__file__).resolve().parent.parent
CARDS = ROOT / "art" / "Cards" / "Cards_Bottom_18x24.png"
OUT = ROOT / "art" / "Titles" / "Title_Fan.png"
SS = 4                                      # samples across a pixel, and down
FELT, FELT_DARK, BLACK = 5, 4, 0
SMOOTH_BLACK = True                         # wherever black meets another colour in the cards
# The colours a smoothed pixel may be: the cards', the felt's and the shades
# between them (not the gold, cream or orange of the title's lettering).
BLENDS = [0, 1, 2, 3, 4, 5, 6, 7, 8, 10, 11, 14]
SMOOTH_EDGES = True                         # where a card meets another, its shadow or the felt
SHADOW = 2                                  # the shadows: the hand moved down and right

# The CHGame library's sine (chgame/Ease.cpp), for its turns exactly.
SIN = [0, 6, 13, 19, 25, 31, 38, 44, 50, 56, 62, 68, 74, 80, 86, 92, 98, 104, 109, 115, 121, 126,
       132, 137, 142, 147, 152, 157, 162, 167, 172, 177, 181, 185, 190, 194, 198, 202, 206, 209,
       213, 216, 220, 223, 226, 229, 231, 234, 237, 239, 241, 243, 245, 247, 248, 250, 251, 252,
       253, 254, 255, 255, 255, 255, 255]


def isin(a):
    a &= 255
    q, i = a >> 6, a & 63
    return [SIN[i], SIN[64 - i], -SIN[i], -SIN[64 - i]][q]


def cdiv(a, b):
    """C's integer division (towards 0)."""
    q = abs(a) // abs(b)
    return q if (a >= 0) == (b > 0) else -q


def constants():
    """The hand's places, from src/game/Title.hpp."""
    src = (ROOT / "src" / "game" / "Title.hpp").read_text()
    c = {k: int(v) for k, v in re.findall(r"constexpr \w+ (Fan_\w+) = (-?\d+);", src)}
    c["Fan"] = [int(v) for v in re.search(r"Fan\[Fan_Cards\] = \{([^}]*)\}", src).group(1).split(",")]
    return c


# The title draws the cards through Title::Cards: the colours its palette
# turns into felt blends drawn as these instead (the Joker's blue as black).
CARD_MAP = {8: 7, 10: 0, 11: 0, 14: 0}


def card_frames(frames):
    im = Image.open(CARDS).convert("RGBA")
    cols = im.width // 18
    out = {}
    for f in frames:
        x0, y0 = (f % cols) * 18, (f // cols) * 24
        def colour(p):
            if p[3] < 128:
                return CLEAR
            c = min(range(16), key=lambda i: sum((a - b) ** 2 for a, b in zip(p[:3], PAL[i])))
            return CARD_MAP.get(c, c)
        out[f] = [[colour(im.getpixel((x0 + x, y0 + y))) for x in range(18)] for y in range(24)]
    return out


def main():
    c = constants()
    cards = card_frames(c["Fan"])
    n, scale = c["Fan_Cards"], c["Fan_Scale"]
    ax, ay = 18 // 2, 24 - 1 + c["Fan_Reach"]
    turns = [((i - n // 2) * c["Fan_Step"]) & 255 for i in range(n)]
    arts = [cards[f] for f in c["Fan"]]

    def library(x, y, px, py):
        """What rotRaw draws at pixel (x, y): (card, colour) of the top card, or None."""
        dx, dy = x - px, y - py
        for k in reversed(range(n)):
            ic, is_ = cdiv(isin(turns[k] + 64) * 256, scale), cdiv(isin(turns[k]) * 256, scale)
            u = (((ic * dx + is_ * dy) << 8) + (ax << 16) + 0x8000) >> 16
            v = (((ic * dy - is_ * dx) << 8) + (ay << 16) + 0x8000) >> 16
            if 0 <= u < 18 and 0 <= v < 24 and arts[k][v][u] != CLEAR:
                return k, arts[k][v][u]
        return None

    def ideal(x, y, px, py):
        """The same, at any point, turned exactly."""
        dx, dy = x - px, y - py
        for k in reversed(range(n)):
            a = turns[k] * 2 * math.pi / 256 if turns[k] < 128 else (turns[k] - 256) * 2 * math.pi / 256
            cs, sn = math.cos(a), math.sin(a)
            u = math.floor((cs * dx + sn * dy) * 256 / scale + ax + 0.5)
            v = math.floor((cs * dy - sn * dx) * 256 / scale + ay + 0.5)
            if 0 <= u < 18 and 0 <= v < 24 and arts[k][v][u] != CLEAR:
                return k, arts[k][v][u]
        return None

    def layered(find, x, y):
        """(what, colour): a card's number, the shadow ('s') or the felt ('f')."""
        got = find(x, y, c["Fan_X"], c["Fan_Y"])
        if got:
            return got
        if find(x, y, c["Fan_X"] + SHADOW, c["Fan_Y"] + SHADOW):
            return "s", FELT_DARK
        return "f", FELT

    out = Image.new("RGBA", (128, 128), (255, 0, 255, 255))
    count = 0
    for y in range(128):
        for x in range(128):
            drawn = layered(library, x, y)
            samples = [layered(ideal, x - 0.5 + (i + 0.5) / SS, y - 0.5 + (j + 0.5) / SS)
                       for j in range(SS) for i in range(SS)]
            whats = {s[0] for s in samples} | {drawn[0]}
            colours = {s[1] for s in samples} | {drawn[1]}
            # The cards' edges (where a card meets another, its shadow or the
            # felt), and wherever black meets another colour: the cards'
            # borders, ranks and black suits.
            edge = len(whats) > 1 and not whats <= {"s", "f"}
            black = BLACK in colours and len(colours) > 1 and whats - {"s", "f"}
            if not (SMOOTH_EDGES and edge or SMOOTH_BLACK and black):
                continue
            avg = [sum(TITLE_PAL[s[1]][ch] for s in samples) / len(samples) for ch in range(3)]
            best = min(BLENDS, key=lambda k: sum((p - q) ** 2 for p, q in zip(avg, TITLE_PAL[k])))
            if best != drawn[1]:
                out.putpixel((x, y), TITLE_PAL[best] + (255,))
                count += 1
    out.save(OUT)
    print(f"{OUT.relative_to(ROOT)}: {count} pixels smoothed, the hand at ({c['Fan_X']}, {c['Fan_Y']})")


if __name__ == "__main__":
    main()
