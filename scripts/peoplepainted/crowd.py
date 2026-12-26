# Everyone else: the game's own heads, tops, middles, legs and packs, in metal and dark cloth with one accent each, and worn 1970s electronics.
import math,sys
from cyber import RAMP,HEAVY,LIGHT,OUT,F,PP,pose
from sheet import *
import poses,wardrobe as W
from figure import Solid,add,sub,mul,mix,dot,size,seen,SCALE,VIEW

def ramp(c):
    """Five shades of a colour: colder where it's dark."""
    o=[]
    for k,cold in((.26,.40),(.50,.25),(.78,.10),(1.05,0),(1.40,-.08)):
        l=(c[0]+c[1]+c[2])/3*k;o.append(tuple(max(3,min(250,int(v*k*(1-max(0,cold))+t*l*max(0,cold)))) for v,t in zip(c,(.70,1.0,1.35))))
    return o
ACCENT={"cyan":[(0,204,226)]*2+[(34,232,246)]*2+[(150,250,255)],"amber":[(232,140,20)]*2+[(255,176,40)]*2+[(255,232,150)],"red":[(214,24,44)]*2+[(246,48,60)]*2+[(255,140,130)],
 "pink":[(220,30,140)]*2+[(250,70,170)]*2+[(255,170,220)],"green":[(60,200,70)]*2+[(110,236,96)]*2+[(200,255,170)],"orange":[(232,84,16)]*2+[(255,118,30)]*2+[(255,200,130)]}
HAIR={"black":(40,38,54),"brown":(78,52,42),"red":(134,48,40),"white":(170,176,184),"pink":(206,84,150),"blond":(150,112,60),"blue":(44,74,128)}
SKIN={"pale":(226,170,140),"tan":(196,130,92),"brown":(140,88,64),"dark":(100,64,50)}
M,Fm,K=poses.MAN,poses.WOMAN,poses.CHILD

#name: (build, head, top, middle, legs, pack, top's colour, middle's, head's, pack's, hair, skin, accent, worn)
PEOPLE={
 "worker":(M,"lamp helmet","boiler suit","boiler suit","heavy boots","radio pack",(150,72,34),0,(176,120,30),0,"brown","pale","amber",("pads","belt","greaves","wrist")),
 "drifter":(Fm,"bob","cropped jacket","slim trousers","strapped boots",None,(168,112,34),(40,42,52),0,0,"black","pale","cyan",("back box","belt","wrist","knees")),
 "executive":(M,"short hair","suit jacket","suit trousers","shoes",None,(44,54,72),(34,42,56),0,0,"black","tan","amber",("collar","wrist","seams","chest set")),
 "singer":(Fm,"long hair","dress","dress","shoes",None,(98,34,66),0,0,0,"white","brown","pink",("collar","wrist","belt","seams")),
 "punk":(M,"mohawk","vest","cargo trousers","strapped boots",None,(52,54,64),(58,60,48),0,0,"red","pale","green",("pads","harness","wrist","knees","back box")),
 "courier":(M,"hood","hooded top","work trousers","trainers","courier's box",(56,72,62),(44,50,62),(56,72,62),(120,52,34),"black","tan","orange",("chest set","wrist","belt")),
 "operator":(Fm,"headset","blouse","skirt","shoes",None,(74,92,108),(42,42,60),0,0,"red","pale","cyan",("collar","chest set","wrist","belt")),
 "scavenger":(M,"gas mask","padded jacket","cargo trousers","heavy boots","rucksack",(84,38,62),(46,48,54),0,(70,78,66),"brown","pale","orange",("pads","belt","greaves","hose")),
 "mechanic":(M,"cap","work shirt","work trousers","heavy boots",None,(104,84,52),(48,58,74),(96,44,36),(84,62,44),"brown","brown","amber",("harness","wrist","belt","knees")),
 "seer":(Fm,"wrap","robe","robe","strapped boots",None,(108,76,52),0,(124,70,40),0,"black","dark","cyan",("collar","belt","back box","wrist")),
 "bruiser":(M,"shaved","t-shirt","shorts","heavy boots",None,(82,86,84),(64,58,48),0,0,"black","brown","red",("harness","one pad","wrist","knees","belt","bag")),
 "guard":(M,"helmet","armour","armour","armour",None,(58,72,104),0,(58,72,104),0,"black","tan","red",("belt","back box","chest set")),
 "runner":(Fm,"visor","vest","cargo trousers","heavy boots",None,(76,80,52),(48,54,48),0,0,"blue","tan","pink",("harness","wrist","belt","one pad","back box")),
 "grandmother":(Fm,"tied hair","cardigan","skirt","shoes",None,(104,60,50),(48,54,66),0,0,"white","pale","amber",("chest set","collar","belt","bag")),
 "student":(M,"beanie","school blazer","suit trousers","trainers",None,(38,50,84),(56,58,66),(96,52,44),0,"blond","pale","green",("wrist","back box","collar")),
 "teenager":(Fm,"school cap","school blazer","skirt","strapped boots","rucksack",(38,50,84),(56,58,66),(38,50,84),(84,46,42),"brown","brown","pink",("wrist","belt")),
 "pilot":(M,"goggles","hooded top","cargo trousers","strapped boots",None,(70,62,48),(44,50,56),0,0,"brown","tan","orange",("harness","belt","pads")),
 "loader":(Fm,"hood","padded jacket","slim trousers","heavy boots",None,(44,80,90),(46,42,54),(44,80,90),0,"black","brown","amber",("back box","belt","greaves","wrist")),
 "docker":(M,"cap","t-shirt","work trousers","strapped boots",None,(102,48,36),(56,62,58),(48,60,80),(58,64,62),"black","dark","cyan",("harness","wrist","knees","bag")),
 "child":(K,"beanie","padded jacket","cargo trousers","heavy boots",None,(134,74,30),(48,54,62),(56,84,90),0,"brown","tan","green",("chest set","belt","back box")),
 "schoolchild":(K,"school cap","school blazer","shorts","trainers","rucksack",(38,50,84),(62,62,70),(38,50,84),(104,50,40),"black","pale","amber",("belt",)),
}

