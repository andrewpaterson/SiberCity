# One person in three parts, head, long coat and boots, in a metallic look.
import math,sys
from sheet import *
import poses
from figure import Solid,add,sub,mul,mix,dot,size,seen,SCALE,VIEW,LIGHT
F=4
RAMP={
 "coat":[(7,17,23),(12,30,38),(17,46,54),(25,68,74),(40,100,100)],
 "edge":[(14,36,42),(24,62,66),(36,92,92),(54,130,124),(86,176,164)],
 "steel":[(16,19,30),(42,50,68),(76,90,112),(118,136,156),(196,212,222)],
 "gun":[(10,12,20),(25,29,40),(42,49,62),(66,77,92),(106,120,134)],
 "dark":[(6,7,12),(15,17,24),(27,30,40),(42,47,60),(66,74,88)],
 "skin":[(104,54,48),(168,96,72),(214,138,100),(238,170,128),(250,200,160)],
 "hair":[(10,9,16),(20,18,28),(34,30,42),(54,48,62),(92,84,100)],
 "shaved":[(10,9,14),(20,18,26),(30,27,37),(42,38,50),(58,54,68)],"streak":[(14,14,24),(34,34,50),(62,64,86),(96,102,128),(140,148,172)],"lip":[(96,46,44)]*5,
 "light":[(0,204,226)]*2+[(34,232,246)]*2+[(150,250,255)],
 "red":[(214,30,70)]*4+[(255,96,120)],
 "gap":[(5,7,11)]*5}
HEAVY={"light":2.2,"red":2.4,"gap":1.25,"edge":1.3,"steel":1.1}
OUT=(3,6,10)

def fold(bone,t,p,b):
    """Cloth's folds: down a skirt, deeper to its hem, and across a sleeve."""
    if bone=="skirt":return b*(1+.42*min(1,t)*math.sin(math.atan2(p[1],p[0]+.15)*7+1.2))
    if bone in("l upper","l fore"):return b*(1+.25*math.sin(t*15))
    return b

def draw(s,back,at=(0,0,0),marks=None,wide=76,high=76,feet=(32,57)):
    near={};W,H=wide*F,high*F;k=-1 if back else 1
    for spot,r,tag,t,bone in s.balls:
        sx,sy,sn=seen(add(spot,at),back);cx,cy,rr=(sx+feet[0])*F,(sy+feet[1])*F,r*SCALE*F
        for py in range(max(0,int(cy-rr)),min(H,int(cy+rr)+2)):
            dy=(py+.5-cy)/rr
            if dy*dy>=1:continue
            reach=math.sqrt(1-dy*dy)*rr
            for px in range(max(0,int(cx-reach+.5)),min(W,int(cx+reach+.5))):
                dx=(px+.5-cx)/rr;d=1-dx*dx-dy*dy
                if d<=0:continue
                dz=math.sqrt(d);n=sn+dz*r;i=py*W+px;o=near.get(i)
                if o is None or n>o[0]:
                    m=(k*(dx*.7071+dy*.3536+dz*VIEW[0]),k*(-dx*.7071+dy*.3536+dz*VIEW[1]),-dy*.866+dz*VIEW[2])
                    near[i]=(n,tag,t,bone,m,(spot[0]+m[0]*r,spot[1]+m[1]*r,spot[2]+m[2]*r))
    out={}
    for y in range(high):
        for x in range(wide):
            got={};lit={};far=0.;c=0;bones={}
            for j in range(F):
                for i in range(F):
                    o=near.get((y*F+j)*W+x*F+i)
                    if o is None:continue
                    n,tag,t,bone,m,p=o
                    if marks:tag=marks(tag,bone,t,m,p) or tag
                    b=max(0.,k*m[0]*LIGHT[0]+k*m[1]*LIGHT[1]+m[2]*LIGHT[2])
                    #A glint, and the street's light in what's upright.
                    if tag in("steel","gun"):b=b*.74+.40*b**9+(.10 if -.15<m[2]<.05 else 0)
                    if tag=="coat":b=fold(bone,t,p,b)
                    got[tag]=got.get(tag,0)+HEAVY.get(tag,1);lit.setdefault(tag,[]).append(b);far+=n;c+=1;bones[bone]=bones.get(bone,0)+1
            if c*2>F*F:
                tag=max(got,key=got.get);l=lit[tag];out[x,y]=(tag,sum(l)/len(l),far/c,max(bones,key=bones.get))
    return out

