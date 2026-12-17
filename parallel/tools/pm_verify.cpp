// pm_verify -- independent check of a CLRP solution file.
//   pm_verify INSTANCE.dat SOLUTION.json [--tol X]
// Prints the cost components and every violated constraint. When the file stores an objective, the recomputed
// value must agree with it within the relative tolerance X (default 1e-9).
// Exit code: 0 feasible and in agreement, 1 infeasible or in disagreement, 2 usage or input error.
#include <cmath>
#include <cstdio>
#include <cstring>
#include <iostream>
#include "pm/clrp_solution.hpp"

int main(int argc, char** argv) {
    if (argc < 3) { std::fprintf(stderr, "usage: pm_verify INSTANCE.dat SOLUTION.json [--tol X]\n"); return 2; }
    double tol = 1e-9;
    for (int i = 3; i < argc; i++) {
        if (!std::strcmp(argv[i], "--tol") && i + 1 < argc) tol = std::atof(argv[++i]);
        else { std::fprintf(stderr, "unknown option %s\n", argv[i]); return 2; }
    }
    try {
        pm::ClrpInstance I = pm::read_clrp_dat(argv[1]);
        double stored = NAN;
        pm::ClrpSolution s = pm::read_solution_json(argv[2], &stored);
        pm::CheckReport R = pm::check(I, s);
        std::printf("instance %s n %d m %d routes %d open_depots %zu\n", I.name.c_str(), I.n, I.m, R.cost.routes, R.cost.open.size());
        std::printf("opening %.17g vehicle %.17g routing %.17g objective %.17g\n", R.cost.opening, R.cost.vehicle, R.cost.routing, R.cost.total());
        for (auto& e : R.errors) std::printf("ERROR %s\n", e.c_str());
        bool agree = true;
        if (!std::isnan(stored)) {
            const double diff = std::fabs(stored - R.cost.total());
            agree = diff <= tol * std::max(1.0, std::fabs(stored));
            std::printf("stored_objective %.17g difference %.3g %s\n", stored, diff, agree ? "AGREE" : "DISAGREE");
        }
        std::printf("%s\n", R.ok && agree ? "VERIFY: OK" : "VERIFY: FAILED");
        return R.ok && agree ? 0 : 1;
    } catch (const std::exception& e) {
        std::fprintf(stderr, "pm_verify: %s\n", e.what()); return 2;
    }
}
