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

## Reproduction and licensing

Build in an isolated, compatible environment with the official upstream headers, libraries, and toolchain; no compiled binaries or dependencies are supplied. Do not replace production libraries. The original upstream licenses accompany the derived code; there is no blanket license for other NH Applied software. Original standalone examples are published for technical evaluation. See each case for scope and provenance.

Engineering case studies and further context: https://nhapplied.co.uk/achievements

Independent research; no affiliation with AMD or the upstream maintainers is implied.
