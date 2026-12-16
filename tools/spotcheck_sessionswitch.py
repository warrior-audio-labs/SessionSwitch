#!/usr/bin/env python3
"""Replica spot-checks for SessionSwitch frozen maths (Session Mod semantics)."""
import math
fails = []
def chk(name, cond):
    print(("PASS " if cond else "FAIL ") + name)
    if not cond: fails.append(name)

# Follow sequences (64 scenes)
def nxt(c, n=64): return (c + 1) % n
def prv(c, n=64): return (c + n - 1) % n
chk("next wraps 63->0", nxt(63) == 0)
chk("prev wraps 0->63", prv(0) == 63)
seq = [0]
for _ in range(4): seq.append(nxt(seq[-1]))
chk("next sequence 0..4", seq == [0,1,2,3,4])

# Scene Select CV zones: floor(v/10 * count) clamped
def scene_cv_idx(v, count):
    return max(0, min(count - 1, math.floor(v / 10 * count)))
chk("scene cv 0V -> scene1", scene_cv_idx(0, 16) == 0)
chk("scene cv 10V -> last", scene_cv_idx(10, 16) == 15)
chk("scene cv 5V 16sc -> scene9 (idx8)", scene_cv_idx(5, 16) == 8)
chk("scene cv negative clamps 0", scene_cv_idx(-3, 16) == 0)
chk("scene cv overrange clamps last", scene_cv_idx(12, 4) == 3)

# BPM CV: knob + clamp(v/10)*135 clamped 30..300
def eff_bpm(knob, cv):
    return max(30.0, min(300.0, knob + max(-1.0, min(1.0, cv/10)) * 135.0))
chk("bpm cv 0 = knob", eff_bpm(120, 0) == 120)
chk("bpm cv +10V = +135", eff_bpm(120, 10) == 255)
chk("bpm cv -10V clamps 30", eff_bpm(120, -10) == 30)
chk("bpm knob300 +cv clamps 300", eff_bpm(300, 10) == 300)

# Internal clock pulses per second: bpm/60 * cpb/4
def pps(bpm, cpb): return bpm/60 * cpb/4
chk("120bpm 16cpb = 8 pulses/s (16ths)", pps(120, 16) == 8)
chk("120bpm 4cpb = 2 pulses/s (quarters)", pps(120, 4) == 2)

# Bar completion: cpb clocks per bar, barsInScene vs length (follow held sticks at len)
def simulate(length, cpb, clocks, follow=True):
    bar_count, bars = 0, 0
    advances = 0
    for _ in range(clocks):
        bar_count += 1
        if bar_count >= cpb:
            bar_count = 0
            bars += 1
            if bars >= length:
                if follow:
                    advances += 1
                    bars = 0
                else:
                    bars = length
    return advances, bars
chk("8 bars at 16cpb over 128 clocks -> 1 advance", simulate(8, 16, 128) == (1, 0))
chk("follow held sticks at length", simulate(8, 16, 200, follow=False) == (0, 8))
chk("1-bar scene advances each bar", simulate(1, 16, 48) == (3, 0))

# De-click gain coeff tau=5ms at 48k
coeff = 1 - math.exp(-1/(0.005*48000))
chk("gain coeff 48k ~0.00416", abs(coeff - 0.004158) < 1e-5)
g = 0.0
for _ in range(240): g += (1-g)*coeff
chk("gain ~63% after 5ms", abs(g - 0.632) < 0.01)
for _ in range(240*8): g += (1-g)*coeff
chk("gain ~98% after 45ms", g > 0.98)

# Random range clamp/swap
def rand_range(a, b, sc):
    a = max(0, min(sc-1, a)); b = max(0, min(sc-1, b))
    return (min(a,b), max(a,b))
chk("random range swaps inverted", rand_range(10, 3, 64) == (3, 10))
chk("random range clamps to count", rand_range(0, 63, 16) == (0, 15))

print("FAILURES:", fails if fails else "none")
raise SystemExit(1 if fails else 0)
