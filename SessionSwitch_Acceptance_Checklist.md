# Session Switch — Acceptance Checklist (owner ear tests)

Restart Rack after install. Test with audio, CV, and gate
sources patched through groups to distinct voices/effects,
plus a drum sequencer whose groups you switch scene by scene.

## Group switching
- [ ] Group enabled in active scene: signal passes unchanged
      (audio clean, CV exact, gates full height).
- [ ] Group disabled in active scene: output silent, with no
      click on audio when scenes change (de-click smoothing).
- [ ] Mono cable behaves mono; polyphonic CV cable passes
      all channels together and mutes together.
- [ ] Transport stopped: all group outputs silent whatever
      scenes enable; changing Active Scene while stopped is
      remembered and takes effect on Run.

## Transport (Session Mod parity)
- [ ] Internal BPM + Clocks per Bar drive Clock Output and
      bar counting; External source follows Clock Input and
      ignores BPM knob (and vice versa).
- [ ] Run switch latching; Run Input toggles it; Reset
      button/input restarts counters and active scene.
- [ ] BPM CV offset: readout speaks effective BPM while
      patched, clamped 30–300.

## Scenes and follow actions
- [ ] Scene length in bars counts correctly at 16 clocks/bar
      and at other Clocks per Bar settings.
- [ ] Follow Next/Previous wrap; Repeat holds scene; Stop
      halts transport and clears Run; Jump lands on target;
      Random stays inside the configured range.
- [ ] Follow Actions Enabled Off (or Follow Enable CV low)
      holds scenes at length; re-enabling resumes actions.
- [ ] Scene Select CV overrides active scene while patched
      (zones across the scene count), including while stopped.

## Editing and menus
- [ ] Selected Scene loads its length/follow/group enables
      into the editor; edits write back to that scene only.
- [ ] Context menu: Copy Selected to All, Reset Selected,
      Reset Active (playing scene only, selection untouched),
      Reset All, Select Active (editor jumps to playing scene)
      — each stored change is one undo step.
- [ ] Patch save/reload on another machine folder reproduces
      all 64 scenes exactly (patch JSON is the whole setlist).