#Women who wear what the others didn't, each with the head of somebody that's been painted.
HEADOF={"homewoman":"drifter","homewoman2":"singer","officewoman":"operator","workwoman":"seer","boilerwoman":"drifter","guardwoman":"runner","medicwoman":"grandmother"}
def _dressed(n,top,mid,leg,pack,ct,cm,cp,accent,worn):
    d=PEOPLE[HEADOF[n]];PEOPLE[n]=(Fm,d[1],top,mid,leg,pack,ct,cm,d[8] or d[6],cp,d[10],d[11],accent,worn)
_dressed("homewoman","t-shirt","slim trousers","bare",None,(84,98,104),(44,48,60),0,"cyan",("wrist",))
_dressed("homewoman2","t-shirt","shorts","sandals",None,(134,46,42),(60,64,56),0,"pink",())
_dressed("officewoman","suit jacket","suit trousers","shoes",None,(62,72,92),(42,48,62),0,"cyan",("collar","wrist","seams"))
_dressed("workwoman","work shirt","work trousers","heavy boots","tool roll",(74,90,76),(50,54,66),(100,70,42),"amber",("harness","wrist","belt","knees"))
_dressed("boilerwoman","boiler suit","boiler suit","heavy boots",None,(46,80,88),0,0,"orange",("chest set","belt","greaves","wrist"))
_dressed("guardwoman","armour","armour","armour",None,(58,72,104),0,0,"red",("belt","back box","chest set"))
_dressed("medicwoman","coat","coat","heavy boots",None,(146,154,160),0,0,"green",("chest set","wrist","belt"))
#Everyone who's in clothes for home, the wards or play.  Their heads are somebody else's painted ones: HEADOF.
PEOPLE.update({
 "homeman":(M,"mohawk","t-shirt","slim trousers","bare",None,(88,94,98),(50,56,72),0,0,"red","pale","cyan",()),
 "robeman":(M,"shaved","house robe","house robe","sandals",None,(58,72,96),0,0,0,"black","brown","amber",()),
 "robewoman":(Fm,"bob","house robe","house robe","sandals",None,(108,56,66),0,0,0,"black","pale","pink",()),
 "medicman":(M,"short hair","coat","coat","shoes",None,(150,160,166),0,0,0,"black","tan","cyan",("chest set","wrist","collar")),
 "medicoveralls":(M,"goggles","boiler suit","boiler suit","heavy boots",None,(140,152,150),0,0,0,"brown","tan","red",("chest set","wrist","belt")),
 "hoodchild":(K,"beanie","hooded top","slim trousers","trainers",None,(92,62,104),(50,56,66),(56,84,90),0,"brown","tan","cyan",("chest set",)),
 "dresschild":(K,"school cap","child dress","child dress","shoes",None,(134,62,46),0,(38,50,84),0,"black","pale","amber",("belt",)),
 "homechild":(K,"beanie","t-shirt","long shorts","bare",None,(70,104,96),(62,60,84),(56,84,90),0,"brown","tan","green",()),
})
HEADOF.update({"homeman":"punk","robeman":"bruiser","robewoman":"drifter","medicman":"executive","medicoveralls":"pilot","hoodchild":"child","dresschild":"schoolchild","homechild":"child"})
#Those of them whose head was put on their own standing picture before that was painted, and whose built poses are in the colours of what was painted.
MATCHED=("homeman","robeman","robewoman","medicman","medicoveralls","hoodchild","dresschild","homechild","coatman","coatwoman","suitwoman","suitman","suitwoman2","meshwoman","meshman","meshwoman2","gangwoman","gangman","gangwoman2","gangman2","towelwoman","towelman","barewoman","bareman")
#The long coats of the street, with their edges lit, and a gauntlet over the right sleeve.
PEOPLE["coatman"]=(M,"visor","lit coat","lit coat","heavy boots",None,(26,72,78),0,0,0,"black","pale","cyan",("pads","sleeve","greaves","back box"))
PEOPLE["coatwoman"]=(Fm,"hood","lit coat","lit coat","strapped boots",None,(58,60,80),0,(44,80,90),0,"black","brown","amber",("one pad","sleeve","knees","belt"))
HEADOF["coatwoman"]="loader"
#Skin-tight suits, and mesh worn over something solid: grown people only.
PEOPLE.update({
 "suitwoman":(Fm,"visor","tight suit","tight legs","strapped boots",None,(44,50,74),(44,50,74),0,0,"black","tan","cyan",("collar","wrist","knees","belt")),
 "suitman":(M,"shaved","tight suit","tight legs","heavy boots",None,(60,62,66),(60,62,66),0,0,"black","brown","orange",("harness","one pad","greaves","back box")),
 "suitwoman2":(Fm,"long hair","tight suit","tight legs","strapped boots",None,(84,48,92),(84,48,92),0,0,"black","pale","pink",("wrist","belt")),
 "meshwoman":(Fm,"bob","mesh top","tight legs","strapped boots",None,(116,38,62),(40,42,54),0,0,"blond","brown","amber",("belt","wrist","knees")),
 "meshman":(M,"mohawk","mesh top","cargo trousers","heavy boots",None,(38,72,76),(52,54,60),0,0,"red","pale","green",("harness","wrist","belt","greaves")),
 "meshwoman2":(Fm,"tied hair","cropped jacket","mesh legs","strapped boots",None,(58,66,78),(70,40,50),0,0,"white","pale","red",("one pad","belt","back box")),
})
HEADOF.update({"suitwoman":"runner","suitman":"bruiser","meshwoman":"singer","meshman":"punk","meshwoman2":"grandmother"})
#Gangs, each in its own colour: leather, studs and straps.  Grown people only.
PEOPLE.update({
 "gangwoman":(Fm,"dreads","gang jacket","strapped trousers","strapped boots",None,(44,44,54),(36,38,48),0,0,"brown","pale","pink",("spikes","thigh straps","gang belt","scarf")),
 "gangman":(M,"mohawk","gang jacket","strapped trousers","heavy boots",None,(44,44,54),(40,40,48),0,0,"pink","tan","pink",("spikes","thigh straps","gang belt","scarf","knees")),
 "gangwoman2":(Fm,"dreads","gang jacket","strapped trousers","heavy boots",None,(52,46,42),(38,42,44),0,0,"blue","brown","green",("thigh straps","gang belt","one pad","knees")),
 "gangman2":(M,"shaved","gang jacket","strapped trousers","strapped boots",None,(52,46,42),(38,42,44),0,0,"black","dark","green",("spikes","thigh straps","gang belt","scarf","wrist")),
})
#Grown people at the baths, in a towel and out of it: a natural body, with no more detail than its shape.
def _bather(n,h,mid,top="bare"):
    d=PEOPLE[h];PEOPLE[n]=(d[0],d[1],top,mid,"bare",None,(70,96,108),(70,96,108),d[8] or d[6],0,d[10],d[11],d[12],());HEADOF[n]=h
