# Memory Lab Study roadmap

## Feature order agreed on 2026-12-28

This sequence takes priority over earlier planning lists. Dice history
shipped in [0.38 alpha.1](releases/v0.38.0-alpha.1.md).

1. **Copy and swap any two parts** in [0.39 alpha.1](releases/v0.39.0-alpha.1.md).
   Try Dice, copy P1 to P2, split the keyboard, tweak each sound and swap.
2. **Independent arpeggiators** in [0.40 alpha.1](releases/v0.40.0-alpha.1.md).
   Try [Four Part Flight](plugin/ARPEGGIATOR.md) with a held chord. Check
   P1 descending in sixteenths, P2 rising in eighths, P3 in triplets and
   P4 sustaining. Older projects retain shared ARP playback.
3. **Individual patterns and rhythm editing** in [0.41 alpha.1](releases/v0.41.0-alpha.1.md).
   Try [Crosswind](plugin/ARPEGGIATOR.md#crosswind). Change the 15-step bass
   to 16 and back while the lead, pluck and pad continue.
4. **Selective ARP randomization through Dice.** Choose which parts and
   pattern settings can change. Keep the other rhythms and sounds intact.
5. **Saw-bank shaping and trance sound design.** Compare new shaping controls
   on level-matched lead, pluck and pad sounds.

## Agreed next order (updated 2026-12-19)

1. **0.35 alpha.1 listening check completed on 2026-12-14.** Holger confirmed
   the five-setting transformation and audible Undo in FL Studio. Part 1
   copied back unchanged using the panel buttons. A duplicate header was
   rejected and prompted a clearer diagnostic in alpha.2.
2. **Capture and Copy Changes implemented in 0.35 alpha.2.** The automated
   replay checks Parts 1 and 3 across 512 values, excludes a reverted
   Part 2 edit and leaves output gain out. Holger confirmed on 2026-12-18
   that he already tested Capture and Copy Changes in FL Studio.
3. **Relative recipes implemented in 0.35 alpha.3.** [Try the v2 example](plugin/RECIPES.md)
   on two different starting sounds in FL Studio. Check the resolved values
   and compare Apply with Undo. Live listening is pending.
4. **Recipe Strength and Copy Relative implemented in 0.35 alpha.4.**
   Try the [combined FL check](plugin/RECIPES.md) with v2. Sweep 0–100%,
   listen across the 50% choice threshold, undo from a partial setting
   and replay the captured differences on another patch. Listening pending.
5. **OSC 2 Glide implemented in 0.36 alpha.1.** Holger heard a slide
   rolling Dice over sounding notes. Compare the original 20 ms with
   120 ms on OSC → Tuning, then try independent times in two layers.
   Listen in FL and check recall after reopening the project.
6. **Per-part playing modes and portamento implemented in 0.36 alpha.2.**
   Try the layered listening and project recall checks below.
7. **Optional colour themes.** Keep the current appearance as the default.

Later ideas include a library of reusable transformations, level-matched
comparisons with Freq Check and Samantha-generated recipes reviewed in the
same preview. A difference between snapshots records the final settings.
Determining which changes listeners hear as warmth or movement needs
separate listening experiments across different starting sounds.

## Per-part playing modes and portamento (0.36 alpha.2)

The [downloaded demonstrations](RELIC-INTERVIEW-EVIDENCE.md) show GLIDE
on the Relic and LEG on its allocator. The timing options and independent
part behaviour below are Memory Lab design choices.

In Parts, open Keyboard Modes. Mono prioritises the last key down and
returns to the most recently held key when you release it. Poly slides
from the sounding pitch of the latest voice whose key is still down.
Always also remembers the previous target across gaps. Pedal sustain alone
doesn't count as overlap. New and older patches start in Poly with Legato
and Glide off. Switching Mono/Poly clears the affected part's notes.

- **Legato** keeps envelopes running across overlapping notes. A detached
  note starts a fresh attack. Mono supports Legato with glide off.
- **Glide** moves pitch smoothly between notes. Choose Off, Always or
  Fingered. Fingered glides only when the keys overlap, independently of
  whether the envelopes retrigger.
- **Constant Time** takes the same duration for any interval. **Constant
  Rate** travels the same number of semitones per second. Compare a
  semitone with an octave to verify both.

Check repeated notes, interrupted glides, stealing, arpeggiator output,
MPE bends and all-notes-off in the host. Verify that switching modes
leaves no stuck notes or pitch jumps in other parts.

In FL Studio, layer a gliding mono bass, a poly pad with glide off and a
legato lead. Solo each part, compare overlapping and detached phrases,
then save and reopen the project and check the combined performance.

## Current evidence and remaining work

The [repeatable spectral and cutoff checks](native/QUALITY-CHECKS.md)
cover held saw tones, both drive stages, filter steps and fast sweeps.
The offline Voice Drive study on 2026-12-18 reduced off-harmonic power
in all 36 held-tone cases at both 2× and 4×. Audition 2× first, then
check delay alignment and polyphonic cost before deciding on an optional
mode. Fast automation at different host update intervals still needs listening.

The [four-part filter experiment](native/SHARED-FILTER-STUDY.md) found less
than 1% median time saved per 96 kHz workload. Leave the DSP unchanged.
Whole-processor profiling and live 96 kHz checks remain open.

The [first recipe prototype](recipes/README.md) works offline with four
cutoffs, partial tweaks, preview, Apply, Undo and original-value restore.
0.35 alpha.1 brings [text tweaks](plugin/RECIPES.md) into SOUNDS with
128 named controls per part and validation against the host parameters.
All 30 regression checks passed and the installed VST3 passed validation.
The default audio fixture matched 0.34 byte for byte. Full text recipes
remain open. Use .mlpatch for complete setups in the meantime. The FPSDK
form concept can reuse the examples. Its live mapping and write verification
belong to the separate FPSDK project.

Multi-part Dice, per-part motion sequencing,
Mute/Solo and saved Play selections are already implemented. Historical sections
below retain their original milestones and are not a list of outstanding tasks.

0.34 alpha.1 is built and installed with a verified backup of 0.33. All 29 plugin
regression checks passed (218.71 seconds; UIA lifecycle excluded). Original Start
matches the previous installed default sample-for-sample in the capture fixture.
Fresh/INIT Shared Drive zero and saved-value recall passed technical checks.
Holger confirmed the installed 0.34a1 in FL Studio: Shared Drive starts at zero,
the fresh sound is clear, and Original Start restores the driven starting sound.
The clean-start listening checkpoint is complete.

## Next route: hardware gaps after approved 0.20

The [2026-11-14 evidence audit](RELIC-COVERAGE-AUDIT.md) compares current code
with manufacturer specs and separately qualified supplied interviews.
Provisional sequence: 0.21 LFO polarity; 0.22 envelope character/timing;
0.23 filter modulation; 0.24 oscillator coverage; 0.25 optional voice-path
study; 0.26 stereo/unison; 0.27 parts/expression; 0.28 envelope-controlled
LFO depth; 0.29 optional extended low-pass bandwidth. Fidelity and release
review follow.
Stages can split; uncertain hardware features require evidence before coding.
These numbers do not promise completion. Preserve approved sound and all IDs.

Holger's agreed additions after the audit: modulation of modulators (start
with envelope-controlled LFO depth), explicitly designed MPE support, and a
switchable extended bandwidth experiment that can affect low-pass responses.
Keep the current bandwidth behavior as Legacy for older patches. Exact hardware
bandwidth laws remain unknown; do not label an approximation as Relic mode.
Assign dedicated stages when their designs/evidence are ready; don't squeeze
these into 0.21 polarity. MPE and modulator-depth routing are planned features,
even where complete hardware mapping is unavailable.

