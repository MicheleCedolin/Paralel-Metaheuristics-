"""Cross-check of the common CLRP layer against the CLRP engine (external/clrp/engine).

The engine solves a set of instances with several heuristics; every solution file it writes is then checked by
pm_verify, which recomputes feasibility and cost with code written independently of the engine. The test passes when
every solution is feasible and its recomputed objective equals the engine's objective (relative tolerance 1e-9).

Runs use fixed trial counts (--budget-mode fixed_trials), so the solutions do not depend on machine speed.

    python3 -I tests/cross_check_engine.py --clrp-root ../external/clrp --verify bin/pm_verify [--engine PATH] [--quick]
"""
import argparse
import csv
import json
import os
import shutil
import subprocess
import sys
import tempfile

# Two instances of each size class of every family (P: Prins et al.; B: Barreto; T: Tuzun and Burke).
INSTANCES = ['coord20-5-1', 'coord20-5-2b', 'coord50-5-1', 'coord50-5-2BIS', 'coord100-5-1', 'coord100-10-2b',
             'coord200-10-1', 'coord200-10-3b',
             'coordMin27', 'coordChrist50', 'coordGaspelle4', 'coordDas88', 'coordChrist100', 'coordMin134', 'coordDas150',
             'coordP111112', 'coordP112212', 'coordP131112', 'coordP132212', 'coordP121112', 'coordP122212']
QUICK = ['coord20-5-1', 'coord100-10-2b', 'coordGaspelle4', 'coordP111112']
# (heuristic, local search, neighbourhoods, extra options): the settings of engine/tests/native_vs_wasm.py
SETUPS = [('grasp', 'vnd', 'light', []), ('ils', 'vnd', 'common5_depot', []), ('sa', 'none', 'light', ['--sa-iters', '1500']),
          ('tabu', 'first', 'light', ['--tabu-iters', '300']), ('alns', 'rvnd', 'light', ['--alns-iters', '400']),
          ('ga', 'first', 'light', ['--ga-generations', '30']), ('vns', 'vnd', 'light', ['--depot-layer', 'halving'])]
SEEDS = '1-2'


def make_kit(root, names, kit):
    man = {o['id']: o for o in json.load(open(os.path.join(root, 'data', 'instances.json')))}
    ref = []
    for name in names:
        o = man[name]
        os.makedirs(os.path.join(kit, 'data', o['family']), exist_ok=True)
        shutil.copyfile(os.path.join(root, 'data', 'instances', o['file']), os.path.join(kit, 'data', o['family'], name + '.dat'))
        ref.append({'problem': 'CLRP', 'family': o['family'], 'instance_id': name, 'reference_best': o.get('bks'), 'status': o.get('status')})
    os.makedirs(os.path.join(kit, 'reference'))
    with open(os.path.join(kit, 'reference', 'CLRP_reference.json'), 'w') as f:
        json.dump(ref, f)
    return {n: man[n] for n in names}


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--clrp-root', required=True)
    ap.add_argument('--verify', required=True)
    ap.add_argument('--engine', default=None, help='default: CLRP_ROOT/engine/bin/clrp_run')
    ap.add_argument('--quick', action='store_true', help='4 instances instead of 21')
    a = ap.parse_args()
    root = os.path.abspath(a.clrp_root)
    engine = os.path.abspath(a.engine or os.path.join(root, 'engine', 'bin', 'clrp_run'))
    verify = os.path.abspath(a.verify)
    if not os.path.exists(engine):
        sys.exit('engine not built: run "bash engine/build_native.sh" in ' + root)
    names = QUICK if a.quick else INSTANCES
    n_sol = n_ok = 0
    bad = []
    with tempfile.TemporaryDirectory() as tmp:
        kit = os.path.join(tmp, 'kit')
        man = make_kit(root, names, kit)
        for name in names:
            dat = os.path.join(kit, 'data', man[name]['family'], name + '.dat')
            for h, ls, nb, extra in SETUPS:
                out = os.path.join(tmp, 'out', name, h)
                cmd = [engine, '--kit-root', kit, '--instances', name, '--out-dir', out, '--seeds', SEEDS, '--heuristic', h,
                       '--local-search', ls, '--neighborhoods', nb, '--budget-mode', 'fixed_trials'] + extra
                subprocess.run(cmd, check=True, capture_output=True)
                engine_obj = {}
                with open(os.path.join(out, 'summary.csv'), newline='') as f:
                    for r in csv.DictReader(f):
                        engine_obj[int(r['seed'])] = float(r['objective'])
                sols = sorted(fn for fn in os.listdir(out) if fn.endswith('.solution.json'))
                if len(sols) != len(engine_obj):
                    bad.append('%s %s: %d solution files for %d runs' % (name, h, len(sols), len(engine_obj)))
                for fn in sols:
                    n_sol += 1
                    seed = int(fn.split('_seed')[1].split('.')[0])
                    p = subprocess.run([verify, dat, os.path.join(out, fn)], capture_output=True, text=True)
                    recomputed = None
                    for line in p.stdout.splitlines():
                        if line.startswith('opening '):
                            recomputed = float(line.split()[-1])
                    ok = p.returncode == 0 and recomputed is not None and \
                        abs(recomputed - engine_obj[seed]) <= 1e-9 * max(1.0, abs(engine_obj[seed]))
                    if ok:
                        n_ok += 1
                    else:
                        bad.append('%s %s seed %d: %s' % (name, h, seed, p.stdout.strip().replace('\n', ' | ')))
            print('%-16s %d settings x seeds %s checked' % (name, len(SETUPS), SEEDS), flush=True)
    for b in bad:
        print('MISMATCH', b)
    print('engine vs pm_verify: %d of %d solutions feasible and equal in cost' % (n_ok, n_sol))
    print('CROSS_CHECK: ALL OK' if n_ok == n_sol and not bad and n_sol > 0 else 'CROSS_CHECK: FAILED')
    return 0 if n_ok == n_sol and not bad and n_sol > 0 else 1


if __name__ == '__main__':
    sys.exit(main())
