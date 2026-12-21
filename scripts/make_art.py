#!/usr/bin/env python3
"""Builds the art of Aus 500 on CHGame: src/images/Sprites.h and Sprites.cpp,
and the palette, src/images/Palette.h.

    python3 scripts/make_art.py            (from anywhere)

Every picture is a PNG under art/ (not art/unused/ or art/palette/), drawn at
the size it appears on the 128 x 128 screen. Its file name is the name the game
gives it: art/Table/Dealer.png is Images::Dealer. A name ending in _<W>x<H>
is a sheet of frames W x H, read left to right, then down (as the Arduboy's
were): art/Cards/Cards_Bottom_18x24.png is Images::Cards_Bottom, its frames
the cards. The folders are only for finding things.

A PNG may be indexed in the game's palette (scripts/palette.py, index 15 =
clear: what scripts/convert_arduboy_art.py writes) or RGB(A): RGB(A) colours
go to the nearest palette colour, and see-through pixels, or magenta
(255, 0, 255), to clear. Editors that save a colour profile (Generic RGB, say)
are converted back to sRGB first, so a colour picked from the palette stays
that colour. Pictures in art/Splash/ are drawn in the splash's own palette, and
pictures named Title_* in the title's (TITLE_PAL).

Each frame is stored trimmed to what is drawn in it. Frames that are the same
are stored once, and a frame of an animation that changes only part of frame 0
(the title's turning suits) is stored as that part alone, drawn over frame 0.
So the art can be edited without thinking about any of that.

A fan of cards (FANS: Cards_Top, the top player's hand) is drawn as frames of
1, 2, 3 ... cards, each centred, the cards a step apart. It is stored as two
cards: the first (frame 0's) and the next one as it lies over the card under
it (the last card of the 3-card frame), and the game lays them out the same
way. Each frame is checked against that, and any pixels that differ said.

art/sheet.png shows every frame as the game will draw it, 2x, to check.
"""

import io
import re
import sys
from pathlib import Path

from PIL import Image, ImageCms

sys.path.insert(0, str(Path(__file__).resolve().parent))
from palette import PAL, SPLASH_PAL, TITLE_PAL, NAMES, CLEAR, rgb444  # noqa: E402

ROOT = Path(__file__).resolve().parent.parent
ART = ROOT / "art"
OUT = ROOT / "src" / "images"
SHEET = ART / "sheet.png"
SKIP = {"unused", "palette"}


def palette_of(path):
    if "Splash" in path.parts or path.name.startswith("Splash_"):
        return SPLASH_PAL
    if path.name.startswith("Title_"):            # the title's pictures: its own palette (TITLE_PAL)
        return TITLE_PAL
    return PAL


def to_srgb(im):
    icc = im.info.get("icc_profile")
    if not icc:
        return im
    try:
        src = ImageCms.ImageCmsProfile(io.BytesIO(icc))
        if "sRGB" in (ImageCms.getProfileDescription(src) or ""):
            return im
        return ImageCms.profileToProfile(im.convert("RGBA"), src, ImageCms.createProfile("sRGB"), outputMode="RGBA")
    except Exception:
        return im


def load_png(path, pal):
    im = Image.open(path)
    if im.mode == "P" and "icc_profile" not in im.info:
        p = im.getpalette() or []
        if len(p) >= 48 and [tuple(p[i * 3:i * 3 + 3]) for i in range(16)] == pal:
            return [[im.getpixel((x, y)) & 15 for x in range(im.width)] for y in range(im.height)]
    im = to_srgb(im).convert("RGBA")
    cache = {}

    def colour(p):
        if p not in cache:
            # The nearest of all 16, so a near-magenta (an editor's colour management
            # can turn #FF00FF into #FB00FF) is still clear.
            cache[p] = CLEAR if p[3] < 128 else \
                min(range(16), key=lambda i: sum((a - b) ** 2 for a, b in zip(p[:3], pal[i])))
        return cache[p]
    return [[colour(im.getpixel((x, y))) for x in range(im.width)] for y in range(im.height)]


def span4(px):
    """CHGame's span4: w, h, then per row the number of runs, then each run as
    (length - 1) << 4 | colour (15 = clear). Trailing clear is left off."""
    h = len(px)
    w = len(px[0]) if h else 0
    out = [w, h]
    for row in px:
        row = list(row)
        while row and row[-1] == CLEAR:
            row.pop()
        runs = []
        i = 0
        while i < len(row):
            c = row[i]
            n = 1
            while i + n < len(row) and row[i + n] == c and n < 16:
                n += 1
            runs.append(((n - 1) << 4) | c)
            i += n
        out.append(len(runs))
        out += runs
    return out


def crop(px, x0, y0, x1, y1):
    return [row[x0:x1] for row in px[y0:y1]]


def bbox(px, keep):
    xs, ys = [], []
    for y, row in enumerate(px):
        for x, c in enumerate(row):
            if keep(x, y, c):
                xs.append(x)
                ys.append(y)
    return (min(xs), min(ys), max(xs) + 1, max(ys) + 1) if xs else None


