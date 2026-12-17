# Code inventory

Location and routing code of the author that the parallel designs of this repository can start from. Surveyed on
2026-12-17. "In this repository" means available as a pinned submodule (see `README.md`, Section 2).

## 1. Code bases in this repository

### 1.1 `external/llrp`: LLRP, GRASP + RVND (C++11)

* **Problem:** latency location-routing (open routes, sum of arrival times, at most `Nv` routes and `Ng` open depots).
* **Method:** GRASP construction, randomised VND over 14 operators, iterated local search, strategic oscillation of the
  capacity penalty, depot swap. Further stages as flags, off by default: depot-set diversification ranked by a p-median bound,
  a route pool whose routes are re-ordered exactly by dynamic programming (up to 16 customers) and recombined by a
  Lagrangian-bounded set-partitioning search, and an edge-assembly-crossover memetic phase.
* **Files:** `cpp/src/llrp_fast.cpp`, `cpp/src/poolsp.hpp`, tools in `cpp/src/llrp_tools.cpp`.
* **State:** tuned with irace (`cpp/irace/best.flags`); self-check, independent verifier and CI; SGE scripts.
* **Starting point for:** an asynchronous *cooperative* GRASP-RVND in which workers search different depot sets and feed a
  shared route pool, while a separate process solves set-partitioning over the pool and returns improved solutions and
  elite depot sets to the workers.

### 1.2 `external/clrp/engine`: CLRP heuristic laboratory (C++17, header-only)

* **Problem:** capacitated location-routing.
* **Method:** 18 heuristics (constructive, single-trajectory, ruin-and-recreate, population-based), 18 local-search operators
  with O(1) move screening, depot layers `halving` (successive halving over depot sets) and `dls` (depot-set local search),
  and DSR-ALNS (ALNS with racing of depot sets).
* **State:** the same source builds the native program and the WebAssembly engine of the CLRP web application; the two give
  identical runs (`engine/tests/native_vs_wasm.py`). The separate folder `cpp/` is an independent re-implementation and does
  not reproduce the web engine run for run.
* **Starting point for:** parallel racing of depot sets (asynchronous successive halving): one ALNS worker per depot set,
  weak sets stopped early, freed cores moved to new sets.

### 1.3 `external/vrp-core`: 20 classical metaheuristics for CVRP and MDVRP (C++17)

* **Methods:** SISR, ILS, simulated annealing, threshold accepting, record-to-record travel, tabu search, VNS, GRASP,
  multi-start local search, ALNS, LNS, iterated greedy, genetic algorithm, ACO, GRASP with path relinking, scatter search,
  BRKGA, PSO, differential evolution, random-key random search; one interface, 68 parameters tuned with irace.
* **State:** release `v1.0.0` (archived on Zenodo), unit tests, irace workflows.
* **Starting point for:** parallel versions of classical methods under one interface, for example replica-exchange simulated
  annealing, island-model GA/BRKGA with migration, ALNS with operator weights shared between workers, parallel ACO with a
  shared pheromone matrix; the sequential versions are the controls.

### 1.4 `external/ccvrp`: CCVRP and MDCCVRP (JavaScript engine, C++ ports, Python checker)

* **Methods:** the 31 methods of the VRP-Learn engine extended to the cumulative objective and a fixed fleet; C++ ports of
  SISR, ALNS, VNS, BRKGA and DE that return the same values as the JavaScript engine for the same seed and iterations;
  independent checker `src/ccvrp/io.py`; published solutions of the literature re-evaluated.
* **State:** work in progress (branch `heuristics-engine`).
* **Starting point for:** the cumulative objective shared with the LLRP, so that one parallel design can be evaluated on
  LLRP, CCVRP and MDCCVRP.

## 2. Related code not included

| Repository | Content | Why not included |
|---|---|---|
| [MicheleCedolin/VRP-Learn](https://github.com/MicheleCedolin/VRP-Learn) | Browser application for CVRP/MDVRP; `src/hgs-md/` multi-depot extension of HGS-CVRP | Possible baseline (hybrid genetic search); can be added as a submodule when needed |
| [MicheleCedolin/VRP-Variants](https://github.com/MicheleCedolin/VRP-Variants) | Browser application for VRP variants (C++ port of the PyVRP solver loop) | Out of scope (time windows, backhauls, ...); its latency solver is an unchanged copy of `external/llrp` |
| [MicheleCedolin/LLRP](https://github.com/MicheleCedolin/LLRP) | Browser application for the LLRP (prebuilt WebAssembly) | Ships compiled modules; the research code is `external/llrp` |
| [DigiOpt/p-LLRPwC](https://github.com/DigiOpt/p-LLRPwC) | Bi-objective priority-weighted LLRP: GRASP-VND-SO in Python, branch-price-and-cut | Python; its process pool distributes independent scenarios, not a cooperative search |

## 3. Parallelism in the existing code

All parallel execution found in the code bases above runs **independent** searches: one seed per process on the cluster, a
pool of browser workers each running its own seed, or a process pool over independent scenarios. None of them shares
information between concurrent searches. The designs of this repository are therefore new relative to these code bases.
