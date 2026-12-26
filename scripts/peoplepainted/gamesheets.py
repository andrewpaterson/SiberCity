# gamesheets.py: game.pickle as the game's own files: Pictures/People/Painted/<person>.png, and PaintingTables.h and .cpp.
import os
from gameparts import *
from people import LIB,PICTURES,cname,POSES
OUT=PICTURES+"Painted/"
#Left and up of the joint, width and height.
CELL={"legs":(28,33,52,46),"top":(28,30,52,59),"pack":(28,31,54,46),"head":(13,10,26,22)}
ROWS=("legs","top","pack","head")
HEADS=[("Standing",0),("Lying",0)]
#What's painted in its own way, and is one of the wardrobe's all the same.
WORN={"lit coat":"coat","house robe":"robe","child dress":"dress","long shorts":"shorts","tight legs":"tight trousers","mesh legs":"mesh leggings","dreads":"long hair","wrapped towel":"bare"}
def words(p,s):return [p+"_"+cname(WORN.get(x,x)) for x in s]
HAIRS=["short hair","long hair","bob","tied hair","shaved","mohawk"];GEAR=["visor","goggles","headset","gas mask"]
SHOD=["heavy boots","trainers","shoes","strapped boots"]
#What each painting can be worn as beside its own: heads, tops, middles.
AS={
 "worker":(["helmet"],[],[]),
 "drifter":(["short hair"],["hooded top"],[]),
 "executive":(["headset","tied hair"],[],[]),
 "punk":([],["cropped jacket","hooded top"],["skirt"]),
 "courier":([],[],["slim trousers"]),
 "mechanic":([],["vest","cardigan"],[]),
 "runner":(["goggles","gas mask","mohawk"],[],["shorts"]),
 "grandmother":(["short hair"],[],[]),
 "student":(["long hair","bob","wrap"],[],["slim trousers"]),
 "teenager":(["cap","beanie"],[],[]),
 "pilot":(["visor","headset"],["cropped jacket"],[]),
 "loader":([],["hooded top"],[]),
 "docker":(["school cap"],["work shirt"],[]),
 "child":(HAIRS+["cap","hood","wrap"]+GEAR,["cropped jacket"],["slim trousers","suit trousers","work trousers"]),
 "schoolchild":(["cap"],[],["skirt"]),
}
AS.update({"homeman":([],[],["shorts"]),"homechild":([],[],["slim trousers"])})
#Those whose head goes with nothing but their own top.
ALONE=("guard","guardwoman")
#Those whose head is somebody else's, and isn't wanted twice, and what it's worn as if it is.
HEADS_AS={n:[] for n in HEADOF};HEADS_AS["guardwoman"]=["visor","helmet"];HEADS_AS["boilerwoman"]=["lamp helmet","helmet"]
#Whose head goes on a sheet in place of its own.
HEAD_FROM={"boilerwoman":"worker"}
#What's only worn in one cloth, and by whoever has nothing on their feet or sandals.
MEDICAL=("medicwoman","medicman","medicoveralls")
AT_HOME=("homewoman","homewoman2","homeman","robeman","robewoman","homechild")+BATHERS
def bits(p,s):return " | ".join("PAINTING_BIT(%s)"%w for w in dict.fromkeys(words(p,s))) or "0"
def sheet_of(n,R,H=None):
    own=n;H=H or R
    w=max(CELL[t][2]*(len(FRAMES) if t!="head" else 2) for t in ROWS);h=sum(CELL[t][3] for t in ROWS)*2
    page=[[(0,0,0,0)]*(w*2) for _ in range(h)];top=0
    for t in ROWS:
        l,u,cw,ch=CELL[t]
        for b in(False,True):
            for i,f in enumerate(FRAMES if t!="head" else HEADS):
                n=HEAD_FROM.get(own,own) if t=="head" else own
                for (x,y),(c,g,v) in (H if t=="head" else R)[b][0].get((t,)+f,{}).items():
                    if not(0<=x+l<cw and 0<=y+u<ch):print(n,t,f,b,"goes past the edge",x,y);continue
                    page[top+y+u][i*cw+x+l]=tuple(c)+(255,)
                    page[top+y+u][w+i*cw+x+l]=(v,(0,128,255)[g],0 if g==OWN else percent(n,t,g,c),255)
            top+=ch
    writea(OUT+own+".png",page)
