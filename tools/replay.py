#!/usr/bin/env python3
"""Replay feature-report SETs recorded by uhid_proxy.py (first transaction only), with the
app's timing and read-backs after 04-xx commands. usage: replay.py /dev/hidrawX proxy.log"""
import fcntl, os, sys, time
def _IOC(d, t, nr, size): return (d << 30) | (size << 16) | (ord(t) << 8) | nr
dev, logf = sys.argv[1], sys.argv[2]
sets = []
for l in open(logf):
    f = l.split()
    if len(f) > 6 and f[1] == "SET":
        sets.append(bytes.fromhex("".join(f[6:])))
# first transaction: from first 04 18 to the following 04 f0
start = next(i for i, p in enumerate(sets) if p[1:3] == b"\x04\x18")
end = next(i for i, p in enumerate(sets) if i > start and p[1:3] == b"\x04\xf0")
tx = sets[start:end + 1]
print(f"replaying {len(tx)} packets")
fd = os.open(dev, os.O_RDWR)
for p in tx:
    time.sleep(0.002)
    b = bytearray(p); fcntl.ioctl(fd, _IOC(3, 'H', 6, len(b)), b)
    time.sleep(0.010)
    if p[1] == 0x04:
        r = bytearray(65); fcntl.ioctl(fd, _IOC(3, 'H', 7, 65), r, True)
        print(f"  reply to {p[1:3].hex(' ')}: {bytes(r[:16]).hex(' ')}")
