#!/usr/bin/env python3
"""Generate res/SessionSwitch.svg from frozen panel bands (720x380)."""
import pathlib

PX_W, PX_H = 720.0, 380.0
MM_W, MM_H = 243.8, 128.5
FX, FY = MM_W / PX_W, MM_H / PX_H

def text(x_px, y_px, s, size=2.0, anchor="middle", bold=False, fill="#d7dde2"):
    w = ' font-weight="bold"' if bold else ""
    return (f'<text x="{x_px * FX:.2f}" y="{y_px * FY:.2f}" font-family="Arial, sans-serif" '
            f'font-size="{size}" fill="{fill}" text-anchor="{anchor}"{w}>{s}</text>')

parts = [f'<svg xmlns="http://www.w3.org/2000/svg" width="{MM_W}mm" height="{MM_H}mm" viewBox="0 0 {MM_W} {MM_H}">',
         f'<rect width="{MM_W}" height="{MM_H}" fill="#1f2630"/>',
         f'<rect x="0.3" y="0.3" width="{MM_W - 0.6:.1f}" height="{MM_H - 0.6:.1f}" fill="none" stroke="#4a5560"/>',
         text(PX_W / 2, 14, "Session Switch", size=4, bold=True, fill="#f0f0f0")]

for x, lab in [(40, "Run"), (95, "Clock Src"), (150, "BPM"), (205, "Clks/Bar"), (260, "Reset"), (315, "Follow On")]:
    parts.append(text(x, 20, lab, size=1.8))
for x, lab in [(60, "Scene Count"), (140, "Selected"), (220, "Active")]:
    parts.append(text(x, 64, lab, size=1.8))
for x, lab in [(60, "Length"), (140, "Follow"), (220, "Target"), (300, "Rand Start"), (380, "Rand End")]:
    parts.append(text(x, 107, lab, size=1.8))
for i in range(8):
    parts.append(text(35 + i * 40, 152, f"G{i+1}", size=1.8))
for x, lab in [(30, "Clock"), (64, "Run"), (98, "Reset"), (132, "Scene Sel CV"), (166, "BPM CV"), (200, "Follow CV")]:
    parts.append(text(x, 187, lab, size=1.5))
for i in range(8):
    parts.append(text(240 + i * 34, 187, f"G{i+1} In", size=1.5))
for x, lab in [(30, "Clock"), (64, "Run"), (98, "Reset")]:
    parts.append(text(x, 268, lab, size=1.5))
for i in range(8):
    parts.append(text(140 + i * 34, 268, f"G{i+1} Out", size=1.5))

parts.append("</svg>")
out = pathlib.Path(__file__).resolve().parent.parent / "res" / "SessionSwitch.svg"
out.write_text("\n".join(parts) + "\n")
print("wrote", out)
