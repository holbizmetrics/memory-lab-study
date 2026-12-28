# Arpeggiator development

## Per-part rhythms in 0.41 alpha.1

Choose **ARP → PART ARPS**, switch a row to **Independent**, then press
**EDIT**. Play fresh notes after switching modes. Edit while holding a
chord to hear the next steps change without restarting the other parts.
Use **< PART ARPS** to return to the four rows.

- **Length** sets a 1–16 step loop. Shorten it and expand it again to
  recover the hidden steps. **Swing** delays the second step of each pair
  by up to half a step. The pairs continue across odd-length loop boundaries.
- Click a column to select it. Right-click or Shift-click toggles Rest and
  Hit. **Reset Step** restores a straight hit on the selected step.
- **Rest** leaves a gap. **Tie** extends the previous note through the
  boundary, with the normal gate on the final step. A tie after silence
  stays silent. Set up ties before the previous hit plays.
- **Velocity** scales the played velocity by 1–150%. **Accent** adds 25%
  to that result, capped at full velocity. A hard strike may already be
  at the ceiling. The height of the bars shows the velocity setting.
- **Chance** decides once for the whole step. The sequence is repeatable
  per part from a fresh chord or transport restart. Copying a pattern to
  another part keeps the percentages and uses that part's chance sequence.
- **Ratchets** divide a hit into 1–4 attacks on the same pitch. **Transpose**
  shifts it up or down by up to 24 semitones. Out-of-range pitches are silent.
  Rests, ties and skipped hits advance the note order. Ratchets do not.

### Crosswind

The smoke preview command generates `Crosswind.mlpatch` and a dry stereo
WAV. Hold E, G and B at 130 BPM. The first three parts use sixteenth notes.
Listen to the 15-step bass move one step earlier against the 16-step lead
each bar. The 12-step pluck repeats every three beats. P4 sustains beneath
them. Try changing only the bass length to 16, then back to 15. The pad
has two voices in this layout, so one chord tone can drop out.

Patterns travel with part transfers, patch saves, project state and Dice
history. Global and Off bypass the stored rhythm. Earlier patches load
16 straight hits at played velocity. New saves use patch schema 34 and
host state 36. Keep older files under separate names for earlier versions.

## Part arpeggiators in 0.40 alpha.1

Open **ARP → PART ARPS**. Each row has its own mode.

- **Global** follows the original shared pattern. With GLOBAL ARP off,
  these parts play direct notes. This is the default for all older sounds.
- **Independent** uses that row's rate, order, octaves and gate. All four
  rows can run independently even with GLOBAL ARP off.
- **Off** plays the keys directly, useful for holding a pad under a rhythm.

Click **GLOBAL ARP** below the panel for host sync, fallback BPM and the
shared pattern. The four rows use that same tempo source. Each independent
clock starts with its first held key. Changing its mode clears just that
part's input. Play fresh notes after switching. Rate, order, range and gate
changes take effect on subsequent steps. The step indicators show clock
position. They do not edit the rhythm.

### Four Part Flight

Choose **PARTS → 4-layer**, set the global ARP on and try 130 BPM. Hold
E, G and B across a few bars. The smoke preview command writes a matching
`Four Part Flight.mlpatch` and 24-bit WAV into its snapshot directory.

| Part | Sound | Mode | Rate | Order | Octaves | Gate |
| --- | --- | --- | --- | --- | --- | --- |
| P1 | Soft Fifth | Global | 1/16 | Down | 2 | 19% |
| P2 | Round Bass, OSC 2 down an octave | Independent | 1/8 | Up | 1 | 55% |
| P3 | Glass Pluck | Independent | 1/8 triplet | Up / Down | 2 | 31% |
| P4 | Slow Air | Off | Direct | | | |

In four layers each part has two voices, so a sustained three-note chord
can lose a pad note. Try a two-note interval to hear both pad voices.
Use SOLO to hear each line and release it to return to the same clock.

### Routing and recall

The shared pattern still routes its generated pitches through the split.
Independent parts take held keys from their own zone and MIDI channel,
then expand the octaves within that part. A low-zone figure can cross the
split in pitch while keeping its bass timbre. The sustain pedal holds the
chord driving an arp and works normally for direct voices. The transport
restarts or clears the generated patterns as described below.