Compatibility policy agreed with Holger: use feature-level Legacy/New choices
where intentional behavior changes would otherwise alter saved sounds (notably
envelope contours, bandwidth and voice signal path). Preserve defaults and old
patch migration; avoid a separate switch for every internal implementation fix.

## Completed 0.28 modulation checkpoint

[ENV 3 FADE](plugin/LFO-FADE.md) shapes LFO 1 depth per note. It starts
at zero in older patches. Holger confirmed the vibrato fade and heard the same
behavior after reopening the FL Studio project with ENV 3 FADE at 100%.
The extended low-pass bandwidth experiment and fidelity review are next.

## Completed 0.29 low-pass bandwidth checkpoint

[EXTENDED LP BW](plugin/EXTENDED-LOW-PASS.md) is a per-part option on
FILTER / MODERN. It lets BANDWIDTH shape low-pass damping. The switch
defaults to Legacy. Holger confirmed the LP2 sweep and the Legacy switch
comparison in FL Studio. After reopening the project with Rubber Ridge,
he confirmed that EXTENDED LP BW was checked. FL Console read back
Bandwidth at 4.00 oct and Modern Profile at 0.135.

## Release-readiness checks

The short FL Studio loop with Rubber Ridge used all eight voices and
played cleanly. FL Studio's CPU meter reached 11%. Holger confirmed
automation playback for Cutoff and several other controls, including
Cutoff updating on both the Drive and Modern pages. He also reported
clean playback during a longer sound-design session in FL Studio.
Investigate any automation failures encountered in normal use.

## Workflow additions

### 0.33 release-readiness review, 2026-12-09

The existing plugin regression suite passed 29/29 checks in 197.02 seconds
on the prepared 0.33 build. This run excluded the UI Automation lifecycle
check under the parked crash-investigation policy. Actual installed-module
validation and Holger's Play isolation/project-recall approval are recorded
in the 0.33 release notes.

Remaining verification priorities from the source and evidence review:

