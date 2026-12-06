#!/usr/bin/env python3
"""Bake Inter and JetBrains Mono (both SIL OFL 1.1) into 4-bit alpha glyph atlases for sumi and the
matching advance tables for kumo. Run from the repo root:

    python3 sumi/tools/bake_fonts.py /usr/share/fonts/opentype/inter

Writes sumi/src/glyphs.fk and kumo/src/face.fk. Glyph slot 0..94 = ASCII 32..126,
slot 95 = U+2022 bullet, slot 96 = U+FFFD-ish box for anything else.
"""
import sys, os
from PIL import ImageFont

SIZES = [11, 12, 13, 14, 16, 18, 20, 24, 32]
WEIGHTS = [("r", "Inter-Regular.otf"), ("b", "Inter-Bold.otf"), ("m", "Inter-Medium.otf")]
MEDIUM_SIZES = [12, 13, 14]
MONO_ROOT = "/usr/share/fonts/truetype/jetbrains-mono"
MONO_WEIGHTS = [("j", "JetBrainsMono-Regular.ttf"), ("k", "JetBrainsMono-Bold.ttf")]
MONO_SIZES = [12, 13, 14, 16, 18]
CHARS = [chr(c) for c in range(32, 127)] + ["•", "□"]

def enc(mask, w, h):
    out = []
    zeros = 0
    def flush():
        nonlocal zeros
        while zeros > 0:
            n = min(zeros, 20)
            out.append(chr(ord('g') + n - 1))
            zeros -= n
    for y in range(h):
        for x in range(w):
            a = mask.getpixel((x, y))
            q = (a + 8) // 17
            if q == 0:
                zeros += 1
            else:
                flush()
                out.append("0123456789abcdef"[q])
    flush()
    return "".join(out)

def main():
    root = sys.argv[1]
    glyph_tasks = []
    face_rows = []
    jobs = [(size, wk, os.path.join(root, fname)) for size in SIZES for wk, fname in WEIGHTS]
    jobs += [(size, wk, os.path.join(MONO_ROOT, fname)) for size in MONO_SIZES for wk, fname in MONO_WEIGHTS]
    inter_asc = {}
    for size, wk, path in jobs:
            if wk == "m" and size not in MEDIUM_SIZES:
                continue
            font = ImageFont.truetype(path, size)
            asc, desc = font.getmetrics()
            if wk == "r": inter_asc[size] = asc
            # mono glyph tops are measured from Inter's ascender, since sumi
            # places every face's baseline with glyphs_ascent (Inter)
            shift = inter_asc.get(size, asc) - asc if wk in ("j", "k") else 0
            data = []
            meta = []
            advs = []
            for ch in CHARS:
                adv = round(font.getlength(ch) * 64)
                advs.append(adv)
                bbox = font.getbbox(ch, anchor="la")
                x0, y0, x1, y1 = bbox
                w, h = max(0, x1 - x0), max(0, y1 - y0)
                if ch == " " or w == 0 or h == 0:
                    meta += [len("".join(data)), 0, 0, 0, 0, 0, adv]
                    continue
                mask = font.getmask(ch, mode="L", anchor="la")
                mw, mh = mask.size
                from PIL import Image
                img = Image.new("L", (mw, mh))
                img.putdata(list(mask))
                s = enc(img, mw, mh)
                meta += [len("".join(data)), len(s), x0, y0 + shift, mw, mh, adv]
                data.append(s)
            name = f"{wk}{size}"
            blob = "".join(data)
            glyph_tasks.append((name, blob, meta))
            if wk not in ("j", "k"): face_rows.append((size, wk, asc, desc, advs))
    with open("sumi/src/glyphs.fk", "w") as f:
        f.write("-- sumi::glyphs: Inter (SIL Open Font License 1.1, rsms.me/inter) baked into\n")
        f.write("-- 4-bit alpha glyphs by tools/bake_fonts.py. Generated: do not edit.\n")
        f.write("-- Pixels: '0'-'f' = alpha/17, 'g'-'z' = a run of 1-20 empty pixels.\n")
        f.write("-- Meta per glyph (space separated): offset, length, left bearing, top (from ascender), w, h, advance (1/64 px).\n\n")
        f.write("task glyphs_blob(atlas: word) -> word {\n")
        for name, blob, meta in glyph_tasks:
            f.write(f'    if atlas == "{name}" {{ give back "{blob}" }}\n')
        f.write('    give back ""\n}\n\n')
        # meta is a word of space-separated numbers: big list literals are slow
        # to type-check on 0.16, words are not
        f.write("task glyphs_meta(atlas: word) -> word {\n")
        for name, blob, meta in glyph_tasks:
            f.write(f'    if atlas == "{name}" {{ give back "{" ".join(map(str, meta))}" }}\n')
        f.write('    give back ""\n}\n\n')
        f.write("task glyphs_ascent(size: int) -> int {\n")
        for size, wk, asc, desc, advs in face_rows:
            if wk == "r": f.write(f"    if size == {size} {{ give back {asc} }}\n")
        f.write("    give back size\n}\n\n")
        f.write("task glyphs_descent(size: int) -> int {\n")
        for size, wk, asc, desc, advs in face_rows:
            if wk == "r": f.write(f"    if size == {size} {{ give back {desc} }}\n")
        f.write("    give back size / 4\n}\n\n")
        f.write(f"task glyphs_sizes() -> List<int> {{\n    give back [{', '.join(map(str, SIZES))}]\n}}\n")
    if not os.path.isdir("kumo/src"):
        print("baked", len(glyph_tasks), "atlases (no kumo/ here, face.fk skipped)")
        return
    with open("kumo/src/face.fk", "w") as f:
        f.write("-- kumo::face: advance widths of the baked Inter faces (1/64 px), made by\n")
        f.write("-- sumi/tools/bake_fonts.py together with sumi's glyphs. Generated: do not edit.\n")
        f.write("-- Slot 0..94 = ASCII 32..126, 95 = bullet, 96 = missing glyph box.\n\n")
        f.write(f"task face_sizes() -> List<int> {{\n    give back [{', '.join(map(str, SIZES))}]\n}}\n\n")
        f.write("task face_ascent(size: int) -> int {\n")
        for size, wk, asc, desc, advs in face_rows:
            if wk == "r": f.write(f"    if size == {size} {{ give back {asc} }}\n")
        f.write("    give back size\n}\n\n")
        f.write("task face_descent(size: int) -> int {\n")
        for size, wk, asc, desc, advs in face_rows:
            if wk == "r": f.write(f"    if size == {size} {{ give back {desc} }}\n")
        f.write("    give back size / 4\n}\n\n")
        f.write("task face_advances(size: int, bold: bool) -> List<int> {\n")
        for size, wk, asc, desc, advs in face_rows:
            if wk == "m": continue
            b = "true" if wk == "b" else "false"
            f.write(f"    if size == {size} and bold == {b} {{ give back [{', '.join(map(str, advs))}] }}\n")
        f.write("    pilot mut none: List<int> = [0]\n    none.clear()\n    give back none\n}\n")
    print("baked", len(glyph_tasks), "atlases;", sum(len(b) for _, b, _ in glyph_tasks), "pixel chars")

main()
