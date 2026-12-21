"""Aus 500's colours on CHGame, shared by the art scripts.

The game draws in 16 colours. Index 15 is never drawn: it is the see-through
colour, shown as magenta (255, 0, 255) in the PNGs. Keep this list in step
with Palettes::Game in src/utils/Palettes.h (scripts/make_art.py checks that
they agree).

The Arduboy drew in four greys (black, dark grey, light grey, white). The
greys are kept, so the Arduboy's panels look as they did, and the rest give
the table its felt, the cards their faces and backs, and the suits their red.
"""

PAL = [
    (0, 0, 0),          #  0 black: ink, outlines, panels
    (255, 255, 255),    #  1 white
    (90, 90, 100),      #  2 dark grey (the Arduboy's dark grey)
    (170, 170, 180),    #  3 light grey (the Arduboy's light grey)
    (0, 85, 45),        #  4 dark felt: shadows on the table
    (0, 125, 65),       #  5 felt: the table
    (60, 170, 100),     #  6 light felt
    (215, 25, 40),      #  7 red: hearts and diamonds
    (120, 20, 30),      #  8 dark red
    (250, 200, 40),     #  9 gold
    (25, 35, 95),       # 10 navy: card backs
    (55, 105, 215),     # 11 blue: card backs' pattern
    (250, 240, 210),    # 12 cream: the bid bubbles
    (245, 130, 30),     # 13 orange
    (130, 80, 40),      # 14 brown
    (255, 0, 255),      # 15 clear (never drawn)
]

NAMES = ["Black", "White", "DarkGrey", "LightGrey", "FeltDark", "Felt", "FeltLight", "Red", "DarkRed",
         "Gold", "Navy", "Blue", "Cream", "Orange", "Brown", "Clear"]

CLEAR = 15



def mix(a, b, t):
    """Colour a, t of the way to colour b."""
    return tuple(round(x + (y - x) * t) for x, y in zip(a, b))


# The title's colours: the game's, with four the title never shows (DarkRed,
# Navy, Blue, Brown) swapped for in-between shades, so the fanned cards'
# edges can be smoothed: felt to white in three steps, and red to white.
TITLE_PAL = list(PAL)
TITLE_PAL[8] = mix(PAL[7], PAL[1], 0.5)         # Pink
TITLE_PAL[10] = mix(PAL[5], PAL[1], 0.5)        # Mint
TITLE_PAL[11] = mix(PAL[5], PAL[1], 0.75)       # PaleMint
TITLE_PAL[14] = mix(PAL[5], PAL[1], 0.25)       # DeepMint

TITLE_NAMES = NAMES[:8] + ["Pink", "Gold", "Mint", "PaleMint", "Cream", "Orange", "DeepMint", "Clear"]

# The Press Play On Tape splash's own colours (Regicide for CHGame's: Scrambler's,
# from Dark Trails). Only the pictures in art/Splash use them.
SPLASH_PAL = [(0, 0, 0), (255, 255, 255), (0, 0, 255), (37, 155, 255), (251, 0, 61), (253, 146, 9),
              (255, 255, 10), (15, 119, 64)] + [(0, 0, 0)] * 7 + [(255, 0, 255)]

SPLASH_NAMES = ["Black", "White", "Blue", "LightBlue", "Red", "Orange", "Yellow", "DarkGreen"] + [""] * 7 + ["Clear"]


def rgb444(c):
    r, g, b = c
    return ((r * 15 + 127) // 255) << 8 | ((g * 15 + 127) // 255) << 4 | ((b * 15 + 127) // 255)
