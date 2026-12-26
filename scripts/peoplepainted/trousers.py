# trousers.py [person...]: trousers that were painted as more jacket, from behind, put back to the trousers' colours, and a belt where the jacket ends.
# Once only after cutout.py, as make.py does.
from cutparts import *
WHO={n:["Sitting","SittingForward","SittingToHead","SittingReaching"] for n in("scavenger","loader","child")}
#Running, what's under the waist: its row and how high the belt is.
WAIST={"scavenger":(33,3),"loader":(37,0),"drifter":(35,1),"child":(43,0)}
def lum(c):return c[0]*3+c[1]*6+c[2]
def mendlegs(n,px,M,like):
    """M's the model it's like, like the colours the trousers should have, dark to light."""
    V=seen_of(M);TOP=list({c for c,d in M["top"].values()});LEGS=list({c for c,d in M["legs"].values()});least=lambda c,A:min(far(c,a) for a in A);o=dict(px)
    B=[p for p,c in px.items() if V.get(p,("",))[0]=="legs" and max(c)>24 and max(c)-min(c)>(12 if n=="scavenger" else 26) and least(c,TOP)<least(c,LEGS)+(60 if n=="scavenger" else 20)]
    #The belt, where the jacket was painted on over it.
    sat=lambda c:max(c)-min(c);hy=max(y for x,y in V)-max(y for x,y in V)+sorted(y for (x,y),v in V.items() if v[0]=="legs")[0]
    G=[p for p,c in px.items() if V.get(p,("",))[0]=="top" and p[1]>=hy-1 and sat(V[p][1])<26 and sat(c)>40 and max(c)>40 and not (c[2]>c[0]+90)]
    for p in G:o[p]=near(V[p][1],pal(n))
    if not B:return o,len(G)
    S=sorted(B,key=lambda p:lum(px[p]))
    for i,p in enumerate(S):o[p]=like[min(len(like)-1,i*len(like)//len(S))]
    return o,len(B)
def like(n):
    px=grid("made/people/%s/Walking back.png"%n);V=seen_of(model(n,"Walking",0,True));Y=min(y for x,y in px)
    C=[c for p,c in px.items() if V.get(p,("",))[0]=="legs" and max(c)-min(c)<=26 and 14<max(c)<110 and p[1]<max(y for x,y in px)-10];return sorted(C,key=lum)[len(C)//10:len(C)*9//10]
def save(n,q,o):writea("made/people/%s/%s back.png"%(n,q),[[tuple(o[x,y])+(255,) if (x,y) in o else (0,0,0,0) for x in range(80)] for y in range(80)])
if __name__=="__main__":
    who=sys.argv[1:] or list(WAIST);R=[]
    for n,(w,belt) in WAIST.items():
        if n not in who:continue
        L=like(n);r=[]
        for q in WHO.get(n,[]):
            px=grid("made/people/%s/%s back.png"%(n,q));o,c=mendlegs(n,px,model(n,q,0,True),L);r+=[px,o];save(n,q,o)
        for q in("Running","RunningForward"):
            px=grid("made/people/%s/%s back.png"%(n,q));u=max(y for x,y in px)-61;y0=w+u;o=dict(px)
            B=[p for p,c in px.items() if p[1]>=y0 and max(c)>26 and max(c)-min(c)>20 and not (c[2]>c[0]+8 and n!="loader") and not(n=="loader" and max(c)-min(c)<34)]
            S=sorted(B,key=lambda p:lum(px[p]))
            for i,p in enumerate(S):o[p]=L[min(len(L)-1,i*len(L)//len(S))]
            #The belt.
            for (x,y) in B:
                if y<y0+(2 if belt else 0):o[x,y]=(42,49,62) if (x+y)%4 else (118,136,156)
            r+=[px,o];save(n,q,o)
        R.append(r)
    sheet(R,"trousers.png",3,48,62,8,4)
