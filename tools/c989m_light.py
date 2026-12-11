#!/usr/bin/env python3
"""Cloud Nine C989M lighting test tool (protocol from static analysis, see notes/protocol.md).

Default is a dry run that only prints the packets. --send writes them to the keyboard.
Only the lighting transaction the vendor app uses is implemented:
  04 18 | 04 13 (.. [8]=0x12) | 18 x 64-byte lighting chunks | 04 02 | 04 F0
"""
import argparse, fcntl, glob, os, sys, time

VID, PID = 0x0C45, 0x8006
REPORT_LEN = 64

# hidraw ioctls (linux/hidraw.h)
def _IOC(d, t, nr, size): return (d << 30) | (size << 16) | (ord(t) << 8) | nr
def HIDIOCSFEATURE(n): return _IOC(3, 'H', 0x06, n)
def HIDIOCGFEATURE(n): return _IOC(3, 'H', 0x07, n)

MODES = ["Static color", "Colorful", "Falling", "Glittering", "Breath", "Spectrum", "Volcano",
         "Scrolling", "Rolling", "Pinwheel", "Explode", "Launch", "Ripples", "Flowing", "Sine wave",
         "Tilt", "Shuttle", "Single on", "Single off", "User defined"]
CUSTOM = 20


def find_device():
    """Interface 0 of 0c45:8006 named SONiX USB-Keyboard with a 64-byte, no-ID feature report."""
    hits = []
    for d in glob.glob("/sys/class/hidraw/hidraw*"):
        try:
            ue = open(f"{d}/device/uevent").read()
            rd = open(f"{d}/device/report_descriptor", "rb").read()
        except OSError:
            continue
        if f"HID_ID=0003:{VID:08X}:{PID:08X}" not in ue or "SONiX USB-Keyboard" not in ue:
            continue
        # .../1-11.3.3.4:1.0/0003:0C45:8006.0007 -> USB interface dir "1-11.3.3.4:1.0" -> "1.0"
        intf = os.path.basename(os.path.dirname(os.path.realpath(f"{d}/device"))).split(":")[-1]
        feat64 = bytes.fromhex("9540 7508 b102".replace(" ", "")) in rd
        if intf.endswith(".0") and feat64:
            hits.append("/dev/" + os.path.basename(d))
    if len(hits) != 1:
        sys.exit(f"expected exactly one matching interface, found {hits}")
    return hits[0]


def mode_entry(mode, rgb=(0, 0, 0), colortype=0, brightness=5, speed=5, direction=0):
    e = bytearray(16)
    if mode == CUSTOM:
        e[0] = 0x80
        e[9] = brightness  # app writes custom-mode brightness without +1
    else:
        e[0] = mode
        e[1:4] = bytes(rgb)
        e[8] = colortype
        e[9] = brightness + 1
        e[10] = speed + 1
        e[11] = direction
    e[14:16] = b"\xaa\x55"
    return e


DEFAULT_RGB = {1: (255, 255, 255), 2: (0, 255, 255), 3: (255, 0, 0), 4: (255, 255, 0), 5: (0, 0, 255)}


def lighting_block(sel_mode, sel_rgb, brightness, speed, direction, colortype, keys):
    buf = bytearray(0x480)
    entries = {}
    for m in range(1, 21):
        ct = 0 if (m <= 6 or m == CUSTOM) else 1
        e = mode_entry(m, DEFAULT_RGB.get(m, (0xA0, 0x20, 0xF0)), ct)
        if m == sel_mode:
            e = mode_entry(m, sel_rgb, colortype, brightness, speed, direction)
        entries[m] = e
        buf[(m - 1) * 16:(m - 1) * 16 + 16] = e
    for i in range(144):
        r, g, b = keys.get(i, (0, 0, 0))
        buf[0x200 + i * 4:0x204 + i * 4] = bytes((0x80, r, g, b))
    buf[0x440:0x450] = entries[sel_mode]
    return buf


def cmd(c, b2=0, b8=0):
    p = bytearray(REPORT_LEN)
    p[0], p[1], p[2], p[8] = 0x04, c, b2, b8
    return p


def transaction(block):
    """Returns list of (kind, 64-byte packet); kind 'cmd' gets a read-back like the app."""
    out = [("cmd", cmd(0x18)), ("cmd", cmd(0x13, b8=len(block) // 64))]
    out += [("data", block[i:i + 64]) for i in range(0, len(block), 64)]
    out += [("cmd", cmd(0x02)), ("cmd", cmd(0xF0))]
    return out


def set_feature(fd, data):
    buf = bytearray(b"\x00" + bytes(data))
    fcntl.ioctl(fd, HIDIOCSFEATURE(len(buf)), buf)


def get_feature(fd):
    buf = bytearray(1 + REPORT_LEN)
    n = fcntl.ioctl(fd, HIDIOCGFEATURE(len(buf)), buf, True)
    return bytes(buf)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--mode", type=int, default=1, help="1..20 (%s)" % ", ".join(f"{i+1}={n}" for i, n in enumerate(MODES)))
    ap.add_argument("--rgb", default="ff0000", help="hex RRGGBB")
    ap.add_argument("--brightness", type=int, default=5)
    ap.add_argument("--speed", type=int, default=5)
    ap.add_argument("--direction", type=int, default=0)
    ap.add_argument("--spectrum", action="store_true", help="colortype=1")
    ap.add_argument("--key", action="append", default=[], help="custom mode: LED=RRGGBB (repeatable)")
    ap.add_argument("--probe", action="store_true", help="only read the feature report, send nothing")
    ap.add_argument("--send", action="store_true", help="actually write to the keyboard")
    ap.add_argument("--delay", type=float, default=30, help="ms after each SET (app uses 10, which fails ~40%% of the time)")
    ap.add_argument("--poll", action="store_true", help="after a command, re-read until status != 0 (max 500 ms)")
    a = ap.parse_args()

    rgb = tuple(bytes.fromhex(a.rgb))
    keys = {int(k.split("=")[0]): tuple(bytes.fromhex(k.split("=")[1])) for k in a.key}
    block = lighting_block(a.mode, rgb, a.brightness, a.speed, a.direction, int(a.spectrum), keys)
    tx = transaction(block)

    if a.probe or a.send:
        dev = find_device()
        print("device:", dev)
        fd = os.open(dev, os.O_RDWR)
        if a.probe:
            print("feature read (idle):", get_feature(fd).hex(" "))
            return
    for kind, p in tx:
        print(f"{kind:4} {p.hex(' ')}")
    if not a.send:
        print("(dry run, nothing sent)")
        return
    for kind, p in tx:
        time.sleep(0.002)
        set_feature(fd, p)
        time.sleep(a.delay / 1000)
        if kind == "cmd":
            r = get_feature(fd)
            t = time.monotonic()
            while a.poll and r[4] == 0x00 and time.monotonic() - t < 0.5:
                time.sleep(0.005); r = get_feature(fd)
            waited = (time.monotonic() - t) * 1000
            print(f"  reply to {p[:2].hex(' ')}: {r[:16].hex(' ')}" + (f"  (+{waited:.0f} ms)" if a.poll else ""))
            if r[4] == 0xFF:  # app: data byte 3 == 0xFF -> resend once
                set_feature(fd, p); time.sleep(0.010)
                print("  resent, reply:", get_feature(fd)[:16].hex(" "))
    print("sent")


if __name__ == "__main__":
    main()
