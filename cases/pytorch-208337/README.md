# PyTorch #208337 — FP64 softmax precision

[Upstream issue and reporter's diagnosis](https://github.com/pytorch/pytorch/issues/208337) | [NH Applied independent regression contribution](https://github.com/pytorch/pytorch/issues/208337#issuecomment-7457502097)

The reporter identified two float-only __expf calls in ROCm's wide-row fast softmax path, and proposed double-only exp for the denominator and output epilogue. NH Applied independently tested the correction's numerical contract, rather than claiming to discover the defect or replace the reporter's work.

Captured 6 December 2026: 96 independent Python arithmetic/route model controls, 159 native Windows host C++ assertions (21 row patterns), and 83 independent source/reference/result audit checks. No GPU or linked PyTorch runtime.

| Native host observation | Original host emulation | Both double-only sites |
|---|---:|---:|
| Maximum moderate-input per-element relative error | 4.882399758326447e-7 | 3.123398490914992e-16 |
| Maximum per-element relative error over all tested motifs | 1 (wide tail) | 4.53656791282831e-16 |
| Positive reference weights lost (131072-wide tail) | 43,690 | 0 |

Correcting only the denominator still loses the tail values; correcting only the numerator restores the values but leaves a relative denominator error. At width 1025 moderate motif, numerator-only is 2.2427477797187384e-8 versus 2.5242877101697721e-16 with both sites. Sum-to-one alone misses individual errors. Low-precision stand-ins retain the existing float arithmetic selection; these are not real half/BF16 encodings or device performance.

## Reproduce

Copy this case to a fresh directory. For the standalone host fixture, in a suitable native compiler environment (captured AMD Clang 21, Windows MSVC developer shell):

    clang++ -std=c++17 -O2 -Wall -Wextra -fuse-ld=lld -ffp-contract=off fixture.cpp -o fixture.exe
    .\fixture.exe

The fixture writes result.txt. Compare the 21 row patterns and PASS=159 FAIL=0 with native-result.txt. FP64 reference literals are independently obtained from exact dyadic logits and high-precision fixed-point arithmetic; the audit also checks a 100-digit Decimal reference. Host __expf emulates float32 input/output rounding of host exp; it does not reproduce actual HIP approximation, FTZ or GPU reduction.

For the source-dependent model and historical audit, obtain official Git checkouts containing PyTorch 3d3aa833db84eed6b7f5595cb5f162c2f78300a4 / 4f8e8059e7f12c689ccad49d00b77f9286539c86 (and cited revision) and ROCm/llvm-project f58b06dce1f9c15707c5f808fd002e18c2accf7e. Run:

    python prepare_sources.py --repo pytorch/pytorch=<local-pytorch> --repo ROCm/llvm-project=<local-llvm>
    python model/softmax_model.py

The model creates MODEL_RESULT.json and DETERMINISTIC_LOGITS.json in its directory. The two unacquired full test_nn ref records remain intentionally absent; source pins distinguish historical missing files. For the independently captured audit, copy fixture.cpp and native-result.txt into audit/ as fixture.cpp and native_result.txt, respectively; then run python audit.py from audit/. The public build/test receipt extracts retain only the audit's necessary historical fields. Do not treat them as fresh executions. Original outputs and independently checked source provenance are supplied; SHA256 identities in historical-pins.json.

Source-derived helper bodies retain the pinned [PyTorch licence](LICENSE-PyTorch). No full upstream source trees/binaries are included. The host fixture and independent oracle are NH Applied technical evaluation. Device regressions at the reported gfx950 and current gfx1250 routes, including odd/even/persistent boundaries, lower precision and timing, remain outstanding.
