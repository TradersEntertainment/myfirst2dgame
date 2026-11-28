import json, sys, numpy as np
sys.path.insert(0,'src')
import springlab as L
JM=L.JM
for p in sys.argv[1:]:
    D=JM.Dump(json.load(open(p)))
    n=len(D.t)
    for ch in ('coat_fl','coat_fr','coat_bl','coat_br','braid'):
        if ch not in JM.chains_of(D.names): continue
        names=JM.chains_of(D.names)[ch]; ids=[D.idx[x] for x in names]
        caps = JM.CAPS_LEGS if ch.startswith('coat') else JM.CAPS_BACK
        fr_all=set(); fr_real=set()
        for s in range(1,n):
            J=D.J[s]
            for k,j in enumerate(ids):
                o=J[j,:3]; tip=J[ids[k+1],:3] if k+1<len(ids) else o+JM.qrot(J[j,3:7],np.array([0,-0.1,0.]))
                for a,b,r in caps:
                    A,B=J[D.idx[a],:3],J[D.idx[b],:3]
                    d=np.linalg.norm(tip-JM.seg_closest(tip,A,B))
                    if d<r-0.005:
                        fr_all.add(s)
                        do=np.linalg.norm(o-JM.seg_closest(o,A,B))
                        if do>=r: fr_real.add(s)
        print("%-40s %-8s frames with a tip inside: %4d (%.1f%%); of them with the bone's own root outside the capsule: %4d (%.1f%%)" % (p.split('/')[-2], ch, len(fr_all), 100*len(fr_all)/n, len(fr_real), 100*len(fr_real)/n))
