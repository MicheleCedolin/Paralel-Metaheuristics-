// clrp_instance.hpp -- capacitated location-routing (CLRP) instance: reader for the .dat format of the P, B and T sets.
//
// Written independently of external/clrp/engine so that it can serve as a second, independent evaluator.
//
// .dat layout (whitespace separated): n, m; m depot coordinates; n customer coordinates; vehicle capacity Q;
// m depot capacities; n demands; m opening costs; vehicle fixed cost F; distance flag.
// Distance flag 0: Euclidean distance x 100, rounded up (P set; Prins, Prodhon, Ruiz, Soriano and Wolfler Calvo 2007,
// see external/clrp/data/DATA_NOTICE.md). Flag 1: Euclidean distance, not rounded (B and T sets).
// coordOr117.dat carries two extra zero fields on each depot row; they are dropped as in the engine.
#pragma once
#include <cmath>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace pm {

enum class DistRule { Ceil100, Real };

struct Point { double x = 0, y = 0; };

struct ClrpInstance {
    std::string name;
    int n = 0, m = 0;                 // customers 0..n-1, depots 0..m-1
    std::vector<Point> dep, cus;
    double Q = 0;                     // vehicle capacity
    std::vector<double> dcap;         // depot capacities
    std::vector<double> demand;       // customer demands
    std::vector<double> open_cost;    // depot opening costs
    double vehicle_cost = 0;          // fixed cost per route
    DistRule rule = DistRule::Real;
    std::vector<double> dcc;          // n x n customer-customer distances
    std::vector<double> ddc;          // m x n depot-customer distances

    double cc(int i, int j) const { return dcc[(size_t)i * n + j]; }
    double dc(int d, int i) const { return ddc[(size_t)d * n + i]; }
    double total_demand() const { double s = 0; for (double q : demand) s += q; return s; }
};

inline double clrp_distance(const Point& a, const Point& b, DistRule r) {
    const double dx = a.x - b.x, dy = a.y - b.y;
    const double d = std::sqrt(dx * dx + dy * dy);
    // The tolerance keeps exact integers (for example 100 x 5 = 500) from being rounded up to the next integer.
    return r == DistRule::Ceil100 ? std::ceil(100.0 * d - 1e-12) : d;
}

inline void build_distances(ClrpInstance& I) {
    I.dcc.assign((size_t)I.n * I.n, 0.0);
    I.ddc.assign((size_t)I.m * I.n, 0.0);
    for (int i = 0; i < I.n; i++)
        for (int j = 0; j < I.n; j++) I.dcc[(size_t)i * I.n + j] = clrp_distance(I.cus[i], I.cus[j], I.rule);
    for (int d = 0; d < I.m; d++)
        for (int i = 0; i < I.n; i++) I.ddc[(size_t)d * I.n + i] = clrp_distance(I.dep[d], I.cus[i], I.rule);
}

inline std::string base_name(const std::string& path) {
    size_t s = path.find_last_of("/\\");
    std::string b = path.substr(s == std::string::npos ? 0 : s + 1);
    size_t d = b.find_last_of('.');
    return d == std::string::npos ? b : b.substr(0, d);
}

inline ClrpInstance read_clrp_dat(const std::string& path) {
    std::ifstream f(path);
    if (!f) throw std::runtime_error("cannot open " + path);
    std::vector<std::vector<std::string>> lines;
    std::string ln;
    while (std::getline(f, ln)) {
        std::istringstream ls(ln);
        std::vector<std::string> row; std::string t;
        while (ls >> t) row.push_back(t);
        if (!row.empty()) lines.push_back(row);
    }
    ClrpInstance I;
    I.name = base_name(path);
    if (I.name == "coordOr117")
        for (size_t i = 2; i < 16 && i < lines.size(); i++)
            if (lines[i].size() > 2) lines[i].resize(2);
    std::vector<std::string> tok;
    for (auto& r : lines) for (auto& t : r) tok.push_back(t);
    size_t p = 0;
    auto num = [&]() -> double {
        if (p >= tok.size()) throw std::runtime_error(path + ": unexpected end of file");
        size_t used = 0; double v = std::stod(tok[p], &used);
        if (used != tok[p].size()) throw std::runtime_error(path + ": not a number: " + tok[p]);
        p++; return v;
    };
    I.n = (int)num(); I.m = (int)num();
    if (I.n <= 0 || I.m <= 0) throw std::runtime_error(path + ": bad n or m");
    for (int d = 0; d < I.m; d++) { Point q; q.x = num(); q.y = num(); I.dep.push_back(q); }
    for (int i = 0; i < I.n; i++) { Point q; q.x = num(); q.y = num(); I.cus.push_back(q); }
    I.Q = num();
    for (int d = 0; d < I.m; d++) I.dcap.push_back(num());
    for (int i = 0; i < I.n; i++) I.demand.push_back(num());
    for (int d = 0; d < I.m; d++) I.open_cost.push_back(num());
    I.vehicle_cost = num();
    const int flag = (int)num();
    if (p != tok.size()) throw std::runtime_error(path + ": extra tokens after the distance flag");
    if (flag != 0 && flag != 1) throw std::runtime_error(path + ": distance flag must be 0 or 1");
    I.rule = flag == 0 ? DistRule::Ceil100 : DistRule::Real;
    build_distances(I);
    return I;
}

}  // namespace pm
