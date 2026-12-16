# Session Switch — Implementation Plan

Phased build with checkpoints between phases (session-resume
from disk: specs + MemoryWrites + git). Build only on owner
go-ahead; packaging blocked until owner description supplied.
Default suite publish rule: install + test-build copy after
sweeps; GitHub publish / live-machine copy only on explicit
owner go-ahead. No factory presets ship. Behavioural source:
Session Mod (`Session Mod/src/SessionMod.cpp`) — transport,
scene engine, editor sync, and context-menu history pattern
reimplemented for this module's reduced scope.

## Phase 0 — verification against Session Mod
Pin exact inherited semantics from SessionMod.cpp: transport
(run latch/input toggle, clock generation + external tick
tracking, reset), bar/follow engine (incl. Stop clearing
Run), Scene Select CV formula, BPM CV effective readout,
editor sync (selected load/writeback), scene defaults,
Copy-to-All/Reset-All history actions. Confirm deviations
list (Design Spec) is complete: no sequences, assignables,
mod gate, burst, scene CV.

## Phase 1 — scaffold, data model, JSON
plugin.json (slug SessionSwitch, version 2.0.0, description =
owner-approved manifest line in README.md), Makefile,
plugin.cpp/hpp, skeleton: 22 params / 14 inputs / 11 outputs
per Control Spec (append-only enums from day one), SceneData[64],
defaults per spec, JSON round-trip with strict sanitising.
Checkpoint: clean compile.

## Phase 2 — Editor + context menu
Selected/Active/Count selectors; scene editor sync (length,
follow, target, random range, 8 group-enable switches synced
per selected scene); context actions (Copy Selected to All,
Reset Selected, Reset Active, Reset All, Select Active),
history-wrapped per Session Mod pattern. Panel audit tool
drafted. Checkpoint.

## Phase 3 — Transport + scene engine
Internal/external clocking, run/reset handling and outputs,
bar counting, follow actions incl. Jump/Random ranges,
Follow Enabled switch + CV override, Scene Select CV,
BPM CV effective readout. Standalone replica spot-checks:
follow sequences (wrap/stop/jump/random bounds), scene-count
clamps, BPM CV clamp, Scene Select CV zones. Checkpoint.

## Phase 4 — Group pass-through engine
Per-group gain targets (running && active-scene enable),
5 ms one-pole de-click, transparent mono/poly pass
(channel-count mirroring, allocation-free loops), stopped
silence with selection remembered. Replica checks: gain
step response, poly channel preservation/muting, stopped
behaviour vs Session Mod group gates. Checkpoint.

## Phase 5 — Panel, artwork, audit
720 × 380 SVG from frozen bands (exact coords pinned here),
labels for all controls/jacks, creation order = panel order,
bounds/overlap/count audit script (22p/14i/11o = 47 widgets),
spot-check script. Rack Scanner source audit; resolve or
document heuristics per suite precedent. Checkpoint.

## Phase 6 — Sweeps, packaging, install
Mandatory per-build cycle: bug sweep (whole build) + fixes;
behaviour-preserving cleanup + clean rebuild;
accessibility/stability/reliability sweep; safe refinements
re-verified. Manifest ABI-major check (2.x). Package
mac-arm64, hash-verified clean install, plain copy to
test-build location. GitHub publish / live-machine copy ONLY
on owner go-ahead. MemoryWrites updates (project + suite).
Owner ear tests per checklist.
