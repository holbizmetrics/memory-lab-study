# Repeatable cutoff and spectral checks

Run `cmd /c native\check-quality.cmd` from the repository root on the Windows
development machine. The script uses Visual Studio 18 Insiders, C++17 and
`py -3` with NumPy and SciPy. It rebuilds both probes. Run one copy at a time
because the compiler targets share names. No host or installation is needed.

Each run creates a new `outputs/quality-<timestamp>/` folder with a JSON report,
source and executable hashes, and 48 kHz WAVs. In filenames the first number
is 0 for Classic or 1 for Modern, followed by test, MIDI note, drive code
(0 clean, 1 Shared Drive 5, 2 Voice Drive 24 dB) and update spacing in samples.
For listening, start low. The main WAVs preserve raw levels. The isolated
subfolder contains the [PWM and clip reference test](SPECTRAL-REVIEW-033.md)
including level-matched examples. Raw results stay local.

## 2026-12-15 measurements

One held saw at full velocity, Q 0.9, no pulse, detune, noise or modulation.
The native Synth renders through the envelope, filter, voice drive and shared
stage. Each case settles for two seconds. Test rates are 44.1, 48 and 96 kHz,
with Classic low pass and Modern profile 1. The test-only accessor reports
smoothed base cutoff before modulation. No audio algorithm changes.

### Held tones

One-second coherent spectra at 440, 1760 and 3520 Hz with cutoff 10 kHz.
The metric sums power outside DC and integer harmonics relative to total AC
power. Lower is cleaner. It can miss foldback landing on harmonics and can
include other time-dependent artifacts. It is neither dBFS nor a listening score.

| Worst of 18 measurements per setting | Off-harmonic power |
|---|---:|
| Clean | −100.85 dB |
| Shared Drive 5 only | −45.76 dB |
| Voice Drive 24 dB only | −20.05 dB |

At 3520 Hz with Classic and 24 dB Voice Drive the strongest unexpected line
moves from 5380 Hz at 44.1 kHz to 9280 Hz at 48 kHz. Both match the reflection
of 11 × 3520 = 38720 Hz. The individual lines measure −27.92 and −28.95 dB
relative to AC power. This is strong evidence of aliasing in that stress case.
The clean setting is the appropriate comparison. Changing drive also changes
the intended timbre.

### Cutoff

Steps from 200 to 12000 Hz and back matched the 20 ms exponential response
within 0.000001 Hz in all six cases. The time constant means about 63% of
the change in 20 ms. All 18 sweep renders were sample-identical when each
block was subdivided into calls of at most 37 samples with unchanged targets.

The separate automation test sweeps up and down in one second on a logarithmic
frequency scale. Against a target refreshed every sample, the largest measured
cutoff differences at block ends at 48 kHz were 10.25, 40.06 and 180.57 cents
for 64, 256 and 1024 samples between updates. These measure filter tracking,
not oscillator tuning. Audio residuals include timing differences. They cannot
establish audible zipper noise. Actual DAW scheduling, modulated cutoff,
multiple simultaneous voices and listening remain separate checks.

## Saved patch and motion lane

Build the Release MemoryLabSmoke target in outputs/plugin-build first. Run
`py -3 plugin/check-cutoff.py "outputs/Memory Lab Study Cutoff Test.mlpatch"`
with NumPy. A second argument can specify a different smoke executable.
The patch is a local input. Each run writes raw left-channel samples, a JSON
report with patch and executable hashes, and listening WAVs under
`outputs/cutoff-<timestamp>`. The WAVs share one gain and have 10 ms fades.
Measurements use the original samples.

Each six-second render loads a fresh processor with no host playhead. MIDI
40, 55, 59, 64 at velocity 100 drives the saved arpeggiator. Compare saved,
knob (one update per block, base to −2 to +2 octaves and back), and triangle
(Part 1 cutoff, four beats, ±2 octaves, loop, 130 BPM fallback). At 48 kHz
try triangleD with MIDI 38, 55, 57, 62, or compare the original triangle
against noFilterLfo (remove only the LFO 1 cutoff route), sine (change LFO 1
shape for all its routes) and lowQ (Q 0.9). The saved patch stays untouched.

At 48 kHz the saved, knob and triangle peaks were −22.23, −22.23 and
−22.81 dBFS. Triangle output matched exactly at 64 and 1024 samples per
block. The knob receives different target schedules and is expected to differ.
The script rejects invalid, silent or incomplete output, changes to the input
file during testing and block-dependent triangle output for this fixture.

The control holds A4 with the lane, arp, filter motion, filter envelope
amount, vibrato, PWM and detune off. Its last second measured −110.45,
−114.31 and −100.88 dB off-harmonic power at 44.1, 48 and 96 kHz.
Only the control uses this metric. Changing notes and modulation can produce
legitimate off-harmonic energy. Other patches may require different controls.

## Offline Voice Drive comparison, 2026-12-18

Run `cmd /c native\check-drive.cmd` from the repository root. This uses
the same compiler and Python with NumPy. Each outputs/drive-* directory
contains raw timings and floats, report.json and nine RMS-matched 48 kHz
Classic WAVs at 24 dB. Start at low volume, particularly for 3520 Hz.

Repeat the held saw comparison above at 12 and 24 dB Voice Drive. For
each of the 36 combinations compare the existing clipper with one or
two cascaded 33-tap Blackman half-band stages surrounding the same clipper.
Each pass settles for a second and times one second of native synthesis.
Rotate order across five passes, take each median and report the median
percentage increase across combinations. These wall times include one
held voice and exclude the host and editor.

| Factor | Worst off-harmonic power at 12 dB | At 24 dB | Extra render time | Delay in samples |
|---|---:|---:|---:|---:|
| 1× | −33.62 dB | −20.05 dB | baseline | 0 |
| 2× | −46.87 dB | −33.27 dB | 7.0% | 16 |
| 4× | −55.26 dB | −41.41 dB | 15.9% | 24 |

Every case improved by at least 12.25 dB at 2× and 18.37 dB at 4×.
Fundamental and RMS changes stayed below 0.004 and 0.05 dB respectively.
The WAVs compensate delay by rotating a periodic steady-state excerpt.
The probe shares filter history across calls for one held voice only.
Before integration test separate voice histories, note stealing, bypass
alignment, automation through the first dB, eight-voice cost and listening.
Existing patches retain the current clipper.

## Native regression policy

The runner fails for invalid renders, failed clean/folded controls, clean
off-harmonic power at or above −75 dB, cutoff errors above the 0.00001 Hz
tolerance, nonmonotonic step responses, block partition differences, clean
pulse/PWM residual at or above −90 dB or failed isolated reference convergence.
These are engineering thresholds for these fixtures. Driven spectra and
automation timing differences are recorded for review. Deliberately improving
drive aliasing should never fail a test that demands today's artifacts.
