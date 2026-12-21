#!/usr/bin/env python3
"""Makes the first colour PNGs in art/ from the Arduboy's four-grey ones.

    python3 scripts/convert_arduboy_art.py [--force] [name ...]

Every picture the game draws (SHEETS below) becomes art/<folder>/<Name>.png,
or art/<folder>/<Name>_<W>x<H>.png for a sheet of frames W x H (read left to
right, then down, as on the Arduboy). They are indexed in the game's 16
colours (scripts/palette.py; index 15, magenta, is see-through).

The Arduboy drew in black, dark grey, light grey and white. Each picture's
greys become colours chosen for what it is (the RULES): white card faces with
red or black suits, blue card backs, the felt behind the title, gold
lettering. The panels and the HUD keep the Arduboy's greys. These are only a
start: repaint the PNGs in art/ freely.

The splash screen's pictures are Regicide for CHGame's (art/Splash/, their own
palette). The Arduboy pictures the game does not draw are copied, unchanged,
to art/unused/.

A PNG already in art/ is never overwritten unless it is named on the command
line (its file name, with or without .png) or --force is given.
"""

import shutil
import sys
from pathlib import Path

from PIL import Image

sys.path.insert(0, str(Path(__file__).resolve().parent))
from palette import PAL, CLEAR  # noqa: E402

ROOT = Path(__file__).resolve().parent.parent
SRC = ROOT / "original" / "images"
ART = ROOT / "art"
REGICIDE = ROOT.parent / "Regicide_CH" / "art"

INK, WHITE, DKGREY, LTGREY, FELT_DK, FELT, FELT_LT, RED, DKRED, GOLD, NAVY, BLUE, CREAM, ORANGE, BROWN = range(15)

# The Arduboy's greys, by brightness: K black, D dark grey, L light grey, W white.
K, D, L, W = "K", "D", "L", "W"


def grey(p):
    if p[3] < 128 or p[:3] == (252, 111, 207):     # the Arduboy art's see-through pink
        return None
    v = p[0]
    return K if v < 40 else D if v < 110 else L if v < 200 else W


# --- what each grey becomes ------------------------------------------------------------

PANEL = {K: INK, D: DKGREY, L: LTGREY, W: WHITE}

# A card back: the Arduboy's dithered back is blue on navy, its edge white;
# the black around the card (reached from the frame's edge) is see-through.
BACK = {K: NAVY, D: BLUE, L: BLUE, W: WHITE, "outside": None}

# A card face: the Arduboy's faces were black with a white edge.
FACE_BLACK = {K: WHITE, W: INK, D: INK, L: INK}
FACE_RED = {K: WHITE, W: INK, D: RED, L: RED}
GREY_BLACK = {K: LTGREY, W: DKGREY, D: DKGREY, L: DKGREY}         # the dimmed (blinking) faces
GREY_RED = {K: LTGREY, W: DKGREY, D: DKRED, L: DKRED}

BUBBLE = {K: INK, D: DKGREY, L: CREAM, W: WHITE}
CHIP = {K: INK, D: ORANGE, L: GOLD, W: WHITE, "outside": None}

# The title and the end of the game: gold lettering on the felt, the suits in
# their colours. The screen is felt already, so the title's black is
# see-through, but for the boxes the suits turn in: a turning suit's frames
# are stored as that box alone, drawn over the first, so it must cover it.
TITLE = {K: None, D: FELT_DK, L: GOLD, W: WHITE}
TITLE_SUIT_BLACK = {K: FELT, D: INK, L: DKGREY}
TITLE_SUIT_RED = {K: FELT, L: RED, W: WHITE}
RESULT = {K: FELT, D: FELT_DK, L: GOLD, W: WHITE}      # a panel of felt, over the cards
ASSIST = {K: None, D: CREAM, L: GOLD, W: WHITE}


def card_face(red_frames, black_map, red_map):
    """Cards_*: frames by getCardIndex(): suit * 11 + rank - 4 (Spades, Clubs,
    Diamonds, Hearts), the Joker as frame 0 and, given a suit, 44 + suit."""
    def rule(frame, x, y, g):
        return (red_map if frame in red_frames else black_map)[g]
    return rule


RED_CARDS = set(range(22, 44)) | {46, 47}


def suits_in(regions, base):
    """Suit pictures in a row: regions are (x0, x1, y0, y1, colours)."""
    def rule(frame, x, y, g):
        for x0, x1, y0, y1, colours in regions:
            if x0 <= x <= x1 and y0 <= y <= y1 and g in colours:
                return colours[g]
        return base[g]
    return rule


