#!/usr/bin/env python3
"""
Completely independent verifier for chip-game winning/losing closures.
Shares ZERO code with solver.cpp.

Definitions follow Bradshaw et al. (arXiv:2411.19462, Def. 2.12 & Section 2.3):
  - Verifier A (WIN): verifies that S_W is a winning closure containing G_0
    (every non-terminal G in S_W has a legal non-empty Pusher move whose every
    Remover response either reaches row >= Gamma or dominates some G' in S_W).
  - Verifier B (LOSE): verifies that S_L is a losing closure containing G_0
    (no state in S_L has a chip at row >= Gamma, and for every non-empty G in S_L
    and EVERY legal non-empty Pusher move, there exists a Remover column choice
    whose resulting board is empty or dominated by some G' in S_L).
"""

import json
import sys
import time
from collections import Counter


def col_dominates(c1, c2):
    """Independent check: column c1 >= column c2 (both sorted descending, removed chips omitted)."""
    if len(c1) < len(c2):
        return False
    for a, b in zip(c1, c2):
        if a < b:
            return False
    return True


def board_dominates(b1, b2):
    """Independent check: board b1 >= board b2 via injective column matching."""
    if len(b1) < len(b2):
        return False
    if not b2:
        return True
    # Quick degree/chip check
    if sum(len(c) for c in b1) < sum(len(c) for c in b2):
        return False

    # Backtracking bipartite matching (exact)
    n1, n2 = len(b1), len(b2)
    adj = [[i for i in range(n1) if col_dominates(b1[i], b2[j])] for j in range(n2)]
    for lst in adj:
        if not lst:
            return False

    used = [False] * n1

    def bt(j):
        if j == n2:
            return True
        for i in adj[j]:
            if not used[i]:
                used[i] = True
                if bt(j + 1):
                    return True
                used[i] = False
        return False

    return bt(0)


def canonical(board):
    cols = [tuple(sorted(c, reverse=True)) for c in board if c]
    cols.sort(reverse=True)
    return tuple(cols)


def has_row_ge(board, gamma):
    return any(r >= gamma for col in board for r in col)


def apply_move(board, move, remover_col):
    """Apply Pusher move (list of pushed row-lists per column) and Remover deleting remover_col."""
    new_cols = []
    for c_idx, (col, pushed) in enumerate(zip(board, move)):
        cnt = Counter(pushed)
        out = []
        for r in col:
            if cnt[r] > 0:
                cnt[r] -= 1
                if c_idx != remover_col:
                    out.append(r + 1)
            else:
                out.append(r)
        if any(v != 0 for v in cnt.values()):
            raise ValueError(f"Illegal move: pushed rows {pushed} not subset of column {col}")
        if out:
            out.sort(reverse=True)
            new_cols.append(tuple(out))
    new_cols.sort(reverse=True)
    return tuple(new_cols)


def verify_win_closure(cert):
    gamma = cert["gamma"]
    init_b = canonical(cert["init"])
    entries = cert["states"]
    boards = [canonical(e["board"]) for e in entries]

    # Check init_b >= some state in S_W
    if not any(board_dominates(init_b, b) for b in boards):
        return False, "Initial board is not dominated by any state in S_W"

    for idx, (e, b) in enumerate(zip(entries, boards)):
        if not b:
            return False, f"State {idx} in S_W is empty (losing state)"
        if has_row_ge(b, gamma):
            continue
        move = e["move"]
        if move is None or len(move) != len(b):
            return False, f"State {idx} missing valid move"
        if not any(len(m) > 0 for m in move):
            return False, f"State {idx} has empty Pusher move"

        # Verify ALL Remover choices (every column 0..len(b)-1)
        for r_col in range(len(b)):
            try:
                nb = apply_move(b, move, r_col)
            except ValueError as err:
                return False, f"State {idx}: {err}"
            if has_row_ge(nb, gamma):
                continue
            if not any(board_dominates(nb, target) for target in boards):
                return False, f"State {idx}, Remover col {r_col}: response {nb} not dominated by S_W"

    return True, f"Verified WIN closure ({len(boards)} states)"