def shade(px,outline=True):
    out={}
    for (x,y),(tag,b,n,bone) in px.items():
        i=max(0,min(4,int(b*5.0+.1)));R=RAMP[tag]
        ns=[px.get(q) for q in((x-1,y),(x+1,y),(x,y+1),(x,y-1))]
        if tag not in("light","red"):
            if any(q and q[2]>n+.34 and q[3]!=bone for q in ns):i=0
            elif ns[1] is None or ns[2] is None:i=max(0,i-1)
        out[x,y]=R[i]
    if outline:
        for x,y in list(px):
            for q in((x-1,y),(x+1,y),(x,y+1),(x,y-1)):
                if q not in px:out[q]=OUT
    return out

# The head.
def head(r):
    s=Solid()
    s.limb((-.04,0,-r*1.5),(0,0,-.2),r*.50,r*.48,"dark","neck")
    s.ball((0,0,0),r*.92,"skin",0,"head");s.ball((.14,0,-r*.46),r*.76,"skin",0,"jaw");s.ball((r*.98,0,-r*.26),.12,"skin",0,"nose")
    #Hair: shaved close at the sides, and long on top, swept back to a point.
    s.ball((-.10,0,.04),r*.95,"shaved",0,"sides")
    for i in range(15):
        k=i/14
        for y in(-.30,-.15,0,.15,.30):s.ball((.50-k*1.55,y*(1-k*.75),.50+.24*math.sin(.7+k*1.9)-k*.12),.23-.13*k*k-.10*abs(y),"streak" if y==.15 else "hair",k,"sweep")
    #The visor goes round to a steel box over each ear.
    for i in range(23):
        a=math.radians(-72+i*6.545);p=(math.cos(a)*r*1.02,math.sin(a)*r*1.02,.10);s.ball(p,.155,"light",0,"visor");s.ball((p[0]*.98,p[1]*.98,.30),.09,"gun",0,"visor frame")
    for y in(-1,1):
        s.ball((-.12,y*r*.94,.06),.22,"steel",0,"ear");s.ball((-.10,y*(r*.94+.17),.10),.09,"red",0,"ear light")
        s.limb((-.16,y*r*.86,-.20),(-.26,y*.46,-1.05),.08,.08,"gun","cable")
    s.limb((.02,r*.80,-.42),(.30,r*.62,-.58),.12,.10,"steel","implant")
    def marks(tag,bone,t,n,p):
        if bone=="sides" and p[0]>.10*r and p[2]<.1*r:return "skin"
        if bone=="head" and p[2]>.12*r:return "shaved"
        if bone=="jaw" and n[0]>.55 and abs(p[1])<.17 and -.50<p[2]<-.40:return "lip"
    return s,marks

def ring(s,at,fwd,rx,ry,gap,r,tag,bone,t=0,n=30,edge=None,side=None):
    """A band round something, open at the front: gap is half the opening, in degrees."""
    for i in range(n+1):
        a=math.radians(gap+(360-2*gap)*i/n);c,q=math.cos(a),math.sin(a)
        p=add(side(q) if side else at,add(mul(fwd,c*rx),(0,q*ry,0)))
        s.ball(p,r,(edge if i<1 else "edge") if edge and (i<1 or i>=n-1) else tag,t,bone)

