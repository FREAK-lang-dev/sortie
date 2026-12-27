#!/usr/bin/env python3
"""Marks a Windows program as a windowed one, so it opens without a console.

Usage: no_console.py <in.exe> <out.exe>
"""
import struct
import sys

b = bytearray(open(sys.argv[1], "rb").read())
pe = struct.unpack_from("<I", b, 0x3C)[0]
opt = pe + 24
assert b[pe:pe + 4] == b"PE\0\0" and struct.unpack_from("<H", b, opt)[0] == 0x20B
struct.pack_into("<H", b, opt + 68, 2)  # the PE subsystem: 2 = GUI
open(sys.argv[2], "wb").write(b)
