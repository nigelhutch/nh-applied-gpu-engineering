# HIPIFY #2809 — BF16 public type-name compatibility

[Upstream issue](https://github.com/ROCm/HIPIFY/issues/2809) | [NH Applied reviewed findings](https://github.com/ROCm/HIPIFY/issues/2809#issuecomment-7454106863)

## Captured qualification (5–6 December 2026 UTC)

22/22 isolated native-Windows x64 host compilation controls produced their expected exit status: 10 successful object compilations and 12 intended failures. This includes three compiler-prerequisite controls, 13 focused header controls and six runtime-header include controls. It is not a GPU/device test, upstream SDK build, installed-header change or accepted patch.

The exact source baseline is [ROCm/rocm-systems bd4af67b](https://github.com/ROCm/rocm-systems/tree/bd4af67b9fc137ab75b12d8bb5691f150158bda9). The additive candidate in the AMD C++ branch of hip/hip_bf16.h exposes the modern scalar and packed-pair names hip_bfloat16_t and hip_bfloat162_t without replacing the legacy hip_bfloat16 type. Reusing the bare legacy names creates type collisions; deliberately failing controls preserve that distinction. hip_runtime.h alone does not acquire the new aliases. Both include orders passed with the explicit modern header. The source-only runtime tree's missing hip_version.h was an expected negative control; the configured tree used a locally reconstructed HIP 7.18.0 version header, not a distributed SDK.

## Files and reproduction

- [controls.csv](controls.csv): independently reviewable expected/observed compile outcomes, diagnostic needles and exact fixture SHA-256 values.
- [fixtures/](fixtures/): 22 original byte-identical C++ inputs.
- [candidate.patch](candidate.patch): narrow candidate diff, not an upstream PR.
- [header_sources.json](header_sources.json): upstream Git blob IDs/SHA-256 for 9 focused and 42 runtime headers, generation inputs and all six overlay trees.
- [prepare_headers.py](prepare_headers.py): local-only reconstruction using Git objects, byte-for-byte verification, and a fresh output directory. No upstream scripts are run.
- [generated/hip_version.h](generated/hip_version.h): exact captured local no-Git/no-PCH version-header reconstruction. Parameters and limitations are in the manifest.

Obtain the pinned upstream Git revision from the official ROCm repository. From this case directory, use Python 3:

    python prepare_headers.py <local-rocm-systems-checkout> <new-overlay-directory>

For each row of controls.csv, compile its fixtures/<control>/fixture.cpp in a fresh temporary output directory, using the stated overlay as the include root. The captured environment used Clang 23.1.7 (x64, revision 6532c21545b74e8dbc62183785d397da73e2442e), MSVC 14.51.36231 and Windows SDK 10.0.26100.0. Use a matching initialized MSVC developer shell:

    clang++ --target=x86_64-pc-windows-msvc -x c++ -std=c++17 -D__HIP_PLATFORM_AMD__ -I <new-overlay-directory>/<overlay> -c <fixture.cpp> -o <temporary-output.obj>

For the three 'none' controls omit the HIP define and include root. Use the matching compiler resource directory if it is not discovered automatically; do not mix installed HIP headers into the overlay. Compare exit status (0 success, 1 expected compiler rejection) and the diagnostic text. Do not run this over a production SDK. The Python reconstruction helper is new packaging; its intended transformations were compared byte-for-byte with the original six captured overlay trees, not recompiled for this release.

Further qualification: actual HIP compiler/device compilation, official generated SDK headers, Linux and additional toolchains, and upstream maintainers' preferred API spelling and compatibility contract.

## Attribution

Source-derived changes and generated header retain the upstream HIP/CLR MIT licence (see [LICENSE-upstream.md](LICENSE-upstream.md), the identical licence blob at the pinned revision). Original standalone evidence by NH Applied is provided for technical evaluation; no compiled files are included.
