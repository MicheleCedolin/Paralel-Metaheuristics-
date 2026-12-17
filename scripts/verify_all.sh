#!/bin/bash
# Builds every component in external/ and runs its own checks.  About 5 minutes on 4 cores.
# Needs: g++ >= 9 (C++17), CMake >= 3.16, Python 3.9+, Node.js 18+.  Exits non-zero on the first failure.
set -euo pipefail
ROOT=$(cd "$(dirname "$0")/.." && pwd)
step() { printf '\n== %s\n' "$*"; }

step "submodules at the pinned commits"
git -C "$ROOT" submodule update --init
git -C "$ROOT" submodule status

step "llrp: build + selfcheck"
( cd "$ROOT/external/llrp/cpp" && ./build.sh && ./selfcheck.sh | tail -1 )

step "clrp: build engine + native vs wasm (needs Node)"
( cd "$ROOT/external/clrp" && bash engine/build_native.sh && python3 engine/tests/native_vs_wasm.py )

step "vrp-core: CMake build + unit tests"
( cd "$ROOT/external/vrp-core" && cmake -S cpp -B cpp/build -DCMAKE_BUILD_TYPE=Release > /dev/null \
  && cmake --build cpp/build -j > /dev/null && ctest --test-dir cpp/build --output-on-failure | tail -3 )

step "ccvrp: engine tests, C++ ports vs JavaScript engine"
( cd "$ROOT/external/ccvrp" && node tests/engine_ccvrp.cjs | tail -1 && mkdir -p cpp/build \
  && for p in sisr alns ccvrp; do g++ -O2 -std=c++17 -o cpp/build/$p cpp/$p.cpp; done \
  && node tests/cpp_methods.cjs | tail -1 )

step "parallel: common CLRP layer, unit tests and quick cross-check against the CLRP engine"
( cd "$ROOT/parallel" && make -s all && make -s test | tail -1 \
  && python3 -I tests/cross_check_engine.py --clrp-root ../external/clrp --verify bin/pm_verify --quick | tail -1 )

step "ccvrp: data check (1 error expected: Li_23_640 is infeasible as distributed, see external/ccvrp/data/README.md)"
( cd "$ROOT/external/ccvrp" && python3 scripts/validate_data.py | tail -2 ) || true

printf '\nALL CHECKS DONE\n'