# The body: a coat to the knees, a rig under it, and the arms.
def coat(b,j,L,flow=0.):
    s=Solid();T=j["trunk"];a=math.radians(L["lean"]);up=(math.sin(a),0,math.cos(a));out=(math.cos(a),0,-math.sin(a));w=b.shoulders;h=b.hips+.2
    s.slabs([(T(-.10),h,.42),(T(.22),h-.06,.38),(T(.56),w*.76,.44),(T(.86),w*.84,.42),(T(1.0),w*.52,.34)],"dark","trunk")
    #A steel breastplate, a belt, and a box of electronics on it.
    s.slabs([(T(.50,.20),.50,.33),(T(.66,.24),.60,.36),(T(.84,.18),.52,.33)],"steel","plate")
    for t in(.22,.32,.42):s.slabs([(T(t-.02,.16),.40,.29),(T(t+.02,.16),.40,.29)],"gun","rib")
    for i in range(24):
        g=i*math.pi/12;s.ball(add(T(.06),add(mul(out,math.cos(g)*.50),(0,math.sin(g)*(h+.02),0))),.13,"gun",0,"belt")
    s.ball(T(.06,.58),.17,"steel",0,"buckle");s.ball(add(T(.73,.53),(0,.12,0)),.15,"red",0,"chest light")
    #The coat above the belt, open down the front.
    for i in range(19):
        t=.02+.92*i/18;wide=(h+.10)*(1-t)+(w*.90+.02)*t if t<.7 else (w*.90+.02)*(1-(t-.7)*.9);deep=.56 if t<.75 else .56-(t-.75)*.5
        ring(s,T(t),out,deep,wide,40 if t<.8 else 44,.17,"coat","coat",t,56,"light" if t>.05 else "coat")
    #Its collar stands up round the jaw.
    for i in range(5):
        t=.97+.05*i;ring(s,T(t),out,.46+.02*i,.60+.04*i,58+5*i,.13,"edge" if i==4 else "coat","collar",i/4,26,"edge")
    #Its skirts hang from the hips along the thighs, and down past the knees if they're straight.
    seat=L["l knee"][2]>L["l hip"][2]-.9 and L["r knee"][2]>L["r hip"][2]-.9
    low=.98 if seat else 1.38;N=34
    def on(q,t):
        H,K,A=L[q+" hip"],L[q+" knee"],L[q+" ankle"];return mix(H,K,t) if t<=1 else mix(K,A,t-1)
    for i in range(N+1):
        t=low*i/N;l,m=on("l",t),on("r",t);c=mix(l,m,.5);l0,m0=on("l",max(0,t-.1)),on("r",max(0,t-.1));l1,m1=on("l",t+.1),on("r",t+.1)
        d=sub(mix(l1,m1,.5),mix(l0,m0,.5));d=(d[0],0,d[2]);d=mul(d,1/max(size(d),.001))
        if not seat:d=add(mul(d,.4),(0,0,-.6));d=mul(d,1/size(d))
        f=(-d[2],0,d[0]);back=flow*t*t;half=abs(l[1]-m[1])/2
        def side(q,l=l,m=m,c=c,back=back):
            p=mix(l,m,(q+1)/2);k=1. if seat else .62
            return (c[0]+(p[0]-c[0])*k-back,c[1],c[2]+(p[2]-c[2])*(k if seat else .25))
        ring(s,c,f,.50+.13*t,half*.35+.62+.14*t,34+12*t,.165,"edge" if i==N else "coat","skirt",t,62,"light",side)
    #On its back: a power pack, with a spine of steel down from it.
    for t in[.46+.44*i/8 for i in range(9)]:
        for y in[-.46+.92*i/8 for i in range(9)]:s.ball(add(T(t,-.84),(0,y,0)),.16,"steel",(t-.46)/.44,"pack");s.ball(add(T(t,-.70),(0,y,0)),.16,"gun",(t-.46)/.44,"pack side")
    for i in range(4):s.ball(T(.06+.115*i,-.66),.19,"steel",i,"spine")
    for y in(-1,1):s.limb(add(T(.84,-.72),(0,y*.30,0)),add(T(1.0,-.30),(0,y*.62,0)),.09,.09,"dark","hose")
    #The left arm's in its sleeve, with a steel cuff and a glove.
    S,E,H=j["l shoulder"],j["l elbow"],j["l hand"]
    s.limb(S,E,.36,.34,"coat","l upper");s.limb(E,H,.35,.32,"coat","l fore");s.limb(mix(E,H,.62),mix(E,H,.90),.36,.35,"gun","l cuff");s.ball(add(H,mul(sub(H,E),.10)),.27,"dark",0,"l hand")
    #The right one's a machine.
    S,E,H=j["r shoulder"],j["r elbow"],j["r hand"]
    s.limb(S,E,.27,.25,"gun","r upper");s.limb(mix(S,E,.36),mix(S,E,.80),.34,.31,"steel","r biceps");s.ball(E,.31,"gun",0,"r elbow")
    s.limb(mix(E,H,.18),mix(E,H,.92),.37,.27,"steel","r fore");s.ball(add(H,mul(sub(H,E),.12)),.27,"steel",0,"r hand")
    #Plates on both shoulders, one over the other.
    for q,y in(("r",1),("l",-1)):
        C=j[q+" shoulder"];s.ball(add(C,add((0,y*.06,0),mul(up,.10))),.50,"steel",0,q+" pad");s.ball(add(C,add((0,y*.16,0),mul(up,-.16))),.47,"gun",0,q+" pad 2")
    def marks(tag,bone,t,n,p):
        if bone=="r fore" and .36<t<.54:return "light"
        if bone=="r fore" and .62<t<.72:return "gap"
        if bone=="r biceps" and .42<t<.58:return "gap"
        if bone in("r pad","l pad"):
            C=j[bone[0]+" shoulder"]
            if -.10<dot(sub(p,C),up)<.04:return "gap"
        if bone=="plate" and abs(p[1])<.05:return "gap"
        if bone=="pack" and dot(n,out)<-.55:
            if .34<t<.62 and abs(p[1])<.40:return "light" if p[1]<-.02 else "gap"
            if .74<t<.84:return "gap"
        if bone=="coat" and .50<t<.56 and dot(n,out)<.4:return "gap"
        if bone=="l fore" and .1<t<.2:return "gap"
        if bone=="skirt" and tag=="coat" and n[0]<-.5 and abs(p[1])<.05:return "gap"
    #What's worn under it: dark trousers with steel at the knee, which the coat mostly hides.
    s.slabs([(add(L["hips"],mul(up,-.10)),b.hips+.28,.42),(add(L["hips"],mul(up,.3)),b.hips+.16,.40)],"dark","seat")
    for q in "rl":
        H,K,A=L[q+" hip"],L[q+" knee"],L[q+" ankle"];s.limb(H,K,.40,.33,"dark",q+" thigh")
        s.limb(mix(H,K,.45),mix(H,K,.56),.42,.41,"gun",q+" strap");s.ball(add(K,mul(sub(K,mix(H,A,.5)),.12)),.36,"steel",0,q+" knee")
    return s,marks