_bather("towelwoman","singer","towel","wrapped towel")
_bather("towelman","punk","towel")
_bather("barewoman","drifter","bare")
_bather("bareman","bruiser","bare")
BATHERS=("towelwoman","towelman","barewoman","bareman")
GANGS=("gangwoman","gangman","gangwoman2","gangman2")
#Middles that are a top as well, all in one piece.
ONEPIECE=("dress","robe","coat","lit coat","house robe","child dress")
_middle,_top=W.middle_maker,W.top_maker
def middle_maker(name):
    if name=="house robe":
        def make(b,L):
            s=Solid();W.seat(s,b,L,"cloth",.03,.02);W.skirt(s,b,L,.45,1.80,flare=.05,waist=.05)
            def marks(tag,bone,t,n,p):
                if bone=="skirt" and n[0]>.3 and abs(p[1])<.05:return "dark"
                if bone=="skirt" and t>.95:return "trim"
            return s,marks,None
        make.shin="cloth";return make
    if name=="child dress":
        def make(b,L):
            s=Solid();W.thighs(s,L,.26,.25,"dark");W.skirt(s,b,L,.44,1.0,flare=.30)
            #A skirt all round, over both thighs however far apart they are.
            for i in range(15):
                t=i/14
                for k in range(11):
                    u=k/10;s.ball(add(mix(mix(L["l hip"],L["l knee"],t),mix(L["r hip"],L["r knee"],t),u),(0,(u-.5)*.30*t,0)),.38+.09*t,"cloth",t,"skirt")
            #And standing out all round at the hem, unless they're sitting on it.
            c=lambda t:mix(mix(L["l hip"],L["l knee"],t),mix(L["r hip"],L["r knee"],t),.5);dz=c(0)[2]-c(1)[2]
            if dz>.65*size(sub(c(0),c(1))) and dz>.5:
                for i in range(13):
                    t=.15+.85*i/12
                    for k in range(18):
                        g=k*math.pi/9;s.ball(add(c(t),(math.cos(g)*.52*t,math.sin(g)*.52*t,0)),.36,"cloth",t,"skirt")
            marks=None
            return s,marks,None
        make.shin="dark";return make
    if name=="lit coat":
        def make(b,L):
            s,m,k=_middle("coat")(b,L)
            def marks(tag,bone,t,n,p):
                if bone=="skirt" and t>.97 and n[2]<-.45:return "light"
                if bone in("skirt","seat") and tag=="cloth" and n[0]>.1 and abs(p[1])<.38:return "light" if abs(p[1])>.26 else "dark"
            return s,marks,k
        make.shin="dark";return make
    if name=="tight legs":
        def make(b,L):
            s=Solid();W.seat(s,b,L,"cloth",-.02,-.02);W.thighs(s,L,.35,.29)
            def marks(tag,bone,t,n,p):
                if tag=="cloth" and abs(n[1])>.86 and "thigh" in bone:return "light"
                if bone=="seat" and n[2]>.6:return "dark"
            return s,marks,None
        make.shin="cloth";return make
    if name=="strapped trousers":
        def make(b,L):
            s=Solid();W.seat(s,b,L,"cloth",0,0);W.thighs(s,L,.38,.32)
            for q in "rl":
                H,N=L[q+" hip"],L[q+" knee"]
                for t in(.40,.62,.84):s.limb(mix(H,N,t),mix(H,N,t+.07),.43,.42,"steel",q+" strap")
            #Leather, with studs.
            def marks(tag,bone,t,n,p):
                if bone.endswith("strap"):return "gun" if int((math.atan2(n[1],n[0])+4)*3.2)%2 else "steel"
            return s,marks,None
        make.shin="cloth";return make
    if name=="mesh legs":
        def make(b,L):
            #Padded shorts, and mesh from there to the boots.
            s=Solid();W.seat(s,b,L,"cloth",.05,.04);W.thighs(s,L,.40,.38,to=.42,bare="mesh");return s,None,None
        make.shin="mesh";return make
    if name=="long shorts":
        def make(b,L):
            s=Solid();W.seat(s,b,L,"cloth",.05,.03);W.thighs(s,L,.42,.40,to=.98);return s,None,None
        make.shin="skin";return make
    return _middle(name)
