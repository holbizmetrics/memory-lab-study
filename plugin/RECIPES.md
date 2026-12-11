# Sound recipes

Open **SOUNDS → RECIPES**. To try a slow attack with a little filter movement,
paste these lines with **PASTE** or edit the example on the left.

```text
Memory Lab tweak v1
Part 1 / Amp / Attack = 250 ms
Part 1 / Cutoff = 900 Hz
Part 1 / LFO 1 rate = 0.5 Hz
Part 1 / Filter motion = 1 oct
```

1. Choose **PREVIEW**. Read the old and new values on the right.
2. Choose **APPLY** and play a fresh note. **CANCEL** discards a preview.
3. **UNDO** restores the controls changed by the last apply while this editor
   stays open, provided those controls still match the applied values.
4. Use **SAVE** to keep the whole setup as a .mlpatch file.

**COPY PART** puts 128 settings from the part you're editing on the clipboard.
**PASTE** brings them into the text box. Keep just the lines you want to share,
including the header. To move a sound to another part, change the part numbers
in the text. You can combine lines for several parts under one header.

The numbers in the text always select the targets. An inactive part can be
edited silently. Check allocation and PLAY on PARTS if you can't hear it.
For example, choose four layers and enable Parts 1 and 3 for this pair.

```text
Memory Lab tweak v1
Part 1 / Cutoff = 280 Hz
Part 3 / Cutoff = 1800 Hz
```

## What travels

The [field list](Recipes.hpp) covers oscillators, noise, unison, stereo spread,
filters, drive, four envelopes, four LFOs and their modulation and expression
controls. COPY PART shows exact spellings, choices and units for the loaded
sound. Use a decimal point. Stereo spread uses 0 to 1, so 0.5 means 50%.
The synth checks each value against its own range and step size. The part
prefix is required even for a single layer. For example,
`Part 2 -> Envelopes -> ENV 3 -> Attack = 2000 ms` is also accepted.

Output gain, PLAY, allocation, MIDI routing, MPE pitch mode, arpeggiator and
motion sequences stay as set. Different starting patches can sound different.
Drive and oscillator edits can change loudness. For exact setup exchange use
.mlpatch. The [offline browser prototype](../recipes/README.md) only handles
cutoff lines.

## Guardrails

Pasted text is settings data. No code runs and no files or URLs open.
An unsupported version, repeated control, unknown setting or invalid value
blocks the entire preview. The limit is 65,536 characters and 200 per setting.
Only differing values are staged. Editing the text requires another preview.
If a staged control changes before Apply, preview again. Undo also checks
its targets before writing. Host notifications are sequential, so pause
automation on the targets while applying. Recipe undo is local to the editor.
A successful apply or undo clears previous Dice and starting-sound undo.
