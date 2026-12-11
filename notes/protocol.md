# Cloud Nine C989M lighting protocol

## Capture results (2026-12-11, vendor app under Wine via UHID proxy, notes/proxy_session1.log)
- Vendor lighting write is byte-identical in structure to the static analysis below (22 SETs).
- Reply = echo of command + status at data byte 3: 01 = ok, 00 = not ready yet, FF = error.
- `04 02` reply carries a 16-bit LE sum of all 0x480 payload bytes at data bytes 4–5 (e.g. 6c 8b = 0x8b6c);
  FF there means the payload was not (fully) accepted.
- Timing: with the app's 10 ms between SETs, ~40% of writes fail (04 02 -> FF), including exact
  replays of the vendor's own bytes. With 30 ms: 20/20 accepted. Use >= 30 ms.
- No idle GET before 04 18 (the app never does one).
- Confirmed on the keyboard: static colour applied; per-key map (Esc, F1, A, Enter, Num0 and the
  whole macro cluster); mode 9 animates.
- Macro cluster physical labels -> LED: M1=90 M2=18 M3=36 M4=54 M5=72 | M6=17 M7=35 M8=53 M9=71 M10=89
  (vendor XML calls them Select all/Copy/Paste/Cut/Fn and M1..M4/Light).
- UI sweep against a fake keyboard (notes/fake_session.log):
  * Mode IDs follow the app's effect list in COLUMN order (the .lan label order is wrong):
    1 Static, 2 Colorful, 3 Falling, 4 Glittering, 5 Breath, 6 Spectrum, 7 Volcano, 8 Scrolling,
    9 Rolling, 10 Pinwheel, 11 Explode, 12 Launch, 13 Ripples, 14 Flowing, 15 Sine wave, 16 Tilt,
    17 Shuttle, 18 Single on, 19 Single off, 20 (sent 0x80) User define.
  * Brightness (offset 9): UI boxes 1..5 -> 01..05; app default is 06.
  * Speed (offset 10): 9 UI boxes -> 01..09; app default 06.
  * Full spectrum checkbox -> offset 8 = 01.
  * Direction (offset 11): no UI for this device; always 00.
  * Choosing an effect and pressing Assign both send a full lighting write.
- Confirmed on the keyboard since: brightness range and persistence across replug (see the
  hardware check below). Still open: whether 04 F0 is the step that saves to the keyboard's
  storage.

# Static analysis

Source: Ghidra decompile of `DeviceDriver.exe` (Cloudnine-2.0.1.15 installer), made with the scripts in
`tools/ghidra/`. The decompiled output itself is not included.

## Transport (FUN_0045a540, hidapi-derived)
- Device selection: VID/PID from device.xml (0C45:8006), then only HID collections whose
  `HidP_GetCaps().FeatureReportByteLength == 0x41` → interface 0 (64-byte feature report, no report ID).
- Every packet: `HidD_SetFeature(report_id=0x00 + 64 data bytes)`.
- Short command (len 0x41): SetFeature, sleep 10 ms, read back with `IOCTL_HID_GET_FEATURE` (0xB0192).
  If reply data byte 3 == 0xFF → resend + read back once more.
- Bulk payload (len > 0x41): `(len >> 6) - 1` consecutive 64-byte SetFeature chunks, 10 ms apart, no read-back.
- Sleep(2) before each transaction.

## Command frame (64 data bytes)
`[0]=0x04 [1]=cmd [2]=arg (profile for some) ... [8]=chunk count for bulk writes`

| cmd | seen in | meaning (inferred) |
|---|---|---|
| 04 18 | start of every write transaction | begin / enter config |
| 04 13, [8]=0x12 | lighting write (FUN_00416660) | lighting data follows: 18 chunks (0x480 bytes) |
| 04 11 / 04 27, [8]=0x0a | key remap (layers 0/1) | keymap data follows: 10 chunks |
| 04 15, [8]=n | macros | macro data |
| 04 19 | macros | macro prep |
| 04 17 [2]=profile [8]=1 | profile/system setting | |
| 04 25 [8]=1 | smart wheel | |
| 04 02 | end of every transaction | end / apply |
| 04 F0 | after lighting + keymap writes | unknown (commit/reload?) |