W.middle_maker=middle_maker
def top_maker(name):
    if name=="lit coat":
        def make(b,j):
            s,m,k=_top("coat")(b,j);T=j["trunk"]
            def marks(tag,bone,t,n,p):
                if bone=="trunk" and n[0]>.2 and abs(p[1])<.38:return "light" if abs(p[1])>.26 else "dark"
                if bone=="collar" and t>.8:return "light"
            return s,marks,k
        return make
    if name=="wrapped towel":
        def make(b,j):
            #Up to under the arms.
            s,m,k=_top("bare")(b,j);W.body(s,b,j,.05,.05,1.08,low=-.10,high=.74);return s,None,k
        return make
    if name=="tight suit":
        def make(b,j):
            s=Solid();W.body(s,b,j,-.03,-.03,.86 if b.woman else .94,collar=.12);W.sleeves(s,b,j,.31,.28,.23,hand="dark")
            def marks(tag,bone,t,n,p):
                if bone=="trunk" and n[0]>.5 and .20<abs(p[1])<.30:return "light"
                if bone=="trunk" and abs(n[1])>.78:return "dark"
                if bone=="collar" and t>.7:return "light"
            return s,marks,None
        return make
    if name=="gang jacket":
        def make(b,j):
            #Open over something dark, with a high collar, and the gang's sign on the back.
            s=Solid();T=j["trunk"];W.body(s,b,j,0,0,.98,tag="dark");W.body(s,b,j,.11,.11,1.06,low=.10,collar=.24);W.sleeves(s,b,j,.41,.37,.31,to=.92,hand="skin")
            up=lambda p:(p[2]-T(0)[2])/max(.2,T(1)[2]-T(0)[2]) if abs(T(1)[2]-T(0)[2])>.5 else .5
            def marks(tag,bone,t,n,p):
                if bone=="trunk" and tag=="cloth" and n[0]>.2 and abs(p[1])<.40:return "metal" if abs(p[1])>.33 else "dark"
                if bone=="trunk" and tag=="cloth" and n[0]<-.5 and .42<up(p)<.78 and abs(p[1])<.42:return "light" if .06<((p[1]*2.1+up(p)*2)%.5) <.30 else "dark"
                if bone.endswith("upper") and .40<t<.58 and tag=="cloth":return "light"
                if bone=="collar" and t>.9:return "metal"
                if bone.endswith("fore") and t>.86 and tag=="cloth":return "metal"
            return s,marks,None
        return make
    if name=="mesh top":
        def make(b,j):
            #A sleeveless body of something solid, and mesh to the wrists over the arms.
            s=Solid();W.body(s,b,j,0,0,.98,high=.92);W.sleeves(s,b,j,.29,.26,.21,"mesh")
            def marks(tag,bone,t,n,p):
                if bone=="trunk" and n[0]>.3 and abs(p[1])<.05:return "metal"
                if bone=="trunk" and t<.05:return "dark"
            return s,marks,None
        return make
    return _top({"house robe":"robe","child dress":"dress"}.get(name,name))
