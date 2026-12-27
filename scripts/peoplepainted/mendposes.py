# mendposes.py: what was painted wrong in one pose or a few, found by looking at everybody in all of them, put right after mendparts.py.  gameparts.py runs it.
# mendposes.py <pickle from> <pickle to> does it to a file, to look at.
import sys
from crowd import BATHERS
from mendparts import *
grey=lambda c:max(c)-min(c)<48 and c[2]>=c[0]-6
def recolour(t,P,of):
    """Those of a part's pixels in the colour out of "of" that's as light."""
    if of:
        for p in P:t[p]=(min(of,key=lambda c:abs(sum(c)-sum(t[p][0]))),OWN,t[p][2])
def fists(n,b,o,T):
    """Running, from behind: the far fist swings up past the face, and looks like a lump on the head.  It's behind it."""
    for k in(4,5,6):
        X,Y=T["Running",k][3:5];t=o["top","Running",k]
        for p in [p for p in t if p[0]<X and p[1]<Y+1 or p[0]<X-4 and p[1]<Y+3]:del t[p]
def strips(n,b,o,T):
    """The step after: a strip of the far leg that shows down the near one's side, from the hip to the knee."""
    t=o["legs","Running",8];top=min(y for x,y in t);low=max(y for x,y in t);dark=lambda p:p not in t or max(t[p][0])<34
    for y in range(top,low-14):
        X=sorted(x for x,v in t if v==y);on=[x for x in X if not dark((x,y))]
        if not on:continue
        g=next((x for x in range(on[0]+1,on[0]+5) if dark((x,y))),None);bare=[x for x in X[:4] if t[x,y][1]==SKIN_]
        cut=[x for x in X if x<=g] if g is not None and sum(x>g for x in on)>=3 else bare if bare and n in SKIRTS and any(t[x,y][1]==OWN and x>max(bare) for x in on) else ()
        for x in cut:del t[x,y]
def floats(o):
    """Bits of a top that touch nothing else of whoever it is."""
    for (s,q,k),t in o.items():
        if s!="top" or q in GAITS or q=="Lying":continue
        for g in sorted(bits_(set(t)),key=len)[:-1]:
            if len(g)<14 and max(max(t[p][0]) for p in g)<70:
                for p in g:del t[p]
