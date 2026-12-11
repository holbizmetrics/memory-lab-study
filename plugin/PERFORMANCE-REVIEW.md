# Four-part processor timing review — 2026-12-10

Measured locally on Intel Core i7-11700, Release `/O2 /Ob2 /DNDEBUG`.
The processor source is the delivered 0.33 alpha.1 revision de2a41c;
the review adds test code only and does not replace the installed plugin.

Reproduce with `MemoryLabSmoke.exe --performance-review`. Raw observations:
[performance-review-033.csv](performance-review-033.csv).

The fixture reuses `integrationSetup(processor, 0)`: four parts, two sustained
notes on each part's independent MIDI channel, four LFOs per part, extra
envelopes, oscillator mixes, alternating Classic/Modern filters, noise,
shared drive and per-voice drive. It additionally enables a bipolar cutoff
motion lane on every part, with host tempo/PPQ at 137.3 BPM. The fixture asserts
eight active voices and finite, non-silent output in every run. Its low output
setting is intentional; this is not a maximum-loudness or worst-case fixture.

Each fresh processor warms up for approximately 0.25 audio seconds, then times
approximately one audio second of processBlock callbacks. Preparation, sample
inspection and reporting are outside the timed region. Three serial repeats
alternate the order of all-audible and Parts 1+3-only. No editor, VST3 wrapper,
audio device or FL project is involved. Machine load and scheduling are not
controlled, so results are descriptive, not realtime reliability guarantees.

## Results

All four parts audible; median of the three per-run callback medians:

| Sample rate | Buffer | Callback time | Block budget used |
|---|---:|---:|---:|
| 48 kHz | 64 | 470.7 us | 35.30% |
| 48 kHz | 128 | 942.2 us | 35.33% |
| 48 kHz | 512 | 3625.8 us | 33.99% |
| 96 kHz | 64 | 467.5 us | 70.13% |
| 96 kHz | 128 | 929.2 us | 69.69% |
| 96 kHz | 512 | 3673.2 us | 68.87% |

Across both audibility settings and all repeats, median budget use was
32.995–35.856% at 48 kHz and 65.989–71.940% at 96 kHz. All observed 48 kHz
callbacks fit their nominal budget. Some 96 kHz callbacks exceeded it:
the largest observation was 2673.1 us against a 1333.3 us budget at 128 samples
with Parts 1+3 audible. This offline observation cannot establish an FL dropout
or distinguish processing work from thread preemption. It identifies a useful
96 kHz live verification and profiling case.

Disabling PLAY for Parts 2+4 showed no consistent timing reduction. All eight
voices remain active by design, preserving ongoing voice and motion state.
PLAY is not a CPU bypass.

No nonfinite samples occurred. Peak magnitude across the fixture runs was
below 0.034. This is fixture-specific, not a general headroom bound.

Holger's earlier clean FL playback at about 11% remains a separate musical
observation with different settings. These percentages describe callback time
divided by buffer duration, not Windows CPU utilization or an FL meter reading.
No sound-changing optimization is justified solely by comparing those numbers.

Next useful performance work: reproduce the demanding fixture in a live 96 kHz
project if that rate matters to use, and profile its hot paths before choosing
an optimization. Spectral characterization remains a separate review item.

## 0.34 baseline and code inspection, 2026-12-11

Repeated the same 36-run fixture on the verified 0.34 binary, with no DSP
optimization. All runs retained eight active voices and finite, non-silent audio.
Raw observations: [0.34 timing CSV](performance-review-034.csv).
Across repeats and buffers, all-audible median callback budget use ranged from
20.69–31.45% at 48 kHz and 41.07–77.34% at 96 kHz. With Parts 2+4 disabled,
the ranges were 20.62–36.64% and 41.30–69.90%. Machine load was uncontrolled;
these are not evidence of an improvement over 0.33 or FL dropout measurements.

Source inspection confirms that part audibility is applied after rendering:
disabling PLAY does not suspend the voice/filter/modulation state. Retain this
behavior unless a separately designed suspend/resume policy is approved.
Every active voice advances the Classic and extended filter paths, plus Modern
when enabled. These paths contain repeated cutoff-related transcendental
calculations. This identifies coefficient reuse as a candidate to measure,
not a proven hot-path attribution. Keeping filter states advancing is essential
to preserve switching behavior; removing unused paths is not a safe shortcut.

Next experiment: isolated timing of filter coefficient preparation versus state
updates, followed by a controlled before/after candidate with identical audio,
including moving cutoff, family changes and variable sample rates. No production
DSP or installed plugin was changed by this investigation.

The subsequent [isolated filter cache study](../native/FILTER-CACHE-STUDY.md)
preserved all tested samples exactly but regressed with fully moving coefficients.
The [follow-up study](../native/SHARED-FILTER-STUDY.md) shared the center
tangent across filters in the four-part native engine. All 42 paired renders
matched exactly. Median render-time savings stayed below 1% in each 96 kHz
workload. Neither candidate was integrated. Whole-processor profiling and
live high-rate verification remain open.
