# How well each painted figure kept to its guide: best(person, side, sheet, cell) over every take there is of that sheet.
import glob,re
from posesheet import *
def split(p):
    a=reada(p);o=[]
    for i in range(6):
        X,Y=i%3*W0,i//3*H0
        o.append({(x,y):a[Y+y][X+x][:3] for y in range(H0) for x in range(W0+(i%3==2)*2) if a[Y+y][X+x][3]>128})
    return o
def score(g,p,r=5):
    """0 to 1: how much of the outlines agree, less how much the head has changed."""
    if not p:return -1.,0.,1.,1.
    best=0.
    for dx in(-1,0,1):
        for dy in(-1,0,1):
            q={(x+dx,y+dy) for x,y in p};best=max(best,len(q&set(g))/len(q|set(g)))
    top=min(y for x,y in g);h=[k for k in g if k[1]<top+14]
    d=sum(min(1.,sum(abs(a-b) for a,b in zip(g[k],p.get(k,(255,0,255))))/200) for k in h)/len(h)
    #And how far the clothes' colours have gone from the guide's: hue and not how light.
    w=[k for k in g if k in p and k[1]>=top+14 and max(g[k])>30];n=0.
    for k in w:
        u,v=g[k],p[k];lu,lv=sum(u)+30,sum(v)+30;n+=min(1.,sum(abs(a/lu-b/lv) for a,b in zip(u,v))*3)
    c=n/max(1,len(w))
    return best-d*.4-c*.6,best,d,c
def takes(n,s,k):
    return [f for f in sorted(glob.glob("painted/%s %s %d*x.png"%(n,s,k))) if re.fullmatch(r"%s %s %d( [a-z]\d*)? x\.png"%(n,s,k),f.replace("\\","/").split("/")[-1])]
def best(n,s,k):
    G=split("guides/%s %s %d x.png"%(n,s,k));T=[(f,split(f)) for f in takes(n,s,k)]
    return [max(((*score(G[i],t[i]),f,t[i]) for f,t in T),key=lambda v:v[0]) if T else None for i in range(6)]
if __name__=="__main__":
    for n in sys.argv[1:]:
        for s in("front","back"):
            for k in(0,1):
                for f in takes(n,s,k):
                    G=split("guides/%s %s %d x.png"%(n,s,k));t=split(f);print("%-34s"%f,"  ".join("%.2f %.2f %.2f"%score(G[i],t[i])[1:] for i in range(6)))