W.top_maker=top_maker
_head=W.head_maker
def head_maker(name):
    if name!="dreads":return _head(name)
    def make(r):
        #Shaved on the right, and hanging in ropes on the left and behind.
        s,m,k=_head("tied hair")(r);s.balls=[q for q in s.balls if q[4]!="knot"]
        for i in range(11):
            g=math.radians(80+i*17);y=-math.sin(g+.5)*r*1.02;x=math.cos(g)*r*.92
            if y>.42*r:continue
            s.limb((x,y,r*.62),(x*1.14-.05,y*1.22-.03,-1.28+.05*(i%3)),.15,.10,"hair","rope %d"%i)
        for i in range(6):s.ball((.42*r-.22*i*r,-.16*r,r*(.98-.02*i)),.21,"hair",i/6,"crest")
        def marks(tag,bone,t,n,p):
            if bone=="hair" and p[1]>.30*r:return "under"
            return m(tag,bone,t,n,p)
        return s,marks,k
    return make
W.head_maker=head_maker

def worn(s,names,b,j,L):
    """Boxes, plates and lamps, over what's on the trunk, the arms and the legs."""
    T=j["trunk"];a=math.radians(L["lean"]);up=(math.sin(a),0,math.cos(a));out=(math.cos(a),0,-math.sin(a));w=b.shoulders;h=b.hips+.2;k=1. if b.hip>3 else .72
    at=lambda t,f,y:add(T(t,f*k),(0,y*k,0))
    def box(t0,t1,f,y0,y1,r,tag,bone):
        n=max(2,int(abs(t1-t0)*b.trunk/.12)+1);m=max(2,int(abs(y1-y0)*k/.12)+1)
        for i in range(n):
            for q in range(m):s.ball(at(t0+(t1-t0)*i/(n-1),f,y0+(y1-y0)*q/(m-1)),r*k,tag,i/(n-1),bone)
    if "pads" in names or "one pad" in names:
        for q,y in(("r",1),("l",-1)):
            if "one pad" in names and q=="l":continue
            C=j[q+" shoulder"];s.ball(add(C,add((0,y*.08,0),mul(up,.10))),.48*k,"steel",0,"x pad");s.ball(add(C,add((0,y*.18,0),mul(up,-.16))),.45*k,"gun",0,"x pad 2")
    if "spikes" in names:
        for q,y in(("r",1),("l",-1)):
            C=j[q+" shoulder"]
            for i in range(4):
                g=math.radians(-50+i*34);o=add((0,y*(.18+.12*i%.3),0),add(mul(out,math.sin(g)*.42),mul(up,.42)));s.limb(add(C,o),add(C,add(o,add(mul(up,.26),(0,y*.10,0)))),.12*k,.05*k,"steel","x spike")
    if "scarf" in names:
        for i in range(24):
            g=i*math.pi/12
            for z,r in((1.02,.50),(1.12,.46)):s.ball(add(T(z),add(mul(out,math.cos(g)*r*k),(0,math.sin(g)*(r+.04)*k,0))),.17*k,"gun",0,"x scarf")
    if "gang belt" in names:
        for i in range(30):
            g=i*math.pi/15;s.ball(add(T(.03),add(mul(out,math.cos(g)*.56*k),(0,math.sin(g)*(h+.14*k),0))),.14*k,"steel" if i%3==0 else "dark",0,"x belt")
        s.ball(at(.03,.66,0),.20*k,"steel",0,"x buckle")
        #A chain at the hip.
        for i in range(9):s.ball(at(-.04-.10*math.sin(i*math.pi/8),.52-.07*i,h+.16),.07*k,"steel",0,"x chain")
    if "sleeve" in names:
        #Steel over the coat's right sleeve, from the elbow down, and a steel glove.
        S,E,H=j["r shoulder"],j["r elbow"],j["r hand"]
        s.limb(mix(E,H,.18),mix(E,H,.86),.45*k,.38*k,"steel","x gauntlet");s.limb(mix(E,H,.44),mix(E,H,.45),.43*k,.43*k,"light","x band");s.ball(add(H,mul(sub(H,E),.10)),.29*k,"steel",0,"x glove")
    if "wrist" in names:
        #A terminal on the left forearm, as big as a brick, with a lit screen.
        E,H=j["l elbow"],j["l hand"];o=add((0,-.10,0),mul(out,.10))
        s.limb(add(mix(E,H,.34),o),add(mix(E,H,.84),o),.34*k,.33*k,"steel","x wrist");c=add(mix(E,H,.58),add(mul(o,2.4),mul(up,.10)));s.ball(c,.20*k,"light",0,"x screen")
    if "belt" in names:
        for i in range(26):
            g=i*math.pi/13;s.ball(add(T(.05),add(mul(out,math.cos(g)*.56*k),(0,math.sin(g)*(h+.12*k),0))),.12*k,"gun",0,"x belt")
        for y in(-1,1):box(-.01,.12,.30,y*(h+.10),y*(h+.18),.19,"steel","x battery")
        s.ball(at(.05,.62,0),.15*k,"steel",0,"x buckle")
    if "chest set" in names:
        box(.52,.70,.56,-.34,.16,.15,"gun","x set");s.ball(at(.66,.72,-.26),.12*k,"light",0,"x lamp");s.ball(at(.57,.72,.02),.11*k,"steel",0,"x dial")
        s.limb(at(.70,.50,.20),at(1.0,.30,.52),.05*k,.05*k,"dark","x lead")
    if "harness" in names:
        for y in(-1,1):
            s.limb(at(.92,.36,y*.56),at(.50,.60,0),.11*k,.11*k,"gun","x strap");s.limb(at(.50,.60,0),at(.12,.50,-y*.50),.11*k,.11*k,"gun","x strap")
            s.limb(at(.92,-.36,y*.56),at(.50,-.56,0),.11*k,.11*k,"gun","x strap");s.limb(at(.50,-.56,0),at(.12,-.46,-y*.50),.11*k,.11*k,"gun","x strap")
        s.ball(at(.50,.68,0),.20*k,"steel",0,"x ring");s.ball(at(.50,.84,0),.10*k,"light",0,"x lamp");s.ball(at(.50,-.66,0),.20*k,"steel",0,"x ring")
    if "collar" in names:
        for i in range(24):
            g=i*math.pi/12;c=add(T(1.03),add(mul(out,math.cos(g)*.46*k),(0,math.sin(g)*.52*k,0)));s.ball(c,.15*k,"steel",0,"x collar")
        s.ball(at(1.02,.62,-.18),.10*k,"light",0,"x lamp");s.ball(at(1.02,-.62,.0),.10*k,"light",0,"x lamp")
    if "back box" in names:
        box(.46,.86,-.66,-.36,.36,.17,"gun","x box side");box(.48,.84,-.82,-.36,.36,.14,"steel","x box");s.ball(at(.70,-.98,-.12),.14*k,"light",0,"x lamp")
        for t in(.54,.59):s.limb(at(t,-.97,.02),at(t,-.97,.34),.04*k,.04*k,"gap","x vent")
        for y in(-1,1):s.limb(at(.84,-.72,y*.30),at(1.0,-.10,y*.62),.08*k,.08*k,"dark","x hose")
    if "bag" in names:
        box(.36,.74,-.66,-.34,.34,.18,"bag","x bag");box(.36,.50,-.82,-.24,.24,.13,"bag","x pocket")
    if "hose" in names:
        for y in(-1,1):s.limb(add(j["head"],(.55,y*.22,-.42)),at(.62,.60,y*.42),.10*k,.10*k,"gun","x hose")
        s.ball(at(.60,.62,.42),.17*k,"steel",0,"x valve");s.ball(at(.60,.62,-.42),.17*k,"steel",0,"x valve")
    if "seams" in names:
        for q,y in(("r",1),("l",-1)):
            S,E,H=j[q+" shoulder"],j[q+" elbow"],j[q+" hand"];o=(0,y*.36*k,0);s.limb(add(S,o),add(E,o),.055,.055,"light","x seam")
        s.limb(at(.10,.52,-.30),at(.86,.52,-.42),.055,.055,"light","x seam")

