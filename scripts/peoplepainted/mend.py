# mend.py: what PixelLab got wrong about one person, put right by colour, measured from their head so that it's the same in every pose.
def grey(c,least=100):return max(c)-min(c)<50 and max(c)>least
def mend(n,b,px,X,Y,top):
    """px with the feet's place at (32, 57), X and Y where the head's joint is on it, top the head's highest row from there."""
    o=dict(px)
    if n=="worker" and not b:
        #The collar's steel, or it looks like a beard.
        for (x,y),c in px.items():
            if Y+4<=y<=Y+7 and -5<=x-X<=4 and c[0]>c[2]*1.8 and c[0]>50 and not (153-25<c[0]<153+25 and c[2]>70):o[x,y]=(75,89,108) if c[0]>150 else (42,49,64)
        #A chin between the face and the collar, which looked like a beard.
        for x,y,c in((0,5,(153,120,101)),(1,5,(153,120,101)),(2,5,(153,120,101)),(3,5,(83,68,63)),(0,6,(107,77,60)),(1,6,(153,120,101)),(2,6,(107,77,60)),(0,7,(57,33,23)),(1,7,(57,33,23)),(2,7,(57,33,23))):
            v=px.get((X+x,Y+y))
            if v and (v[0]>v[2]*1.8 or max(v)<80):o[X+x,Y+y]=c
    if n=="grandmother" and not b:
        #The collar's the cardigan's, not white.
        for (x,y),c in px.items():
            if Y+4<=y<=Y+6 and abs(x-X)<=5 and grey(c):o[x,y]=(105,56,47) if max(c)>150 else (70,42,38)
    if n=="teenager" and b:
        #A dark pleated skirt and thick black tights, not a long blue coat over bare legs.
        for (x,y),c in px.items():
            d=y-(Y+top);r,g,l=c
            if d>=23 and l>r+18 and l>50 and d<36:
                v=min(66,20+l//4);o[x,y]=(v,v,v+7)
            elif d>=26 and r>l+20 and r>45:o[x,y]=(30,29,36)
    if n=="schoolchild" and b:
        #Dark shoes and socks.
        for (x,y),c in px.items():
            d=y-(Y+top);r,g,l=c
            if d>=27 and grey(c,60):o[x,y]=(38,42,58) if max(c)>95 else (24,27,38)
            elif d>=31 and r>l+25 and r>100:o[x,y]=(30,36,60)
    return o
