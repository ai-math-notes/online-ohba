# Parallel driver: same per-state LOSE check as verifier.py (old logic, no index), split over 4 processes.
import sys, json
sys.path.insert(0, sys.argv[1])
import verifier_old as V
from multiprocessing import Pool
cert=json.load(open(sys.argv[2])); gamma=cert["gamma"]
init_b=V.canonical(cert["init"]); boards=[V.canonical(b) for b in cert["states"]]
NS,SH=int(sys.argv[3]),int(sys.argv[4])
buckets={}
for t in boards: buckets.setdefault((len(t),sum(map(len,t))),[]).append(t)
def domd(nb):
    nc=len(nb); ch=sum(map(len,nb))
    return any(V.board_dominates(t,nb) for (a,c),L in buckets.items() if a>=nc and c>=ch for t in L)
def check(idx):
    b=boards[idx]
    if V.has_row_ge(b,gamma): return idx,False
    if not b: return idx,True
    col_opts=[V.all_col_pushes(c) for c in b]; n=len(b); chosen=[0]*n; bad=[False]
    def dfs(ci,anyp):
        if bad[0]: return
        if ci==n:
            if not anyp: return
            mv=[col_opts[i][chosen[i]] for i in range(n)]
            for r in range(n):
                if not mv[r]: continue
                nb=V.apply_move(b,mv,r)
                if V.has_row_ge(nb,gamma): continue
                if not nb or domd(nb): return
            bad[0]=True; return
        st=chosen[ci-1] if (ci>0 and b[ci]==b[ci-1]) else 0
        for m in range(st,len(col_opts[ci])):
            chosen[ci]=m; dfs(ci+1, anyp or bool(col_opts[ci][m]))
            if bad[0]: return
    dfs(0,False); return idx, not bad[0]
if __name__=="__main__":
    ok0=any(V.board_dominates(b,init_b) for b in boards)
    with Pool(4) as p: res=p.map(check, [i for i in range(len(boards)) if i%NS==SH], chunksize=1)
    fails=[i for i,o in res if not o]
    print(sys.argv[2].split('/')[-1], 'init_ok' if ok0 else 'INIT_FAIL', 'states',len(boards), 'PASS' if ok0 and not fails else f'FAIL {fails[:5]}')
