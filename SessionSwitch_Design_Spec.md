# Session Switch — Design Spec

Owner name/slug: **Session Switch** (`SessionSwitch`).
Owner description: supplied by dictation 2026-12-15, corrected
with owner approval; full text in `README.md`. Locked wording
must not be altered beyond approved corrections. Manifest description: "Accessible compact scene switcher: eight group pass-throughs switched by scenes with follow actions."

Compact scene-switching module for RackAccess: the switching
core of Session Mod, standalone. Eight group pass-through
channels are switched by a 1–64 scene system with follow
actions, driven by Session Mod's full transport. No sequence
sources, no assignable modulation outputs, no Burst, no
Scene CV — switching only.

## Structure (owner decisions 2026-12-15)

- **Groups 1–8:** each group has one Input and one Output.
  Group N Input passes to Group N Output when group N is
  enabled in the active scene; otherwise the output is
  silence (0 V). Signals may be audio, CV, or gates.
  Mono cables behave as mono; polyphonic cables (up to
  16 channels) pass or mute transparently as a whole —
  channel count is a cable property, no extra controls.
  Scene-change and enable/disable transitions are de-click
  smoothed (builder freeze: ~5 ms one-pole gain).
  When transport is stopped, all group outputs are silent
  regardless of scene enables (Session Mod group-gate
  behaviour); scene selection still changes while stopped
  and takes effect on resume.
- **Transport (full Session Mod carry-over):** internal BPM
  (30–300), Clock Source selector (Internal/External),
  Clock Input, Run Input, latching Run switch (authoritative;
  Run Input toggles it), Reset Input, panel Reset button,
  Clocks per Bar, and Clock/Run/Reset outputs. Behaviour
  matches Session Mod (`SessionMod.cpp` transport section)
  unless stated below.
- **Scenes:** configurable count 1–64, default 16. Separate
  Selected Scene (being edited) and Active Scene (playing)
  selectors, as in Session Mod. Per scene, stored settings
  are only:
  - Scene length in bars (1–64, default 8)
  - Follow action: Next / Previous / Repeat / Stop /
    Jump to Scene / Random Scene, with Follow Target and
    Random Range Start/End (Session Mod semantics verbatim)
  - Group 1–8 enables (default all On)
  Explicitly **not** carried over: Sequence Select, Mod Gate,
  Burst on Scene Start, Scene CV value, assignable outputs.
- **Scene/modulation CV inputs (Session Mod carry-overs):**
  Scene Select CV (stepped 0–10 V across the scene count,
  direct override of Active Scene while patched), BPM CV
  (additive ±135 BPM at ±10 V, clamped 30–300, readout shows
  effective BPM), Follow Enable CV (≥1 V allows follow
  actions, below holds at scene length) overriding the panel
  Follow Actions Enabled switch while patched.
- **Panel:** standard suite 720 × 380 focused-editor format.
  Selected Scene loads that scene's editor controls (length,
  follow action/target/range, eight group-enable switches);
  editor sync follows the Session Mod focused-editor pattern.
  Creation order = panel order; functional groups contiguous.
- **Context menu (all stored-scene changes history-wrapped):**
  Copy Selected Scene Settings to All Scenes; Reset Selected
  Scene; Reset Active Scene (direct — resets the playing
  scene without changing the selection); Reset All Scenes to
  Defaults; Select Active Scene (sets Selected = Active for
  editing). Copy-to-current-scene was considered and
  **rejected** by owner recommendation (2026-12-15) — do not
  add it.

## Accessible translations

- Standard VCV widgets/params/ports/menus only; clear,
  specific spoken names ("Group 1 Input", "Scene 5 length
  8 bars"); real-unit values throughout.
- No mouse-only or hidden-gesture actions; everything
  important is a named panel control or context-menu item.
- Active/Selected scene selectors speak scene numbers, giving
  the selection context a status field would provide — no
  separate status param (Session Mod precedent).

## Persistence and portability

- All 64 scene slots and every setting persist in module
  patch JSON. **No separate preset/export mechanism is
  needed or provided** (owner-accepted 2026-12-15): moving a
  patch file between machines moves the complete setlist.
  Runtime counters reset on load, as in Session Mod.
- **No factory presets ship** (owner decision). The module
  powers up at Session Mod scene defaults (length 8 bars,
  Follow Next, target next scene, random range Scenes 1–16,
  all groups enabled).
