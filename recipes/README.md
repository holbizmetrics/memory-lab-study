# Four-part cutoff recipes

Download [index.html](index.html) and open the saved file in a browser.
It works locally without a server or an FL Console connection.

1. In Memory Lab 0.34, SAVE a patch. Use four layers to hear all four parts.
2. Open the patch in the editor. Inactive and PLAY-off parts are marked.
3. Move a slider, type a frequency or paste the example below into Text recipe.
4. Review the before and after values. Apply to copy commits the draft locally.
5. Download the new patch and use LOAD in Memory Lab. Play fresh notes.

```text
Memory Lab tweak v1
Part 1 / Cutoff = 280 Hz
Part 3 / Cutoff = 1800 Hz
```

Only the named cutoffs change when pasting this text. Use whole Hz from 30
through 18000. Copy text copies the text field. Moving a slider or editing a
number expands the recipe to all four cutoffs. These are base frequencies.
Existing envelopes, motion and modulation still shape what you hear.

Discard draft returns to the last applied values. Undo apply reverses one local
apply. Preview original stages all four values from the file you opened.
Apply again to restore them. The demo has no patch attached. Opening a file
starts a new session, so copy any demo text you want to reuse first.

This prototype accepts schema 29 patches with 530 parameters. It checks the
structure and four bindings, preserves the other settings and writes a
separately named download. The synth performs full patch validation on LOAD.
The tool has no live host access and performs no audio processing.

## Reproduce the checks

From the repository root, use MemoryLabSmoke from the 0.34 build to export
factory patches with `--factory-patches` and the absolute path to
`outputs/recipe-fixtures`. With Playwright available to Node and Chrome installed,
run `node recipes/check.cjs`. Run MemoryLabSmoke again with `--check-patch-file`
and the absolute path to `outputs/recipe-result.mlpatch`.

The test uses four layers with PLAY enabled on Parts 1 and 3. It checks invalid
recipes, preview, undo, restore and an exported Part 3 edit against the original
XML values. The 0.34 smoke host accepted the export and its recall round trip.