def low(s,names,b,L):
    k=1. if b.hip>3 else .72
    for q in "rl":
        H,N,A,T=L[q+" hip"],L[q+" knee"],L[q+" ankle"],L[q+" toe"]
        f=sub(N,mix(H,A,.5));n=size(f);f=mul(f,1/n) if n>.05 else (1,0,0)
        if "knees" in names:s.ball(add(N,mul(f,.10)),.40*k,"steel",0,"x knee");s.limb(mix(H,N,.40),mix(H,N,.52),.47*k,.46*k,"gun","x strap")
        if "greaves" in names:
            g=sub(T,A);al=mul(sub(A,N),1/size(sub(A,N)));g=sub(g,mul(al,dot(g,al)));g=mul(g,1/max(size(g),.01))
            s.limb(add(mix(N,A,.24),mul(g,.14)),add(mix(N,A,.86),mul(g,.14)),.34*k,.29*k,"steel","x greave")
        if "knees" in names or "greaves" in names:s.ball(T,.30*k,"steel",0,"x toe")

def draw(s,back,at=(0,0,0),marks=None,keep=None,wide=80,high=80,feet=(32,57)):
    near={};Wd,H=wide*F,high*F;k=-1 if back else 1
    for spot,r,tag,t,bone in s.balls:
        sx,sy,sn=seen(add(spot,at),back);cx,cy,rr=(sx+feet[0])*F,(sy+feet[1])*F,r*SCALE*F
        for py in range(max(0,int(cy-rr)),min(H,int(cy+rr)+2)):
            dy=(py+.5-cy)/rr
            if dy*dy>=1:continue
            reach=math.sqrt(1-dy*dy)*rr
            for px in range(max(0,int(cx-reach+.5)),min(Wd,int(cx+reach+.5))):
                dx=(px+.5-cx)/rr;d=1-dx*dx-dy*dy
                if d<=0:continue
                dz=math.sqrt(d);n=sn+dz*r;i=py*Wd+px;o=near.get(i)
                if o is None or n>o[0]:
                    m=(k*(dx*.7071+dy*.3536+dz*VIEW[0]),k*(-dx*.7071+dy*.3536+dz*VIEW[1]),-dy*.866+dz*VIEW[2]);p=(spot[0]+m[0]*r,spot[1]+m[1]*r,spot[2]+m[2]*r)
                    if keep is None or bone[:2]=="x " or keep(bone,p):near[i]=(n,tag,t,bone,m,p)
    out={}
    for y in range(high):
        for x in range(wide):
            got={};lit={};far=0.;c=0;bones={}
            for jj in range(F):
                for i in range(F):
                    o=near.get((y*F+jj)*Wd+x*F+i)
                    if o is None:continue
                    n,tag,t,bone,m,p=o
                    if marks and bone[:2]!="x ":tag=marks(tag,bone,t,m,p) or tag
                    b=max(0.,k*m[0]*LIGHT[0]+k*m[1]*LIGHT[1]+m[2]*LIGHT[2])
                    if tag in("steel","gun","metal"):b=b*.74+.40*b**9+(.10 if -.15<m[2]<.05 else 0)
                    got[tag]=got.get(tag,0)+HEAVY.get(tag,1);lit.setdefault(tag,[]).append(b);far+=n;c+=1;bones[bone]=bones.get(bone,0)+1
            if c*2>F*F:
                tag=max(got,key=got.get);l=lit[tag]
                #Mesh: every other pixel is what's under it.
                if tag=="mesh":tag="skin" if (x+y)%2 else "net"
                out[x,y]=(tag,sum(l)/len(l),far/c,max(bones,key=bones.get))
    return out

