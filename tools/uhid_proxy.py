#!/usr/bin/env python3
"""UHID logging proxy for the C989M feature-report interface.

Creates a virtual HID device (same VID/PID, 64-byte feature report, vendor usage so Wine's
winebus does not ignore it as a keyboard) and forwards every feature SET/GET unchanged to the
real interface-0 hidraw node, logging each one. Run as root inside the test VM only.

usage: uhid_proxy.py /dev/hidrawX logfile
       uhid_proxy.py --fake logfile   (no real device: reply like the keyboard does)
"""
import fcntl, os, select, struct, sys, time, glob

REAL, LOG = sys.argv[1], sys.argv[2]

UHID_DESTROY, UHID_START, UHID_STOP, UHID_OPEN, UHID_CLOSE, UHID_OUTPUT = 1, 2, 3, 4, 5, 6
UHID_GET_REPORT, UHID_GET_REPORT_REPLY, UHID_CREATE2 = 9, 10, 11
UHID_SET_REPORT, UHID_SET_REPORT_REPLY = 13, 14
FEATURE = 0
EV_SIZE = 4 + 4372

def _IOC(d, t, nr, size): return (d << 30) | (size << 16) | (ord(t) << 8) | nr
def SFEAT(n): return _IOC(3, 'H', 0x06, n)
def GFEAT(n): return _IOC(3, 'H', 0x07, n)

RD = bytes.fromhex("0600ff 0901 a101 1500 26ff00 7508 9540 0901 b102 c0".replace(" ", ""))

log = open(LOG, "a", buffering=1)
t0 = time.monotonic()
def L(s):
    line = f"{time.monotonic() - t0:9.3f} {s}"
    print(line); log.write(line + "\n")

FAKE = REAL == "--fake"
real = None if FAKE else os.open(REAL, os.O_RDWR)
fake = {"last": bytes(65), "sum": 0, "left": 0}
u = os.open("/dev/uhid", os.O_RDWR)

def send(ev):
    os.write(u, ev.ljust(EV_SIZE, b"\0"))

name = b"SONiX USB-Keyboard (proxy)".ljust(128, b"\0")
create = struct.pack("<I128s64s64sHHIIII", UHID_CREATE2, name, b"c989m-proxy".ljust(64, b"\0"),
                     b"".ljust(64, b"\0"), len(RD), 0x03, 0x0C45, 0x8006, 0x0182, 0) + RD
send(create)
L(f"created proxy -> {REAL}")

try:
    while True:
        select.select([u], [], [])
        ev = os.read(u, EV_SIZE)
        et = struct.unpack_from("<I", ev)[0]
        if et == UHID_GET_REPORT:
            rid, rnum, rtype = struct.unpack_from("<IBB", ev, 4)
            buf = bytearray(65); buf[0] = rnum
            err = 0
            if FAKE:
                buf[:] = fake["last"]
                buf[4] = 0x01
                if buf[1:3] == b"\x04\x02":
                    buf[5:7] = (fake["sum"] & 0xFFFF).to_bytes(2, "little")
            else:
                try:
                    fcntl.ioctl(real, GFEAT(len(buf)), buf, True)
                except OSError as e:
                    err = e.errno
            L(f"GET  rtype={rtype} rnum={rnum} err={err} {bytes(buf).hex(' ')}")
            send(struct.pack("<IIHH", UHID_GET_REPORT_REPLY, rid, err, len(buf)) + bytes(buf))
        elif et == UHID_SET_REPORT:
            rid, rnum, rtype, size = struct.unpack_from("<IBBH", ev, 4)
            data = bytearray(ev[12:12 + size])
            err = 0
            if FAKE:
                if fake["left"] > 0:  # bulk chunk announced by a previous 04 xx [8]=n
                    fake["left"] -= 1
                    fake["sum"] += sum(data[1:])
                elif data[1] == 0x04:
                    fake["last"] = bytes(data).ljust(65, b"\0")
                    if data[2] != 0x18 and data[2] not in (0x02, 0xF0):
                        fake["sum"] = 0
                        fake["left"] = data[9]
            else:
                try:
                    fcntl.ioctl(real, SFEAT(len(data)), data)
                except OSError as e:
                    err = e.errno
            L(f"SET  rtype={rtype} rnum={rnum} len={size} err={err} {bytes(data).hex(' ')}")
            send(struct.pack("<IIH", UHID_SET_REPORT_REPLY, rid, err))
        elif et == UHID_START:
            L("start")
            for d in glob.glob("/sys/class/hidraw/hidraw*"):
                if "c989m-proxy" in open(f"{d}/device/uevent").read():
                    os.chmod("/dev/" + os.path.basename(d), 0o666)
                    L(f"proxy node /dev/{os.path.basename(d)}")
        elif et == UHID_OUTPUT:
            L(f"OUTPUT (not forwarded) {ev[4:4+68].hex(' ')}")
        else:
            L(f"event {et}")
except KeyboardInterrupt:
    pass
finally:
    send(struct.pack("<I", UHID_DESTROY))
    L("destroyed")
