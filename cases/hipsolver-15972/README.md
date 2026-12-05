# hipSOLVER #15972 — device Cholesky singularity

[Upstream issue and technical follow-up](https://github.com/ROCm/rocm-libraries/issues/15972#issuecomment-7440331346)

Source inspection was based on ROCm monorepo commit 74c88303fd820d7dcdf9a601ce9329f6a2f823b7. Native local tests used Windows, Radeon 8060S (gfx1151), ROCm/HIP 7.2 SDK components; this does not establish behavior on the reporter's gfx1201 hardware.

## Reproduction files

- `pair_contract.cpp`: exact original host/device sparse Cholesky API reproduction. Expected results on the original isolated library were host 12/12, device 4/12 for the 24 scoped cells. The positive-definite and singular/omitted-zero cases use a fixed 3x3 matrix. The source checks that the required DLLs come from the executable directory and logs the module paths.
- `pivot_probe_v2.cpp`: exact direct rocSPARSE experiment with numerical and structural zero-pivot checks, independent dense Cholesky oracle, FP32 and FP64, eight cases and two permutations.
- `pivot_output.txt`: historical captured output with the local DLL path omitted; 32 individual result rows retained exactly as text.
- `check_pivot_output.py`: new review helper for verifying all 32 distinct combinations; it does not run the GPU or install anything.

## Build and run the direct probe

Use an isolated VS developer command prompt, an AMD ROCm SDK compatible with these API calls, and set ROCM_ROOT to that SDK's root. The command is an adaptation of the local historical build. The official upstream runtime must be obtained separately.

```bat
"%ROCM_ROOT%\bin\clang++.exe" -std=c++17 -O2 -D__HIP_PLATFORM_AMD__=1 "-I%ROCM_ROOT%\include" pivot_probe_v2.cpp "%ROCM_ROOT%\lib\rocsparse.lib" "%ROCM_ROOT%\lib\amdhip64.lib" -o pivot_probe.exe
pivot_probe.exe > pivot_output_new.txt
python check_pivot_output.py pivot_output_new.txt
```

Make sure the intended compatible DLLs are found, the GPU identity is the intended one and examine the output. The original executable's exit code does not independently establish that every oracle comparison matched; use the checker (the preserved output passes 32/32).

## Build and run the original hipSOLVER reproducer

The exact historical source and the original program require a matched isolated hipSOLVER build, matching HIP/hipSPARSE headers and imports, and the CHOLMOD header used for the corresponding SuiteSparse build. Obtain the upstream dependencies separately. All DLLs named by modules() must be present and loaded from the test executable's directory. The historical build used C++17 with the matching hipSOLVER include and import library, ROCm include, hipSPARSE and amdhip64 import libraries, and SuiteSparse include. Run the program for each combination of precision `f/d`, reorder `0/1`, kind `0/1/2` and route `host/gpu`; for example:

```bat
pair_contract.exe f 0 0 gpu
pair_contract.exe f 0 1 gpu
pair_contract.exe f 0 2 gpu
```

Kind 0 is the SPD control; kind 1 an explicit zero pivot; kind 2 an omitted diagonal. Expected singularity index 1 for the latter two; failure on the original GPU route is the reported defect. The exact source also supports a lifecycle control: `pair_contract.exe life`. The source and scope are retained, not a fully portable replacement build.

## Repair status

The separate integrated candidate achieved 244/244 scoped cells in earlier native qualification. It checks actual factor status before solve and refreshes analysis for changed patterns. That integrated repair is not shipped here: the experimental implementation needs additional source-only integration review. Do not infer upstream acceptance, production readiness, cross-vendor ordering parity or tested real failure recovery from these probes. The published direct pivot test is a focused independently reviewable demonstration of why the numerical singular-pivot query matters.

Applicable upstream hipSOLVER and rocSOLVER license notices preserved. The binaries and dependencies are intentionally not included.
