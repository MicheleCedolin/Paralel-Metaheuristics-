// clrp_solution.hpp -- CLRP solution (routes with their depot), objective, independent feasibility check, file I/O.
//
// Objective = sum of opening costs of the depots that serve at least one route
//           + vehicle fixed cost x number of non-empty routes
//           + routing cost (closed routes depot -> customers -> same depot).
// Feasible  = every customer exactly once, route load <= Q, load assigned to each depot <= its capacity.
#pragma once
#include <algorithm>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <string>
#include <vector>
#include "clrp_instance.hpp"
#include "mini_json.hpp"

namespace pm {

struct ClrpRoute { int depot = -1; std::vector<int> cus; };
using ClrpSolution = std::vector<ClrpRoute>;

inline double route_cost(const ClrpInstance& I, const ClrpRoute& r) {
    if (r.cus.empty()) return 0.0;
    double z = I.dc(r.depot, r.cus.front());
    for (size_t k = 1; k < r.cus.size(); k++) z += I.cc(r.cus[k - 1], r.cus[k]);
    return z + I.dc(r.depot, r.cus.back());
}
inline double route_load(const ClrpInstance& I, const ClrpRoute& r) {
    double q = 0; for (int c : r.cus) q += I.demand[c]; return q;
}

struct CostBreakdown { double opening = 0, vehicle = 0, routing = 0; int routes = 0; std::vector<int> open; double total() const { return opening + vehicle + routing; } };

inline CostBreakdown evaluate(const ClrpInstance& I, const ClrpSolution& s) {
    CostBreakdown b; std::vector<char> used(I.m, 0);
    for (auto& r : s) {
        if (r.cus.empty()) continue;
        used[r.depot] = 1; b.routes++; b.routing += route_cost(I, r);
    }
    for (int d = 0; d < I.m; d++) if (used[d]) { b.open.push_back(d); b.opening += I.open_cost[d]; }
    b.vehicle = I.vehicle_cost * b.routes;
    return b;
}

struct CheckReport { bool ok = true; std::vector<std::string> errors; CostBreakdown cost; };

// Independent check. Capacities are compared with a small absolute tolerance (demands are integers in all three sets).
inline CheckReport check(const ClrpInstance& I, const ClrpSolution& s) {
    CheckReport R; auto err = [&](const std::string& e) { R.ok = false; R.errors.push_back(e); };
    std::vector<int> seen(I.n, 0); std::vector<double> dload(I.m, 0.0);
    for (size_t k = 0; k < s.size(); k++) {
        const ClrpRoute& r = s[k];
        if (r.depot < 0 || r.depot >= I.m) { err("route " + std::to_string(k) + ": depot index out of range"); continue; }
        for (int c : r.cus) {
            if (c < 0 || c >= I.n) { err("route " + std::to_string(k) + ": customer index out of range"); continue; }
            seen[c]++;
        }
        const double q = route_load(I, r);
        if (q > I.Q + 1e-9) err("route " + std::to_string(k) + ": load " + std::to_string(q) + " exceeds vehicle capacity");
        dload[r.depot] += q;
    }
    for (int c = 0; c < I.n; c++) {
        if (seen[c] == 0) err("customer " + std::to_string(c) + " not served");
        else if (seen[c] > 1) err("customer " + std::to_string(c) + " served " + std::to_string(seen[c]) + " times");
    }
    for (int d = 0; d < I.m; d++)
        if (dload[d] > I.dcap[d] + 1e-9) err("depot " + std::to_string(d) + ": load " + std::to_string(dload[d]) + " exceeds capacity");
    R.cost = evaluate(I, s);
    return R;
}

// Reads the solution file of external/clrp/engine (".solution.json": "routes":[{"depot":d,"customers":[...]}...], 0-based)
// or of this repository (same keys). Returns the objective stored in the file, if any, in *stored.
inline ClrpSolution read_solution_json(const std::string& path, double* stored = nullptr) {
    std::ifstream f(path, std::ios::binary);
    if (!f) throw std::runtime_error("cannot open " + path);
    std::string text((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
    json::Value v = json::parse(text);
    if (v.has("index_base") && v.at("index_base").d != 0) throw std::runtime_error(path + ": only index_base 0 is supported");
    ClrpSolution s;
    for (auto& r : v.at("routes").a) {
        ClrpRoute q; q.depot = (int)r.at("depot").d;
        for (auto& c : r.at("customers").a) q.cus.push_back((int)c.d);
        s.push_back(q);
    }
    if (stored) *stored = v.has("objective") && v.at("objective").t == json::Value::Num ? v.at("objective").d : NAN;
    return s;
}

inline std::string to_json(const ClrpInstance& I, const ClrpSolution& s) {
    CostBreakdown b = evaluate(I, s);
    std::ostringstream o; o << std::setprecision(17);
    o << "{\"problem\":\"CLRP\",\"instance\":\"" << I.name << "\",\"index_base\":0,\"objective\":" << b.total()
      << ",\"objective_components\":{\"opening\":" << b.opening << ",\"vehicle\":" << b.vehicle << ",\"routing\":" << b.routing << "}"
      << ",\"open_depots\":[";
    for (size_t k = 0; k < b.open.size(); k++) o << (k ? "," : "") << b.open[k];
    o << "],\"routes\":[";
    bool first = true;
    for (auto& r : s) {
        if (r.cus.empty()) continue;
        o << (first ? "" : ",") << "{\"depot\":" << r.depot << ",\"customers\":[";
        for (size_t k = 0; k < r.cus.size(); k++) o << (k ? "," : "") << r.cus[k];
        o << "],\"load\":" << route_load(I, r) << ",\"cost\":" << route_cost(I, r) << "}";
        first = false;
    }
    o << "]}";
    return o.str();
}

}  // namespace pm