def by_frame(maps, default):
    def rule(frame, x, y, g):
        return maps.get(frame, default)[g]
    return rule


def plain(m):
    return lambda frame, x, y, g: m[g]


TITLE_SUITS = [(28, 43, 37, 58, TITLE_SUIT_BLACK), (45, 63, 37, 58, TITLE_SUIT_RED), (65, 81, 37, 58, TITLE_SUIT_RED),
               (83, 99, 37, 58, TITLE_SUIT_BLACK)]
RESULT_SUITS = [(2, 17, 22, 43, TITLE_SUIT_BLACK), (19, 37, 22, 43, TITLE_SUIT_RED), (39, 55, 22, 43, TITLE_SUIT_RED),
                (57, 73, 22, 43, TITLE_SUIT_BLACK)]

# Bid_Suits: Spades, Clubs, Diamonds, Hearts, NT; then the same dimmed.
BID_SUITS = by_frame({2: {K: INK, D: DKGREY, L: LTGREY, W: RED}, 3: {K: INK, D: DKGREY, L: LTGREY, W: RED},
                      7: {K: INK, D: DKRED, L: DKRED, W: RED}, 8: {K: INK, D: DKRED, L: DKRED, W: RED}}, PANEL)

# (source in original/images, art path, frame w, frame h, rule, outside see-through)
SHEETS = [
    ("Cards/Cards_Bottom.png",        "Cards/Cards_Bottom",        18, 24, card_face(RED_CARDS, FACE_BLACK, FACE_RED), False),
    ("Cards/Cards_Bottom_Grey.png",   "unused/Cards/Cards_Bottom_Grey", 18, 24, card_face(RED_CARDS, GREY_BLACK, GREY_RED), False),
    ("Cards/Cards_Left.png",          "unused/Cards/Before_Border/Cards_Left", 23, 24, card_face(RED_CARDS, FACE_BLACK, FACE_RED), True),
    ("Cards/Cards_Right.png",         "unused/Cards/Before_Border/Cards_Right", 23, 24, card_face(RED_CARDS, FACE_BLACK, FACE_RED), True),
    ("Cards/Hand_Left.png",           "Cards/Hand_Left",            5, 40, plain(BACK), True),
    ("Cards/Hand_Right.png",          "Cards/Hand_Right",           5, 40, plain(BACK), True),
    ("Cards/Hand_Top.png",            "unused/Cards/Hand_Top",     43,  8, plain(BACK), True),
    ("Cards/Hand_Full.png",           "Cards/Hand_Full",         None, None, plain(BACK), True),
    ("Cards/Rotate/Rotate_00.png",    "Cards/Deal_Card",         None, None, plain(BACK), True),
    ("Cards/Rotate/Rotate.png",       "unused/Cards/Rotate",       30, 32, plain(BACK), True),
    ("HUD/Hud_Top.png",               "HUD/HUD_Top",               23, 32, by_frame({0: {**BACK, K: INK}}, PANEL), False),
    ("HUD/Hud_Bottom.png",            "HUD/HUD_Bottom",            23, 32, plain(PANEL), False),
    ("HUD/HUD_Trick_Score.png",       "HUD/HUD_Trick_Score",        7,  8, plain(PANEL), False),
    ("HUD/HUD_Game_Score.png",        "unused/HUD/HUD_Game_Score", 14,  8, plain(PANEL), False),
    ("Bid/Bid_Panel.png",             "Bid/Bid_Panel",             52, 24, plain(PANEL), False),
    ("Bid/Bid_Numbers.png",           "Bid/Bid_Numbers",            7,  8, plain(PANEL), False),
    ("Bid/Bid_Suits.png",             "Bid/Bid_Suits",              9,  8, BID_SUITS, False),
    ("Bid/Bid_Top.png",               "Bid/Bid_Top",               23,  8, plain(BUBBLE), False),
    ("Bid/Bid_Bottom.png",            "Bid/Bid_Bottom",            23,  8, plain(BUBBLE), False),
    ("Bid/Bid_Left.png",              "Bid/Bid_Left",               8, 24, plain(BUBBLE), False),
    ("Bid/Bid_Right.png",             "Bid/Bid_Right",              8, 24, plain(BUBBLE), False),
    ("Bid/Bid_Result.png",            "Bid/Bid_Result",            40,  8, plain(PANEL), False),
    ("Bid/Bid_Result_Narrow.png",     "Bid/Bid_Result_Narrow",     21,  8, plain(PANEL), False),
    ("Titles/Title500.png",           "unused/Titles/Title500",   128, 64, suits_in(TITLE_SUITS, TITLE), False),
    ("Titles/Title500_Assist.png",    "unused/Titles/Title500_Assist", None, None, plain(ASSIST), False),
    ("Titles/You_Won.png",            "Titles/You_Won",            75, 48, suits_in(RESULT_SUITS, RESULT), False),
    ("Titles/You_Lost.png",           "Titles/You_Lost",           75, 48, suits_in(RESULT_SUITS, RESULT), False),
    ("Dealer.png",                    "Table/Dealer",            None, None, plain(CHIP), True),
    ("EveryonePassed.png",            "Table/EveryonePassed",    None, None, plain(PANEL), False),
    ("KittyInstructions.png",         "Table/KittyInstructions", None, None, plain(PANEL), False),
    ("ChooseSuit.png",                "Table/ChooseSuit",          49, 24, plain(PANEL), False),
]