- Motion-sequence coverage expanded on 2026-12-10. The dedicated check passed
  72 combinations of cutoff/profile/resonance, Classic/Modern filters,
  44.1/48/96/192 kHz and 17/127/512-sample buffers. It verifies finite audio,
  an audible-output difference against disabled lanes, unchanged base
  parameters, tempo changes, negative/forward/backward timeline positions,
  stopped continuation, fallback tempo and resumed host alignment. Existing
  note-offset restart, isolation and recall checks also passed. The first
  test attempt had Classic Profile at its upper bound, where positive
  modulation correctly clamps; centering the test baseline resolved it.
  The older combined integration fixture still leaves motion lanes disabled.
- Four-part offline timing measured on 2026-12-10: 36 runs at 48/96 kHz,
  64/128/512 samples, eight sustained voices, four LFOs and a motion lane per
  part, envelopes and drive. Median callback budget use was about 33–36% at
  48 kHz and 66–72% at 96 kHz. Some 96 kHz callbacks exceeded their budget;
  live verification/profiling is still needed before a realtime claim.
  PLAY off for Parts 2+4 did not consistently reduce cost. See
  [measurement method and raw results](plugin/PERFORMANCE-REVIEW.md).
  Holger's earlier clean FL playback at 11% covers a different musical setup.
- Isolated high-register PWM/drive characterization completed 2026-12-11:
  36 comparisons against same-bandwidth oversampled references. Static/5 Hz
  PWM oscillator residuals were below -99 dB in these fixtures; 12/24 dB
  clipping produced substantially larger residuals. Reference convergence
  and analysis controls passed. Full-patch/shared-drive and perceptual results
  remain open; no sound changes made. See
  [scope, limits and results](native/SPECTRAL-REVIEW-033.md).
- Reconcile historical evidence before making release claims. Several native
  documents describe pre-VST3 milestones. Hardware-equivalence claims still
  require controlled reference recordings.

This review found verification gaps. The passing regression suite does not
resolve these broader performance and spectral questions.

### Completed 0.33 saved Play selections

Subsequent 0.34 preparation: Holger requested a clean initial impression, with
Shared Drive zero on fresh instances and INIT. Preserve the old starting sound
as Original Start in SOUNDS, and preserve existing saved values and DSP behavior.
Build/validation status is tracked in the 0.34 release notes.

Holger's 2026-12-11 full-patch high-register Voice Drive listening check was
positive: the distortion was not unpleasant and he liked it. Keep the present
drive character; optional anti-aliasing remains future exploration, not a default
sound change or a measured perceptual necessity.

The Parts page saves each part's Play selection with the patch and project.
On 2026-12-09, Holger rolled all four parts with Dice and confirmed by ear
that Parts 1 and 3 sounded distinct individually and blended together,
with Parts 2 and 4 excluded. He saved the FL project, opened another
project, and reloaded the saved project. The selections and sound returned
correctly. This completes the FL listening and project-recall check.
Standalone patch-file recall has technical validation only for this milestone.

[0.33 alpha.1 release notes](releases/v0.33.0-alpha.1.md)

### 0.32 Per-part motion sequencing

**Parts → Sequence** has one tempo-synced, eight-point curve per part.
Route it to cutoff, filter profile or resonance, and choose host-aligned
looping or a restart on each new note. Curves and routing save with the
patch. Older sounds open with the lanes disabled. The first FL listening
check can use Mute and Solo to isolate the sequenced part.

[0.32 alpha.1 release notes](releases/v0.32.0-alpha.1.md)

### 0.30 Multi-part Dice

