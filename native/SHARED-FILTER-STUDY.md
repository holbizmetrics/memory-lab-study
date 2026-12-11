# Sharing the center frequency calculation

Keep the production engine unchanged. This follow-up to the [cache study](FILTER-CACHE-STUDY.md)
computes one center tangent per voice per sample for Classic, extended and Modern.
The existing voice cutoff clamp already puts that frequency inside Modern's bounds.
Each filter still advances its own state. The generator creates private headers
under outputs/shared-filter. Only the study's voice path uses these headers.
The generated Classic and extended methods take a coefficient in the cutoff
argument and must stay private to the experiment.

Run from the repository root in an MSVC developer prompt.

```
python native/shared-filter-study.py
cl /nologo /std:c++17 /O2 /EHsc /fp:precise native/shared-filter-study.cpp /Fooutputs/shared-filter.obj /Feoutputs/shared-filter.exe
outputs/shared-filter.exe
```

All 42 paired stereo renders matched byte for byte across 44.1, 48, 96 and
192 kHz. Each engine starts with eight sustained voices across four parts,
cutoff motion, four LFO routes and both drives. Each run covers about 250 ms.
After the first fifth, time the native render call for each block, alternating
which engine goes first every four blocks and reversing order across repeats.
The [measurements](shared-filter-results.csv) give nanoseconds per stereo frame.
An initial serial experiment was sensitive to machine load and motivated this
interleaved comparison.

| Mode | 96 kHz setting | Median time saved | Faster pairs |
|---|---|---:|---:|
| 0 | Mixed Classic and Modern, moving cutoff | 0.39% | 5/8 |
| 1 | Modern on all parts, changing Q, bandwidth and profile | 0.59% | 5/8 |
| 2 | Family changes and Modern toggles during modulation | 0.63% | 7/8 |

Modes 0 and 1 use 128 frames, mode 2 uses 127. Short toggles exercise
crossfades and may leave the Modern path running between toggles. The small
savings do not justify an integration change. This native test excludes JUCE,
FL scheduling and audio device deadlines. It cannot establish live 96 kHz
reliability. For further optimization, profile the whole processor first.
