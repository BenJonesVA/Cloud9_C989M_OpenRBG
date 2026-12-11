# Cloud Nine C989M OpenRGB driver

An [OpenRGB](https://openrgb.org) driver for the **Cloud Nine C989M** keyboard
(SONiX `0c45:8006`, firmware 1.82), with the reverse-engineered lighting protocol
and the tools used to work it out.

The vendor only ships a Windows app. This project lets you control the keyboard's
lighting on Linux through OpenRGB.

> **Status: working.** The OpenRGB driver in `driver/` has been tested on the keyboard
> (detection, every effect, brightness, per-key colours over the OpenRGB SDK, the write
> rate limit, and recovery after a replug). Not yet submitted upstream.

## What works

- All 20 built-in effects: Static, Colorful, Falling, Glittering, Breath, Spectrum, Volcano,
  Scrolling, Rolling, Pinwheel, Explode, Launch, Ripples, Flowing, Sine wave, Tilt, Shuttle,
  Single on, Single off, and User defined (per-key colour)
- Per-key colours, including the macro keys M1–M10
- Brightness (0–5, where 0 = off), speed (1–9, higher is faster; 1 is very slow), and a single
  colour or the full spectrum
- Settings are saved to the keyboard and survive unplugging it

### Limitations

- **No Direct mode.** The keyboard saves every lighting change, and a full write takes about a
  second. The driver skips writes that change nothing and waits at least 2 seconds between
  writes, to avoid wearing out the keyboard's storage. Don't drive Custom mode with fast
  animations.
- Only lighting is implemented. Key remapping, macros and profiles are not.

## Installing

### 1. Build OpenRGB with the driver

```sh
git clone https://gitlab.com/CalcProgrammer1/OpenRGB.git
mkdir -p OpenRGB/Controllers/CloudNineKeyboardController
cp driver/* OpenRGB/Controllers/CloudNineKeyboardController/
cd OpenRGB
mkdir build && cd build
qmake ../OpenRGB.pro
make -j"$(nproc)"
```

OpenRGB's build picks up every folder under `Controllers/` automatically, so no other files
need changing. See OpenRGB's own docs for build dependencies. The driver was written against
upstream commit `8e16de2` (2026-10-16).

### 2. Give your user access to the keyboard

```sh
sudo cp tools/61-cloudnine-c989m.rules /etc/udev/rules.d/
sudo udevadm control --reload-rules && sudo udevadm trigger
```

Then unplug the keyboard and plug it back in. The keyboard shows up in OpenRGB as **Cloud Nine C989M**.

Detection is strict, because other Sonix keyboards reuse the generic `0c45:8006` ID: the driver
only attaches to interface 0 when the USB strings are `SONiX` / `USB-Keyboard` and the HID
report descriptor matches this keyboard's byte for byte.

### 3. Optional: recover after a replug

This OpenRGB build has no HID hot-plug support. After the keyboard is unplugged and plugged back
in, OpenRGB keeps a handle to the old device and lighting writes fail until it restarts. The
udev rule's second part starts `tools/c989m-replug.service` (a systemd **user** unit) when the
lighting interface appears, which restarts the OpenRGB server:

```sh
cp tools/c989m-replug.service ~/.config/systemd/user/
systemctl --user daemon-reload
```

Edit its `ExecStart` line to match the names of your own OpenRGB services. If you don't
want this, delete the last two lines of the udev rule.

## Protocol summary

The full write-up is in [`notes/protocol.md`](notes/protocol.md).

- Lighting goes over **interface 0**, using 64-byte HID feature reports with no report ID.
- A lighting update is one transaction:
  `04 18` (begin) → `04 13` (header, `[8]=0x12`) → 18 × 64-byte data chunks (0x480 bytes) →
  `04 02` (end, the reply carries a 16-bit checksum) → `04 F0`.
- The 0x480-byte payload holds:
  - `0x000`: a table of 20 effects, 16 bytes each (mode, RGB, colour type, brightness, speed)
  - `0x200`: 144 per-key colour slots `[0x80, R, G, B]`, indexed by LED number
  - `0x440`: a copy of the active effect's entry
- Wait **at least 30 ms** between packets. The vendor app uses 10 ms, and about 40% of its
  writes fail on this keyboard.

## Repository layout

| Path | Contents |
|---|---|
| `driver/` | OpenRGB controller (C++). Copy it to `Controllers/CloudNineKeyboardController/` |
| `notes/protocol.md` | Protocol documentation and hardware findings |
| `notes/led_map.txt` | Key → LED index map, taken from the vendor's layout file |
| `notes/*.log`, `notes/*.pcapng` | Captures of the vendor app (run under Wine) talking to the keyboard: proxy logs and USB control transfers only, no keystrokes |
| `tools/c989m_light.py` | Standalone lighting tool. It only prints packets unless you pass `--send` |
| `tools/uhid_proxy.py` | Virtual HID device that logs and forwards the vendor app's traffic |
| `tools/replay.py`, `tools/sel_entries.py` | Replay and analyse the proxy logs |
| `tools/parse_layout.py`, `tools/gen_matrix.py` | Build the LED map and OpenRGB matrix from the vendor layout |
| `tools/ghidra/` | Ghidra headless scripts used for the static analysis |
| `tools/61-cloudnine-c989m.rules` | udev rule for access without root, and the replug trigger |
| `tools/c989m-replug.service` | systemd user unit that restarts OpenRGB after a replug |

### Testing without OpenRGB

```sh
# Print the packets only (dry run)
python3 tools/c989m_light.py --mode 1 --rgb 00ff00
# Write static green to the keyboard
python3 tools/c989m_light.py --mode 1 --rgb 00ff00 --send
# Per-key colours (User defined mode); LED numbers are in notes/led_map.txt
python3 tools/c989m_light.py --mode 20 --key 1=ff0000 --key 90=0000ff --send
```

## How it was reverse-engineered

1. The vendor installer was unpacked. The keyboard layout and LED indices came from its
   `KeyboardLayout.xml`.
2. Ghidra was used to decompile `DeviceDriver.exe` and find the HID transport and the
   lighting payload format.
3. The vendor app was run under Wine in a VM, with `uhid_proxy.py` sitting between it and the
   real keyboard. This logged every feature report the app sent, and a fake-keyboard mode
   mapped each UI control to its bytes.
4. The findings were confirmed on the keyboard with `c989m_light.py`.

This repository does not include any vendor software: no installers, extracted files or
decompiled code.

## Safety

- Nothing here touches firmware. The vendor's firmware updater was never run or analysed.
- The driver only sends the lighting transaction that the vendor app was seen sending.

## Disclaimer

This project is not affiliated with or endorsed by Cloud Nine or SONiX. Use it at your own risk.

## License

The OpenRGB driver in `driver/` is licensed under **GPL-2.0-or-later**, the same as OpenRGB.