def frames_of(path):
    """The sheet's name, its frame size, and its frames (lists of rows)."""
    pal = palette_of(path)
    px = load_png(path, pal)
    h, w = len(px), len(px[0])
    m = re.fullmatch(r"(.+)_(\d+)x(\d+)", path.stem)
    name, fw, fh = (m.group(1), int(m.group(2)), int(m.group(3))) if m else (path.stem, w, h)
    if w % fw or h % fh:
        print(f"  {path.relative_to(ROOT)}: {w} x {h} is not a whole number of {fw} x {fh} frames")
    frames = [crop(px, fx, fy, fx + fw, fy + fh) for fy in range(0, h - fh + 1, fh) for fx in range(0, w - fw + 1, fw)]
    return name, fw, fh, frames, pal


# A fan's step between cards: see the doc above.
FANS = {"Cards_Top": 6}


def fan_of(name, frames, step):
    """The fan's two cards, and the frames that are not just those two laid
    out (with how many pixels differ)."""
    x0, y0, x1, y1 = bbox(frames[0], lambda x, y, c: c != CLEAR)
    w = x1 - x0
    first = crop(frames[0], x0, y0, x1, y1)
    nxt = crop(frames[2], x0 + step, y0, x0 + step + w, y1)
    off = []
    for k, frame in enumerate(frames):
        lay = [[CLEAR] * len(frame[0]) for _ in frame]
        left = x0 - (k * step) // 2
        for i in range(k + 1):
            card = first if i == 0 else nxt
            for y, row in enumerate(card):
                for x, c in enumerate(row):
                    if c != CLEAR:
                        lay[y0 + y][left + i * step + x] = c
        n = sum(a != b for ra, rb in zip(lay, frame) for a, b in zip(ra, rb))
        if n:
            off.append(f"{k + 1} cards: {n} px")
    if off:
        print(f"  {name}: drawn as its first card and the next, {step} apart; these frames differ from that: {', '.join(off)}")
    return [first, nxt], w, y1 - y0


def encode(frames, i, done):
    """Frame i as (pixels to draw, dx, dy, base): trimmed to what it draws, or
    the part that differs from an earlier frame (base) drawn under it.
    None if it draws nothing; an int if it is the same as that earlier frame."""
    frame = frames[i]
    for j in range(i):
        if frames[j] == frame:
            return j
    trimmed = bbox(frame, lambda x, y, c: c != CLEAR)
    if trimmed is None:
        return None
    best = (crop(frame, *trimmed), trimmed[0], trimmed[1], None)
    size = len(span4(best[0]))
    for j in range(i):
        base = frames[j]
        if done[j] is None:
            continue
        diff = bbox(frame, lambda x, y, c: c != base[y][x])
        x0, y0, x1, y1 = diff
        # Drawn over the base, the patch must cover every pixel that differs:
        # it cannot clear one that the base draws.
        if any(frame[y][x] == CLEAR and base[y][x] != CLEAR for y in range(y0, y1) for x in range(x0, x1)):
            continue
        patch = crop(frame, x0, y0, x1, y1)
        n = len(span4(patch)) + 3           # a patch costs drawing its base too: only when it pays
        if n < size:
            best, size = (patch, x0, y0, j), n
    return best


def c_bytes(data, per_line=24):
    return "\n".join("    " + ", ".join(f"0x{b:02x}" for b in data[i:i + per_line]) + ","
                     for i in range(0, len(data), per_line))


