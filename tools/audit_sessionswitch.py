#!/usr/bin/env python3
"""Panel audit for SessionSwitch: bounds, overlaps, strict (y,x) creation
order for explicit widgets, loop expansions, counts, tokens, labels, manifest."""
import itertools, json, pathlib, re, sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
cpp = (ROOT / "src" / "SessionSwitch.cpp").read_text()
svg = (ROOT / "res" / "SessionSwitch.svg").read_text()
fail = []
W, H = 720, 380

pat = re.compile(r"add(Param|Input|Output)\(create(?:Param|Input|Output)Centered<[^>]+>\(Vec\((\d+(?:\.\d*)?)f, (\d+(?:\.\d*)?)f\), module, SessionSwitch::(\w+)(?: \+ i)?\)\)")
widgets = []
for kind, xs, ys, ident in pat.findall(cpp):
    x, y = float(xs), float(ys)
    r = 14 if kind == "Param" else 11
    if ident in ("RUN_SWITCH_PARAM", "RESET_BUTTON_PARAM", "FOLLOW_ENABLED_SWITCH_PARAM") or ident.startswith("GROUP") and ident.endswith("ENABLE_PARAM"):
        r = 11
    widgets.append((ident, x, y, r, kind))

explicitKeys = [(y, x) for _l, x, y, _r, _k in widgets]
if explicitKeys != sorted(explicitKeys):
    fail.append("explicit widget creation order is not strict (y,x)")

if "GROUP1_ENABLE_PARAM + i" in cpp:
    for i in range(8):
        widgets.append((f"GEN_{i+1}", 35 + i * 40, 168, 11, "Param"))
if "GROUP1_INPUT + i" in cpp:
    for i in range(8):
        widgets.append((f"GIN_{i+1}", 240 + i * 34, 205, 11, "Input"))
if "GROUP1_OUTPUT + i" in cpp:
    for i in range(8):
        widgets.append((f"GOUT_{i+1}", 140 + i * 34, 285, 11, "Output"))

if len(widgets) != 47:
    fail.append(f"widget count {len(widgets)} != 47 (22 params + 14 inputs + 11 outputs)")

for lab, x, y, r, kind in widgets:
    if x - r < 0 or x + r > W or y - r < 0 or y + r > H:
        fail.append(f"OOB {lab} ({x},{y}) r{r}")
for a, b in itertools.combinations(widgets, 2):
    if abs(a[1] - b[1]) < a[3] + b[3] and abs(a[2] - b[2]) < a[3] + b[3]:
        fail.append(f"OVERLAP {a[0]} / {b[0]}")

for tok in ["RUN_SWITCH_PARAM", "ACTIVE_SCENE_PARAM", "GROUP8_ENABLE_PARAM", "GROUP8_OUTPUT",
            "advanceScene", "onClockTick", "dataToJson", "syncEditorFromScene", "Reset Active Scene", "Select Active Scene"]:
    if tok not in cpp:
        fail.append(f"missing token {tok}")

for lab in ["Session Switch", "BPM", "Follow", "G1 In", "G1 Out"]:
    if lab not in svg:
        fail.append(f"SVG label missing {lab}")

man = json.loads((ROOT / "plugin.json").read_text())
if man.get("version") != "2.0.0" or man.get("slug") != "SessionSwitch" or len(man.get("modules", [])) != 1:
    fail.append(f"manifest {man.get('slug')} {man.get('version')}")

if fail:
    print("AUDIT FAIL:")
    for f in fail:
        print(" -", f)
    sys.exit(1)
print(f"AUDIT CLEAN: {len(widgets)} widgets in {W}x{H}, bounds/overlaps/order/counts/tokens/labels OK")
