import sys, itertools
from functools import lru_cache
sys.setrecursionlimit(100000)
def canon(cols): return tuple(sorted((tuple(sorted(c,reverse=True)) for c in cols if c), reverse=True))
def pushes(col):
    # all sub-multisets of a column as tuple of counts per distinct row
    rows=sorted(set(col),reverse=True); cnt=[col.count(r) for r in rows]
    for ks in itertools.product(*[range(c+1) for c in cnt]):
        yield [(r,k) for r,k in zip(rows,ks) if k]
def run(parts,k):
    @lru_cache(None)
    def win(b):  # Pusher (Lister) to move; True if Pusher forces a chip to row k
        if not b: return False
        opts=[list(pushes(list(c))) for c in b]
        for mv in itertools.product(*opts):
            if not any(mv): continue
            ok=True
            for rc in range(len(b)):
                if not mv[rc]: continue          # Remover (Painter) colours one part's presented set
                new=[]; lost=False
                for ci,(col,p) in enumerate(zip(b,mv)):
                    c=list(col)
                    for r,kk in p:
                        for _ in range(kk):
                            c.remove(r)
                            if ci!=rc:
                                if r+1>=k: lost=True
                                c.append(r+1)
                    new.append(c)
                if lost: continue
                if not win(canon(new)): ok=False; break
            if ok: return True
        return False
    r=win(canon([[0]*a for a in parts]))
    return ('WIN' if r else 'LOSE'), win.cache_info().currsize
for parts,k in [((4,4,1,1,1,1),6),((5,3,1,1,1,1),6)]:
    print(parts,k,*run(parts,k),flush=True)
