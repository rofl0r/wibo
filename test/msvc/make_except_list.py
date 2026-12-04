#!/usr/bin/env python3
# Writes a COFF object defining __except_list as an absolute symbol with value 0. MSVC code links fs:[__except_list],
# which the static CRT normally provides; without it LINK leaves the reference unresolved.
import struct
import sys

name = b"__except_list"
strtab = struct.pack("<I", 4 + len(name) + 1) + name + b"\0"
symbol = struct.pack("<8sIhHBB", b"\0\0\0\0" + struct.pack("<I", 4), 0, -1, 0, 2, 0)
header = struct.pack("<HHIIIHH", 0x14C, 0, 0, 20, 1, 0, 0)
with open(sys.argv[1], "wb") as f:
	f.write(header + symbol + strtab)
