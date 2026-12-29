# Linked knobs

Open **VOICE** and choose a **LINK** mode above the keyboard. The first
time you enable linking, your current part is checked. Check another part
to form a group. Changing the mode or the checkboxes moves no knobs.

- **Off** keeps edits local. It is the default for each new instance.
- **Absolute** sets the matching knobs on the other checked parts to the
  value you dial. They match on the first change.
- **Relative** moves the other knobs by the same fraction of their travel.
  A quarter turn on cutoff can represent different numbers of Hz depending
  on where each knob started.
- **Wrap** applies to Relative. A follower stays at the exact minimum or
  maximum until you cross it. Beyond that point it continues from the
  other end. The knob under your hand still stops at its limits.

Any checked part can lead. Choose **PARTS → EDIT PART** to change which
part you are editing. Unchecked parts edit alone. The group is independent
of playback, so you can prepare an inactive part. The numbers beside the
checkboxes show the focused knob on the checked parts.

## Try it with Crosswind

1. Load Crosswind and choose P1. Set **Relative** and check P1 and P3.
2. Turn P1 cutoff down until P3 reaches its minimum. Let go, grab P1 again
   and turn back. P3 waits until the original spacing fits and then follows.
3. Enable **Wrap** and try the same sweep. Listen for P3 opening up as P1
   moves down. P2 and P4 keep their settings.
4. Switch to **Absolute** and adjust resonance. Both values should match.

## Scope and recall

Linking applies to direct edits of the eight rotary controls, including
their typed values and double-click resets. The global arpeggiator controls,
right-hand output fader, routing, switches and pattern editors are outside
the group. The rotary OUTPUT controls on the oscillator mix and modern
filter pages do link. Wrap can take a quiet follower straight to a high
level, so use the right-hand fader for individual level adjustments.
Changing a knob can update a follower's stored setting even if its filter
or clock mode makes that setting inaudible.

With Wrap off, offsets survive a limit across multiple edits of the same
knob. Changing leader, mode, group or Wrap establishes new offsets, as
does an intervening change to a linked value outside the group.

Patch loading, Dice and incoming host automation do not broadcast edits.
Manual linked edits send a gesture for each changed parameter. Stop conflicting
automation while editing. Patches and projects store the resulting values.
The group, mode and offsets last for the current plugin instance, including
closing and reopening its editor. Reloading a project starts with Link off.
Linking does not route an LFO between parts.
