# armsheet.py <person>... : g/<person> front 2, their raised, reaching and pocketed arms on painted bodies, to have the arms painted.
from cutout import *
from pixels import note
A5=["StandingToHead","StandingReaching","StandingInPockets","WalkingToHead","SittingToHead"]
def make(n):
    _,_,R=job((n,False),False);cells=[fit(painted(n,False))[0]];o=[]
    for i,q in enumerate(A5):px,l,u=fit(R[q]);cells.append(px);o.append("%s,%s,front,2,%d,%d,%d"%(n,q,i+1,l,u))
    lay(cells,"guides/%s front 2 x.png"%n);return o
if __name__=="__main__":
    from multiprocessing import Pool
    with Pool(12) as p:r=p.map(make,sys.argv[1:],1)
    note("guides/arms.txt",[l for o in r for l in o])