def parts(name,lk,lf,ak,af,back):
    """[(slot, pixels)]"""
    b,head,top,mid,leg,pack,_,_,_,_,_,_,_,names=PEOPLE[name];L=poses.legs(b,lk,lf);A=poses.arms(b,ak,af,L["lean"],L["hips"]);o=[]
    s,m,k=W.legs_maker(leg)(b,L);o.append(("legs",draw(s,back,marks=m,keep=k)))
    s,m,k=W.middle_maker(mid)(b,L)
    if not (mid in("dress","robe","coat","skirt") and False):low(s,names,b,L)
    o.append(("middle",draw(s,back,marks=m,keep=k)))
    s,m,k=W.top_maker(top)(b,A);worn(s,names,b,A,L);o.append(("top",draw(s,back,marks=m,keep=k)))
    if pack:s,m,k=W.pack_maker(pack)(b,A);o.append(("pack",draw(s,back,marks=m,keep=k)))
    s,m,k=W.head_maker(head)(b.head)
    if lk=="lying":s,m,k=W.laid(s),W.stood(m),W.stood(k)
    o.append(("head",draw(s,back,A["head"],m,k)));return o

def colours(name,slot,tag):
    b,head,top,mid,leg,pack,ct,cm,ch,cp,hair,skin,accent,_=PEOPLE[name]
    if tag=="shin":tag,slot=W.middle_maker(mid).shin,"middle"
    if tag=="cloth" and slot=="legs" and leg!="armour":slot="middle"
    if tag=="skin":return [tuple(int(v*k) for v in SKIN[skin]) for k in(.42,.62,.82,.98,1.08)]
    if tag=="hair":return ramp(HAIR[hair])
    if tag=="light":return ACCENT[PEOPLE[HEADOF[name]][12] if slot=="head" and name in HEADOF else accent]
    if tag=="cloth":return ramp({"top":ct,"middle":cm or ct,"head":ch or ct,"pack":cp or ct,"legs":ct}[slot])
    if tag=="metal":return RAMP["steel"]
    if tag=="net":return ramp((40,42,54))
    if tag=="mesh":return ramp((40,42,54))
    if tag=="trim":return RAMP["gun"]
    if tag=="bag":return ramp((82,84,64))
    if tag=="under":return ramp((66,68,78))
    return RAMP[tag]

