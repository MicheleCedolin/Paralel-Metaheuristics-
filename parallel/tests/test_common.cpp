// test_common -- unit tests of the common CLRP layer (instance reader, objective, checker, views).
//   test_common CLRP_ROOT      (CLRP_ROOT = external/clrp: reads data/instances/, data/instances.json, data/example_solution.json)
#include <cmath>
#include <cstdio>
#include <fstream>
#include <string>
#include "pm/clrp_solution.hpp"
#include "pm/views.hpp"

static int fails = 0, checks = 0;
#define EXPECT(cond, msg) do { checks++; if (!(cond)) { fails++; std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, std::string(msg).c_str()); } } while (0)

static std::string slurp(const std::string& p) { std::ifstream f(p, std::ios::binary); return std::string((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>()); }

int main(int argc, char** argv) {
    if (argc != 2) { std::fprintf(stderr, "usage: test_common CLRP_ROOT\n"); return 2; }
    const std::string root = argv[1];

    // 1. Published optimum of coord20-5-1 (Prins et al. set): 54793 = opening 25549 + vehicles 5000 + routing 24244.
    {
        pm::ClrpInstance I = pm::read_clrp_dat(root + "/data/instances/coord20-5-1.dat");
        EXPECT(I.n == 20 && I.m == 5 && I.rule == pm::DistRule::Ceil100, "coord20-5-1 header");
        double stored = NAN;
        pm::ClrpSolution s = pm::read_solution_json(root + "/data/example_solution.json", &stored);
        pm::CheckReport R = pm::check(I, s);
        EXPECT(R.ok, "example solution feasible");
        EXPECT(R.cost.opening == 25549 && R.cost.vehicle == 5000 && R.cost.routing == 24244, "coord20-5-1 components");
        EXPECT(R.cost.total() == 54793 && stored == 54793, "coord20-5-1 objective");

        // 2. Each kind of violation is reported.
        pm::ClrpSolution t = s; t[0].cus.push_back(t[1].cus[0]);
        EXPECT(!pm::check(I, t).ok, "duplicate customer detected");
        t = s; t[0].cus.pop_back();
        EXPECT(!pm::check(I, t).ok, "missing customer detected");
        t = s; for (size_t k = 1; k < t.size(); k++) if (t[k].depot == t[0].depot) { for (int c : t[k].cus) t[0].cus.push_back(c); t[k].cus.clear(); }
        EXPECT(!pm::check(I, t).ok, "vehicle capacity violation detected");
        t = s; for (auto& r : t) r.depot = s[0].depot;
        EXPECT(!pm::check(I, t).ok, "depot capacity violation detected");

        // 3. Views: CVRP views of the solution lift back to the same routes and cost; the open-set view carries the opening cost.
        std::vector<pm::CvrpView> cv = pm::cvrp_views_of(I, s);
        EXPECT(cv.size() == 3, "three open depots give three CVRP views");
        double routing = 0;
        for (auto& v : cv)
            for (auto& r : s) if (r.depot == v.depot) {
                std::vector<int> local;
                for (int c : r.cus) local.push_back((int)(std::lower_bound(v.cus.begin(), v.cus.end(), c) - v.cus.begin()));
                pm::ClrpRoute back = v.lift(local);
                EXPECT(back.cus == r.cus && back.depot == r.depot, "CVRP view lift");
                routing += pm::route_cost(I, back);
            }
        EXPECT(routing == 24244, "routing cost through the CVRP views");
        pm::OpenSetView mv = pm::make_open_set_view(I, R.cost.open);
        EXPECT(mv.opening_cost() == 25549 && mv.m() == 3, "open-set view opening cost");
        EXPECT(pm::key_of(s[0]) == pm::key_of(pm::ClrpRoute{s[0].depot, std::vector<int>(s[0].cus.rbegin(), s[0].cus.rend())}), "route key ignores order");
    }

    // 4. Every instance of the set agrees with the separately stored metadata (data/instances.json).
    {
        pm::json::Value man = pm::json::parse(slurp(root + "/data/instances.json"));
        int count = 0, p_ceil = 0;
        for (auto& o : man.a) {
            const std::string id = o.at("id").s;
            pm::ClrpInstance I = pm::read_clrp_dat(root + "/data/instances/" + o.at("file").s);
            // Coordinates: the .dat files of the T set store float32 values (88.900002 for 88.9); instances.json stores the
            // published decimals. The engine and this reader both use the .dat values, so coordinates agree to 1e-5 only.
            auto xy = [](double a, double b) { return std::fabs(a - b) <= 1e-5; };
            bool ok = I.n == (int)o.at("n").d && I.m == (int)o.at("m").d && I.Q == o.at("Q").d && I.vehicle_cost == o.at("vcost").d;
            for (int d = 0; d < I.m && ok; d++)
                ok = xy(I.dep[d].x, o.at("dep").a[d].a[0].d) && xy(I.dep[d].y, o.at("dep").a[d].a[1].d) &&
                     I.dcap[d] == o.at("dcap").a[d].d && I.open_cost[d] == o.at("dopen").a[d].d;
            for (int i = 0; i < I.n && ok; i++)
                ok = xy(I.cus[i].x, o.at("cus").a[i].a[0].d) && xy(I.cus[i].y, o.at("cus").a[i].a[1].d) && I.demand[i] == o.at("cus").a[i].a[2].d;
            EXPECT(ok, id + ": data agree with instances.json");
            const bool is_p = o.at("family").s == "P";
            EXPECT((I.rule == pm::DistRule::Ceil100) == is_p, id + ": rounding rule by family (P rounded up, B and T real)");
            if (is_p && I.rule == pm::DistRule::Ceil100) p_ceil++;
            double cap = 0; for (double c : I.dcap) cap += c;
            EXPECT(cap + 1e-9 >= I.total_demand(), id + ": total depot capacity covers total demand");
            count++;
        }
        EXPECT(count == 79, "79 instances");
        std::printf("instances read: %d (P rounded up: %d)\n", count, p_ceil);
    }

    std::printf("%d checks, %d failed\n%s\n", checks, fails, fails ? "TEST_COMMON: FAILED" : "TEST_COMMON: ALL OK");
    return fails ? 1 : 0;
}
