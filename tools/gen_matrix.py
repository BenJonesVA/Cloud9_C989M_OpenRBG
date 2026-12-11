# Build the OpenRGB LED table + matrix map for the C989M from notes/led_map.txt (LayoutK89M).
import re, sys
PHYS = {90: "M1", 18: "M2", 36: "M3", 54: "M4", 72: "M5",
        17: "M6", 35: "M7", 53: "M8", 71: "M9", 89: "M10"}   # confirmed on hardware
RENAME = {"~": "`", "\\|": "\\", "<": ",", ">": ".", "?": "/", "BKS": "Backspace",
          "Caps": "Caps Lock", "PrtSc": "Print Screen", "ScrLk": "Scroll Lock",
          "PgUp": "Page Up", "PgDn": "Page Down", "Del": "Delete",
          "Num": "Num Lock", "App": "Menu", "Win": "Left Windows",
          "↑": "Up Arrow", "↓": "Down Arrow", "←": "Left Arrow", "→": "Right Arrow",
          "Light": "Light"}
rows = []
pat = re.compile(r"^LayoutK89M\s+(\d+) code=(\S+)\s+(.+?)\s+x=\s*(-?\d+) y=\s*(-?\d+) w=\s*(\d+) h=\s*(\d+)")
for line in open(sys.argv[1], encoding="utf-8"):
    m = pat.match(line)
    if m:
        idx, code, name, x, y, w, h = m.groups()
        rows.append([int(idx), name.strip(), int(x), int(y), int(w), int(h)])
ys = sorted({r[3] for r in rows})
def rowof(y):  # bin by 52 px pitch
    return round((y - min(ys)) / 52)
NUMPAD = set(range(32, 35)) | {50, 51, 52, 68, 69, 70, 86, 87, 88, 104, 105, 106, 122, 123}
leds = []
for idx, name, x, y, w, h in rows:
    if idx in PHYS: n = PHYS[idx]
    elif idx in NUMPAD:
        n = {"Num": "Num Lock", "Enter": "Enter", ".": "."}.get(name, name)
        n = "Number Pad " + n
    else:
        n = RENAME.get(name, name)
        if n in ("Shift", "Ctrl", "Alt", "Fn"):
            n = ("Left " if x < 600 else "Right ") + n
        if n == "Enter": n = "Enter"
        if n == "Space": pass
    if n == "Right Fn": n = "Fn"
    if name == "Left Space": n = "Left Space"
    if name == "Right Space": n = "Right Space"
    leds.append((idx, n, rowof(y), (x + w / 2)))
nrows = max(l[2] for l in leds) + 1
# columns: key centre on the 52 px key pitch (no collisions for this layout)
raw = {l[0]: round((l[3] - 27) / 52) for l in leds}
used = list(range(max(raw.values()) + 1))
cmap = {c: c for c in used}
grid = {}
for idx, n, r, cx in leds:
    c = cmap[raw[idx]]
    assert (r, c) not in grid, (idx, n, grid.get((r, c)))
    grid[(r, c)] = idx
ncols = len(used)
order = sorted(leds, key=lambda l: (l[2], l[3]))
pos = {l[0]: i for i, l in enumerate(order)}
print(f"// {len(order)} LEDs, matrix {nrows}x{ncols}")
print("static const c989m_led c989m_leds[] =\n{")
for idx, n, r, cx in order:
    q = n.replace("\\", "\\\\")
    print(f'    {{ {idx:3d}, "Key: {q}" }},')
print("};\n")
print(f"static unsigned int c989m_matrix[{nrows}][{ncols}] =\n{{")
for r in range(nrows):
    cells = ["%3s" % (pos[grid[(r, c)]] if (r, c) in grid else "NA") for c in range(ncols)]
    print("    { " + ", ".join(cells) + " },")
print("};")
