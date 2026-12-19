# Sound recipes

## Combined FL check for Strength and Copy Relative

1. Load **Clean Foundation** on Part 1. Open **SOUNDS → RECIPES** and
   click **CAPTURE**. Paste the three-setting v2 example below.
2. Click **PREVIEW**. Check the values on the right, then **APPLY**.
   The sound now has the full edit and **STRENGTH** is active.
3. Play fresh notes as you move between 100%, 50% and 0%. At halfway
   the cutoff is half an octave lower and the attack is 40 ms longer.
   Return to 100%, click **COPY RELATIVE**, then try 30% and **UNDO**.
4. Load a different sound, click **PASTE** and check the target parts.
   Preview again. The cutoff should halve and the attack should gain 80 ms.
   Release gains the captured number of milliseconds. Apply and listen.

Strength works with both v1 and v2. It always starts from the values
immediately before Apply, independently of CAPTURE. Base cutoff moves in
octaves. Other numeric settings move linearly in their displayed units,
rounded to available steps. Switches and choices change at 50%. To try
this, add `Part 1 / Filter family = BP4` and compare 49% with 50%.

Strength changes the actual controls. SAVE and the host project keep those
values. The slider itself belongs to the current editor session. Leaving
the panel, cancelling, editing the text or previewing again ends live
adjustment and keeps the sound. Use UNDO to restore the starting values.
Pause automation. If a target changes externally, the next slider move
stops before writing any targets. Re-preview from the current sound.

**COPY RELATIVE** uses the same four-part capture as COPY CHANGES. It
infers a cutoff multiplier (an exact Hz difference for range endpoints),
percentage points for stereo spread and signed differences in the displayed
units for other numeric values. Choices remain fixed assignments. This
records the difference between settings. It cannot infer which operator
you originally used. Edit the text if you prefer a multiplier. Transferring
to another patch can exceed a control's range, which blocks the preview.

## Apply the same idea to different sounds

Paste this into **SOUNDS → RECIPES** and click **PREVIEW**. Try it first on
Clean Foundation. Listen after **APPLY**, then compare with **UNDO**.

```text
Memory Lab tweak v2
Part 1 / Cutoff -= 1 oct
Part 1 / Amp / Attack += 80 ms
Part 1 / Amp / Release *= 1.5
```

On a sound starting at 800 Hz, the cutoff becomes 400 Hz. On a brighter
sound starting at 2000 Hz, it becomes 1000 Hz. The attack takes 80 ms
longer and the release lasts 50% longer. Preview shows the actual values.
Repeating Preview leaves the sound alone. Applying and then previewing
again starts from the newly edited sound, so changes can accumulate.

| v2 example | Meaning |
|---|---|
| `Part 1 / Cutoff += 0.5 oct` | Raise the cutoff by half an octave |
| `Part 2 / Cutoff -= 100 Hz` | Subtract a fixed frequency |
| `Part 2 / Voice drive += 3 dB` | Add 3 dB of drive |
| `Part 3 / Stereo spread += 15 pp` | Add 15 percentage points, moving 0.20 to 0.35 |
| `Part 4 / LFO 1 rate *= 0.75` | Multiply the current rate by 0.75 |
| `Part 4 / LFO 1 shape = Triangle` | Set a fixed choice |

Use an unsigned decimal after `+=`, `-=` or `*=`. Add and subtract in the
units and steps shown by COPY PART, with `pp` required for spread and
`oct` also available for base cutoff. Multipliers are unitless. Octave
and multiplier results round to the nearest supported step, ties upward.
Any result outside the range before rounding blocks the entire preview.
Choices and switches accept only `=`. Use each target once per recipe.

COPY PART and COPY CHANGES still export absolute v1 settings. To adapt
one, change the header to v2 and edit the desired lines. Earlier versions
of Memory Lab need v1 text.

## Share just your edits

1. Start with a sound you like. Open **SOUNDS → RECIPES → CAPTURE**.
2. Turn a few knobs, switch parts or roll Dice. Return to **RECIPES**
   and choose **COPY CHANGES**. Paste into a message or a text editor.
3. Share the starting patch name alongside the recipe. Ask the recipient
   to copy just the recipe, including its first line, then use the synth's
   **PASTE → PREVIEW → APPLY** buttons. Play fresh notes and compare with **UNDO**.

For example, starting from the initial sound you can send just three lines.

```text
Memory Lab tweak v1
Part 1 / Cutoff = 600 Hz
Part 1 / Amp / Attack = 800 ms
```

Capture remembers all four parts, including inactive ones. Copy Changes
exports the current absolute values of supported controls that still differ.
Turn a knob back and it drops out. With no differences the clipboard stays
untouched. Pasting back into the sound you just copied should report
“No changes needed.” Return to the starting sound to hear the transformation.

Capture again to replace your reference. It belongs to the loaded instance,
survives closing the editor and stays in place across patch changes. It is
absent from saved projects and patches. Pause automation for a stable comparison.

## Try a recipe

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
