# Session Switch

**Owner description — dictated 2026-12-15, corrected with owner
approval 2026-12-15 (including one clarity tightening);
Manifest description (owner-approved):**
"Accessible compact scene switcher: eight group pass-throughs switched by scenes with follow actions."

This is Session Switch. A plug-in module for VCV Rack. It is an eight-way switch that is CV controlled with follow actions and it is based on Session Mod. The idea being that you connect a source, for example, a sequencer. Send that group's output wherever you want to send it. Connect up another source, i. e., another sequencer, to another group. Connect that group's outputs wherever you want to send it, and switch between them, using the follow actions to switch in terms of time. So after four bars, playback switches from one sequencer to the other. This was inspired because I liked Session Mod, but I wanted a more compact version that just performed the dedicated role I have described here. Session Switch is 100% compatible with the RackAccess accessibility solution and should be 100% usable by those blind users using screen readers. It was vibe coded with AI, OpenCode specifically. I am not a software developer, and I do not claim to be one. If you are a user, please feel free to enjoy this plugin and report back any bugs or errors you encounter. If you are a developer and you feel you could make a meaningful contribution towards this project or this plugin, then please feel free to submit your contributions for review.

Compact scene switcher for VCV Rack (Warrior Audio Labs):
Session Mod's transport and scene system, reduced to its
switching job. Eight group inputs pass audio, CV, or gates —
mono or polyphonic — to their outputs when enabled in the
active scene, with de-click smoothing. Over 1–64 scenes with
full follow actions, the module switches between sequences,
modulation sources, and any other signals routed through the
groups, in real time. Built RackAccess-first for
blind VoiceOver users: standard widgets, clear spoken names,
real-world units, focused scene editing.

Design/build documents: `SessionSwitch_Design_Spec.md`,
`SessionSwitch_Control_Spec.md`,
`SessionSwitch_Implementation_Plan.md`,
`SessionSwitch_Acceptance_Checklist.md`.