def main():
    pngs = sorted(p for p in ART.rglob("*.png")
                  if p != SHEET and not SKIP & set(p.relative_to(ART).parts[:-1]))
    sheets = []
    seen = {}
    for p in pngs:
        name, fw, fh, frames, pal = frames_of(p)
        if not name.isidentifier():
            print(f"  skipped {p.relative_to(ROOT)}: {name} is not a C name")
            continue
        if name in seen:
            sys.exit(f"{p.relative_to(ROOT)} and {seen[name].relative_to(ROOT)} are both Images::{name}")
        seen[name] = p
        if name in FANS:
            frames, fw, fh = fan_of(name, frames, FANS[name])
        sheets.append((name, fw, fh, frames, pal, p))

    art = []            # every frame's span4, one after another
    blobs = {}          # span4 bytes -> offset in art, so art drawn twice is stored once
    h = ["// Generated by scripts/make_art.py from art/: do not edit.", "", "#pragma once", "",
         '#include "Sheet.h"', "", "namespace Images {", ""]
    tables = []
    sizes = []
    preview = []
    for name, fw, fh, frames, pal, path in sheets:
        done = []
        rows = []
        before = len(art)
        for i in range(len(frames)):
            e = encode(frames, i, done)
            if isinstance(e, int):
                done.append(done[e])
                rows.append(rows[e])
                continue
            done.append(e)
            if e is None:
                rows.append("{ Frame::Empty, 0, 0, Frame::NoBase }")
                continue
            px, dx, dy, base = e
            data = bytes(span4(px))
            if data not in blobs:
                blobs[data] = len(art)
                art.extend(data)
            rows.append(f"{{ {blobs[data]}, {dx}, {dy}, {'Frame::NoBase' if base is None else base} }}")
        # Empty frames at the end are left out: drawFrame draws nothing past
        # the last, as it would for them (5 bytes of flash each).
        while len(rows) > 1 and rows[-1] == "{ Frame::Empty, 0, 0, Frame::NoBase }":
            rows.pop()
        n = len(rows)
        sizes.append((len(art) - before + 5 * n, name))
        body = ",\n".join(f"    {r}" for r in rows)
        tables.append(f"static const Frame {name}_frames[] = {{\n{body}\n}};\n"
                      f"const Sheet {name} = {{ {name}_frames, {n}, {fw}, {fh} }};\n")
        h.append(f"    extern const Sheet {name};{' ' * max(1, 28 - len(name))}"
                 f"// {fw} x {fh}{f', {n} frames' if n > 1 else ''}: {path.relative_to(ROOT).as_posix()}")
        preview.append((name, fw, fh, done, pal))

    if len(art) >= Frame_Empty:
        sys.exit(f"the art is {len(art)} bytes: more than a Frame's offset can reach")
    h += ["", "}", ""]
    cpp = ["// Generated by scripts/make_art.py from art/: do not edit.", "", '#include "Sprites.h"', "",
           "namespace Images {", "", f"const uint8_t Art[] = {{\n{c_bytes(art)}\n}};", ""] + tables + ["}", ""]
    OUT.mkdir(parents=True, exist_ok=True)
    (OUT / "Sprites.h").write_text("\n".join(h))
    (OUT / "Sprites.cpp").write_text("\n".join(cpp))
    write_palette()
    write_sheet(preview)
    total = len(art) + sum(5 * len(p[3]) for p in preview)
    print(f"{len(sheets)} pictures, {sum(len(p[3]) for p in preview)} frames, {total} bytes "
          f"(the most: {', '.join(f'{n} {s}' for s, n in sorted(sizes, reverse=True)[:40])}). "
          f"Check them in {SHEET.relative_to(ROOT)}")


Frame_Empty = 0xFFFF


def write_palette():
    def table(pal):
        return "\n".join(f"        0x{rgb444(c):03X},      // {i:2d}" for i, c in enumerate(pal))
    names = "\n".join(f"    constexpr uint8_t {n} = {i};" for i, n in enumerate(NAMES[:15]))
    (OUT / "Palette.h").write_text(f"""// Generated by scripts/make_art.py from scripts/palette.py: do not edit.

#pragma once

#include <stdint.h>

namespace Palettes {{

    // The game's colours, RGB444 (PAL in scripts/palette.py; art/palette/Aus500.clr).
    static const uint16_t Game[16] = {{
{table(PAL)}
    }};

    // The title's: the game's, with DarkRed, Navy, Blue and Brown swapped
    // for the shades its smoothed cards need (TITLE_PAL).
    static const uint16_t Title[16] = {{
{table(TITLE_PAL)}
    }};

    // The splash screen's own colours (SPLASH_PAL; art/palette/Aus500_Splash.clr).
    static const uint16_t Splash[16] = {{
{table(SPLASH_PAL)}
    }};

}}

// The game's colours by name.
namespace Colour {{
{names}
}}
""")


def write_sheet(preview):
    """Every frame, rebuilt from what was stored (so a fault in the storing shows), 2x."""
    W = 256
    x = y = rowh = 0
    place = []
    for name, fw, fh, done, pal in preview:
        for i in range(len(done)):
            if x + fw > W:
                x, y, rowh = 0, y + rowh + 2, 0
            place.append((x, y, fw, fh, done, i, pal))
            x += fw + 2
            rowh = max(rowh, fh)
        x, y, rowh = 0, y + rowh + 6, 0
    sheet = Image.new("RGB", (W, y), (60, 60, 70))

    def draw(ox, oy, done, i, pal):
        e = done[i]
        if e is None:
            return
        px, dx, dy, base = e
        if base is not None:
            draw(ox, oy, done, base, pal)
        for yy, row in enumerate(px):
            for xx, c in enumerate(row):
                if c != CLEAR:
                    sheet.putpixel((ox + dx + xx, oy + dy + yy), pal[c])

    for ox, oy, fw, fh, done, i, pal in place:
        for yy in range(fh):
            for xx in range(fw):
                sheet.putpixel((ox + xx, oy + yy), (120, 120, 130) if (xx // 4 + yy // 4) % 2 else (100, 100, 110))
        draw(ox, oy, done, i, pal)
    sheet.resize((W * 2, sheet.height * 2), Image.NEAREST).save(SHEET)


if __name__ == "__main__":
    main()