HEADER="""#ifndef __PAINTING_TABLES_H__
#define __PAINTING_TABLES_H__
#include "PeopleTables.h"


%s#define PERSON_PAINTINGS		%d
#define PAINTING_FRAMES			%d
#define PAINTING_HEAD_FRAMES	2		//Upright, and lying.
#define PAINTING_BIT(x)			((uint32)1 << (x))


//What's cut from a painting of someone.  The legs are what's on them and on the feet, and a dress or a robe is all top.
enum EPaintingPart
{
%s
	PP_Max,
};


//One of the people painted, and what each of their parts can be worn as, a bit for each style.
struct SPersonPainting
{
	const char*		szName;
	uint8			uiBuild;		//EPersonBuild.
	bool			bAlone;			//Whether the head goes with nothing but the same painting's top.
	uint8			uiCloth;		//The cloth the top and the legs are only worn in, or PERSON_CLOTHS for any.
	uint32			uiHeads;
	uint32			uiTops;
	uint32			uiMiddles;		//The legs are worn as both a middle
	uint32			uiLegs;			//and what's on the feet.
	uint32			uiPacks;
};


//Where the hips are from the feet in a frame, and the head from the hips.  They sway as they were painted to.
struct SPaintingJoints
{
	SPersonJoint	sHips;
	SPersonJoint	sHead;
};


//How a part's frames are laid out on a sheet.
struct SPaintingCell
{
	uint8			uiLeft;			//How far a picture goes from its joint.
	uint8			uiUp;
	uint8			uiWidth;
	uint8			uiHeight;
	uint8			uiFrames;
};


extern const SPersonPose		gasPaintingPoses[PO_Max];		//The legs' frames, and the top's.
extern const SPaintingCell		gasPaintingCells[PP_Max];
extern const SPersonPainting	gasPersonPaintings[PERSON_PAINTINGS];
extern const SPaintingJoints	gaaasPaintingJoints[PERSON_PAINTINGS][PERSON_FACES][PAINTING_FRAMES];


#endif // __PAINTING_TABLES_H__
"""
NOTE="//Written by scripts/peoplepainted/gamesheets.py, as the pictures in Pictures/People/Painted are.  Change them there.\n\n\n"
def tables(D):
    head=open(LIB+"PeopleTables.h",encoding="utf-8").read();head=head[:head.index("#ifndef")];N=[n for n in PEOPLE if n in D]+[n for n in D if n not in PEOPLE]
    h=head+HEADER%(NOTE,len(N),len(FRAMES),"".join("\tPP_%s,\n"%t.capitalize() for t in ROWS))
    first=lambda q:FRAMES.index((q,1 if q in("Walking","Running") else 0))
    c=head+"#include \"PaintingTables.h\"\n#include \"PersonWear.h\"\n\n\n"+NOTE+"const SPersonPose\tgasPaintingPoses[PO_Max] =\n{\n"
    for q,_,_ in POSES:
        #What's painted once has the legs of the walk or the run it's part of.
        l="Running" if q.startswith("Running") else "Walking" if q.startswith(("Walking","Dawdling")) else q
        c+="\t{%d, %d, %d, %d},\t//%s\n"%(first(l),8 if l in("Walking","Running") else 1,first(q),8 if q in("Walking","Running") else 1,q)
    c+="};\n\n\nconst SPaintingCell\tgasPaintingCells[PP_Max] =\n{\n"
    c+="".join("\t{%d, %d, %d, %d, %s},\n"%(CELL[t]+("PAINTING_HEAD_FRAMES" if t=="head" else "PAINTING_FRAMES",)) for t in ROWS)
    c+="};\n\n\nconst SPersonPainting\tgasPersonPaintings[PERSON_PAINTINGS] =\n{\n"
    for n in N:
        if n not in PEOPLE:
            #Nobody's but a pack.
            K,who=PACKS[n[5:]][:2];B=PEOPLE[who][0];c+='\t{\n\t\t"%s", %s, false, PERSON_CLOTHS,\n'%(n,"PB_Man" if B is M else "PB_Woman" if B is Fm else "PB_Child")+"\t\t0,\n"*4+"\t\t%s,\n\t},\n"%bits("WP",[K]);continue
        B,hd,tp,md,lg,pk=PEOPLE[n][:6];a=AS.get(n,([],[],[]));feet=[lg] if lg=="armour" else ["sandals","bare"] if n in AT_HOME else SHOD
        hats=HEADS_AS[n] if n in HEADS_AS else [hd]+a[0]
        c+='\t{\n\t\t"%s", %s, %s, %s,\n'%(n,"PB_Man" if B is M else "PB_Woman" if B is Fm else "PB_Child","true" if n in ALONE else "false","PERSON_CLOTH_MEDICAL" if n in MEDICAL else "PERSON_CLOTHS")
        c+="".join("\t\t%s,\n"%v for v in(bits("WH",hats),bits("WT",[tp]+a[1]),bits("WM",[md]+a[2]),bits("WL",feet),bits("WP",[pk] if pk else [])))+"\t},\n"
    c+="};\n\n\nconst SPaintingJoints\tgaaasPaintingJoints[PERSON_PAINTINGS][PERSON_FACES][PAINTING_FRAMES] =\n{\n"
    for n in N:
        c+="\t//%s\n\t{\n"%(n[0].upper()+n[1:])+"".join("\t\t{%s},\n"%", ".join("{{%d, %d, %d}, {%d, %d, %d}}"%D[n][b][1][f] for f in FRAMES) for b in(False,True))+"\t},\n"
    c+="};\n"
    for f,t in(("PaintingTables.h",h),("PaintingTables.cpp",c)):
        if not os.path.exists(LIB+f) or open(LIB+f,encoding="utf-8").read()!=t:open(LIB+f,"w",encoding="utf-8",newline="\n").write(t)
if __name__=="__main__":
    from multiprocessing import Pool
    D={}
    for n,b,o,T in pickle.load(open("made/game.pickle","rb")):D.setdefault(n,{})[b]=(o,T)
    from packs import PACKS,cut
    os.makedirs(OUT,exist_ok=True)
    with Pool(12) as p:
        p.starmap(sheet_of,[(n,D[n],D[HEAD_FROM.get(n,n)]) for n in PEOPLE if n in D],1)
        for n,R in zip(PACKS,p.map(cut,PACKS,1)):D["pack "+n]=R
        p.starmap(sheet_of,[("pack "+n,D["pack "+n]) for n in PACKS],1)
    tables(D);print(len(D),"sheets")
