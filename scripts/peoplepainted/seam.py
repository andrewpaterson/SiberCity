# seam.py: the executive's amber seam from behind, the same as in front: down the sleeves and the outside of the trousers.
# Once only after cutout.py and walks.py, as make.py does.
from mixwalk import *
import wardrobe as W
from figure import add as a_,mix as mx,mix as a_mix
def lines(q,f):
    """Where the seams show from behind, on the model."""
    b,_,_,_,_,_,_,_,_,_,_,_,_,_=PEOPLE["executive"];L=poses.legs(b,*pose(q,f)[:2]);k=pose(q,f);A=poses.arms(b,k[2],k[3],L["lean"],L["hips"])
    s,m,kp=W.legs_maker("shoes")(b,L);T=draw(s,True,marks=m,keep=kp);s2,m2,k2=W.middle_maker("suit trousers")(b,L)
    for S in(s2,):
        for z,y in(("r",1),("l",-1)):
            o=(0,y*.40,0);H,N,An=L[z+" hip"],L[z+" knee"],L[z+" ankle"];S.limb(a_(mx(H,N,.1),o),a_(N,o),.07,.07,"light","x seam");S.limb(a_(N,o),a_(mx(N,An,.9),(0,y*.33,0)),.07,.07,"light","x seam")
    M=draw(s2,True,marks=m2,keep=k2);s3,m3,k3=W.top_maker("suit jacket")(b,A)
    for z,y in(("r",1),("l",-1)):
        Sh,E,H=A[z+" shoulder"],A[z+" elbow"],A[z+" hand"];o=(0,y*.36,0);s3.limb(add(Sh,o),add(E,o),.07,.07,"light","x seam");s3.limb(add(E,o),add(a_mix(E,H,.8),(0,y*.30,0)),.07,.07,"light","x seam")
    U=draw(s3,True,marks=m3,keep=k3);out={}
    for px in(T,M,U):
        for p,v in px.items():
            if p not in out or v[2]>out[p][2]:out[p]=v
    return {p for p,v in out.items() if v[0]=="light" and v[3]=="x seam"}
AM=[(150,84,24),(222,134,30)]
def amber(c):return c[0]>c[2]*2+20 and c[0]>90 and c[0]>c[1]*1.25 and c[2]<70
def one(a):
    q,k=a;n="executive";f="made/walks/%s %s back %d.png"%(n,q,k) if k else "made/people/%s/%s back.png"%(n,q)
    px=grid(f);M=model(n,q,max(0,k-1),True);dx,dy=moved(bare(px),seen_of(M)) if k else (0,0);o=dict(px)
    ds=[(34,40,54),(24,28,40),(44,52,68)]
    for (x,y),c in px.items():
        if amber(c):
            N=[px[x+i,y+j] for i in(-1,0,1) for j in(-1,0,1) if (x+i,y+j) in px and not amber(px[x+i,y+j]) and max(px[x+i,y+j])<90 and max(px[x+i,y+j])>16]
            o[x,y]=sorted(N,key=sum)[len(N)//2] if N else ds[0]
    S={(x+dx,y+dy) for x,y in lines(q,max(0,k-1))}
    for x,y in S:
        c=o.get((x,y))
        if c is None or c[0]>c[2]+20:continue      #Not on a hand, nor off them.
        if any((x+i,y+j) not in o for i,j in((-1,0),(1,0),(0,1))):
            i=1 if (x-1,y) not in o else -1
            if (x+i,y) in o and o[x+i,y][0]<=o[x+i,y][2]+20:x+=i
            else:continue
        o[x,y]=AM[1] if (x,y-1) not in S or y%4 else AM[0]
    writea(f,[[tuple(o[x,y])+(255,) if (x,y) in o else (0,0,0,0) for x in range(80)] for y in range(80)]);return px,o
if __name__=="__main__":
    from multiprocessing import Pool
    Q=[q for q,_,_ in PP.POSES if q!="Lying"];J=[(q,0) for q in Q]+[(q,k) for q in("Walking","Running") for k in range(1,9)]
    with Pool(10) as p:r=p.map(one,J,1)
    fr=[grid("made/people/executive/%s front.png"%q) for q in Q]
    sheet([[v[1] for v in r[:12]],[v[1] for v in r[12:23]]+[grid("made/people/executive/Standing front.png")],[v[1] for v in r[23:31]],[v[1] for v in r[31:39]]],"seam.png",3,48,62,8,4)
