# newface.py: everybody's eyes, by one rule: a soft dark pixel each, with a white beside the near one, under a brow.  Places are from the head's joint.
import sys
from posesheet import *
#name: (near eye, far eye, their row, whether there's a brow, {(x, y): shade} put right first)
EYES={
 "worker":(0,2,4,False,{(-1,3):"b",(0,3):"b",(1,3):"b",(2,3):"b",(-1,4):"l",(1,4):"l"}),
 "drifter":(0,2,1,True,{(0,2):"l",(2,2):"l",(1,3):"m"}),
 "executive":(0,2,0,True,{(-1,1):"l",(2,1):"l",(1,2):"m"}),
 "singer":(0,2,0,True,{(-1,-1):"l",(1,-1):"l"}),
 "punk":(0,2,0,True,{(-1,-1):"l",(-1,0):"l",(1,2):"m",(1,1):"l",(0,1):"l",(-1,1):"l",(1,3):"m"}),
 "courier":(1,3,0,True,{}),"loader":(1,3,0,True,{}),
 "operator":(0,2,0,True,{}),
 "mechanic":(0,2,2,False,{(-1,1):"b",(0,1):"b",(1,1):"b",(2,1):"b",(3,1):"b",(1,2):"l",(-2,2):"b"}),
 "docker":(0,2,2,False,{(-1,1):"b",(0,1):"b",(1,1):"b",(2,1):"b",(3,1):"b",(1,2):"l"}),
 "seer":(0,2,0,False,{(1,0):"l",(-1,0):"m"}),
 "bruiser":(0,2,0,True,{(0,1):"l",(1,1):"l",(1,2):"l",(2,1):"l",(3,1):"m",(1,3):"m"}),
 "grandmother":(0,2,0,True,{(1,0):"l",(3,0):"m",(1,1):"l",(1,2):"m"}),
 "student":(1,3,1,True,{(1,2):"l",(3,2):"l",(2,3):"m"}),
 "teenager":(0,2,2,False,{(1,2):"l"}),
 "pilot":(0,2,1,False,{(-1,1):"l",(1,1):"l",(1,2):"l",(2,2):"l",(3,2):"m"}),
 "child":(1,3,1,False,{(1,2):"l",(3,2):"l"}),
 "schoolchild":(0,2,2,False,{(1,2):"l"}),
}
for _n,_d in HEADOF.items():
    if _d in EYES:EYES[_n]=EYES[_d]
LIGHT={"pilot":(164,109,77)}
def light(n,h):
    """The commonest bright skin of a face."""
    if n in LIGHT:return LIGHT[n]
    s=SKIN[PEOPLE[n][11]];C={}
    for (x,y),c in h.items():
        if -3<=x<=4 and -3<=y<=4 and c[0]>c[1]+14 and c[1]>c[2] and sum(abs(a/sum(c)-b/sum(s)) for a,b in zip(c,s))<.09:C[c]=C.get(c,0)+(sum(c)/300)**2
    return max(C,key=C.get)
def shade(c,k):
    if k=="w":return tuple(int(v*.55+w*.45) for v,w in zip(c,(214,220,226)))
    if k=="W":return tuple(int(v*.3+w*.7) for v,w in zip(c,(214,220,226)))
    f={"l":1,"m":.80,"b":.64,"e":.20}[k];return tuple(int(v*f+(1-f)*w) for v,w in zip(c,(20,12,22)))
def newface(n,h,way=""):
    if n not in EYES:return dict(h)
    a,b,r,brow,fix=EYES[n];o=dict(h);L=light(n,h)
    for p,k in fix.items():o[p]=shade(L,k)
    if brow:
        for x in(a-1,a,b):
            if h.get((x,r-1),(0,0,0))[0]>60 and (x,r-1) in h or (x,r-1) in fix or x in(a,b):o[x,r-1]=shade(L,"b") if (x!=a-1 or way!="") else o[x,r-1]
    o[a,r]=o[b,r]=shade(L,"e")
    if way:o[a-1,r]=shade(L,way)
    return o
if __name__=="__main__":
    N=[n for n in PEOPLE if n in EYES];R=[]
    H={n:head(n,False) for n in N};S=lambda h:{(x+9,y+11):c for (x,y),c in h.items()}
    for i in(0,9):
        for f in(lambda n:H[n],lambda n:newface(n,H[n],""),lambda n:newface(n,H[n],"w"),lambda n:newface(n,H[n],"W")):R.append([S(f(n)) for n in N[i:i+9]])
    sheet(R,"newfaces.png",9,19,17,0,0);sheet(R,"newfaces small.png",3,19,17,0,0)
