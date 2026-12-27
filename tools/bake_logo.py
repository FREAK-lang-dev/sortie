#!/usr/bin/env python3
"""Bake Sortie's logo (by Akumarin) into the app and the README.

Writes sortie/src/logo.fk, a small PNG as hex that the start page decodes,
and docs/sortie-logo.png for the README.

Usage: python3 tools/bake_logo.py <sortie-logo-original.png>   (needs Pillow)
"""
import io
import os
import sys

from PIL import Image

HEIGHT = 192  # the start page shows 72 at 100% zoom, so 144 at 200%
README_HEIGHT = 240

root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
logo = Image.open(sys.argv[1]).convert("RGBA")
logo = logo.crop(logo.getbbox())


def sized(height):
    return logo.resize((logo.width * height // logo.height, height), Image.LANCZOS)


out = io.BytesIO()
# 256 colours, alpha included: a fifth of the size and no visible difference
sized(HEIGHT).quantize(256, method=Image.Quantize.FASTOCTREE).save(out, "PNG", optimize=True)
with open(os.path.join(root, "sortie/src/logo.fk"), "w", encoding="utf-8", newline="\n") as f:
    f.write("-- sortie::logo: Sortie's logo, by Akumarin, as a PNG in hex. Made by\n"
            "-- tools/bake_logo.py; don't edit by hand.\n\n"
            "task logo_hex() -> word {\n    give back \"" + out.getvalue().hex() + "\"\n}\n")
sized(README_HEIGHT).save(os.path.join(root, "docs/sortie-logo.png"), optimize=True)
