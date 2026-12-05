# rocBLAS #16703 — stable Euclidean norm

[Upstream issue and technical follow-up](https://github.com/ROCm/rocm-libraries/issues/16703#issuecomment-7440328391)

## Source and qualification boundary

- Upstream monorepo commit: 74c88303fd820d7dcdf9a601ce9329f6a2f823b7.
- Native local hardware: AMD Radeon 8060S (gfx1151), Windows, HIP runtime 70260201.
- Candidate avoids forming an unrepresentable squared norm during reduction. For the regular binary16 path with FP32 accumulation, promotion before multiplication avoids half-precision overflow/underflow.

| Scoped comparison | Original | Candidate |
|---|---:|---:|
| Exact exponent ladder (FP32/FP64/FP16 EX) | 64/180 | 180/180 |
| Mixed/subnormal FP16 comparison | 6/24 | 24/24 |
| Extracted GoogleTest fixture | 0/2 | 2/2 |

The final patch is a source candidate. Actual isolated native builds and relinks were used during qualification; a clean complete rebuild from this final three-file patch has not been executed. Counts are scoped, not a general correctness guarantee. The 64-bit API tests do not exercise true large ILP64 chunk lengths.

## Files and reproduction

- `01_corrective_candidate.patch`: exact retained three-file source patch. Local helper names are just candidate-local symbols.
- `02_regression_integration_proposal.patch`: separate proposed upstream GoogleTest integration.
- `03_validated_minimal_fixture.cpp`: exact extracted GoogleTest source used in the local DLL-linked experiment.
- `04_provenance_main.cpp`: Windows test main checks actual loaded rocBLAS DLL identity.
- `qualification_summary.json` and CSVs: retained scoped numerical results and binary identities, not binaries. The two sanitized GoogleTest logs demonstrate the original failure and repaired pass.

From a clean clone of the upstream monorepo, first check out the exact revision. Check the patches before applying them. Replace the placeholder paths with the absolute paths of the downloaded files:

```sh
git checkout 74c88303fd820d7dcdf9a601ce9329f6a2f823b7
git apply --check /path/to/02_regression_integration_proposal.patch
git apply /path/to/02_regression_integration_proposal.patch
# Configure/build upstream rocBLAS and its GoogleTest clients using its documented toolchain.
# Execute the nrm2_exact_range.* filter; preserve the baseline results.
git apply --check /path/to/01_corrective_candidate.patch
git apply /path/to/01_corrective_candidate.patch
# Reconfigure/build the candidate in isolation and repeat the same filter.
```

The minimal fixture uses upstream rocBLAS client utilities and GoogleTest; it isn't a standalone SDK-only executable. The source integration proposal is provided for compiling with the official rocBLAS client test build. The historical isolated link used upstream client_utility, host_alloc, rocblas_random, singletons and gtest_helpers, plus GoogleTest, HIP and real rocBLAS imports. Confirm which library is loaded before comparing results. The public full-build recipe above is a review route, not an independently verified clean build.

Remaining qualification: ASUM/nonfinite, BF16/complex, true ILP64 chunk execution, MI210/Linux, general precision performance and upstream review. Dense FP16 timing figures (1.29–1.99x) compare optimized candidate against robust candidate, not a correctly functioning original baseline.

Applicable upstream license retained in `LICENSE_rocBLAS.md`.
