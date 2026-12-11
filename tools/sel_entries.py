#!/usr/bin/env python3
"""Print the selected-mode entry (payload 0x440) of each lighting write in a uhid_proxy log."""
import sys
sets = [bytes.fromhex("".join(l.split()[6:]))[1:] for l in open(sys.argv[1]) if " SET " in l]
label = sys.argv[2:] or []
n = 0
for i, p in enumerate(sets):
    if p[:2] == b"\x04\x13" and p[8] == 0x12:
        block = b"".join(sets[i + 1:i + 19])
        e = block[0x440:0x450]
        tag = label[n] if n < len(label) else ""
        print(f"{n:2} {tag:14} sel={e.hex(' ')}")
        n += 1
