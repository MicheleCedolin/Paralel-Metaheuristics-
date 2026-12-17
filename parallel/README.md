# parallel/

New parallel designs. Every design has a sequential counterpart in `external/` with the same operators, so
speed-up and solution quality can be compared at equal total CPU time and at equal wall-clock time.

## Design under development: cooperative search over the CLRP problem hierarchy

**Scope (decided 2026-12-17).** The main problem is the capacitated location-routing problem (CLRP) on the
Prodhon (P), Barreto (B) and Tuzun-Burke (T) sets. Its lower level is the capacitated vehicle routing problem (CVRP):
once the depots are opened and the customers assigned, every open depot is a CVRP. CVRP benchmark instances (X set,
Uchoa et al. 2017) are used only to validate the CVRP sub-solvers, not to claim new best-known values. MDVRP, CCVRP and
LLRP are outside the study (at most a short section on generalisation); the work is kept separate from the LLRP manuscript
under review.

| Level | Decision | Worker (planned) | Source |
|---|---|---|---|
| CLRP (location) | which depots to open, which customers each serves | location worker: depot-set proposals and assignments with the depot layers of the CLRP engine | `external/clrp/engine` |
| CVRP (routing) | routes of one open depot and its customers | routing workers: CVRP metaheuristics on the CVRP views | HGS-CVRP (Vidal 2022, MIT) and `external/vrp-core` |
| Integrator | which routes and depots form the CLRP solution | set partitioning with depot opening and capacity rows over a shared route pool (MIP, HiGHS) | to be written |

Workers exchange routes and depot sets through a shared pool while they run; this, not the number of cores, is what the
design studies. The baselines are those of `README.md`, Section 5.

## Phase 1: common layer (this folder, done)

Header-only C++17 library in `include/pm/`, written independently of the CLRP engine so that it can serve as a second
evaluator:

| File | Content |
|---|---|
| `clrp_instance.hpp` | Reader of the `.dat` files of the P, B and T sets; distance rule from the file's flag (P: Euclidean x 100 rounded up; B, T: real Euclidean; see `external/clrp/data/DATA_NOTICE.md`) |
| `clrp_solution.hpp` | Routes, objective (opening + vehicle fixed cost + routing), independent feasibility check, reader of the engine's `.solution.json` files, JSON writer |
| `views.hpp` | Open-set view (location decision fixed) and CVRP view (one depot, a customer subset) of a CLRP instance, `lift()` back to CLRP routes, canonical route key (depot + customer set) for the route pool |
| `mini_json.hpp` | Small JSON reader |

Programs and tests:

```bash
cd parallel
make                 # bin/pm_verify, bin/test_common  (g++ >= 9; -O2 -std=c++17 -ffp-contract=off)
make test            # unit tests: must end with "TEST_COMMON: ALL OK"
make cross-check     # needs the CLRP engine: (cd ../external/clrp && bash engine/build_native.sh)
bin/pm_verify ../external/clrp/data/instances/coord20-5-1.dat ../external/clrp/data/example_solution.json
```

* `make test` (`tests/test_common.cpp`): the published optimum of `coord20-5-1` (54793 = opening 25549 + vehicles 5000 +
  routing 24244, the value in the creators' table) is reproduced; each kind of violation (customer missing, customer twice,
  vehicle capacity, depot capacity) is reported; views lift back to the same routes and cost; all 79 instance files agree
  with the separately stored metadata `external/clrp/data/instances.json` (coordinates to 1e-5, because the `.dat` files of
  the T set store float32 values such as 88.900002 for 88.9; all other fields exactly).
* `make cross-check` (`tests/cross_check_engine.py`): the engine solves 21 instances (two per size class of each family) with
  the 7 heuristic settings of `external/clrp/engine/tests/native_vs_wasm.py` (the GA setting only up to 50 customers, because
  it takes more than 10 minutes per instance from about 90 customers on) and seeds 1-2, fixed trial counts; every
  solution file is checked by `pm_verify`. Pass: every solution feasible and its recomputed objective equal to the
  engine's (relative tolerance 1e-9). `--quick` uses 4 instances; `--jobs N` runs N engine runs at a time (the runs are
  independent, so the result does not depend on N).

Results on the reference machine of `README.md`, Section 6 (2026-12-17): `TEST_COMMON: ALL OK` (255 checks);
cross-check: table below.

| Check | Instances | Solutions | Result | Time |
|---|---|---|---|---|
| `cross_check_engine.py --quick --jobs 4` | 4 | 52 | 52 of 52 feasible and equal in cost | 22 s |
| `cross_check_engine.py --jobs 4` (`make cross-check`) | 21 | 266 | 266 of 266 feasible and equal in cost | 6 min 43 s |

## Next phases

2. Routing workers: CVRP metaheuristics (HGS-CVRP, methods of `external/vrp-core`) on the CVRP views, with the vehicle
   fixed cost of the CLRP; validated on CVRP instances of the X set and against the CLRP engine on the same depot assignments.
3. Integrator: route pool keyed by `RouteKey`, set partitioning with depot opening and capacity rows (HiGHS).
4. Parallel orchestration: threads, shared pool, broadcast of incumbents and depot sets; a synchronous deterministic variant
   for exact reproduction.
5. Pilot (6 instances, 2 seeds), then the full campaign after approval.
