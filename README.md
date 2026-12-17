# Paralel-Metaheuristics-

Research repository for **new parallel designs of classical metaheuristics for location-routing problems**:

* the **latency location-routing problem** (LLRP): open depots (at most *p*) and open routes that minimise the sum of the customer arrival times;
* the **capacitated location-routing problem** (CLRP): capacitated depots and vehicles, opening + vehicle + routing cost;
* the **cumulative capacitated vehicle routing problem** (CCVRP) and its multi-depot variant (MDCCVRP);
* the classical **CVRP / MDVRP**, used as a control setting.

The parallel designs studied here **exchange information between processes during the search** (shared pools, cooperative
search, racing of depot sets, shared adaptive memories). Running the same sequential algorithm independently on several cores,
one seed per core, is the *baseline* of every comparison, not a method of this repository.

**Status (2026-12-17).** The repository currently holds the sequential code bases the designs start from (as pinned git
submodules), a single script that rebuilds and checks all of them, and an inventory of the code. The parallel code goes into
`parallel/`.

**Scope of the current study.** The capacitated location-routing problem (CLRP) with the CVRP as its lower level
(`parallel/README.md`). The other problems listed above are outside this study, except for a possible short section on
generalisation.

---

## 1. Contents

| Path | Content |
|---|---|
| `external/llrp/` | Submodule: [Latency-Location-Routing-Problem](https://github.com/MicheleCedolin/Latency-Location-Routing-Problem) |
| `external/clrp/` | Submodule: [CLRP](https://github.com/MicheleCedolin/CLRP) (use its `engine/` folder) |
| `external/vrp-core/` | Submodule: [VRP-Learn-core](https://github.com/MicheleCedolin/VRP-Learn-core) |
| `external/ccvrp/` | Submodule: [DigiOpt/CCVRP](https://github.com/DigiOpt/CCVRP), branch `heuristics-engine` |
| `INVENTORY.md` | What each code base contains: problem, methods, language, licence, tests, and why it is a starting point for a parallel design |
| `scripts/verify_all.sh` | Builds every submodule and runs its own checks (Section 4) |
| `parallel/` | The new parallel designs (to be written) |
| `instances/` | Instance lists of the experiments; the instance files are read from the submodules |
| `experiments/hpc/` | Job scripts for the SGE cluster |
| `analysis/` | Statistics, tables and figures |

## 2. Pinned versions

All four submodules are **public** repositories. They are pinned to fixed commits, so the code behind published or archived
results does not move. A pin is changed only on purpose, in its own commit, and this table is updated with it.

| Submodule | Repository | Pinned commit | Reference |
|---|---|---|---|
| `external/llrp` | MicheleCedolin/Latency-Location-Routing-Problem | `cabfde8` | `main` of 2026-11-29; companion code of a manuscript under review |
| `external/clrp` | MicheleCedolin/CLRP | `cc8cd07` | `main` of 2026-12-17 (differs from `d0b6d3e` of 2026-12-16 only by one removed instructions file); software DOI [10.5281/zenodo.25152397](https://doi.org/10.5281/zenodo.25152397) (concept) |
| `external/vrp-core` | MicheleCedolin/VRP-Learn-core | `8a8bff6` | release `v1.0.0`, DOI [10.5281/zenodo.24906795](https://doi.org/10.5281/zenodo.24906795) |
| `external/ccvrp` | DigiOpt/CCVRP | `7bee181` | branch `heuristics-engine` of 2026-12-17 (work in progress) |

## 3. Getting the code

```bash
git clone --recurse-submodules https://github.com/MicheleCedolin/Paralel-Metaheuristics-.git
cd Paralel-Metaheuristics-
# after a plain clone instead:
git submodule update --init
git submodule status        # must print the four commits of Section 2
```

## 4. Building and checking everything

```bash
scripts/verify_all.sh
```

Requirements: g++ >= 9 (C++17; the LLRP code needs only C++11), CMake >= 3.16, Python >= 3.9 (standard library only),
Node.js >= 18. No commercial solver, no Python or R package and no internet access (after the clone) are needed.

What the script runs, and what it printed on the reference machine (Section 6):

| Step | Command (inside the submodule) | Expected output |
|---|---|---|
| LLRP: build and self-check | `cpp/build.sh && cpp/selfcheck.sh` | `SELFCHECK: ALL OK` (move evaluation against full recomputation, independent verifier, determinism, `--atmost`) |
| CLRP: build and native-vs-WebAssembly check | `bash engine/build_native.sh && python3 engine/tests/native_vs_wasm.py` | `native vs wasm: 28 of 28 settings identical (56 runs)` (4 instances x 7 heuristic settings x 2 seeds) |
| CVRP/MDVRP: build and unit tests | `cmake -S cpp -B cpp/build -DCMAKE_BUILD_TYPE=Release && cmake --build cpp/build -j && ctest --test-dir cpp/build` | `100% tests passed` |
| CCVRP: engine tests | `node tests/engine_ccvrp.cjs` | `15 passed` |
| CCVRP: C++ ports against the JavaScript engine | `g++ -O2 -std=c++17` of `cpp/{sisr,alns,ccvrp}.cpp`, then `node tests/cpp_methods.cjs` | `54 same, 0 different or infeasible` |
| CCVRP: data check | `python3 scripts/validate_data.py` | `1 error(s)`: the published solution `Li_23_640` omits 29 customers as distributed; this is documented in `external/ccvrp/data/README.md` and is expected |

Total time on the reference machine: 5 min 18 s (most of it the CLRP and CVRP test suites).

### A first run of each solver

```bash
# LLRP: GRASP + RVND with strategic oscillation and depot swap, 100 iterations, seed 1
cd external/llrp/cpp
bin/llrp_fast --instance inst/barreto/Ch50-5.inst --seed 1 --ops full --so --ds --max-iter 100 --out /tmp/ch50
#   writes /tmp/ch50.{run,routes,iter,ops,trace}.csv; the tuned configuration of the study is in irace/best.flags

# CCVRP: ALNS in C++ for 5 seconds on CMT1 (the JavaScript engine writes the problem view the C++ program reads)
cd external/ccvrp
node engine/cpp.js CMT1 --seconds 5 --program alns
```

The CLRP command-line engine reads a benchmark "kit" directory; `external/clrp/engine/README.md` and
`engine/tests/native_vs_wasm.py` show how one is laid out. The CVRP/MDVRP programs `vrp` and `vrp_experiments` need the
instance files fetched by `external/vrp-core/tuning/fetch_data.sh` (network access to the original sources).

## 5. Reproducibility rules for the experiments of this repository

1. **Fixed code.** Every result names the commit of this repository; the submodule commits follow from it.
2. **Fixed arithmetic.** All C++ code is compiled with `-ffp-contract=off`, without `-ffast-math` and without `-march=native`,
   so that floating-point results do not depend on the machine (the submodules already follow this rule).
3. **Seeds.** Seeds are 1, 2, ..., 30 unless stated otherwise. A parallel run with *P* workers derives the seed of worker *w*
   from the run seed and *w* in a documented way, and records it.
4. **Budgets.** Comparisons are made both at equal total CPU time (sum over workers) and at equal wall-clock time; both are
   recorded, together with the number of cores and threads actually used.
5. **Baselines.** For every parallel design: (a) the sequential algorithm with the same operators, and (b) *P* independent runs
   of it, best of *P* (the "independent multi-start" baseline).
6. **Independent verification.** Every reported solution is re-evaluated by the verifier of its submodule
   (`llrp_tools verify`, `clrp_verify`, `src/ccvrp/io.py`) before it enters a table.
7. **Raw data.** Run-level CSV files are kept and archived with the paper; tables and figures are produced by scripts in `analysis/`.

## 6. Reference machine for Section 4

Ubuntu 24.04, Intel Xeon @ 2.30 GHz (4 cores), g++ 13.3.0, CMake 3.28.3, Python 3.13, Node.js 22.
The study runs themselves are planned on the Phoenix HPC cluster (SGE) of the American University of the Middle East.

## 7. Benchmark instances

The instance files come with the submodules and keep the terms of their original sources:

| Problem | Sets | Location |
|---|---|---|
| LLRP | Barreto (10), Tuzun-Burke (36), Prins (30) | `external/llrp/cpp/inst/`, best-known values in `external/llrp/bks/` |
| CLRP | Prodhon, Barreto, Tuzun-Burke (79) | `external/clrp/data/instances/`, notice in `external/clrp/data/DATA_NOTICE.md` |
| CVRP / MDVRP | X (Uchoa et al.), CMT, Golden, Cordeau (GPL-2.0) | fetched by `external/vrp-core/tuning/fetch_data.sh`, sources in `tuning/data_sources.txt` |
| CCVRP / MDCCVRP | CMT, GWKC, L, A/B/E/F/M/P, lr, p, pr, X and published solutions | `external/ccvrp/data/`, see `external/ccvrp/data/README.md` |

## 8. Licence and citation

The code written in this repository is under the MIT licence (`LICENSE`). Every submodule keeps its own licence (all four
are MIT for their code); instance data keep the terms of their sources. Cite this repository with `CITATION.cff`
("Cite this repository" on GitHub), and cite the submodules you use with their own `CITATION.cff` files.

## Acknowledgement

All simulations were performed using the Phoenix High Performance Computing facility at the American University of the
Middle East (AUM), Kuwait.
