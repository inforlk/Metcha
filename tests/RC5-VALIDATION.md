# Gemina 2.0.1 RC5 — local candidate, 2026-12-22

RC4 base: Gemina-2.0.1-rc4-source.zip
SHA-256: 629a7dc270f843a3b3e2c45eed03a934577224f170fb39d0c133add2f5e0f7f6

Alternative reviewed: Gemina-2.0.1-optimizado-source.zip
SHA-256: 8ba07c973cbf974ce09ead37c2812cf2a154b34b99302e893af5c688b51a6ea6

RC5 is an experimental source candidate, not an official release.
The plugin/module slugs and manifest version remain Metcha/Gemina, 2.0.1.
No source, tag, draft, release, or VCV Library submission has been changed on GitHub.

## Retained
- Cache the exact original RC4 pitch calculation; do not substitute an approximation for std::exp2.
- Replace modulo with bounded wrap for echo ring indexing.
- Equivalent bit masks for woven (INLV) JOIN.
- C++11 guarded initialization of the shared factory wavetable bank.

## Deferred
- Custom exponential: significant audio discrepancies in independent comparisons.
- Parallel/precomputed wavetable generation: tiny floating-point differences caused PULSE discrepancies in aggressive-math tests.
- Skipping unused oscillator/FOLD computations: transients on reconnect.
- Block filter rearrangement: round-off differences, and mixed measured performance.
- Lazy echo allocation: reduced RSS in Linux but introduced small differences in expanded dynamic tests with aggressive math.
- Additional mip and shape caches: measurable regressions in some workloads.
- Module-level control caching: not adopted without Rack integration tests.

## Validation
Environment: Linux, GCC 14.2.0. Standalone DSP tests only.
- Existing regression and quality tests pass.
- New optimization test passes (concurrent factory initialization, echo reset, pitch cache, interleave), including ASan and UBSan. LeakSanitizer is unavailable under the environment tracer; leak detection was disabled for that run.
- 786 deterministic cases, 3,440,640 frames per setting; four output samples per frame, 13,762,560 float samples. All 16 JOIN modes, all three quality levels, modulation, sync, chords, LFO, FX, bank transitions, custom waves, quality/sample-rate changes.
- Factory and custom table arrays and all four audio outputs are byte-for-byte identical against the RC4 baseline with GCC -O3, both standard and -funsafe-math-optimizations.
- Reproduce: from source directory, run `make test` and `tests/compare_rc4.sh /path/to/rc4/source`.
- CPU microbenchmarks: 15 combinations (3 quality levels x simple oscillator, chords, FM, fold, vocoder), 200,000 frames per case after warmup, median of three rounds, all sound output calculations active. GCC -O3: 0.7% aggregate time reduction, median case -1.9% (slowdown), range -8.6% to +17.0%. GCC -O3 -funsafe-math-optimizations: 3.6% aggregate reduction, median case 6.5%, range -12.8% to +14.1%. Negative means slower. This is not a VCV Rack CPU meter result. Benchmarks can vary with platform, compiler and patch.
- To reproduce CPU measurements, compile `tests/bench_rc5.cpp` against each version's `src` include directory with the same compiler/flags; run three times, compare median CPU time per case.
- Windows runtime testing and full plugin builds (including macOS) remain pending; Rack SDK and Windows toolchain were not available in this environment. No installers were built.

Prefer the official draft RC4 until RC5 is compared in the actual Windows VCV Rack application. The RC5 source retains RC4 panel assets, manuals, presets, menus, patch identifiers, and bundled patch unchanged.

## Final release follow-up

The preceding notes record the initial local candidate assessment. RC5 subsequently passed the Windows and Linux builds and the standalone DSP tests in GitHub Actions. The final 2.0.1 source retains the same RC5 sound engine, module code, panel assets and example patch. The release includes updated documentation; the developer confirmed testing the candidate in Rack before promoting it.
