# NH Applied — GPU Engineering Reproductions

Independent GPU software compatibility, numerical correctness and deployment investigations by Nigel Hutchinson (NH Applied), tested on AMD hardware where stated.

This repository is a curated collection of reviewable, narrowly scoped engineering contributions. Each case records what was actually measured, its source/version boundary, reproducible inputs and remaining qualification. It is not an upstream ROCm or ComfyUI release, a driver installer, or a claim of upstream acceptance.

## Reproduction materials in this release

| Investigation | Material | Qualification |
|---|---|---|
| [rocBLAS #16703](cases/rocblas-16703/) | Candidate source patch, independent exact-range regression and previously captured numerical evidence | Native Windows Radeon 8060S; full final rebuild and Linux/MI210 qualification outstanding |
| [hipSOLVER #15972](cases/hipsolver-15972/) | Original host/device Cholesky reproducer, direct rocSPARSE pivot probe and checked historical output | Native Windows Radeon 8060S; integrated repair still requires a portable source-only release and wider qualification |
| [HIPIFY #2809](cases/hipify-2809/) | 22 original compile fixtures, diagnostic matrix, source pins and additive BF16 alias candidate | Native Windows x64 host compilation: 22/22 expected outcomes; device/SDK qualification outstanding |
| [PyTorch #207083](cases/pytorch-207083/) | Isolated source-derived TunableOp fixture, 84 historical observations and independent state/API checker | Host fixture only: proposed gate 28/28 contracts; integrated ATen/backend qualification outstanding |
| [PyTorch #208337](cases/pytorch-208337/) | Source-derived FP64 softmax fixture, numerical model, captured results and independent audit | Host-only precision qualification; MI355X/gfx950 and integrated device regression outstanding |
| [TheRock #10499](cases/therock-10499/) | Configure-only OpenBLAS export fixture, feature and static topology controls, source pins | Isolated CMake and source models; real package/ELF/runtime validation outstanding |

## Other published technical investigations

- [ComfyUI #17736: VAE memory qualification](https://github.com/Comfy-Org/ComfyUI/issues/17736#issuecomment-7440220065) — earlier upstream [PR #17826](https://github.com/Comfy-Org/ComfyUI/pull/17826); latest candidate is separate.
- [ROCm #17070: Windows APU memory accounting](https://github.com/ROCm/rocm-systems/issues/17070#issuecomment-7440333928).
- [ROCm #16097: kpack deployment diagnostics](https://github.com/ROCm/rocm-systems/issues/16097#issuecomment-7440337017).
- [ROCm #14860: GPU memory reporting diagnostics](https://github.com/ROCm/rocm-systems/issues/14860#issuecomment-7440339696).

These four links are public findings rather than code releases in this repository.

## Recent upstream engineering outcomes — 22 December 2026

- [PyTorch #209663](https://github.com/pytorch/pytorch/issues/209663#issuecomment-7751321245) — NH Applied independently reproduced a NaN propagation defect and identified an additional AVX2 infinity-clamp inconsistency under directed rounding on Windows. The additional correction passed 262,144 source-extracted native CPU lane checks across strict and precise modes. The [contributor explicitly acknowledged and incorporated the correction](https://github.com/pytorch/pytorch/issues/209663#issuecomment-7756711062) in follow-up commit `61bf8c4`. Integrated PyTorch qualification remains the next objective.
- [rocBLAS #17337](https://github.com/ROCm/rocm-libraries/issues/17337#issuecomment-7469604613) — NH Applied supplied 43,362 scoped source-derived CPU control-flow checks and regression recommendations adopted by the developer. [PR #17338](https://github.com/ROCm/rocm-libraries/pull/17338) merged on 22 December. NH Applied supported the upstream repair through independent review; these checks were not integrated GPU qualification.
- [Unsloth #18316](https://github.com/unslothai/unsloth/issues/18316#issuecomment-7833500944) — independent Strix Halo memory measurements and source/saved-trace qualification supported investigation of the Windows ROCm APU fit budget. [PR #18352](https://github.com/unslothai/unsloth/pull/18352) merged on 22 December; the [maintainer reopened the issue for validation](https://github.com/unslothai/unsloth/issues/18316#issuecomment-7938725892). NH Applied will continue to assist with runtime qualification.
- [ROCm #16570](https://github.com/ROCm/rocm-libraries/issues/16570#issuecomment-7112934592) — independent native HIP measurements on Radeon 8060S distinguished pageable transfer blocking (263.197/270.063 ms under queued GPU work) from pinned controls (0.006/0.010 ms); 16/16 scoped controls and five byte-exact readbacks passed. [PR #17450](https://github.com/ROCm/rocm-libraries/pull/17450) merged on 16 December, resolving the reported attention-engine issue. NH Applied's evidence establishes the transfer mechanism on gfx1151, not direct gfx942/gfx950 engine qualification.
- [hipBLASLt #16947](https://github.com/ROCm/rocm-libraries/issues/16947#issuecomment-7445936875) — NH Applied investigated additional exception and allocation-ownership paths: 84/84 selected host-model observations passed with the local candidate. [PR #17650](https://github.com/ROCm/rocm-libraries/pull/17650) merged on 14 December and the maintainer closed the original issue on 17 December. Separate additional paths remain subject to integrated qualification.
- [TheRock #10529](https://github.com/ROCm/TheRock/issues/10529#issuecomment-7523674942) — NH Applied identified multiple graph-capture workspace-binding and cleanup paths; the [rocBLAS developer acknowledged the additional analysis](https://github.com/ROCm/TheRock/issues/10529#issuecomment-7523913735). The temporary revert was validated and revised corrective work continues.

These are public engineering contributions and documented upstream outcomes, not new downloadable code releases in this repository. See the [engineering achievements register](https://nhapplied.co.uk/achievements) for the full qualification scope.

## Reproduction and licensing

Build in an isolated, compatible environment with the official upstream headers, libraries, and toolchain; no compiled binaries or dependencies are supplied. Do not replace production libraries. The original upstream licenses accompany the derived code; there is no blanket license for other NH Applied software. Original standalone examples are published for technical evaluation. See each case for scope and provenance.

Engineering case studies and further context: https://nhapplied.co.uk/achievements

Independent research; no affiliation with AMD or the upstream maintainers is implied.
