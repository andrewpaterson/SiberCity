# zoom.py out.png scale file,x,y,w,h ...: pieces of pictures side by side, enlarged.
import sys
from sheet import *
k=int(sys.argv[2]);R=[]
for a in sys.argv[3:]:
    f,x,y,w,h=a.split(",");x,y,w,h=map(int,(x,y,w,h));p=reada(f);P=[[tuple(c[:3])+(255,) for c in r[x:x+w]] for r in p[y:y+h]];R.append(P)
H=max(map(len,R));o=[]
for y in range(H):
    r=[]
    for P in R:r+=(P[y] if y<len(P) else [BG]*len(P[0]))+[BG]*3
    r=[c for c in r for _ in range(k)];o+=[r]*k
writea(sys.argv[1],o)