[Multi-part Dice](plugin/RANDOMIZER.md#multi-part-dice-in-030) optionally
rolls checked Parts 1–4. **Select All** and **Invert** set the scope.
The existing locks apply to each checked part, and one Undo restores the
whole roll. Single-part rolling is still the default. FL Studio listening
and workflow confirmation are pending.
Alpha.2 checks the part being edited when Multi-part is enabled with an
empty selection. Clearing all checks prompts you to choose parts.

## Completed 0.27 parts and expression checkpoint

[MPE PITCH](plugin/MPE-PITCH.md) adds independent member-channel bends
and a zone-wide manager bend. Existing projects use the earlier MIDI
behavior by default. Holger confirmed independent bends and project recall
in FL Studio with MIDI Out channels 2 and 3. Alpha.2 adds
[MPE PRESSURE](plugin/MPE-PRESSURE.md) for member-channel cutoff modulation.
Holger confirmed the dedicated pressure route and project recall in FL Studio.
Alpha.3 adds [per-note timbre from CC 74](plugin/MPE-TIMBRE.md). Holger
confirmed timbre isolation and project recall in FL Studio.

## Completed 0.26 stereo and unison checkpoint

[VOICE / EXPRESSION / STEREO SPREAD](plugin/STEREO-SPREAD.md) positions voices
across the main stereo output per part. Holger heard the effect with two
notes in FL Studio. [Unison](plugin/UNISON.md) adds one, two or four voices
per note within each part's reservation. Additional output buses remain
separate work.
Holger confirmed unison by ear and recalled the four-voice setting in FL.

## Completed 0.25 voice-path checkpoint

[DRIVE / AMP POSITION](plugin/VOICE-PATH.md) offers a choice between amp
envelope and velocity before the filter or after it. Existing patches start in
Legacy. The mode is selected when each note begins. Holger heard the clean
and driven differences and confirmed an older patch loaded correctly in FL.

## Completed 0.24 oscillator checkpoint

[Independent OSC 1 PWM](plugin/OSCILLATOR-PWM.md) adds signed LFO 1–4 and
ENV 3–4 depths per part. Older patches start with zero depth on these routes.
Existing PWM keeps its OSC 2 destination. Sync and cross-modulation remain
separate investigations. Holger heard the LFO 1 and ENV 3 routes, confirmed
OSC 2 isolation, and reloaded the saved PWM patch in FL Studio.

## Completed 0.23 filter-modulation checkpoint

FILTER / MOD ROUTES now offers ENV 3 and LFO 1 profile/Q depths, with zero
defaults and bounded outputs. See [route contract](plugin/FILTER-MODULATION.md).
Technical checks passed. Holger heard all four routes in FL Studio.
A single-oscillator setup isolated the envelope sweep from oscillator beating.
473 parameters, with all previous 457 IDs/order/ranges preserved. This is the
first explicit two-source step, not a completed general matrix.

## Completed 0.22 envelope-character checkpoint

Optional curves and time scaling are implemented and technically verified;
the planned amplitude listening and patch/project recall round is approved. See
[envelope contract](plugin/ENVELOPE-CHARACTER.md). Preserve Legacy/x1 for old
sounds; new stages apply on the next note. Modulation destinations remain
on ROUTES and other existing pages. There are 457 controls, with all previous
425 IDs/order/ranges preserved. Holger confirmed Legacy/Curved, x0.250/x2.000,
patch reload and project recall after FL restart.

## Completed 0.21 polarity checkpoint

Independent polarity is implemented, technically checked and approved in the
planned listening round. See [polarity contract](plugin/LFO-POLARITY.md).
Holger confirmed PULSE/SINE motion, patch/project recall after FL restart and
loading a 0.17 patch. Next: design optional envelope character/timing in 0.22.

## Completed 0.20 integration checkpoint

Combined-feature tests and actual VST3 preservation captures are documented
in [integration scope](plugin/INTEGRATION.md). No controls or DSP changes;
live CPU/dropout, FL automation recording/undo and hardware comparisons remain.
Holger confirmed the 0.20 fresh-instance, split, combined-motion and note-release
regression round. Next is the hardware coverage audit and a refreshed route.

Four native sounds are now connected to host state and the Parts editor.
Single / 2-layer / 2-way split / 4-layer use eight total voices. Sound pages,
starter sounds, Dice and output follow part selection; arp remains global.
Schema 15 / host state 17 store 409 controls, preserving the first 106 IDs.
18 plugin suites pass; native sources retain the earlier 9/9 result.
Thirty-four actual previous captures remain byte-identical.
Holger confirmed 0.19 layers, split, patch/project recall, voice reservations
and MIDI routing. See [parts scope](plugin/PARTS.md).
The 0.18 waveform/modern-filter and patch/project recall round is approved.

## Future software extra: readable sound recipes (2026-11-08)

Holger requested recording this idea and delegated implementation timing. Keep
the core Relic-inspired oscillator/filter work ahead of it; revisit after that
checkpoint rather than interrupting the current 0.17 listening round. No fixed
release number yet. This is a software convenience, not a hardware feature.

People should be able to jot down settings away from the DAW, exchange them as
plain text and paste them into the instrument. Accept human-readable labels and
tab paths, for example `Voice -> Sound -> Classic Profile = 0.5` or
`Envelopes -> ENV 3 -> Attack = 2000 ms`. Internal parameter IDs may remain an
optional exact form, but must not be required. Accept short names only when
unambiguous; explain unknown or ambiguous names without guessing.

Provide both directions: Copy settings as text and Paste recipe. Distinguish a
tweak recipe (only named controls change) from a complete recipe (all sound
settings, or an explicitly identified/versioned foundation plus overrides).
Partial tweaks are not guaranteed to reproduce the same sound on different
starting patches. Include a format/version marker and readable units for durable
exchange; resolve aliases to existing stable host IDs without changing them.

Parse and validate the entire recipe before changing anything. Preview matched
controls and values, with Apply / Cancel and one-action Undo. Reject unsupported
versions, conflicting repeated assignments, unknown names, invalid units and
out-of-range values without partial application. Treat pasted content strictly
as settings data, never executable commands or automatic file/network requests.
Full sound exchange should retain .mlpatch as the existing precise alternative.

## Historical 0.17 checkpoint (2026-11-07)

Eight additional routes are implemented: tremolo from each LFO, pitch from the
amplitude/filter contours, and PWM from ENV 3/4. SOUNDS offers optional auto-load.
All 14 plugin and six native suites pass; 19 real VST3 captures and exact
0.16 active-envelope/older-sound preservation pass. The first 92 host IDs
are unchanged, 100 total; patch schema 12, host state 14. New listening/UI
approval and installation are separate from this technical/source milestone.
See [routing scope and validation](plugin/MODULATION-ROUTES.md).

## Agreed addition for 0.17: optional preset auditioning

Add an "Auto-load on selection" checkbox to SOUNDS, off by default. When off,
keep passive browsing and the explicit LOAD SOUND action. When on, choosing a
sound loads it immediately through the same load path. Changing categories
only filters the list: repopulating the sound selector must not trigger a load.
Enabling the checkbox itself must not load the currently highlighted sound.
Preserve existing output and drive policy; UNDO LOAD restores the sound before
the most recent load. Remember the checkbox as a local browsing preference,
not a host sound parameter or part of .mlpatch/project state. Keep broader
modulation routing as 0.17's synthesis milestone; this is a bounded workflow
addition approved by Holger and implemented in 0.17, not in 0.16.

## Historical 0.16 checkpoint (2026-11-07)

ENV 3/4 add independent per-voice dAHDSR contours and pitch/cutoff depths.
All 13 plugin and six native checks pass; nine actual VST3 audio fixtures and
exact older-sound preservation pass. The first 76 IDs remain stable, 92 total;
patch schema 11 and host state 13. Holger confirmed 0.15 combined LFO 3/4,
patch recall and full FL restart/project recall. New-envelope listening is next.
See [four-envelope scope and validation](plugin/FOUR-ENVELOPES.md).

## Historical 0.15 checkpoint

Holger approved all eight 0.13 starting sounds and the 0.14 LFO 2 listening round:
filter, pitch and PWM, combined sources, tempo sync, retrigger/free run and recall
of Slow Wah, Fast Heart after edits/Dice. He explicitly approved keeping Dice
independent of ARP and continuing development. Preserve that scope; new LFO 3/4
also stay as set during Dice rolls.

0.15 implements four independent LFOs with the four existing shapes per source,
own timing/clock/retrigger and fixed pitch/PWM/cutoff routes. New depths default
inactive; 18 host controls append, 76 total, patch schema 10. All 12 plugin and six native checks passed; actual-module default/clocked and
user-patch audio preservation passed. The verified build is installed with a
0.14 backup. Holger's new-source musical approval remains pending. Extra waveform/range/routing coverage
remains an explicit gap rather than an implied part of the LFO-count milestone.
Use a copy of Holger's saved two-LFO patch for actual-VST3 sound preservation.

## Active 0.14 checkpoint (2026-11-06)

0.14 is now technically verified and installed after closed-host backup/hash
verification of 0.12. All 11 plugin and six native checks pass; musical approval
of LFO 2 and starting sounds remains pending.

0.13 is preserved as v0.13.0-alpha.1 after 10 plugin checks, actual VST3 validation,
unchanged default/legacy-clock captures and inspected editor screenshots. It was
not installed separately; the combined update went directly from 0.12 to 0.14. Holger chose to test its starting sounds with 0.14.

0.14 adds one independent second LFO, not four: own rate/shape, sync/division,
retrigger/free-run/fallback and pitch/PWM/cutoff depths. Nine controls append to
the existing 49, with inactive-depth defaults and schema-9 migration. Verify and
install with closed hosts, then STOP for Holger's requested musical test before
any 0.15/four-LFO expansion. See plugin/LFO2.md and the offline roadmap/index.html.

See [the current milestone checklist](MILESTONES.md) for synthesis coverage,
musical approval and the proposed 0.13-0.20 sequence. Historical entries below
are a development log, not a statement that every old limitation remains current.

## Listening approval and next milestone (2026-11-06)

Holger confirmed 0.12 AMP VELOCITY with his MIDI keyboard, then FILTER ENV VEL
and KEY TRACK in guided comparisons. He also confirmed DICE BYPASS DRIVES sets
both drives to zero and UNDO restores the pre-roll sound and drive values.
This closes that combined listening/interaction round, not the separate full
FL automation/undo/project-reload or saved-file migration verification.

0.13 in progress: eight original starting sounds with a category/sound browser,
explicit LOAD and one-step UNDO LOAD. Browsing is passive, output is preserved,
and starting sounds bypass both drives. No DSP, host-ID or schema change.
Holger wants progress toward the complete Relic-inspired instrument; preset
browsing is this bounded milestone, not completion of the hardware architecture.
Multiple independent LFOs/envelopes, wider modulation routing and multitimbral
voice organisation remain substantial separate work. Do not call this a faithful
Relic conversion or measured hardware match. Older entries below retain their
historical pending status; the confirmation above supersedes that status.

## Current 0.12 work (2026-11-03)

Holger explicitly authorized continuing before testing 0.11 alpha 2, intending
to listen to the changes together. Keep its bypass-checkbox check pending.
0.12 follows the planned expression milestone: filter note tracking around C4,
independent amp/filter-envelope velocity sensitivities, neutral defaults and
legacy migration. A VOICE/EXPRESSION subpage provides the new controls and
response previews. Dice preserves expression settings. See plugin/EXPRESSION.md
for the combined listening recipe and exact behaviour. Musical approval pending.
All nine plugin checks pass. Actual default and migrated clocked-patch renders
are byte-identical to prior captures; the expression UI was visually checked.

## Instrument project list (2026-11-02)

2026-11-03: Holger reports loving the installed 0.11 dice results and approves them
for now. He requested an extra drive-bypass option. 0.11 alpha 2 adds BYPASS DRIVES,
off by default, applying only on the next roll; undo restores the prior drives.
The new checkbox still needs its own live listening/interaction confirmation.

Finish Memory Lab before starting another instrument. Current list:

1. Memory Lab Study — active Relic-inspired hardware-to-VST3 experiment; not a
   verified faithful Relic emulation. Holger approved 0.11 dice; its new alpha-2
   bypass checkbox is technically verified and awaits live confirmation.
2. Wordless hybrid vocal/choir synth — blend a directly controlled formant layer
   with a physically modeled vocal source/tract and breath. One project with two
   approaches, not two separate instruments.
3. Genki Instruments Katla-inspired VST3 — previously recorded future idea.
4. Con Brio ADS 200 recreation — possible future research/build, not committed.
5. Technos 16pi / 16π recreation — possible future research/build, not committed.

### Con Brio ADS 200 and Technos 16pi (2026-11-02)

Holger explicitly requested retaining both as possible later instrument projects.
Con Brio's additive/FM/phase-modulation architecture and segmented envelopes are
the research interest. The 16pi's additive/resynthesis system and touch-console
workflow are the research interest; its inventor reports missing original
first-version hardware, making faithful reconstruction particularly uncertain.
Do not confuse 16pi with the later Acxel, for which a software recreation was
found during research. Search results do not prove the absence of other emulations.

Sources for later investigation:
- Con Brio original brochure: https://www.preservationsound.com/wp-content/uploads/2013/05/ConBrio_ADS_200.pdf
- Technos inventor's history: https://idarca.com/pages/acxel-en_hist1.html
- 16pi hardware history: https://idarca.com/pages/acxel-en_hist2b.html

Implementation strategy is undecided. Record the distinction discussed with
Holger: executing original firmware is different from independently implementing
behaviour. A formal clean-room project needs controlled analysis/specification
and implementation separation with records; merely using different AI assistants
does not establish that process. No firmware permission, rights clearance, exact
emulation feasibility or market demand has been established. Assess those before
committing to either recreation or distributing protected material. Current
Memory Lab work is independently written and hardware-inspired, not a documented
formal clean-room reconstruction.

## Requested extension: patch randomizer (2026-11-01)

0.11 implementation: DICE page with four section locks, protected output/drive/
arp/fallback BPM settings and one-roll undo invalidated by subsequent sound edits.
Per-instance UI session state only; no new sound parameters or patch schema.
All eight plugin checks pass; actual default/clocked audio is unchanged, and
generated-patch examples rendered through the VST3. Holger subsequently approved
the dice sounds; the alpha-2 checkbox remains to be checked live.
0.10 clock received Holger's musical confirmation; he also reports saving a
clocked patch. Live recall of that particular file was not independently checked.

Holger also requested INIT to restore the factory sound without needing a saved
default patch. Include that small usability addition in 0.10. It restores sound
parameters to their factory defaults and leaves the remembered patch folder alone.

Holger proposed a dice/randomizer for generating presets. Record it for after
0.10's LFO timing work, rather than expanding the current milestone. Proposed
first scope: bounded musical variation of oscillators, filters, envelopes and
motion, with output and intentional distortion controlled; optional section locks
and undo/restore of the previous patch. Keep it explicit and opt-in, preserve saved
patches/default sound, and distinguish it from hardware Relic equivalence. Exact
controls and implementation remain to be decided.

## Future project note (2026-10-31)

### Hybrid physically modeled choir (2026-11-01)

Holger proposed a future choir instrument with two blendable voice-generation
approaches: a directly controlled formant layer and a physical vocal model
(voiced excitation feeding a simplified vocal tract, with turbulent breath).
Both should offer vowel/tract shaping and expressive controls. Physical vocal
models naturally produce formants too; these are alternative implementations,
not a division between having formants and having none.

Holger confirmed the initial scope on 2026-11-01: wordless choir only, with
shapable vowels, evolving choir pads and breathy textures. Lyrics and intelligible
words are outside this first scope. Build
one expressive voice first, then add a small ensemble with individual pitch,
timing, vibrato, vowel and breath variation. Consonants, lyrics and intelligible
singing are separate, substantially harder milestones. No acoustic fidelity or
specific implementation has been established. Keep this as a future project;
finish the current Memory Lab work before starting implementation.

### Genki Instruments Katla

Holger requested recording Genki Instruments Katla as a future VST3 instrument
project/inspiration (video reference: "Genki Instruments Katla #2 | Winterdagen").
Research, implementation scope and any hardware-modeling claims are undecided.
Stay focused on completing the current Memory Lab project before starting it.

## Release policy and current installation

0.10 is implemented and technically verified: MOTION/CLOCK adds BPM sync and
retrigger/free-run, and INIT restores factory controls. Seven plugin checks pass;
actual default/legacy modulation parity and clock comparisons pass. Holger has
since confirmed the CLOCK effect works musically and reports saving a patch.
Holger also approved 0.9's shapes in FL on November 1.
See releases/v0.10.0-alpha.1.md for precise limits and validation scope.

2026-11-01: Holger provisionally accepts the current sound with drives off, and
also accepted voice drive down with shared drive enabled. Its intentional
clipping purpose was unclear. No DSP repair is claimed. Finish the 0.8 usability
update: explicit drive help, disabled/dimmed Classic Profile outside Classic,
and persistent successful patch-folder preference. Preserve sound/defaults.

0.9 scope (implemented and technically verified, 2026-11-01): extend the existing per-voice LFO
with triangle, saw and pulse waveforms alongside sine, update the waveform preview
and append a stable host control with old patches restoring sine. Six plugin tests
pass, with exact default and active sine-modulation VST3 audio parity against 0.8.
Holger subsequently confirmed the new shapes work musically. Waveform changes are
discrete and may cause intentional modulation jumps on held notes.
This is an incremental motion feature, not the full four-LFO Relic modulation system.

Tentative sequence discussed with Holger, not promised or frozen: 0.10 adds LFO
tempo sync/retrigger options; the proposed multiple-LFO/modulation expansion was
deferred when 0.11 became the requested patch-dice milestone;
0.12 expression/keyboard tracking; 0.13 starting patches and browsing; later 0.x
closes agreed gaps and performs compatibility/CPU/DAW validation. 1.0 is the
stable, documented, musically approved completion point. 1.x refines it; a possible
2.0 layering/splits/multitimbral expansion is a separate scope decision. Compare
hardware documentation before claiming equivalence or committing those features.

2026-10-30 priority: Holger reports possible persistent distortion in 0.8 and is
testing before 0.9. Keep the regression open. [Investigation](plugin/DISTORTION-INVESTIGATION.md)
found no parameter writes from tab switching and byte-identical actual VST3 audio
across 0.4/0.6/0.7/0.8 for three controlled settings. His affected patch/FL chain
still needs reproduction; do not infer musical approval from these checks.

Every verified, delivered numbered synth version receives an annotated source
tag and a published GitHub prerelease. This is a standing user instruction,
recorded in AGENTS.md. Tags point to the exact verified source and are never moved.
Versions 0.6, 0.7 and 0.8 are preserved as v0.6.0-alpha.1, v0.7.0-alpha.1 and
v0.8.0-alpha.1 respectively; their release notes live under releases/.
0.8 alpha 2 was installed and hash-verified on November 1, with the previous 0.8
bundle retained as a verified backup. 0.9 development follows that installation.

## Preserved milestone

v0.4.0-alpha.1 is the first tagged source prerelease: editable amplitude/filter
envelopes and an optional arpeggiator. Holger confirmed extended musical playing
in FL Studio and values the current sound's perceived analog character.
Preserve existing patches and the approved sound while adding features.

v0.4.0-alpha.2 preserves the subsequent patch save/load development milestone,
automation/accessibility checks and interview evidence as a source prerelease.
The installed plugin remains unchanged. See
[release notes](releases/v0.4.0-alpha.2.md).

## Later milestone: DAW knob automation

Initial work has started: FL Studio recognized Cutoff as last tweaked and played
an edited automation clip with visible knob/curve movement. Source-side parameter
and gesture checks passed. Project reload was followed by an unexpected FL exit
with a UI Automation provider-cleanup failure in the captured dump; provider
ownership and reliable recall remain unverified. See
[the detailed status](plugin/AUTOMATION.md).

Decision on 2026-10-29: park active crash investigation and continue instrument
development. Preserve the dump, analysis and isolated lifecycle regression;
resume triage if the crash recurs. Passing the isolated test does not establish
that FL Studio reload or VST3 module unloading is safe.

Requested by Holger on 2026-10-28: automate knob movements in the DAW to create
evolving sounds and record performances.

The current plug-in already exposes synthesis and arp controls through JUCE's
AudioProcessorValueTreeState, and editor knobs use parameter attachments. This
provides the host-parameter foundation; a complete FL Studio automation workflow
has not yet been verified. Current parameter changes reach the native core at
audio-block boundaries. Sample-accurate parameter automation is not claimed.

Acceptance criteria for the future milestone:

- Record a mouse-driven knob movement in FL Studio and replay it accurately.
- Create/edit host automation for cutoff, resonance, drive, envelope stages and
  arp controls; document a short verified FL Studio workflow.
- Have visible knobs and their response/curve displays follow host automation,
  including when switching editor pages.
- Verify begin/end gestures and undo behavior so recording does not merge
  unrelated knob movements into a single edit.
- Preserve parameter IDs and automation mappings when reopening projects or
  upgrading the plug-in. Confirm project save/reload with automation present.
- Check rapid ramps for zipper noise and bounded output; define smoothing and
  timing behavior per parameter without making discrete modes continuous.
- Keep envelope stage edits latched to the next note, unless a future explicit
  design changes that contract. Distinguish MIDI learn/controller mapping from
  host automation and verify it separately if added.

This is a recorded future task, not a claim that these host checks have passed.
The installed synth remains available for playing while the work is planned.

## Broader instrument direction

Version 0.5 is installed and verified. Holger approved the integrated per-voice
drive sound in FL Studio on 2026-10-29. The SAVE/LOAD and drive milestone is
preserved in v0.5.0-alpha.1; see releases/v0.5.0-alpha.1.md.

Next listening candidate: [independent oscillator levels and oscillator 2
intervals](native/OSCILLATOR-MIX-STUDY.md). Twelve level-matched clips and raw
renders are ready locally. All four native checks and independent WAV checks
pass. This experiment is not compiled into the plugin; listening review precedes
any live-control integration.

Holger approved all oscillator study examples as correct and very clean.
Version 0.6 development integrates separate saw/pulse levels and an oscillator 2
interval, with 20 ms smoothing, stable appended parameter IDs and old patch/state
migration. See plugin/OSCILLATORS.md. The installed 0.5 milestone and its tag
remain preserved while the new build is validated.

Version 0.6 is now installed and its actual installed module passed validation.
Holger approved the integrated instrument during musical playing. The 0.5 backup
and v0.5.0-alpha.1 tag remain preserved. Next listening candidate:
[noise before the filter](native/NOISE-STUDY.md), with six level-matched examples
and independent WAV checks. All five native CTest checks pass. The installed
plugin remains unchanged while this new source is auditioned.

Holger approved both noise-solo fixtures and the other noise examples as clean
and musically useful, and requested live integration. Version 0.7 development
adds WHITE NOISE to OSC, defaulting to zero, with old patch/state migration.
See plugin/NOISE.md. The installed 0.6 baseline is retained until validation and
the guarded update complete.

Version 0.7 is installed and its installed module passed validation. Holger's
integrated noise listening judgment remains open; the matched production noise
diagnostic reproduces all six approved offline examples exactly (see
native/NOISE-DIAGNOSTIC.md). Keep that concern distinct from technical checks.

Next isolated candidate: [filter families](native/FILTER-FAMILY-STUDY.md).
Twelve level-matched examples compare the existing LP2, cascaded LP4, normalized
BP4 and a BP4/LP2 blend, including a shared-drive context. Equation/impulse,
render and independent WAV checks pass. Installed 0.7 is unchanged.

Following the request to continue, 0.8 development integrates optional filter
families with a FILTER page, preserved Classic default, continuously running
filter paths and 20 ms output-weight smoothing. Old patch schemas restore Classic.
Musical approval remains open. The production engine matches all twelve study
contexts within 3.72529e-09 absolute sample error after settling. See
plugin/FILTER-FAMILIES.md for behavior and validation status.

The next sound experiment is an isolated [per-voice post-filter drive study](native/VOICE-DRIVE-STUDY.md).
Six matched listening clips compare bypass/+8/+24 dB on a note and chord. The
original experimental stage was not compiled into the plugin. Holger found all three
settings clear and good, without perceived flattening or unwanted distortion;
no preferred gain setting was specified. Version 0.5 development integrates an optional per-voice drive, defaulting to exact bypass. See plugin/VOICE-DRIVE.md for its signal path and limits.

Development step on 2026-10-29: SAVE/LOAD patch files now preserve all 35 controls
independently of the host project. File validation and roundtrip tests pass, as
do the existing wrapper/automation/accessibility and actual-module checks. The
installed plugin is unchanged; native dialogs in FL still need verification.
See [patch file behavior](plugin/PATCHES.md).

Continue incrementally toward richer oscillator, filter, modulation and allocator
features using the hardware evidence and explicit modeling limits. Earlier
research/implementation ordering is retained in NEXT-VOICE.md and
VOICE-EVIDENCE.md; those documents also contain historical milestone status.

## After the core work: optional skins (Holger, 2026-11-15)

Revisit only after the planned synthesis, fidelity and release-readiness work
is complete. Start with color themes sharing the existing layout, such as
dark/mint, light and amber. Keep the current appearance as the default.
Store theme selection as a local UI preference, separate from sound patches
and host sound parameters. Check contrast, readable control states and resizing.
Alternative knob artwork or layouts are optional later scope, not required
for the first theme implementation. No version or implementation date assigned.
