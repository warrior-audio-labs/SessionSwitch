# Session Switch — Control Spec (frozen build contract)

Frozen 2026-12-15 from owner-locked design session. Manifest
version 2.0.0 (Rack ABI major gate) at first build. Owner
long description supplied and corrected 2026-12-15 (README.md);
manifest description approved 2026-12-15 (README.md).
Transport/scene semantics inherited from Session Mod
(`Session Mod/src/SessionMod.cpp`); deviations are listed in
the Design Spec and §Engine rules below.

## Panel format

Focused editor, 720 × 380 (SVG 243.8 × 128.5 mm). Creation
order = strict (y, x). Knobs/selectors r14, switches/buttons/
jacks r11. Exact utility-jack x positions pinned in
Implementation Phase 5 under panel audit; bands are binding.

## Parameters (22, config order = enum order, append-only forever)

Transport:
1. RUN_SWITCH (CKSS latching, "Run", Off/On, default Off)
2. CLOCK_SOURCE_SELECTOR (snap, "Clock Source": Internal/External, default Internal)
3. BPM_KNOB (30–300, default 120, unit " BPM"; quantity speaks effective BPM incl. BPM CV)
4. CLOCKS_PER_BAR_KNOB (snap 1–16, default 16, "Clocks per Bar")
5. RESET_BUTTON (momentary "Reset")
6. FOLLOW_ENABLED_SWITCH (CKSS, "Follow Actions Enabled", default On)

Scene global:
7. SCENE_COUNT (snap 1–64, default 16)
8. SELECTED_SCENE (snap 0–63, display +1)
9. ACTIVE_SCENE (snap 0–63, display +1)

Scene editor (synced from Selected Scene; Session Mod pattern):
10. SCENE_LENGTH (snap 1–64 bars, default 8)
11. FOLLOW_ACTION (Next/Previous/Repeat/Stop/Jump to Scene/Random Scene, default Next)
12. FOLLOW_TARGET (snap scene display +1)
13. RANDOM_START (snap scene display +1)
14. RANDOM_END (snap scene display +1)
15.–22. GROUP1_ENABLE … GROUP8_ENABLE (CKSS "Scene Group N Enabled", default On)

## Inputs (14) / Outputs (11)

Inputs: CLOCK_INPUT, RUN_INPUT, RESET_INPUT,
SCENE_SELECT_CV_INPUT, BPM_CV_INPUT, FOLLOW_ENABLE_CV_INPUT,
GROUP1_INPUT … GROUP8_INPUT.
Outputs: CLOCK_OUTPUT, RUN_OUTPUT, RESET_OUTPUT,
GROUP1_OUTPUT … GROUP8_OUTPUT. No lights.

## Panel bands

- Strip y=38: Run x40; Clock Source x95; BPM x150;
  Clocks/Bar x205; Reset button x260; Follow Enabled x315.
- Scene row y=82: Scene Count x60; Selected Scene x140;
  Active Scene x220.
- Scene settings row y=125: Length x60; Follow Action x140;
  Follow Target x220; Random Start x300; Random End x380.
- Group enables row y=168: G1–G8 switches x=35+i·40.
- Inputs row y=205: Clock, Run, Reset, Scene Select CV,
  BPM CV, Follow Enable CV (x ascending, utility group),
  then Group 1–8 Inputs continuing the row.
- Outputs row y=285: Clock, Run, Reset, then Group 1–8
  Outputs continuing the row.

## Engine rules (builder freezes)

- All inputs sanitised (finite-clamped); outputs clamped
  ±10 V. Audio-rate work allocation-free (fixed 8×16 channel
  loops; no per-sample heap).
- **Transport:** replicates Session Mod: Run switch is
  authoritative, Run Input toggles it (edge), Follow Stop
  clears it; internal clock generated at BPM × Clocks per
  Bar; External source takes ticks from Clock Input (edge
  detector tracked while Internal to avoid spurious ticks);
  Reset (button edge or Reset Input edge) resets bar/clock
  counters and restarts the active scene. Clock/Run/Reset
  outputs follow Session Mod semantics.
- **Scenes:** bar counting in clocks; at scene-length
  completion, if follow actions enabled (panel switch, or
  Follow Enable CV while patched: ≥1 V allowed, <1 V held),
  perform the scene's follow action (Next/Previous wrap,
  Repeat restarts, Stop stops transport and clears Run,
  Jump to Follow Target, Random Scene uniform in
  Random Start..End clamped to scene count).
- **Scene Select CV:** while patched, stepped voltage
  `floor(v/10 × sceneCount)` clamped sets Active Scene
  directly (Session Mod formula), regardless of transport.
- **BPM CV:** additive `(v/10 clamped −1..1) × 135` BPM on
  the knob value, clamped 30–300; BPM quantity displays the
  effective BPM while patched.
- **Group pass-through:** per group gain g with target
  `running && scenes[active].groupEnabled[g] ? 1 : 0`;
  one-pole smoothing τ = 5 ms (`g += (t−g)·(1−exp(−1/(0.005·sr)))`).
  Output channels = input channels when patched (1 when
  unpatched, value 0); each channel out = in × g.
  Disabled/stopped groups therefore fade to exact silence.
- **Editor sync:** per Session Mod focused-editor pattern —
  when Selected Scene changes, editor params load from it;
  every sample editor params write back to it. Scene Count
  clamps Selected/Active into range.

## JSON persistence

`scenes[64]`: {lengthBars, followAction, followTarget,
randomStart, randomEnd, groupEnabled[8]}. Params persist via
Rack. Runtime counters/clock phase not persisted. Strict
sanitise/clamp on load; unknown keys ignored. This JSON is
the complete cross-machine carrier — patches move setlists
with no sidecar mechanism (owner decision).

## Defaults

Scenes: length 8, Follow Next, target next scene (wrap),
random range Scenes 1–16, all groups On. Transport: BPM 120,
Clocks per Bar 16, Internal clock, Follow Enabled On, Run Off.

## Context menu

Copy Selected Scene Settings to All Scenes; Reset Selected
Scene; Reset Active Scene; Reset All Scenes to Defaults;
Select Active Scene. Stored-scene changes are single
history ModuleChanges (Session Mod `withSceneHistory`
pattern); Select Active Scene only sets the Selected param.
