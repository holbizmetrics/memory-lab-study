# Patch Dice

Click **DICE** below the output section. **SOUND** varies unlocked sound
sections. **ARP** varies the way your selected parts play. Switching tabs
keeps the locks on each page and leaves the patch alone. Both pages share
part selection, Undo and History. **SAVE** writes the entire patch.

## ARP Dice in 0.42

Choose **ARP > PART ARPS > Independent** on each part you want to vary.
In **DICE > ARP**, check the **WILL ROLL** list before clicking **ROLL ARP**.
Global and Off parts are skipped even with Select All. With Multi-part off,
only the part you are editing is considered. If the roll button is disabled,
read the hint below History.

| Lock | What stays fixed when checked |
| --- | --- |
| Note order | Up, Down or Up/Down |
| Rhythm | Hits, rests, ties, chance, ratchets and swing |
| Gate | Note length as a percentage of the step |
| Velocity | Step velocity values and accent positions |
| Octaves | Octave range |
| Division | Clock division, including triplets |

Rolling rhythm gives the loop a guaranteed first hit and keeps any locked
accents in place. Loop length, hidden steps, step transpositions, tempo,
routing, sound settings and drives always stay fixed on this tab. Velocity
alone changes playable hits and accents. A pattern with only rests or ties
needs another unlocked setting to roll.

Try **Crosswind** with P1 selected. Lock everything except Velocity on the
ARP tab and roll a few times. Play gently to hear changes in emphasis on
the lead. The P2 bass, P3 pluck and P4 pad should stay the same. Now
unlock Rhythm and compare with **PREV**. **UNDO ROLL** restores the entire
patch from immediately before the last roll.

## History in 0.38

Roll twice, then click **PREV** to hear the first roll again. Use **NEXT**
to compare. The amber label shows the last history entry you visited.
**START** returns to the sound before the first successful roll in this
instance. **LATEST** recalls the newest entry. Rolling from an earlier
entry adds a new roll at the end and keeps the intervening sounds.

If you change a sound, browsing away or rolling again keeps your changed
patch as a numbered **EDIT** at the end of the list. For example, turn
cutoff down, click **START**, then **LATEST** to hear your edit again.
**UNDO ROLL** returns to the sound just before a roll, even if you rolled
from the middle of the list. History still retains the roll.

History keeps the starting sound plus up to 32 rolls and 32 edits.
At capacity a new entry replaces the oldest entry of the same type,
preserving the entry being recalled. History survives closing the editor.
Removing the instance or reopening a project starts a fresh history.
Use **SAVE** to keep a favourite as a full `.mlpatch`.

Recall applies all four parts, Play settings, motion lanes, playing modes,
saw banks, glide, global ARP and output levels. Locks affect generation only.
Temporary mute, solo, part selection and Dice options stay as set.
Stop conflicting automation and play fresh notes when comparing sounds.

## Multi-part Sound Dice in 0.30

With **MULTI-PART** off, **ROLL NEW SOUND** rolls the part you are editing.
When you turn it on with an empty selection, it checks the part you are
editing so you can roll straight away. Check any additional parts, then
click **ROLL SELECTED PARTS**. **SELECT ALL** checks all four. **INVERT**
swaps the checked and unchecked parts. You can prepare parts that are
inactive in the current allocation.

Each checked part gets its own roll using the current section locks and
BYPASS DRIVES choice. A single **UNDO ROLL** restores the setup from
before the whole roll. If you clear the selection, the button shows
**CHOOSE PARTS TO ROLL** until you check a part.
Your selection survives closing and reopening the editor in the same
instance. A new instance starts with Multi-part off and all four boxes empty.
These choices live in the editor session. The resulting sounds save with the
patch or FL Studio project.

Four independent locks preserve the parameters in these sections:

- OSC: saw/pulse/noise mix, pulse width, detune and oscillator-2 interval.
- FILTER: filter family, cutoff, resonance and Classic profile.
- ENVELOPES: all amplitude/filter envelope stages and filter-envelope amount.
- MOTION: waveform, Hz rate, vibrato/PWM/cutoff/pressure depths, sync, division and
  LFO retrigger. Fallback BPM is always preserved.

Output, memory depth/recovery, all arpeggiator settings, oscillator phase reset
and fallback BPM never change in a Sound roll. Both drives are preserved by default.
The optional BYPASS DRIVES checkbox sets VOICE DRIVE and SHARED DRIVE to zero
on the next roll. Checking it alone changes no sound controls. Undo restores
the whole previous patch, including its drives. This bypasses the two intentional
drive stages; it is not a limiter or a guarantee against clipping elsewhere.
Locks protect
base controls: other unlocked modulation can still affect a locked oscillator
or filter audibly. Lock those modulation sections as well if desired.

The generator uses constrained ranges: positive source levels, subtle noise,
moderate resonance, selected musical oscillator intervals, nonzero amplitude
sustain, and bounded envelope/modulation ranges. It is a source of starting
patches, not a guarantee that every roll will be pleasing, equally loud, or
audible with arbitrary locked controls. Preserving OUTPUT does not normalize
loudness or guarantee headroom for arbitrary output/drive/locked settings.
Release held notes and play again after a roll: existing envelopes remain latched.

Locks, the bypass checkbox and one-roll undo live in the instrument instance and survive editor
close/reopen. They are not host sound parameters and are not saved into patches
or projects. A new instance starts unlocked. Only the latest roll is undoable
with **UNDO ROLL**. Browsing history or changing sound controls after a roll
invalidates undo, so it cannot overwrite those later edits. INIT, load or host
automation changes can invalidate it too. Unchanged settings do not invalidate it.
If every section is locked, rolling is disabled unless BYPASS DRIVES would change
an active drive. In that case a roll changes only those drives. Once both are
zero, another all-locked roll is a no-op and retains the prior history.
Undo restores the entire prior patch regardless of current section locks.

This is a message-thread action notifying the host of changed parameters, like
patch loading. Stop conflicting automation before rolling; host automation may
override generated settings. DAW undo grouping has not been verified.

The 0.11 dice milestone changed no DSP, default sound, 46 host IDs/order or
schema-7 patch format. In 0.12 the three new expression parameters are always
preserved by dice rolls; current patch format is schema 8 with 49 controls.
The random seed is an internal generator input for reproducible development
checks; it is not a saved sound parameter. Generated parameter values are saved
normally. This is a software extension, not a hardware Relic modelling claim.