# The game draws three of these itself, so they are kept in colour in
# art/unused: the dimmed cards are Cards_Bottom through a remap (Palettes::Dim),
# the scores are drawn with HUD_Digits (made from HUD_Game_Score), and
# the deal's card, turning as it flies, is Deal_Card turned by the game: the
# Arduboy's 36 turned pictures (Cards/Rotate/Rotate.png) are in art/unused.

# The Arduboy's own splash is replaced by Regicide for CHGame's.
SPLASH = ["Splash_PPOT.png", "Splash_Arrow.png", "Splash_Spindle.png"]



def outside(gr, fw, fh, w, h):
    """The black pixels joined to a frame's edge through black: the background."""
    out = set()
    for fy in range(0, h - fh + 1, fh):
        for fx in range(0, w - fw + 1, fw):
            stack = [(x, y) for x in range(fx, fx + fw) for y in (fy, fy + fh - 1)] + \
                    [(x, y) for y in range(fy, fy + fh) for x in (fx, fx + fw - 1)]
            while stack:
                x, y = stack.pop()
                if (x, y) in out or not (fx <= x < fx + fw and fy <= y < fy + fh) or gr[y][x] not in (K, None):
                    continue
                out.add((x, y))
                stack += [(x + 1, y), (x - 1, y), (x, y + 1), (x, y - 1)]
    return out


def convert(src, fw, fh, rule, clear_outside):
    im = Image.open(src).convert("RGBA")
    w, h = im.size
    fw, fh = fw or w, fh or h
    px = im.load()
    gr = [[grey(px[x, y]) for x in range(w)] for y in range(h)]
    out_set = outside(gr, fw, fh, w, h) if clear_outside else set()
    cols = w // fw

    out = Image.new("P", (w, h), CLEAR)
    flat = []
    for c in PAL:
        flat += c
    out.putpalette(flat + [0] * (768 - len(flat)))
    o = out.load()
    for y in range(h):
        for x in range(w):
            g = gr[y][x]
            if g is None or (x, y) in out_set:
                continue
            frame = (y // fh) * cols + x // fw
            c = rule(frame, x % fw, y % fh, g)
            o[x, y] = CLEAR if c is None else c
    return out


def main():
    args = [a for a in sys.argv[1:] if not a.startswith("-")]
    force = "--force" in sys.argv
    named = {a[:-4] if a.endswith(".png") else a for a in args}

    def wanted(path):
        return force or not path.exists() or path.stem in named or path.name in named

    made = kept = 0
    used = set()
    for src, dst, fw, fh, rule, clear_outside in SHEETS:
        used.add(src)
        name = dst + (f"_{fw}x{fh}" if fw else "") + ".png"
        path = ART / name
        if not wanted(path):
            kept += 1
            continue
        path.parent.mkdir(parents=True, exist_ok=True)
        convert(SRC / src, fw, fh, rule, clear_outside).save(path)
        made += 1
        print(f"art/{name}")

    for name in SPLASH:
        path = ART / "Splash" / name
        if wanted(path):
            path.parent.mkdir(parents=True, exist_ok=True)
            shutil.copyfile(REGICIDE / name, path)
            made += 1
            print(f"art/Splash/{name} (from Regicide_CH)")
        else:
            kept += 1

    for src in sorted(SRC.rglob("*.png")):
        rel = src.relative_to(SRC).as_posix()
        if rel in used:
            continue
        path = ART / "unused" / rel
        if wanted(path):
            path.parent.mkdir(parents=True, exist_ok=True)
            shutil.copyfile(src, path)
            made += 1

    print(f"{made} written, {kept} kept (already in art/: name them or pass --force to remake)")


if __name__ == "__main__":
    main()
