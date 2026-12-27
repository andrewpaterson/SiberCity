# The outside walls' sheets for PixelLab to paint, and compose.py, which cuts what it painted into Pictures/Facades.
# sheets.py in                : "in/<style>.png" and "... more.png", from "before", the walls as they were, and "guides", MakeCity's
#                               FacadeGuides; and "... full.png", the same with the wall over the whole sheet, which is what's painted.
# sheets.py show <out> <in>.. : sheets side by side, twice the size.
# compose.py <folder> [style] : the sheets of every style, or of those, from "painted/<style> <1 to 3>.png" into a folder.
import os, sys
H = os.path.dirname(os.path.abspath(__file__)).replace("\\", "/") + "/"
sys.path.insert(0, H + "../propmodels/")
from png import reada,writea
P=H+"../../Pictures/";W=H;G=H+"guides/";OLD=H+"before/"
STYLES=["concrete slab","glass tower","rusted sheet","riveted panels","panel block","glazed tile","sheet steel","armoured hall","capsule shell","ribbed concrete","patched sheet","works panels"]
MORE=[s for s in STYLES if s not in("glass tower","works panels")]
L,T,CW,CH=8,64,40,96
def cell(i):return L+i%6*CW,T+i//6*CH
def px(a,x,y):return tuple(a[y][x][:3])
def strip(pg):
    st=reada(P+"Concept/Strip.png")
    for y in range(min(62,len(st))):
        for x in range(256):pg[y][x]=tuple(st[y][x][:3])+(255,)
def main_in(s):
    a=reada(OLD+s+".png");pg=[[px(a,x,y)+(255,) for x in range(256)] for y in range(256)];strip(pg);return pg
def more_in(s,base=None):
    """The pieces in their guide's colours on the style's own painted plain wall."""
    a=reada(base or OLD+s+".png");g=reada(G+s+" more.png");g0=reada(G+s+".png");pg=[[(0,0,0,255)]*256 for _ in range(256)];strip(pg);bx,by=cell(5)
    sx,sy=cell(8)
    for i in range(12):
        X,Y=cell(i);ox,oy=(sx,sy) if i==11 else (bx,by)
        for y in range(CH):
            for x in range(CW):
                same=px(g,X+x,Y+y)==px(g0,ox+x,oy+y)
                pg[Y+y][X+x]=(px(a,ox+x,oy+y) if same else px(g,X+x,Y+y))+(255,)
    return pg
def full(a):
    """The margins filled, so that the wall runs over the whole sheet."""
    for y in range(62,256):
        yy=max(y,64)
        for x in range(256):
            a[y][x]=a[yy][x+40] if x<8 else a[yy][x-40] if x>=248 else a[yy][x]
    return a
if __name__=="__main__":
    c=sys.argv[1]
    if c=="in":
        for s in STYLES:
            writea(W+"in/"+s+".png",main_in(s))
            if s in MORE:writea(W+"in/"+s+" more.png",more_in(s))
        for s in STYLES:
            writea(W+"in/"+s+" full.png",full(reada(W+"in/"+s+".png")))
            if s in MORE:writea(W+"in/"+s+" more full.png",full(reada(W+"in/"+s+" more.png")))
    if c=="show":   # show out.png file...: side by side, twice the size
        S=[reada(f) for f in sys.argv[3:]];n=len(S)
        writea(sys.argv[2],[[tuple(s[y][x][:3])+(255,) for s in S for x in range(0,256) for _ in range(2)] for y in range(60,256) for _ in range(2)])
