#!/usr/bin/env python3
"""Writes the game's colours as swatch files, to draw the art/*.png with:

    art/palette/Aus500.clr         the Mac's colour picker (Colour Palettes tab, the
                                   menu > Open...; or copy it to ~/Library/Colors)
    art/palette/Aus500.ase         Adobe Swatch Exchange: Photoshop, Illustrator,
                                   Aseprite, Affinity, Pixelmator...
    art/palette/Aus500.gpl         GIMP and Aseprite
    art/palette/Aus500_Title.*     the title's (pictures named Title_*): the game's, with blends
    art/palette/Aus500_Splash.*    the same for the splash's own colours (art/Splash)

The colours are scripts/palette.py's (PAL, SPLASH_PAL): change them there,
then run this and scripts/make_art.py again. Colour 15, magenta, is "clear"
in the PNGs. The .clr is made with AppKit, through osascript.
"""
import pathlib
import struct
import subprocess
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "scripts"))
from palette import PAL, NAMES, SPLASH_PAL, SPLASH_NAMES, TITLE_PAL, TITLE_NAMES  # noqa: E402


def swatches(pal, names):
    return [(f"{i:02d} {n}", pal[i]) for i, n in enumerate(names) if n]


def write_ase(path, title, colours):
    def utf16(s):
        s += "\0"
        return struct.pack(">H", len(s)) + s.encode("utf-16-be")

    blocks = [struct.pack(">HI", 0xC001, len(utf16(title))) + utf16(title)]
    for name, (r, g, b) in colours:
        body = utf16(name) + b"RGB " + struct.pack(">fffH", r / 255, g / 255, b / 255, 2)  # 2: normal
        blocks.append(struct.pack(">HI", 0x0001, len(body)) + body)
    blocks.append(struct.pack(">HI", 0xC002, 0))
    path.write_bytes(b"ASEF" + struct.pack(">HHI", 1, 0, len(blocks)) + b"".join(blocks))


def write_gpl(path, title, colours):
    lines = ["GIMP Palette", f"Name: {title}", "Columns: 4", "#"]
    lines += [f"{r:3d} {g:3d} {b:3d}\t{n}" for n, (r, g, b) in colours]
    path.write_text("\n".join(lines) + "\n")


def write_clr(path, title, colours):
    # AppKit's NSColorList, through JavaScript for Automation (osascript).
    lines = [f'l.setColorForKey($.NSColor.colorWithSRGBRedGreenBlueAlpha({r / 255:.6f}, {g / 255:.6f}, {b / 255:.6f}, 1), {n!r});'
             for n, (r, g, b) in colours]
    src = "ObjC.import('AppKit');\n" \
          f"var l = $.NSColorList.alloc.initWithName({title!r});\n" + "\n".join(lines) + "\n" \
          f"if (!l.writeToURLError($.NSURL.fileURLWithPath({str(path)!r}), null)) throw 'not written';\n"
    if path.exists():
        path.unlink()
    subprocess.run(["osascript", "-l", "JavaScript", "-e", src], check=True, capture_output=True)
    if not path.exists():
        sys.exit(f"{path} was not written")


def main():
    out = ROOT / "art" / "palette"
    out.mkdir(parents=True, exist_ok=True)
    for title, file, colours in (("Aus 500", "Aus500", swatches(PAL, NAMES)),
                                 ("Aus 500 Title", "Aus500_Title", swatches(TITLE_PAL, TITLE_NAMES)),
                                 ("Aus 500 Splash", "Aus500_Splash", swatches(SPLASH_PAL, SPLASH_NAMES))):
        write_ase(out / f"{file}.ase", title, colours)
        write_gpl(out / f"{file}.gpl", title, colours)
        write_clr(out / f"{file}.clr", title, colours)
        print(f"art/palette/{file}.clr, .ase, .gpl: {len(colours)} colours")


if __name__ == "__main__":
    main()
