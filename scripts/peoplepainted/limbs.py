# limbs.py: a walk with each limb painted once.  The figure they were painted over says where every limb is in each step, how much of it shows and what's in front
# of what, and each is covered with that limb out of the one picture that it came out best in, so that nothing on it changes from step to step.
import math
import crowd
from cutparts import *
from people import place
from figure import SCALE,add,sub,mul,dot,size,seen
FINE=crowd.F
#From behind, an arm that swung ahead went straight out, as they're looked at along it.  It hangs lower: how far each half of it goes.
AHEAD=(11,15)
_arms=poses.arms
def lowered(build,kind,frame=0,lean=0.,hips=(0,0,0)):
    j=_arms(build,kind,frame,lean,hips)
    if kind!="swinging":return j
    c=math.cos(frame*math.pi/4)
    for s,y in(("r",1),("l",-1)):
        if -y*c<=0:continue
        u,f=-y*c*AHEAD[0]+2,16+(AHEAD[1]-16)*-y*c
        e=add(j[s+" shoulder"],poses.swing(build.upper,u+lean*.4,9*y));j[s+" elbow"],j[s+" hand"]=e,add(e,poses.swing(build.fore,u+f+lean*.4,-5*y))
    return j
def draw(s,back,at=(0,0,0),marks=None,keep=None,wide=80,high=80,feet=(32,57)):
    """crowd.py's, and with where on the figure each pixel is."""
    near={};W,H=wide*FINE,high*FINE;k=-1 if back else 1;V=crowd.VIEW;out={}
    for spot,r,tag,t,bone in s.balls:
        sx,sy,sn=seen(add(spot,at),back);cx,cy,rr=(sx+feet[0])*FINE,(sy+feet[1])*FINE,r*SCALE*FINE
        for py in range(max(0,int(cy-rr)),min(H,int(cy+rr)+2)):
            dy=(py+.5-cy)/rr
            if dy*dy>=1:continue
            reach=math.sqrt(1-dy*dy)*rr
            for px in range(max(0,int(cx-reach+.5)),min(W,int(cx+reach+.5))):
                dx=(px+.5-cx)/rr;d=1-dx*dx-dy*dy
                if d<=0:continue
                dz=math.sqrt(d);n=sn+dz*r;i=py*W+px;o=near.get(i)
                if o is None or n>o[0]:
                    m=(k*(dx*.7071+dy*.3536+dz*V[0]),k*(-dx*.7071+dy*.3536+dz*V[1]),-dy*.866+dz*V[2]);p=(spot[0]+m[0]*r,spot[1]+m[1]*r,spot[2]+m[2]*r)
                    if keep is None or bone[:2]=="x " or keep(bone,p):near[i]=(n,tag,t,bone,m,p)
    LIGHT=crowd.LIGHT
    for i in {(i//W//FINE)*wide+i%W//FINE for i in near}:
        y,x=divmod(i,wide);got={};lit={};far_=0.;c=0;bones={};P=[0.,0.,0.]
        for v in range(FINE):
            for u in range(FINE):
                o=near.get((y*FINE+v)*W+x*FINE+u)
                if o is None:continue
                n,tag,t,bone,m,p=o
                if marks and bone[:2]!="x ":tag=marks(tag,bone,t,m,p) or tag
                b=max(0.,k*m[0]*LIGHT[0]+k*m[1]*LIGHT[1]+m[2]*LIGHT[2])
                if tag in("steel","gun","metal"):b=b*.74+.40*b**9+(.10 if -.15<m[2]<.05 else 0)
                got[tag]=got.get(tag,0)+crowd.HEAVY.get(tag,1);lit.setdefault(tag,[]).append(b);far_+=n;c+=1;bones[bone]=bones.get(bone,0)+1;P=[a+e for a,e in zip(P,p)]
        if c*2>FINE*FINE:
            tag=max(got,key=got.get);l=lit[tag];out[x,y]=(tag,sum(l)/len(l),far_/c,max(bones,key=bones.get),tuple(a/c for a in P))
    return out
BONES={"l arm":("l shoulder","l elbow"),"r arm":("r shoulder","r elbow"),"l hand":("l elbow","l hand"),"r hand":("r elbow","r hand"),
    "l thigh":("l hip","l knee"),"r thigh":("r hip","r knee"),"l shin":("l knee","l ankle"),"r shin":("r knee","r ankle"),"l foot":("l ankle","l toe"),"r foot":("r ankle","r toe")}
def limb(slot,bone):
    """The limb a bone's on, or None for what's worn on whichever it's nearest."""
    s,_,w=bone.partition(" ")
    if s=="x" or bone in("pad","pocket"):return None
    if slot=="top":return s+" hand" if w in("fore","hand") else s+" arm" if w in("upper","sleeve") else "body"
    if s not in("l","r"):return bone if bone=="skirt" else "seat"
    return s+(" foot" if w=="foot" else " shin" if w in("shin","boot") else " thigh")
def figure(n,q,k,b,low=True):
    """{slot: {(x, y): (limb, tag, light, nearness, place)}} of the figure in step k, and its joints.  low: with the arms lowered."""
    a=pose(q,k-1);B=PEOPLE[n][0];old=crowd.draw,poses.arms;crowd.draw=draw
    if low and b:poses.arms=lowered
    try:
        L=poses.legs(B,*a[:2]);A=poses.arms(B,a[2],a[3],L["lean"],L["hips"]);R=crowd.parts(n,*a,b)
    finally:crowd.draw,poses.arms=old
    J=dict(L);J.update(A);del J["trunk"];o={}
    for s,px in R:
        m=o.setdefault(SLOT[s],{})
        for p,(tag,l,d,bone,at) in px.items():
            if p not in m or d>m[p][3]:m[p]=(limb(SLOT[s],bone),tag,l,d,at)
    for s,m in o.items():
        K=[z for z in({"top":("l arm","r arm","l hand","r hand"),"legs":("l thigh","r thigh","l shin","r shin","l foot","r foot")}.get(s,()))]
        for p,v in m.items():
            if v[0] is None:
                #Off the trunk's own thickness it's on whichever limb is nearest.
                z=min([(off(v[4],J[BONES[z][0]],J[BONES[z][1]]),z) for z in K]+([(trunkoff(v[4],J,B),"body")] if s=="top" else []),default=(0,s));m[p]=(z[1],)+v[1:]
    return o,J
def off(p,a,b):
    d=sub(b,a);t=max(0,min(1,dot(sub(p,a),d)/dot(d,d)));return size(sub(p,add(a,mul(d,t))))
def trunkoff(p,J,B):
    return max(0,off(p,J["hips"],J["neck"])-B.shoulders*.45)
def where(v,J,b):
    """A pixel's place on its limb: pixels along it, and across it as it's seen."""
    z,_,_,_,p=v
    if z not in BONES:
        #The trunk hardly turns, so it's as it was, from the neck; and so are the hips.
        x,y,_=seen(p,b);X,Y,_=seen(J["neck" if z=="body" else "hips"],b);return y-Y,x-X
    a,c=J[BONES[z][0]],J[BONES[z][1]];d=sub(c,a);n=size(d);t=dot(sub(p,a),d)/n
    x,y,_=seen(p,b);X,Y,_=seen(a,b);U,V,_=seen(c,b);u,v_=U-X,V-Y;m=math.hypot(u,v_)
    if m<1.5:u,v_,m=0.,1.,1.
    #From the bone's line, not from where its joint is.
    return t*7.07*.87,((x-X)*v_-(y-Y)*u)/m
def fits(A,B):
    """How far the pixels A are from the pixels B."""
    return max((len(A&{(x+i,y+j) for x,y in B})-.5*(abs(i)+abs(j)),i,j) for i in range(-3,4) for j in range(-3,4))[1:]
def samples(n,b,q,o,T,F0,s):
    """{limb: [(how good, step, [(along, across, colour, whose)])]}, best first: each limb as it was painted in each step, where it shows and is like the figure's."""
    r={}
    for k in range(1,9):
        O,J=F0[k];X,Y,Z=(32,57,0) if s=="legs" else (32+T[q,k][0],57+T[q,k][1],0);px={(x+X,y+Y):v for (x,y),v in o[s,q,k].items()};m=O.get(s,{})
        dx,dy=fits(set(px),set(m));S={}
        for (x,y),v in m.items():
            c=px.get((x+dx,y+dy))
            if c is None or v[0] is None:continue
            if any(t!=s and (x,y) in f and f[x,y][3]>v[3] for t,f in O.items()):continue
            S.setdefault(v[0],[]).append(where(v,J,b)+(c[0],c[1],min(200,far(c[0],colours(n,s if s!="legs" else "middle",v[1])[max(0,min(4,int(v[2]*5+.1)))]))))
        for z,l in S.items():r.setdefault(z,[]).append((sum(1-e[4]/200 for e in l),k,[e[:4] for e in l]))
    for z in r:r[z].sort(key=lambda v:-v[0])
    return r
def painted_(S,t,u,most=2.6):
    """The colour a limb was painted at t along it and u across it, from the first of its pictures that has it."""
    best=None
    for _,k,l in S:
        e=min(l,key=lambda e:(e[0]-t)**2+(e[1]-u)**2,default=None)
        if not e:continue
        d=math.hypot(e[0]-t,e[1]-u)
        if d<=most*.6:return e[2:]
        if best is None or d<best[0]:best=(d,e[2:])
    return best[1] if best else None
def net(n,v,x,y,J,b):
    """A pixel of a mesh sleeve or stocking: skin and thread in turn, by where the limb's joint is, so that they go with it."""
    X,Y=place(J[BONES[v[0]][0]],b)[:2] if v[0] in BONES else (0,0)
    #No darker than half lit, or an arm behind them looks like cloth.
    if (x+y+X+Y)%2:return tuple(int(e*(.93 if v[0][0]=="l" else .84)) for e in colours(n,"top","skin")[max(2,min(4,int(v[2]*5+.1)))]),FLESH
    return (14,16,20) if v[2]<.7 else (22,24,32),OWN_
OWN_,FLESH=0,1
def settle(m,keep):
    """Single pixels unlike all of those round them, which taking the nearest of what was painted leaves, made like most of those."""
    for _ in range(2):
        r={}
        for (x,y),v in m.items():
            if (x,y) in keep:continue
            N=[m[x+i,y+j] for i in(-1,0,1) for j in(-1,0,1) if (i or j) and (x+i,y+j) in m and (x+i,y+j) not in keep]
            if len(N)<4 or any(far(v[0],w[0])<34 for w in N) or max(v[0])>105:continue
            w=min(N,key=lambda w:sum(far(w[0],u[0]) for u in N));r[x,y]=w[:2]+v[2:]
        if not r:return
        m.update(r)
def hand(M,J,z):
    """The end of a forearm: the figure's sleeves cover most of its hands."""
    A,E=J[z[0]+" elbow"],J[z];d=sub(E,A);u=dot(d,d);return {p for p,v in M.items() if v[0]==z and dot(sub(v[4],A),d)>=.9*u}
def bare_(n,l):
    """Bare skin of somebody's own, as light falls on it."""
    return tuple(min(255,int(e*(.55,.74,.90,1.)[max(0,min(3,int(l*4.1)))])) for e in SKIN[PEOPLE[n][11]])
def stripe(m,O,J,b,c,X=32,Y=57):
    """One stripe down the outside of each leg, to the boot, wherever that can be seen: a pixel for each one along it.  What was painted of any is taken off."""
    D=[v[0] for v in m.values() if max(v[0])-min(v[0])<40];dark=sorted(D,key=sum)[len(D)//3]
    for p,v in list(m.items()):
        if v[0][0]>v[0][2]+70:m[p]=(dark,)+v[1:]
    side=sub(J["l hip"],J["r hip"]);w=size(side)
    for z in("l thigh","l shin","r thigh","r shin"):
        a,e=(J[i] for i in BONES[z]);d=sub(e,a);L=dot(d,d);u,v_=(seen(e,b)[i]-seen(a,b)[i] for i in(0,1));G={}
        for (x,y),v in O.items():
            if v[0]!=z:continue
            t=dot(sub(v[4],a),d)/L;f=sub(v[4],add(a,mul(d,t)));out=dot(f,side)/w*(1 if z[0]=="l" else -1)
            if size(f)>0 and out>.45*size(f) and (t<.72 or z[2:]=="thigh"):G.setdefault(y if abs(v_)>=abs(u) else x,[]).append((out/size(f),(x-X,y-Y)))
        if len(G)<6:continue          #The far leg's faces away.
        for l in G.values():
            p=max(l)[1]
            if p in m:m[p]=(c,)+m[p][1:]
#Whose legs have a stripe, and its colour.
STRIPES={"suitman":(255,84,0)}
#Which steps some limbs are to come from, where the one that's most like the figure's has something on it that it shouldn't.
BEST={("gangwoman2",True,"Running"):{"l shin":(1,3,4)}}
def dress(n,b,q,o,T,best={},low=True,F0=None,F1=None):
    """The top's and the legs' pixels in all eight steps, as gameparts.py has them.  best: the steps some limbs are to come from."""
    from people import NEAR as N_
    F0=F0 or {k:figure(n,q,k,b,False) for k in range(1,9)};F1=F1 or ({k:figure(n,q,k,b,True) for k in range(1,9)} if low and b and q=="Walking" else F0);r={}
    E=[O["top"][p][1] for O,J in F0.values() for z in("l hand","r hand") for p in hand(O["top"],J,z)];BARE=E.count("skin")>=.1*len(E)
    best=best or BEST.get((n,b,q),{})
    for s in("top","legs"):
        S=samples(n,b,q,o,T,F0,s);SO={z:[(g,k,[e for e in l if e[3]!=FLESH]) for g,k,l in L] for z,L in S.items()}
        for z in S:
            if z in best:S[z]=[next(v for v in S[z] if v[1]==k) for k in best[z] if any(v[1]==k for v in S[z])]+[v for v in S[z] if v[1] not in best[z]]
        for k in range(1,9):
            O,J=F1[k];X,Y,Z=(32,57,0) if s=="legs" else (32+T[q,k][0],57+T[q,k][1],T[q,k][2]);m=r[s,q,k]={};K=set();H=hand(O["top"],J,"l hand")|hand(O["top"],J,"r hand") if s=="top" and BARE else ()
            for (x,y),v in O[s].items():
                z,tag,l,d,p=v;c=net(n,v,x,y,J,b) if tag=="mesh" else painted_(S.get(z,()),*where(v,J,b))
                if tag=="mesh" or z=="body":K.add((x-X,y-Y))
                if c is None:c=(colours(n,s if s!="legs" else "middle",tag)[max(0,min(4,int(l*5+.1)))],0)
                if (x,y) in H:c=(bare_(n,l),FLESH)
                elif s=="top" and tag!="mesh" and c[1]==FLESH and (tag!="skin" or z[2:]=="arm"):c=painted_(SO.get(z,()),*where(v,J,b)) or (near(c[0],colours(n,"top",tag if tag!="skin" else "cloth")),OWN_)
                m[x-X,y-Y]=(c[0],c[1],max(1,min(255,128+round((d+.08333*(y+.5-57))/.82073*N_)-Z)))
            settle(m,K)
            if s=="legs" and n in STRIPES:stripe(m,O[s],J,b,STRIPES[n])
    return r
def figures(W=None,Q=("Walking","Running")):
    """Everybody's, (person, pose, step, from behind): figure(), with the arms as they were painted.  Kept in made/limbs, as they take a while to draw."""
    from multiprocessing import Pool
    os.makedirs("made/limbs",exist_ok=True);W=list(W or PEOPLE);N=[n for n in W if not os.path.exists("made/limbs/%s.pickle"%n)];o={}
    if N:
        with Pool(FEW) as p:p.map(keep,N,1)
    for n in W:o.update(pickle.load(open("made/limbs/%s.pickle"%n,"rb")))
    return {a:v for a,v in o.items() if a[1] in Q}
FEW=8
def keep(n):
    o={(n,q,k,b):figure(n,q,k,b,False) for q in("Walking","Running") for k in range(1,9) for b in(False,True)};T="made/limbs/%s%d"%(n,os.getpid());pickle.dump(o,open(T,"wb"));os.replace(T,"made/limbs/%s.pickle"%n)
