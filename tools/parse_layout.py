# Regex parser: vendor KeyboardLayout.xml has unescaped '<' in attributes.
import sys, re
text = open(sys.argv[1], encoding="utf-8", errors="replace").read()
attr = re.compile(r'(\w+)="([^"]*)"')
cur, layouts = None, {}
for line in text.splitlines():
    s = line.strip()
    m = re.match(r'<(Layout\w+)\s', s)
    if m:
        cur = m.group(1); layouts[cur] = []; continue
    if s.startswith("<key ") and cur:
        a = dict(attr.findall(s))
        layouts[cur].append((int(a["light_index"]), a.get("code"), a.get("name"),
                             int(a.get("rect_left", 0)), int(a.get("rect_top", 0)),
                             int(a.get("rect_width", 0)), int(a.get("rect_height", 0))))
for name, rows in layouts.items():
    rows.sort()
    li = [r[0] for r in rows]
    missing = sorted(set(range(1, max(li) + 1)) - set(li))
    print(f"# {name}: {len(rows)} keys, light_index {min(li)}..{max(li)}, dupes {sorted({x for x in li if li.count(x)>1})}, unused {missing}")
    for r in rows:
        print("%-10s %3d code=%-5s %-12s x=%4d y=%4d w=%3d h=%3d" % ((name,) + r))
