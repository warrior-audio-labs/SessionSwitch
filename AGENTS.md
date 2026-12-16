# Session Switch — project notes

Final owner name (2026-12-15): **Session Switch**
(slug `SessionSwitch`). Compact switching core of Session Mod:
eight group pass-through channels switched per scene, with
Session Mod's full transport and scene/follow-action system,
and nothing else. Original suite design (owner-locked
2026-12-15). Behavioural reference: Session Mod in this suite
(`Session_Mod_Design_Spec.md` + `src/SessionMod.cpp`) — scenes,
follow actions, transport, and scene/group semantics are
inherited from it verbatim unless a locked decision below
says otherwise. Design contract: `SessionSwitch_Design_Spec.md`;
frozen controls: `SessionSwitch_Control_Spec.md`; build phases:
`SessionSwitch_Implementation_Plan.md`; owner ear tests:
`SessionSwitch_Acceptance_Checklist.md`.

**Owner description supplied:** owner-dictated 2026-12-15,
corrected with owner approval, in README.md. Manifest description: "Accessible compact scene switcher: eight group pass-throughs switched by scenes with follow actions." Never alter locked wording
beyond approved corrections.

Suite rules in the workspace root AGENTS.md apply in full
(RackAccess first, standard widgets, creation order = panel
order, real-unit spoken values, append-only enums, manifest
ABI-major gate, mandatory per-build completion cycle). Build
procedure: default suite rule — GitHub publish and live-machine
copy only on the owner's explicit go-ahead. **No factory
presets ship** (owner decision). Portability: all scene data
lives in patch JSON, so patches carry complete setups between
machines — no separate preset/export mechanism (owner-accepted
recommendation, 2026-12-15).

## Mandatory build completion cycle
After every build, without exception: bug sweep + fixes;
behaviour-preserving cleanup with clean rebuild;
accessibility/stability/reliability sweep; safe refinements
re-verified. Only when all pass: manifest ABI-major check,
hash-verified clean install, plain package to default
test-build location; GitHub publish and live-machine copy
only on owner explicit go-ahead/request. Full rule: suite
AGENTS.md `## Mandatory per-build completion cycle`.