def shoulders(n,b,o,T):
    """The far shoulder of whoever has nothing on it is no higher than the near one, and not up by their chin."""
    for (s,q,k),t in o.items():
        if s!="top" or q=="Lying":continue
        X,Y=T[q,k][3:5];near=[p[1] for p in t if -8<=p[0]-X<=-4 and p[1]>Y-1]
        if not near:continue
        for p in [p for p in t if p[0]>X and p[1]<min(near)-1]:del t[p]
        #Specks of what the figure had on there.
        for p in [p for p in t if p[1]<Y+7 and grey(t[p][0]) and t[p][1]==OWN and sum(t.get((p[0]+i,p[1]+j),(0,OWN))[1]==SKIN_ for i in(-1,0,1) for j in(-1,0,1))>=3]:
            c=[t[p[0]+i,p[1]+j][0] for i in(-1,0,1) for j in(-1,0,1) if t.get((p[0]+i,p[1]+j),(0,OWN))[1]==SKIN_];t[p]=(sorted(c,key=sum)[len(c)//2],SKIN_,t[p][2])
def towelwoman(o,T):
    #A tuft of hair behind her shoulder, in some steps.
    for q in GAITS:
        for k in STEPS:
            X,Y=T[q,k][3:5];t=o["top",q,k]
            for p in [p for p in t if p[0]<X-4 and p[1]<Y+9 and t[p][1]!=SKIN_ and grey(t[p][0])]:del t[p]
def loader(o,T):
    for k in(3,7):
        t=o["top","Running",k]
        for p,(c,g,v) in list(t.items()):
            if min(c)>120:t[p]=(tuple(int(i*.42) for i in c),g,v)
def gangwoman(o,T,b):
    of=lambda t:[c for c,g,v in t.values() if g==OWN and max(c)-min(c)<30 and max(c)<75]
    if b:
        t=o["top","RunningForward",0];X,Y=T["RunningForward",0][3:5];recolour(t,[p for p in t if t[p][1]!=OWN and p[0]>X-6 and p[1]>Y+10],of(t));return
    for q in("Leaning","LeaningToHead","LeaningInPockets"):
        t=o["top",q,0];X,Y=T[q,0][3:5];s=SKIN[PEOPLE["gangwoman"][11]]
        P=[p for p in t if t[p][1]==SKIN_ and sum(t[p][0])<.8*sum(s) and p[1]<Y+18]
        for p in P:
            if p[1]<Y+10 and (p[0]<X-6 or p[0]>X+4):del t[p]
        recolour(t,[p for p in P if p in t],of(t))
def suitwoman(o):
    #The end of the arm that hung there before it was raised.
    for q in("StandingToHead","StandingReaching","StandingInPockets"):
        for s in("legs","top"):
            t=o[s,q,0]
            if s=="legs":
                for p in [p for p in t if p[0]<-5 and -21<p[1]<-12]:del t[p]
def coatwoman(o):
    """Leaning, she's only the toe of her near boot: the rest of it's as she stands."""
    S={p:v for p,v in o["legs","Standing",0].items() if p[0]<=0 and p[1]>=-7 and max(v[0])<130}
    for q in("Leaning","LeaningToHead","LeaningInPockets"):
        t=o["legs",q,0]
        for (x,y),v in S.items():t.setdefault((x-4,y+1),v)
def coatback(n,o,T):
    """The steel on her near shoulder's there in every step from behind, as it is when she stands, and never on the far one."""
    def at(q,k):a=pose(q,max(0,k-1));B=PEOPLE[n][0];L=poses.legs(B,*a[:2]);return [round(v) for v in seen(poses.arms(B,a[2],a[3],L["lean"],L["hips"])["l shoulder"],True)[:2]]
    steel=lambda c:grey(c) and max(c)>92;own=lambda q,k,p:(p[0]+T[q,k][0],p[1]+T[q,k][1])
    X,Y=at("Standing",0);S={}
    for p,v in o["top","Standing",0].items():
        x,y=own("Standing",0,p)
        if grey(v[0]) and max(v[0])>72 and abs(x-X)<=4 and abs(y-Y)<=5:S[x-X,y-Y]=v
    for q in GAITS:
        for k in STEPS:
            t=o["top",q,k];X,Y=at(q,k);cloth=[c for c,g,v in t.values() if g==OWN and max(c)<=80 and max(c)>44 and max(c)-min(c)<24]
            recolour(t,[p for p,(c,g,v) in t.items() if steel(c) and own(q,k,p)[1]<Y+7],cloth)
            for (x,y),v in S.items():
                p=(x+X-T[q,k][0],y+Y-T[q,k][1])
                if p in t:t[p]=(v[0],OWN,t[p][2])
    #The hem's edge, that's splashed up her coat in one step.
    t=o["legs","Walking",2];recolour(t,[p for p,(c,g,v) in t.items() if c[0]>c[2]*2 and c[0]>80 and p[1]<-7],[c for c,g,v in t.values() if grey(c) and 44<max(c)<90])
def shins(o,T):
    """Crouching, from behind: the near shin was cut into the top in one of the two ways of crouching and lost in the other, and there was only a foot by itself."""
    F,G=("CrouchingForward",0),("CrouchingReaching",0);X,Y,Z=T[G][:3];t=dict(o[("top",)+G]);l=dict(o[("legs",)+G])
    for x,y in [p for p in t if p not in o[("top",)+F] and p[1]+Y>-15]:
        c,g,v=t.pop((x,y));p=(x+X,y+Y);w=max(1,min(255,v+Z))
        if p not in l or w>=l[p][2]:l[p]=(c,g,w)
    for q in(F,G):o[("top",)+q]=dict(t);o[("legs",)+q]=dict(l)
    T[F]=T[G]
def smooth(o):
    """Whoever's legs are bare, walking from behind: black specks on the thigh, where the hand in front of it was cut away."""
    for k in(4,5,6):
        l=o["legs","Walking",k]
        for _ in range(3):
            for p in [p for p,v in l.items() if p[0]<2 and -23<p[1]<-10 and sum(v[0])<100]:
                C=sorted((l[p[0]+i,p[1]+j] for i in(-1,0,1) for j in(-1,0,1) if (p[0]+i,p[1]+j) in l and sum(l[p[0]+i,p[1]+j][0])>=150),key=lambda v:sum(v[0]))
                if len(C)>=2:l[p]=C[len(C)//2][:2]+(l[p][2],)
def stripes(n,b,o,T):
    """The lit stripe down the office woman's near sleeve, that was painted in only some steps of her run."""
    lit=lambda c:c[2]>c[0]+90;s="l" if b else "r";C=[v[0] for v in o["top","Standing",0].values() if lit(v[0])];blue=sorted(C,key=sum)[len(C)//2]
    for k in STEPS:
        t=o["top","Running",k];a=pose("Running",k-1);B=PEOPLE[n][0];L=poses.legs(B,*a[:2]);A=poses.arms(B,a[2],a[3],L["lean"],L["hips"]);X,Y=T["Running",k][:2]
        recolour(t,[p for p,v in t.items() if lit(v[0])],[c for c,g,v in t.values() if g==OWN and not lit(c) and 60<max(c)<130 and c[2]>c[0]])
        S,E,H=[seen(A[s+j],b)[:2] for j in(" shoulder"," elbow"," hand")]
        for (x0,y0),(x1,y1),f,g in((S,E,.3,1.),(E,H,0.,.7)):
            for i in range(21):
                e=f+(g-f)*i/20;p=(round(x0+(x1-x0)*e-X),round(y0+(y1-y0)*e-Y))
                if p in t and t[p][1]==OWN:t[p]=(blue,OWN,t[p][2])
def dresschild(o):
    red=[c for c,g,v in o["legs","LeaningInPockets",0].values() if c[0]>c[2]*1.8 and c[0]>90]
    for s,low in(("legs",-7),("top",99)):t=o[s,"LeaningInPockets",0];recolour(t,[p for p,(c,g,v) in t.items() if p[1]<low and c[2]>=c[0]-4 and max(c)>44],red)
def robewoman(o):
    """Her dressing gown's one red all the way down, from behind."""
    red=[c for k in(1,8) for c,g,v in o["legs","Walking",k].values() if g==OWN and c[0]>c[1]*1.6 and c[0]>50]
    for k in STEPS:
        t=o["legs","Walking",k];recolour(t,[p for p,(c,g,v) in t.items() if g==OWN and max(c)>38 and c[0]<c[1]*1.6],red)
def mended_poses(R):
    for n,b,o,T in R:
        if n not in PEOPLE:continue
        if b:fists(n,b,o,T);strips(n,b,o,T)
        floats(o)
        if n in BATHERS:shoulders(n,b,o,T)
        if n=="towelwoman" and not b:towelwoman(o,T)
        if n=="loader" and b:loader(o,T)
        if n=="gangwoman":gangwoman(o,T,b)
        if n=="suitwoman" and not b:suitwoman(o)
        if n=="coatwoman" and not b:coatwoman(o)
        if n=="coatwoman" and b:coatback(n,o,T)
        if n in("suitwoman","meshman") and b:shins(o,T)
        if n in("barewoman","bareman") and b:smooth(o)
        if n=="officewoman":stripes(n,b,o,T)
        if n=="dresschild" and b:dresschild(o)
        if n=="robewoman" and b:robewoman(o)
    return R
if __name__=="__main__":pickle.dump(mended_poses(pickle.load(open(sys.argv[1],"rb"))),open(sys.argv[2],"wb"))
