#!/usr/bin/env python3
"""Bake Sortie's logo (by Akumarin) into the app, Setup and the README.

Writes sortie/src/logo.fk, a small PNG as hex that the start page decodes,
catapult/src/logo.fk, the same for Setup's window and the Linux menu, and
docs/sortie-logo.png for the README.

Usage: python3 tools/bake_logo.py <sortie-logo-original.png>   (needs Pillow)
"""
import io
import os
import sys

from PIL import Image

HEIGHT = 192  # the start page shows 72 at 100% zoom, so 144 at 200%
README_HEIGHT = 240
SETUP_HEIGHT = 168  # Setup's window shows it at this size
ICON_SIDE = 256  # the Linux menu's icon, square

root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
logo = Image.open(sys.argv[1]).convert("RGBA")
logo = logo.crop(logo.getbbox())


def sized(height):
    return logo.resize((logo.width * height // logo.height, height), Image.LANCZOS)


def png(image):
    out = io.BytesIO()
    # 256 colours, alpha included: a fifth of the size and no visible difference
    image.quantize(256, method=Image.Quantize.FASTOCTREE).save(out, "PNG", optimize=True)
    return out.getvalue().hex()


def write_module(path, name, tasks):
    with open(os.path.join(root, path), "w", encoding="utf-8", newline="\n") as f:
        f.write(f"-- {name}: Sortie's logo, by Akumarin, as a PNG in hex. Made by\n"
                "-- tools/bake_logo.py; don't edit by hand.\n")
        for task, image in tasks:
            f.write(f"\ntask {task}() -> word {{\n    give back \"{png(image)}\"\n}}\n")


icon = Image.new("RGBA", (ICON_SIDE, ICON_SIDE))
mark = sized(ICON_SIDE) if logo.height >= logo.width else logo.resize((ICON_SIDE, logo.height * ICON_SIDE // logo.width), Image.LANCZOS)
icon.paste(mark, ((ICON_SIDE - mark.width) // 2, (ICON_SIDE - mark.height) // 2))

write_module("sortie/src/logo.fk", "sortie::logo", [("logo_hex", sized(HEIGHT))])
write_module("catapult/src/logo.fk", "catapult::logo", [("logo_hex", sized(SETUP_HEIGHT)), ("icon_hex", icon)])
sized(README_HEIGHT).save(os.path.join(root, "docs/sortie-logo.png"), optimize=True)