No separate "live/preview" lighting command exists in the app: every UI change
re-sends the whole lighting block (`04 18`, `04 13`, 18 chunks, `04 02`, `04 F0`).

## Lighting payload (0x480 bytes sent; buffer 0x500)
### 0x000–0x13F: mode table, 20 × 16-byte entries (row order = mode 1..20)
| off | field (DB column) |
|---|---|
| 0 | mode id (1..20); user-defined (20 = 0x14) is written as 0x80 |
| 1,2,3 | R, G, B (byte2, byte3, byte4) |
| 8 | colortype: 0 = single colour, 1 = full spectrum |
| 9 | brightness + 1 (byte6) — for user-defined mode: brightness without +1 |
| 10 | speed + 1 (byte7) |
| 11 | direction (byte5): radio buttons → 0..3 |
| 14,15 | AA 55 |

### 0x200–0x43F: per-key colours, 144 × 4 bytes, indexed by LED number
`[0x80, R, G, B]` (unset slots are `80 00 00 00`). LED number = `light_index` from
KeyboardLayout.xml (LayoutK89M) / HID-usage→LED table FUN_0045b6e0. DB stores colour as COLORREF 0x00BBGGRR.

### 0x440–0x44F: copy of the currently selected mode entry (`sel=1`), bytes 14,15 = AA 55
(mode 0x14 again written as 0x80; this block is what makes that mode active.)

## Mode IDs — SUPERSEDED, see capture results above (list below is .lan label order, not IDs)
1 Static color, 2 Explode, 3 Colorful, 4 Launch, 5 Falling, 6 Ripples, 7 Glittering,
8 Flowing, 9 Breath, 10 Sine wave, 11 Spectrum, 12 Tilt, 13 Volcano, 14 Shuttle,
15 Scrolling, 16 Single on, 17 Rolling, 18 Single off, 19 Pinwheel, 20 User defined.
Defaults: brightness 5, speed 5, direction 0; colortype 0 for 1–6 and 20, else 1.
Default colours: 1 white, 2 cyan, 3 red, 4 yellow, 5 blue, others A0 20 F0.
User-defined default: W A S D white.

## Open questions for the capture (step 2)
- Slider ranges for brightness/speed (default 5 → sent as 6?).
- Meaning of 04 F0, and the read-back reply format.
- Whether lighting writes hit flash (wear concern for animated OpenRGB direct mode).
- Exact on-wire framing (report ID 0 prefix stripped by Linux hidraw?).

## Hardware brightness check (2026-12-11, user-observed)
- Entry byte 9 (wire value): 1 dim < 3 < 5 bright, visibly distinct steps.
- 6 (app default) not distinguishable from 5 -> treat 5 as max.
- 0 = LEDs off (app never sends it, keyboard accepts it, status 01).
- Driver: brightness range 0..5 on the wire (0 = off).
- Persistence: after unplug/replug the keyboard came back with the last written setting (static red),
  so every full write is stored on the keyboard (likely flash). Unknown whether 04 F0 is the "save" step.
- Speed (entry byte 10, wire value), Breath mode in green, user-observed: 9 = a steady, moderate
  breath; 1 = nothing visible in 15 s (extremely slow, or the cycle starts dark). Higher = faster,
  which matches OpenRGB's speed_min/speed_max order in the driver.

## Driver checks through OpenRGB (2026-12-11)
- Rate limit: 41 UpdateLEDs in 2 s (Custom mode) -> 3 keyboard writes, exactly 2.00 s apart,
  last one carrying the final colour. 10 identical frames afterwards -> no write (dedupe).
  Counted with the driver's debug log line ("Lighting written", visible with `-vv`).
- Custom mode brightness 100% / 50% / 20%: visibly dimmer at each step (user-observed).
- All 17 remaining effects (Colorful .. Reactive Off) shown via the CLI at speed 70%, colour
  00A0FF where supported: all looked right, Reactive/Reactive Off light on key press (user-observed).
- Replug recovery (udev + c989m-replug.service) and the nebula-drift gradient: pass.
