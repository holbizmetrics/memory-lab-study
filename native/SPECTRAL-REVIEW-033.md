# Isolated PWM and voice-drive review — 2026-12-11

## Finding

The current oscillator bank closely matches the same-bandwidth Fourier reference
in the tested static and 5 Hz PWM cases. Applying the steady per-voice hard-clip
law creates appreciable residual relative to a low-passed oversampled reference,
especially at 24 dB drive. This motivates listening and an optional anti-aliased
drive experiment, not a change to the approved default or existing patches.

| Drive | Residual relative to reference, across 12 fixtures |
|---|---|
| Bypassed | -132.46 to -99.41 dB |
| 12 dB | -43.77 to -24.72 dB |
| 24 dB | -25.87 to -12.76 dB |

These are mean-square residual/reference ratios expressed in dB, not dBFS or
perceptual ratings. The largest residual is 48 kHz, 6 kHz fundamental, 5 Hz PWM,
24 dB drive. Foldback can overlap intended harmonics, so an off-harmonic-bin
measurement alone would miss some differences.

## Method and scope

`spectral-review.cpp` directly uses the production `OscillatorBank` from
`voice.hpp`. It emits one second at 48/96 kHz, fundamentals 1/3/6 kHz, with width
0.43 or sinusoidal 5 Hz width modulation from 0.1 to 0.9. Pulse level is 0.28.
Its drive columns duplicate the production steady >=1 dB fully-wet law:
`clamp(x * 10^(drive/20), -1, 1)` at 12 and 24 dB. This does not invoke the full
voice render path. Filters, envelopes, parameter smoothing, mixes, and shared
MemoryDrive are excluded. This is 12 source fixtures and 36 output comparisons.

`spectral-review.py` independently generates the direct Fourier pulse sum with
the *target rate's* harmonic-bank weights fixed, at 8x, 16x and 32x resolution.
It applies the same clip law, then Fourier-resamples to the target rate. Integer
frequencies and modulation rates make the one-second signals periodic, allowing
this ideal offline low-pass without boundary transients. Intended PWM sidebands
are included in the reference, rather than classified as unwanted energy.

All 16x-to-32x reference differences met the predeclared -60 dB relative limit;
the worst was -65.98 dB at 24 dB drive. This convergence is well below the driven
residuals. Below-Nyquist preservation and an intentionally above-Nyquist tone
control passed. All compiled outputs were finite.

Important limits: these coherent frequencies can favor table lookup; there is
no arbitrary-pitch, fast-modulation, transient, full-patch, or perceptual claim.
The clean residual measures interpolation/numerical/reference differences as
well as any foldback, not a universal alias-power bound. Raising the target
sample rate also changes the source bank bandwidth, so cross-rate differences
are not a controlled estimate of oversampling benefit. The within-rate
references deliberately hold that bandwidth fixed.

## Evidence and reproduction

- Tracked numerical results: `spectral-review-033-results.json`.
- Local raw files, source/executable hashes, frozen method and results:
  `outputs/spectral-review-033-20261211/` (`contract.json`, `report.json`).
- Listening comparison: `outputs/spectral-review-033-20261211/index.html`.
  Actual and ideal-reference examples are independently matched to -24 dBFS
  RMS. Listening is UNASSESSED. Reference clips are not an implemented realtime
  quality mode and carry no CPU/latency promise.

Build `native/spectral-review.cpp` with C++17, optimized and precise floating
point (local helper: `outputs/build-spectral-review.cmd`), producing
`outputs/spectral-review.exe`; run `py -3 native/spectral-review.py` with NumPy
and SciPy. The script refuses to overwrite the dated evidence directory.

Next: listen to actual versus reference at matched level, then test relevant
full patches before deciding whether a selectable anti-aliased drive warrants
its CPU cost. No production DSP, plugin version or installed bundle changed.
