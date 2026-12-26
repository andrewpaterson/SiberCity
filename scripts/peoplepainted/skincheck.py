# skincheck.py: how much of each painting's top and legs is skin, beside how much of its model's is, in every frame: nobody's clothes may be.
from gameparts import *
def one(a):
    n,b,o=a;r=[];S=set(colours(n,"top","skin"))
    for q,k in FRAMES:
        if q=="Lying":continue
        M=model(n,q,max(0,k-1),b);seen={p for p,(t,c,d) in seen_of(M).items()}
        for s in("top","legs"):
            m=M.get(s,{});u=sum(c in S for c,d in m.values())/max(1,len(m));px=o.get((s,q,k),{});v=sum(g==FLESH_ for c,g,d in px.values())/max(1,len(px))
            r.append((v-u,n,"back" if b else "front",q,k,s,round(v,2),round(u,2)))
    return r
if __name__=="__main__":
    from multiprocessing import Pool
    R=[(n,b,o) for n,b,o,T in pickle.load(open("made/game.pickle","rb"))]
    with Pool(8) as p:r=sorted([x for y in p.map(one,R,1) for x in y],reverse=True)
    bad=[x for x in r if x[0]>.08]
    for x in bad[:25]:print(*x[1:])
    print(len(bad),"too bare of",len(r))
