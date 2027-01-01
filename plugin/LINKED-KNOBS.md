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
- In **Relative**, click the **+** beside a checked part to switch it to
  **−**. Matching signs move together. Opposite signs move in opposite
  directions. The knob you grab always follows your hand. The header marks
  followers that move in reverse. Unchecking a part clears its sign to **+**.
- **Wrap** applies to Relative. A follower stays at the exact minimum or
  maximum until you cross it. Beyond that point it continues from the
  other end. The knob under your hand still stops at its limits.
  Wrap stays visible in Off and Absolute. Returning to Relative restores
  the previous Wrap choice.

Choose **EDIT PART** in the header to switch between parts on the current
page. The selected tab controls which part you edit. **GROUP** checkboxes
control which knobs move together. The header says who leads and lists
the followers. Select a different checked tab to lead from that part.
A chain beside the part tabs stays visible on every page while a Link
mode is selected. It lights amber for a checked edit part and dims if
you select a part outside the group. Check at least two parts to link.
Unchecked parts edit alone. The numbers beside the checkboxes show
the focused knob on the checked parts.

You can edit inactive parts. Selecting a tab leaves playback, the Link
group and Multi-Part Dice targets alone. Single-part Dice follows the
selected tab. The Dice header lists targets separately, excluding Global
and Off arpeggiators on the ARP Dice page. In PART ARPS, use the EDIT
button on the desired row to open its rhythm editor.

## Try a counter-sweep

1. Start with two audible layers. Turn Link off and set their cutoffs
   somewhere near the middle of the knobs' travel.
2. Select **P1** for editing. Choose **Relative**, check **P1** and **P2**,
   leave **P1 +**, and click the sign beside **P2** to get **P2 −**.
3. With **Wrap** off, open P1's cutoff. P2 closes. Turn P1 back to its
   starting position and listen for the original balance.
4. Select **P2** and turn its cutoff up. P1 now closes. Add **P3 +** to
   have it follow P1 even when P2 leads.

The signs apply to all linked knobs. Cutoff still controls cutoff and
resonance still controls resonance. For a single independent edit, turn
Link off. Returning to Relative restores the signs.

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
filter pages do link. Relative OUTPUT edits always stop at the
limits, even with Wrap enabled. The original level offset returns as you
turn back. Use the right-hand fader for individual level adjustments.
Changing a knob can update a follower's stored setting even if its filter
or clock mode makes that setting inaudible.

With Wrap off, offsets survive a limit across multiple edits of the same
knob. Changing leader, mode, group, direction or Wrap establishes new offsets, as
does an intervening change to a linked value outside the group.

Patch loading, Dice and incoming host automation do not broadcast edits.
Manual linked edits send a gesture for each changed parameter. Stop conflicting
automation while editing. Patches and projects store the resulting values.
The group, mode, signs and offsets last for the current plugin instance, including
closing and reopening its editor. Reloading a project starts with Link off.
Linking does not route an LFO between parts.
