#!/usr/bin/env python3
"""
Shard runner with identical per-state LOSE verification logic to verifier_old.py / verifier.py
and Claude's par_lose.py, without POSIX SemLock (which macOS sandbox blocks).
Imports canonical, board_dominates, has_row_ge, apply_move, all_col_pushes directly from verifier_old.py.
Uses only the Claude-approved lossless (num_cols, total_chips) bucket index + pure memoization dom_cache
(with a lossless clear at 500k entries to keep RAM bounded).

Usage: python3 -I shard_lose.py <code_dir> <cert.json> <num_shards> <shard_id>
"""
import json
import sys
import time

sys.path.insert(0, sys.argv[1])
import verifier_old as V

cert_path = sys.argv[2]
NS = int(sys.argv[3])
SH = int(sys.argv[4])

t0 = time.time()
with open(cert_path, "r") as f:
    cert = json.load(f)

gamma = cert["gamma"]
init_b = V.canonical(cert["init"])
boards = [V.canonical(b) for b in cert["states"]]

buckets = {}
for t in boards:
    buckets.setdefault((len(t), sum(map(len, t))), []).append(t)
bucket_keys = sorted(buckets.keys())
dom_cache = {}


def is_dominated_by_SL(nb):
    res = dom_cache.get(nb)
    if res is not None:
        return res
    if len(dom_cache) >= 500000:
        dom_cache.clear()
    nc = len(nb)
    ch = sum(map(len, nb))
    for k_nc, k_ch in bucket_keys:
        if k_nc >= nc and k_ch >= ch:
            for t in buckets[(k_nc, k_ch)]:
                if V.board_dominates(t, nb):
                    dom_cache[nb] = True
                    return True
    dom_cache[nb] = False
    return False


def check(idx):
    b = boards[idx]
    if V.has_row_ge(b, gamma):
        return False
    if not b:
        return True
    col_opts = [V.all_col_pushes(c) for c in b]
    n = len(b)
    chosen = [0] * n
    bad = [False]

    def dfs(ci, anyp):
        if bad[0]:
            return
        if ci == n:
            if not anyp:
                return
            mv = [col_opts[i][chosen[i]] for i in range(n)]
            for r in range(n):
                if not mv[r]:
                    continue
                nb = V.apply_move(b, mv, r)
                if V.has_row_ge(nb, gamma):
                    continue
                if not nb or is_dominated_by_SL(nb):
                    return
            bad[0] = True
            return
        st = chosen[ci - 1] if (ci > 0 and b[ci] == b[ci - 1]) else 0
        for m in range(st, len(col_opts[ci])):
            chosen[ci] = m
            dfs(ci + 1, anyp or bool(col_opts[ci][m]))
            if bad[0]:
                return

    dfs(0, False)
    return not bad[0]


ok0 = any(V.board_dominates(b, init_b) for b in boards) if SH == 0 else True
fails = []
checked = 0
indices = list(range(SH, len(boards), NS))
for i in indices:
    checked += 1
    if not check(i):
        fails.append(i)
        break
    if checked % 200 == 0 and SH == 0:
        print(f"  [progress shard 0/{NS}] {checked}/{len(indices)} ({time.time()-t0:.1f}s)", flush=True)

dt = time.time() - t0
status = "PASS" if (ok0 and not fails) else f"FAIL init={ok0} fails={fails[:5]}"
print(
    f"{cert_path.split('/')[-1]} shard {SH}/{NS}: checked={checked}/{len(boards)} "
    f"cache={len(dom_cache)} {status} [{dt:.2f}s]",
    flush=True,
)
sys.exit(0 if (ok0 and not fails) else 1)