# The boots: a greave of three plates, and a steel toe.
def boots(b,L):
    s=Solid()
    for q in "rl":
        K,A,T,H=L[q+" knee"],L[q+" ankle"],L[q+" toe"],L[q+" heel"]
        s.limb(K,A,.31,.27,"dark",q+" shin");s.limb(mix(K,A,.24),A,.38,.34,"gun",q+" boot")
        f=sub(T,A);f=mul(f,1/size(f));along=sub(A,K);along=mul(along,1/size(along));f=sub(f,mul(along,dot(f,along)));f=mul(f,1/max(size(f),.01))
        s.limb(add(mix(K,A,.22),mul(f,.12)),add(mix(K,A,.92),mul(f,.12)),.34,.29,"steel",q+" greave")
        s.limb(H,T,.31,.29,"gun",q+" foot");s.ball(T,.31,"steel",0,q+" toe")
    def marks(tag,bone,t,n,p):
        if bone.endswith("greave") and (.32<t<.44 or .70<t<.80):return "gap"
        if bone.endswith("boot") and .40<t<.52 and n[1]*(1 if bone[0]=="r" else -1)>.35:return "light"
        if bone.endswith("foot") and n[2]<-.35:return "gap"
    return s,marks

def person(lk,lf,ak,af,back,b=poses.MAN,only=None,outline=True):
    L=poses.legs(b,lk,lf);A=poses.arms(b,ak,af,L["lean"],L["hips"]);flow={"walking":.18,"running":.42,"dawdling":.08}.get(lk,0.)
    ps=[];s,m=boots(b,L);ps.append(("boots",draw(s,back,marks=m)))
    s,m=coat(b,A,L,flow);ps.append(("body",draw(s,back,marks=m)))
    s,m=head(b.head)
    if lk=="lying":
        import wardrobe as W;s=W.laid(s);m=W.stood(m)
    ps.append(("head",draw(s,back,A["head"],m)))
    out={}
    for name,px in ps:
        if only and name!=only:continue
        for q,v in px.items():
            if q not in out or v[2]>out[q][2]:out[q]=v
    return shade(out,outline)
import people as PP
ARM={a[0]:(a[1],a[2]) for a in PP.ARM_FRAMES}
def pose(name,f=0):
    n,l,a=[q for q in PP.POSES if q[0]==name][0];k,g={"Swinging":("swinging",f),"Pumping":("pumping",f)}.get(a) or ARM[a];return (l,f,k,g)
def one(a):return person(*a[0],**a[1])