def all_col_pushes(col):
    """All distinct subsets of chips in a single column (chips in the same row are identical)."""
    groups = []
    for r in col:
        if groups and groups[-1][0] == r:
            groups[-1][1] += 1
        else:
            groups.append([r, 1])

    out = []

    def rec(g_idx, cur):
        if g_idx == len(groups):
            out.append(tuple(cur))
            return
        r, cnt = groups[g_idx]
        for k in range(cnt + 1):
            rec(g_idx + 1, cur + [r] * k)

    rec(0, [])
    return out


def verify_lose_closure(cert):
    gamma = cert["gamma"]
    init_b = canonical(cert["init"])
    boards = [canonical(b) for b in cert["states"]]

    # Check init_b <= some state in S_L
    if not any(board_dominates(b, init_b) for b in boards):
        return False, "Initial board is not dominated by any state in S_L"

    # Lossless bucket index by (num_cols, total_chips) + memoization
    buckets = {}
    for target in boards:
        key = (len(target), sum(len(c) for c in target))
        buckets.setdefault(key, []).append(target)
    bucket_keys = sorted(buckets.keys())
    dom_cache = {}

    def is_dominated_by_SL(nb):
        res = dom_cache.get(nb)
        if res is not None:
            return res
        nc = len(nb)
        ch = sum(len(c) for c in nb)
        for k_nc, k_ch in bucket_keys:
            if k_nc >= nc and k_ch >= ch:
                for target in buckets[(k_nc, k_ch)]:
                    if board_dominates(target, nb):
                        dom_cache[nb] = True
                        return True
        dom_cache[nb] = False
        return False

    for idx, b in enumerate(boards):
        if has_row_ge(b, gamma):
            return False, f"State {idx} in S_L already has chip at row >= {gamma}"
        if not b:
            continue

        # Exhaustively test ALL non-empty Pusher moves (only identical-column symmetry)
        col_opts = [all_col_pushes(c) for c in b]
        n = len(b)
        chosen = [0] * n
        fail_msg = [None]

        def dfs(c_idx, any_pushed):
            if fail_msg[0] is not None:
                return
            if c_idx == n:
                if not any_pushed:
                    return
                move = [col_opts[i][chosen[i]] for i in range(n)]
                # Check if there exists a Remover choice c_r whose result is empty or <= some L in S_L
                ok = False
                for r_col in range(n):
                    if not move[r_col]:
                        continue
                    nb = apply_move(b, move, r_col)
                    if has_row_ge(nb, gamma):
                        continue
                    if not nb or is_dominated_by_SL(nb):
                        ok = True
                        break
                if not ok:
                    fail_msg[0] = f"State {idx} {b}: no valid Remover response for move {move}"
                return

            start = chosen[c_idx - 1] if (c_idx > 0 and b[c_idx] == b[c_idx - 1]) else 0
            for m_idx in range(start, len(col_opts[c_idx])):
                chosen[c_idx] = m_idx
                dfs(c_idx + 1, any_pushed or bool(col_opts[c_idx][m_idx]))
                if fail_msg[0] is not None:
                    return

        dfs(0, False)
        if fail_msg[0] is not None:
            return False, fail_msg[0]

    return True, f"Verified LOSE closure ({len(boards)} states)"


def main():
    if len(sys.argv) != 2:
        print("Usage: verifier.py <cert.json>", file=sys.stderr)
        sys.exit(2)
    t0 = time.time()
    with open(sys.argv[1], "r") as f:
        cert = json.load(f)
    res = cert["result"]
    if res == "WIN":
        ok, msg = verify_win_closure(cert)
    elif res == "LOSE":
        ok, msg = verify_lose_closure(cert)
    else:
        ok, msg = False, f"Unknown result: {res}"
    dt = time.time() - t0
    print(f"{'PASS' if ok else 'FAIL'} ({res}): {msg} [{dt:.3f}s]")
    sys.exit(0 if ok else 1)


if __name__ == "__main__":
    main()
