// views.hpp -- projections of a CLRP instance onto its lower level, the CVRP, and the way back.
//
//   CLRP  --(open depot set S)-->  open-set view: the depots S with their capacities and opening costs (the location
//                                  decision fixed; customers still to be assigned)
//   CLRP  --(depot d, customer set C)-->  CVRP view: one depot, the customers C (re-indexed 0..|C|-1)
//
// A view keeps the distances of the instance (no copy); lift() maps routes of a view back to CLRP routes, so that a
// solution of any level can be checked and priced by the same code (clrp_solution.hpp). RouteKey is the canonical key
// of a route (depot + set of customers) under which the shared route pool will store it.
#pragma once
#include <algorithm>
#include <cstdint>
#include <stdexcept>
#include <vector>
#include "clrp_instance.hpp"
#include "clrp_solution.hpp"

namespace pm {

struct OpenSetView {
    const ClrpInstance* I = nullptr;
    std::vector<int> depots;                 // view depot k -> instance depot depots[k]
    int n() const { return I->n; }
    int m() const { return (int)depots.size(); }
    double Q() const { return I->Q; }
    double vehicle_cost() const { return I->vehicle_cost; }
    double depot_capacity(int k) const { return I->dcap[depots[k]]; }
    double dc(int k, int i) const { return I->dc(depots[k], i); }
    double cc(int i, int j) const { return I->cc(i, j); }
    double demand(int i) const { return I->demand[i]; }
    // fixed part of the CLRP objective that this view does not see
    double opening_cost() const { double z = 0; for (int d : depots) z += I->open_cost[d]; return z; }
    double capacity() const { double z = 0; for (int d : depots) z += I->dcap[d]; return z; }
    // route of the view (view depot index, customers) -> CLRP route
    ClrpRoute lift(int k, const std::vector<int>& cus) const { ClrpRoute r; r.depot = depots.at(k); r.cus = cus; return r; }
};

inline OpenSetView make_open_set_view(const ClrpInstance& I, std::vector<int> open) {
    std::sort(open.begin(), open.end());
    open.erase(std::unique(open.begin(), open.end()), open.end());
    for (int d : open) if (d < 0 || d >= I.m) throw std::runtime_error("make_open_set_view: depot out of range");
    OpenSetView v; v.I = &I; v.depots = open; return v;
}

struct CvrpView {
    const ClrpInstance* I = nullptr;
    int depot = -1;                          // instance depot
    std::vector<int> cus;                    // view customer i -> instance customer cus[i]
    int n() const { return (int)cus.size(); }
    double Q() const { return I->Q; }
    double vehicle_cost() const { return I->vehicle_cost; }
    double depot_capacity() const { return I->dcap[depot]; }
    double d0(int i) const { return I->dc(depot, cus[i]); }
    double cc(int i, int j) const { return I->cc(cus[i], cus[j]); }
    double demand(int i) const { return I->demand[cus[i]]; }
    ClrpRoute lift(const std::vector<int>& local) const {
        ClrpRoute r; r.depot = depot;
        for (int i : local) r.cus.push_back(cus.at(i));
        return r;
    }
};

inline CvrpView make_cvrp_view(const ClrpInstance& I, int depot, std::vector<int> customers) {
    if (depot < 0 || depot >= I.m) throw std::runtime_error("make_cvrp_view: depot out of range");
    std::sort(customers.begin(), customers.end());
    if (std::adjacent_find(customers.begin(), customers.end()) != customers.end()) throw std::runtime_error("make_cvrp_view: repeated customer");
    for (int c : customers) if (c < 0 || c >= I.n) throw std::runtime_error("make_cvrp_view: customer out of range");
    CvrpView v; v.I = &I; v.depot = depot; v.cus = customers; return v;
}

// One CVRP view per depot of a CLRP solution: the customers that the solution assigns to that depot.
inline std::vector<CvrpView> cvrp_views_of(const ClrpInstance& I, const ClrpSolution& s) {
    std::vector<std::vector<int>> by(I.m);
    for (auto& r : s) for (int c : r.cus) by[r.depot].push_back(c);
    std::vector<CvrpView> out;
    for (int d = 0; d < I.m; d++) if (!by[d].empty()) out.push_back(make_cvrp_view(I, d, by[d]));
    return out;
}

// Canonical key of a route: its depot and its set of customers (order ignored). Two routes with the same key differ
// only in the visiting order; the pool keeps the cheaper one.
struct RouteKey {
    int depot = -1; std::vector<int> set;
    bool operator==(const RouteKey& o) const { return depot == o.depot && set == o.set; }
};
inline RouteKey key_of(const ClrpRoute& r) { RouteKey k; k.depot = r.depot; k.set = r.cus; std::sort(k.set.begin(), k.set.end()); return k; }
struct RouteKeyHash {
    size_t operator()(const RouteKey& k) const {                 // FNV-1a over depot and customers
        uint64_t h = 1469598103934665603ull;
        auto mix = [&](uint64_t v) { for (int b = 0; b < 4; b++) { h ^= (v >> (8 * b)) & 0xff; h *= 1099511628211ull; } };
        mix((uint64_t)(uint32_t)k.depot); for (int c : k.set) mix((uint64_t)(uint32_t)c);
        return (size_t)h;
    }
};

}  // namespace pm
