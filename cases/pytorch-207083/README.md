# PyTorch #207083 — TunableOp validation guard

[Upstream issue](https://github.com/pytorch/pytorch/issues/207083) | [NH Applied reviewed findings](https://github.com/pytorch/pytorch/issues/207083#issuecomment-7454107210)

## Captured qualification (6 December 2026 UTC)

The reporter identified an inverted validation predicate in LoadTuningResults. This independent host fixture preserves the relevant upstream function bodies with standalone adapters; it compares the original predicate, the proposed not-FAIL predicate, and the post-parse ReadFile gate model. It does not link PyTorch, run the actual ReadFile implementation, use a GPU or invoke real backend validators. It is not an upstream patch or claim of upstream acceptance.

The two pinned source revisions are [reporter 6b36411a](https://github.com/pytorch/pytorch/tree/6b36411a7108e6edfe65cfc182bbc35c3695c4e1) and [current 79f8393d](https://github.com/pytorch/pytorch/tree/79f8393d62864712919865e5fe9656411f57b0f2). The fixture uses source-derived 2.16.0 and 2.17.0 version constants and an intentionally synthetic LAB_VERSION callback. No runtime version getter was queried.

| Gate | State + API contract |
|---|---:|
| Original LoadTuningResults | 0/28 |
| Proposed LoadTuningResults guard | 28/28 |
| ReadFile post-parse gate model | 28/28 |

All 84 recorded observations matched the independent expectations, including the intentionally defective baseline. The original guard admitted 12 invalid nonempty payloads; the proposed guard admitted none. Valid disjoint results merged while preserving the existing key/time pair. Rejecting invalid results preserved the entire seeded state. The matrix spans seven validator conditions, empty/nonempty payloads, two source-version constants and three gate variants.

## Files and reproduction

- [fixture.cpp](fixture.cpp): original byte-identical isolated host fixture with source-derived implementations and adapters.
- [historical-result.txt](historical-result.txt): byte-identical recorded output, with complete API, exception and state observations.
- [source_pins.json](source_pins.json): exact upstream source URLs, Git blob IDs and SHA-256 values, including version provenance.
- [check_results.py](check_results.py): independent public-package oracle; verifies row identity, state, validation, exception, manager access, and totals.

Validate the historical output without compiling:

    python check_results.py historical-result.txt

For a fresh host run, copy fixture.cpp into a new temporary working directory and compile in an initialized MSVC developer shell (captured run: native Windows AMD Clang 21):

    clang++ -std=c++20 -O0 -Wall -Wextra -fuse-ld=lld fixture.cpp -o fixture.exe
    .\fixture.exe

The fixture writes result.txt in its working directory. Run check_results.py against that fresh file. Do not overwrite the historical evidence.

Remaining qualification: upstream ATen integration and independent real TunableOp tests using the installed PyTorch/ROCm or CUDA configuration, including the actual file read path and backend validators.

## Attribution

Original TunableOp derives from ONNX Runtime (Microsoft, MIT) and was adapted into PyTorch by AMD. See [NOTICE.md](NOTICE.md) and [LICENSE-PyTorch](LICENSE-PyTorch). No compiled binaries are distributed.
