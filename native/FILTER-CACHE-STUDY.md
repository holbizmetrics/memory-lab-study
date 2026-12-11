# Isolated Modern filter cache experiment — 2026-12-11

Decision: **do not integrate this candidate as-is**. This experiment changes no
production header, host parameter or installed plugin.

`filter-cache-study.py` derives a separate candidate header from the production
Modern filter, preserving arithmetic and all state updates. It caches center,
band corner, bandwidth and resonance calculations only while their exact inputs
are unchanged. There is no quantisation or reduced modulation update rate.
The source SHA-256 used was
`8d697047ae7dcffd9846c160052c892f36d58041efdbb8386aeca3df84ac9218`.

Build: run the generator, then compile `native/filter-cache-study.cpp` with MSVC
C++17 `/O2 /EHsc /fp:precise`. Example from a developer command prompt:

```
python native/filter-cache-study.py
cl /nologo /std:c++17 /O2 /EHsc /fp:precise native/filter-cache-study.cpp /Fooutputs/filter-cache-study.obj /Feoutputs/filter-cache-study.exe
outputs/filter-cache-study.exe
```

## Correctness and timing

All five output anchors and their moving-profile blend were bit-identical as
doubles in 16 contexts: four rates (44.1, 48, 96, 192 kHz) and four fixtures,
131,072 samples per context. Fixtures cover steady coefficients, moving cutoff,
moving cutoff/Q/bandwidth/extended control, and abrupt boundary/clamp changes,
sample-rate changes and explicit filter reset. Both outputs were checked finite.
This establishes isolated-filter equality in these fixtures, not whole-plugin
or arbitrary-input equivalence. It does not exercise Classic/family switching.

Eighty paired timings alternate baseline/candidate order across five repeats,
after warming both. Input preparation and verification are outside the timings;
results are consumed to prevent dead-code removal. Machine scheduling is not
controlled. Raw data: [CSV](filter-cache-study-results.csv).

Median percentage saving across the 20 pairs per mode (positive is faster):

| Mode | Workload | Saving |
|---|---|---:|
| 0 | Steady coefficients, moving profile | 54.5% |
| 1 | Continuously moving cutoff | 13.3% |
| 2 | All coefficient inputs moving | -9.6% |
| 3 | Repeated values with abrupt changes/resets | 48.2% |

These are Modern-filter timings, **not whole-instrument CPU savings**. Individual
measurements vary considerably. The fully modulated fixture regressed, so the
candidate is not a general improvement for an instrument emphasizing motion.

## Next performance decision

Keep the installed 0.34 unchanged. A stronger next candidate is sharing identical
same-sample calculations between Classic/extended/Modern paths while preserving
each path's state and arithmetic, rather than testing every input for a cache hit.
Measure that in the complete processor fixture before choosing integration.
Any integration needs family transitions, motion, saved-state and full audio
parity checks, plus renewed live testing. The 96 kHz release-readiness question
remains open; this experiment does not settle it.
