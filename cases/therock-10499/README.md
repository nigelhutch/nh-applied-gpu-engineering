# TheRock #10499 — OpenBLAS export and topology qualification

[Upstream issue](https://github.com/ROCm/TheRock/issues/10499) | [Contributor PR #10500](https://github.com/ROCm/TheRock/pull/10500) | [NH Applied signed contribution](https://github.com/ROCm/TheRock/issues/10499#issuecomment-7456554583)

Independent configure-only and source-extracted qualification of PR f4be8aba91e189ce7d1455bce85aeff0efaad1d9 against base 4bd97af38699e2dfe97821dded1c3eb8085ffbcb. The PR author owns the underlying OpenBLAS threading repair. NH Applied investigated the surrounding package/export/dependency contract.

| Captured controls | Scope |
|---|---|
| 240/240 | Source model and provenance/baseline integrity; selected public-scope observations retained |
| 22/22 | Actual reviewed feature CMake functions, synthetic five-node configure semantics |
| 12/12 | CMake interface-export/consumer expected outcomes (LP64 and ILP64) |
| 217/217 | Source-extracted static classifier, runtime path and topology model |

The BUILD_INTERFACE rewrite preserves build-tree OpenMP and other sentinel dependencies while omitting OpenMP from installed metadata. The raw negative fails generation without the imported OpenMP target, in both namespaces; declaring it restores success. CBLAS forwarding also verified. These are synthetic interface targets, not binary OpenBLAS archives. The fixture's config deliberately avoids the real LOCATION query.

The topology model adds base to the existing amd-llvm artifact dependency list, closing the declared rocm-cmake prerequisite without changing the 12 stage produced/inbound sets or default x86_64 feature sets. This is a diagnostic candidate, not an upstream PR. The global host-blas edge conservatively enables compiler/sysdeps for granular Windows selection; not proof of a Windows performance fault. Static virtual-path tests establish expected libomp/triple classification, not actual ELF or wheel closure.

## Reproduce

Copy this case to a fresh directory. For the configure-only fixture use CMake >=3.25, Ninja, Windows MSVC developer environment and compatible AMD Clang 21/lld-link (captured CMake 4.3.1-msvc1). From export/:

    cmake -Dninja=<absolute-ninja.exe> -Dclang=<absolute-clang++.exe> -Dlld=<absolute-lld-link.exe> -P driver.cmake

The public driver differs from the captured script only in explicit local tool paths and a fresh-output guard; exact fixture content otherwise retained. The driver runs only CMake synthetic configure, compiler probe and metadata install into local out/. No executable build, no production package changes. Compare out/RESULT.txt to historical-result.txt.

From feature/ in a fresh copy:

    cmake -P fixture.cmake

Compare RESULT.txt with 22/22 historical-result.txt. Actual upstream feature functions at pinned blob are included under their original MIT licence.

For the 217 static controls, obtain local official Git checkouts with the commits in source-pins.json, including ROCm/llvm-project 0dbf9f7564eb101af58e25de54b2d9f265e3c9a4. Run:

    python prepare_sources.py --repo ROCm/TheRock=<local-therock> --repo ROCm/llvm-project=<local-llvm>
    python static/controls.py

The helper verifies upstream Git blob, SHA256 and size before writing. The control script executes only selected source-derived AST definitions from those exact local inputs, not upstream modules or project entry points. Compare RESULT.json and CANDIDATE_TOPOLOGY.toml with historical-result.json and provenance.json. Selected earlier model observations are provided separately as historical data, not a full public rerun of the 240 controls.

## Attribution / remaining integration

TheRock wrapping loop, feature functions and cblas forwarding template retain [TheRock's licence](LICENSE-TheRock). The original OpenBLAS upstream revision referenced by the investigation is 93a2969ea669278b463ce8c73e501ca804ed9f56 ([OpenBLAS licence](LICENSE-OpenBLAS)). Remaining work is real granular build/installation, both installed consumer ABIs, actual Linux wheel libomp member and ELF DT_NEEDED/RUNPATH closure, and actual benchmark qualification. No independent OpenBLAS binary rebuild or Linux runtime/performance measurement is claimed.