Part ARP settings move with COPY and SWAP. They first appeared in
patch schema 33 and host state 35. INIT restores Global. The 530 host parameters
are unchanged. The new row settings have no individual automation IDs.
Only the existing global controls are host-automatable on this page.

## Version 0.4 controls and behavior

ARP is off by default, including when recalling a 0.3 or older patch. Existing
parameter and plug-in IDs remain unchanged. The seven new host parameters are
arpOn, arpSync, arpBpm, arpRate, arpOrder, arpOctaves and arpGate. All are saved
with the patch; held notes, pedal state and clock phase are transient.

The ARP page has eight controls: on/off, host tempo, internal BPM, rate, order,
octaves, gate and the existing base cutoff. The display shows a sixteen-step
rhythm/gate preview, not a pitch sequencer. The step highlight advances during
audio processing. Internal tempo is used when host sync is off or valid host
tempo is unavailable. Rates are 1/4, 1/8, 1/16, 1/32, 1/8 triplet and 1/16 triplet.
Orders are Up, Down and Up/Down without repeated endpoints, over 1–3 octave
layers. Within a layer, notes are ordered by pitch then MIDI channel. Notes above
MIDI 127 are omitted. Original channel and velocity are preserved.

The first held note starts immediately. Additional notes enter the next step;
releasing the last held note releases the current output immediately. CC64 holds
the input chord, without sustaining every generated output note. Channel all-off
commands clear only that channel. Switching ARP on/off clears sounding notes and
pedals; re-press notes after switching. Transport start restarts the pattern;
transport stop clears held arp notes. Playing while the host is stopped remains
available for auditioning. Host sync follows BPM; this first implementation does
not quantize the first note to the host PPQ grid or track timeline seek/loop
boundaries. Tempo, rate and gate edits affect subsequent steps.

Gate is 5–95% of step length; envelope release is additional audible time.
Pitch bend and channel pressure still reach the voice engine. The arp generates
internal voice events, not MIDI output. Latch, swing, random order and a step
sequencer are not included in this first version.

Try: turn ARP on, choose 1/16, Up and 2 octaves, gate 40%, then hold an E-minor
chord. For your existing piano-roll pattern, leave ARP off. Save the FL project
before installing updates. Version 0.3 is retained as a backup during installation.

This is original behavior. The supplied panel references show an arpeggiator
section, but the manufacturer's public specs do not establish its detailed modes:
https://www.shearelectronics.com/relic/specs/

Historical clarification (2026-10-29): the creator's NAMM 2017 interview describes
a 64-step polyphonic sequencer and distinguishes it from an arpeggiator. That
interview does not confirm a native hardware arp. See
[interview evidence by generation](../RELIC-INTERVIEW-EVIDENCE.md).

A subsequently supplied NAMM 2024 screenshot visibly labels ARP GATE % on the
hardware panel. This supports an arp-related control on that prototype; its modes
and operating behavior remain unverified. Do not generalize the 2017 description
to later versions or claim our arp implements the hardware's behavior.

## Verification

The native tests cover order and octave range, fractional sample timing, gate
length, exact block partition agreement across 54 mode/rate/sample-rate cases,
sustain, channel isolation, high-note limits and tested render allocation counts.
Wrapper tests cover audio partition parity, host/internal/fallback BPM,
transport stop, disabling the arp, state recall and legacy-preset bypass.
Editor and actual-module checks are required before installation.

## User listening reference, 2026-10-28

Holger confirmed enjoying the installed 0.3 instrument in FL Studio. Screenshots
show the following patch values; this is a partial transcription, not a complete
host preset (the filter envelope page and other state were not shown).

- Voice: detune 0 cents, pulse width .698, cutoff 381 Hz, Q 2.72,
  profile .736, drive 1.4, memory .58, recovery 145 ms, output .250,
  oscillator phase reset on.
- Motion: rate 7.13 Hz, vibrato -18 cents, pulse motion .072,
  filter motion .74 octaves, filter envelope amount 1.28 octaves,
  pressure depth -2 octaves.
- Amplitude: delay 0 ms, attack 0 ms, hold 2 ms, decay 57 ms,
  sustain .394, release 23 ms.

The Voice screenshot preceded the Motion screenshot and shows memory .80 /
recovery 250 ms; the later Motion and Amplitude screenshots show .58 / 145 ms.
Save the FL project to retain the complete patch.