def person(name,lk,lf,ak,af,back,only=None,who=False):
    out={}
    for slot,px in parts(name,lk,lf,ak,af,back):
        if only and slot!=only:continue
        for q,v in px.items():
            if q not in out or v[2]>out[q][2]:out[q]=v+(slot,)
    o={};lit=("light",)
    for (x,y),(tag,b,n,bone,slot) in out.items():
        i=max(0,min(4,int(b*5.0+.1)));ns=[out.get(q) for q in((x-1,y),(x+1,y),(x,y+1),(x,y-1))]
        if tag not in lit:
            if any(q and q[2]>n+.34 and q[3]!=bone for q in ns):i=0
            elif ns[1] is None or ns[2] is None:i=max(0,i-1)
        o[x,y]=colours(name,slot,tag)[i]
    for x,y in list(out):
        for q in((x-1,y),(x+1,y),(x,y+1),(x,y-1)):
            if q not in out:o[q]=OUT
    return (o,{q:v[4] for q,v in out.items()}) if who else o
def one(a):return person(a[0],*pose(a[1],a[2]),a[3])
if __name__=="__main__":
    from multiprocessing import Pool
    J=[(n,"Standing",0,b) for n in PEOPLE for b in(False,True)]
    with Pool(12) as p:r=p.map(one,J)
    sheet([r[i:i+14] for i in range(0,len(r),14)],"crowd.png",4,34,58,15,4)
