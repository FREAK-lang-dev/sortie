#!/usr/bin/env python3
"""Bakes the bigger JetBrains Mono sizes (SIL OFL 1.1) into sumi/src/mono.fk,
in the same format as glyphs.fk. Needs Pillow and the fonts-jetbrains-mono
package. Run from the repo root:

    python3 sumi/tools/bake_mono.py [font folder]

The sizes are the ones Sortie's zoom steps land on: their glyphs are 9, 12, 14
and 16 whole pixels wide, so zoomed code stays on a whole-pixel grid. Sizes 12
to 18 are in glyphs.fk.
"""
import os
import sys

from PIL import ImageFont

SIZES = [15, 20, 23, 26]
FACES = [("j", "JetBrainsMono-Regular.ttf"), ("k", "JetBrainsMono-Bold.ttf")]
# the slots of glyphs.fk: ASCII 32..126, a bullet, a box for anything else
CHARS = [chr(c) for c in range(32, 127)] + ["\u2022", "\u25a1"]
LONGEST_RUN = 20


def encode(mask):
    out = []
    empty = 0
    for a in list(mask) + [None]:
        q = None if a is None else (a + 8) // 17
        if q == 0:
            empty += 1
            continue
        while empty > 0:
            run = min(empty, LONGEST_RUN)
            out.append(chr(ord("g") + run - 1))
            empty -= run
        if q is not None:
            out.append("0123456789abcdef"[q])
    return "".join(out)


def bake(path, size):
    font = ImageFont.truetype(path, size)
    # sumi puts a baseline `size` pixels under the top of these sizes
    shift = size - font.getmetrics()[0]
    blob, meta = "", []
    for ch in CHARS:
        advance = round(font.getlength(ch) * 64)
        x0, y0, x1, y1 = font.getbbox(ch, anchor="la")
        if ch == " " or x1 <= x0 or y1 <= y0:
            meta += [len(blob), 0, 0, 0, 0, 0, advance]
            continue
        mask = font.getmask(ch, mode="L", anchor="la")
        w, h = mask.size
        s = encode(mask)
        meta += [len(blob), len(s), x0, y0 + shift, w, h, advance]
        blob += s
    return blob, " ".join(map(str, meta))


def main():
    root = sys.argv[1] if len(sys.argv) > 1 else "/usr/share/fonts/truetype/jetbrains-mono"
    faces = [(f"{k}{size}", *bake(os.path.join(root, name), size)) for size in SIZES for k, name in FACES]
    with open("sumi/src/mono.fk", "w") as f:
        f.write("-- sumi::mono: bigger JetBrains Mono sizes (SIL Open Font License 1.1), baked by\n")
        f.write("-- tools/bake_mono.py in the format of glyphs.fk. Generated: do not edit.\n\n")
        for task, at in (("mono_blob", 1), ("mono_meta", 2)):
            f.write(f"task {task}(atlas: word) -> word {{\n")
            for face in faces:
                f.write(f'    if atlas == "{face[0]}" {{ give back "{face[at]}" }}\n')
            f.write('    give back ""\n}\n\n')
        f.write(f"task mono_sizes() -> List<int> {{\n    give back [{', '.join(map(str, SIZES))}]\n}}\n")


main()
