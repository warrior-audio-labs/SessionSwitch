# Session Switch — MemoryWrites

- DESIGN LOCKED verbally 2026-12-15 (owner session, questions
  asked one at a time): compact Session Mod switching core.
  Name Session Switch, slug SessionSwitch (suite convention).
- Owner decisions: 8 group pass-throughs (Group N In -> Out),
  audio + CV + gates, mono cables mono / poly transparent,
  per-scene per-group enables, de-click smoothing, silent
  when disabled or transport stopped (selection remembered,
  Session Mod group-gate behaviour verified in code
  `SessionMod.cpp:688` running && enabled).
- Transport: full Session Mod carry-over incl. Clock Source
  Internal/External selector and panel Reset button (owner:
  "I don't think so, but we'll keep it").
- Scenes: 1-64 default 16, Selected/Active selectors; per
  scene ONLY length + follow(+target/range) + 8 group enables.
  Burst on Scene Start and Scene CV value considered and
  LEFT OUT (owner agreed with recommendation).
- CV carry-overs: Scene Select CV, BPM CV, Follow Enable CV
  + Follow Actions Enabled switch.
- Panel: standard 720x380 focused editor (owner-approved
  over Session Mod-style larger panel).
- Presets: NONE ship (owner decision). Portability: patch
  JSON only, no separate preset/export mechanism needed
  (owner-accepted) — patches carry all 64 scenes between
  machines.
- Context menu (owner-approved additions over Session Mod's
  two): Copy Selected Scene Settings to All Scenes; Reset
  Selected Scene; Reset Active Scene (direct, owner-requested);
  Reset All Scenes to Defaults; Select Active Scene.
  Copy-to-current-scene considered and REJECTED (recommendation
  accepted). Select Active Scene naming preferred over
  "Select Current Scene" for clarity.
- 2026-12-15: design documents written (Design/Control/
  Implementation/Acceptance). Owner description PENDING
  dictation — packaging/publishing blocked until supplied.
  Nothing built yet; build needs separate owner go-ahead.
- OWNER DESCRIPTION DICTATED 2026-12-15 (Session Switch): placed verbatim in README.md pending owner approval of spelling/grammar corrections ("vis-a-vis rack" -> "VCV Rack", "session switch" -> "Session Switch", missing spaces, "one hundred%" -> "100%", "Rack Access Accessibility Solution" -> "RackAccess accessibility solution", "open code" -> "OpenCode", "connect to the source" missing article, group outputs grammar). Manifest one-liner still to be agreed. Do not alter locked wording beyond approved corrections.
- CORRECTIONS APPLIED 2026-12-15 (owner-approved, incl. clarity tightening of the four-bars sentence): README long description final text; stale pending references updated across doc set. Manifest one-liner still to be agreed (packaging blocked until approved).
- MANIFEST DESCRIPTION APPROVED 2026-12-15 (owner, "Accessible" dropped from draft): "Compact scene switcher: eight group pass-throughs switched by scenes with follow actions." Documentation wording now complete; build still needs separate owner go-ahead.
- MANIFEST DESCRIPTION AMENDED same day 2026-12-15 (owner reversal): "Accessible" REINSTATED (supersedes dropped-wording entry above). Final line: "Accessible compact scene switcher: eight group pass-throughs switched by scenes with follow actions."
- BUILD COMPLETE (local) 2026-12-15 (owner go-ahead build+install+test-build+live+GitHub publish): Session Switch v2.0.0 implemented per frozen Control Spec (Session Mod transport/scene semantics adapted, 8 group pass-throughs 5ms de-click poly-transparent, 5 context actions). Audit clean (47 widgets), spotchecks pass, scanner 0 blockers (1 accepted RS-W03 heuristic). Installed hash-verified; copies test-build + live-machine (SessionSwitch/). Restart Rack; owner ear tests pending per checklist.
- PUBLISHED 2026-12-15 (owner go-ahead): GitHub warrior-audio-labs/SessionSwitch v2.0.0 (4 assets; mac-x64 cancelled first attempt, succeeded on rerun). Battlestation v1.9.15 includes SessionSwitch (65 plugins, 264 assets verified).
