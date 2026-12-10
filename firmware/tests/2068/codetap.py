#!/usr/bin/env python3
"""Append a CODE block to a TAP: codetap.py out.tap name start file.bin"""
import sys

def block(flag, body):
    data = bytes([flag]) + body
    x = 0
    for b in data:
        x ^= b
    data += bytes([x])
    return len(data).to_bytes(2, "little") + data

out, name, start, binfile = sys.argv[1], sys.argv[2], int(sys.argv[3]), sys.argv[4]
code = open(binfile, "rb").read()
header = bytes([3]) + name.encode()[:10].ljust(10) + len(code).to_bytes(2, "little") \
    + start.to_bytes(2, "little") + (32768).to_bytes(2, "little")
with open(out, "ab") as f:
    f.write(block(0x00, header) + block(0xFF, code))
print(f"{out}: CODE {name} {start},{len(code)}")
