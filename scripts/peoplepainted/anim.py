# anim.py: a/<person> <Walking|Running> <side> x.png, the first frame of each, 64 by 64, and a/places.txt with how far each was moved.
import os,sys
from sheet import *
from crowd import PEOPLE
from pixels import note
os.makedirs("walks",exist_ok=True)
def grid(p):
    a=reada(p);return {(x,y):c[:3] for y,r in enumerate(a) for x,c in enumerate(r) if c[3]>128}
if __name__=="__main__":
    o=[]
    for n in sys.argv[1:]:
        for q in("Walking","Running"):
            for s in("front","back"):
                px=grid("made/people/%s/%s %s.png"%(n,q,s));xs=[x for x,y in px];l=(min(xs)+max(xs)+1)//2-32;u=max(y for x,y in px)-61
                writea("walks/%s %s %s x.png"%(n,q,s),[[px[x+l,y+u]+(255,) if (x+l,y+u) in px else (0,0,0,0) for x in range(64)] for y in range(64)]);o.append("%s,%s,%s,%d,%d"%(n,q,s,l,u))
    note("walks/places.txt",o)
