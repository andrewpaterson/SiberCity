# pixels.py: what's done with a picture's pixels, {(x, y): colour}, and with the lists of where things are.
import os
def near(c,P):
    """The nearest of P's colours, by how it looks."""
    return min(P,key=lambda q:(q[0]-c[0])**2*.3+(q[1]-c[1])**2*.59+(q[2]-c[2])**2*.11)
def clean(px):
    #The biggest joined piece is the person; anything of under six pixels apart from it isn't.
    left=set(px)
    while left:
        s=[left.pop()];g=set(s)
        while s:
            x,y=s.pop()
            for a in(-1,0,1):
                for b in(-1,0,1):
                    q=(x+a,y+b)
                    if q in left:left.remove(q);g.add(q);s.append(q)
        if len(g)<6:
            for q in g:del px[q]
    return px
def crop(px):
    lo=max(y for x,y in px);up=max(0,lo-61);xs=[x for x,y in px];left=0
    if max(xs)>62:left=max(xs)-62
    if min(xs)-left<1:left=min(xs)-1
    return {(x-left,y-up):c for (x,y),c in px.items()},left,up
def note(path,lines):
    """Puts lines that begin with somebody's name in a list, in place of those of theirs that were there."""
    old=open(path).read().splitlines() if os.path.exists(path) else [];who={l.split(",")[0] for l in lines}
    open(path,"w",newline="\n").write("\n".join([l for l in old if l and l.split(",")[0] not in who]+list(lines))+"\n")
