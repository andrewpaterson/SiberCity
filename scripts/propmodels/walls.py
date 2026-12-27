# What gives a building's outside its shape: ledges, buttresses, pipes as thick as a person, and signs that have gone out.  All hang
# on a wall, a storey high or less, and go on from one storey or game cell to the next.
from iso import *
from roofs import *
import neon
OFF = (74, 88, 92)


def plate(base, every=2.0):
    """Riveted, with a seam where one sheet ends."""
    def f(p, n):
        if n[2] > .5: return mul(base, 1.35)
        q = p[0] if abs(n[1]) > .5 else p[1]
        if p[2] % 8 < .2: return mul(base, .5)
        if p[2] % every < .3 and q % 1.4 < .3: return mul(base, 1.6)
        return base
    return f


def all_walls():
    P = [Prop("dead " + d, neon.flat(d, OFF, (58, 72, 76)) if d in neon.FLAT else neon.blade(d, OFF, (58, 72, 76)), sides=2) for d in ("bowl", "words", "arrow", "blade words", "blade bars")]
    for p in P:
        for s in p.solids: s.keep = False
    edge = lambda p, n: (126, 138, 132) if n[2] > .5 else (60, 74, 76) if p[2] < .35 or p[0] % 8 < .15 else (96, 110, 106)
    P.append(Prop("wall ledge", [Box(0, 0, .2, 8, 1.5, 1.2, edge, "FK_CopingStone"), Box(0, 0, 0, 8, .9, .3, (44, 56, 60), None), [Box(x, 0, -.0, x + .4, 1.2, .5, (70, 84, 84), None) for x in (1.8, 5.8)]], sides=2))
    P.append(Prop("wall cornice", [Box(0, 0, 1, 8, 2.2, 2, lambda p, n: (132, 144, 136) if n[2] > .5 else (102, 116, 112) if p[0] % 2 > .2 else (52, 66, 70), "FK_CopingStone"), Box(0, 0, 0, 8, 1.2, 1.1, lambda p, n: (84, 98, 96) if p[0] % 2 < 1.2 else (40, 52, 56), "FK_CopingStone")], sides=2))
    P.append(Prop("wall buttress", [Box(2.4, 0, 0, 5.6, 1.9, 16, plate((82, 98, 96)), "FK_ConcreteColumn"), Box(3.3, 1.8, 0, 4.7, 2.3, 16, plate((104, 120, 114), 4), "FK_SteelGirder"), Box(2, 0, 7.6, 6, 2.4, 8.4, (112, 126, 120), "FK_SteelGirder")], sides=2))
    P.append(Prop("buttress foot", [Box(2.4, 0, 0, 5.6, 1.9, 16, plate((82, 98, 96)), "FK_ConcreteColumn"), Box(3.3, 1.8, 0, 4.7, 2.3, 16, plate((104, 120, 114), 4), "FK_SteelGirder"), Box(1.4, 0, 0, 6.6, 2.9, 2.6, lambda p, n: (124, 134, 128) if n[2] > .5 else (214, 158, 64) if (p[0] + p[1] + p[2]) % 1.6 < .7 and p[2] > 1.4 else (40, 48, 50) if p[2] > 1.4 else (88, 100, 98), "FK_Concrete")], sides=2))
    band = lambda base: lambda p, n: mul(base, 1.45) if p[2] % 8 < .5 else mul(base, .5) if p[2] % 8 < .8 or 4.0 < p[2] % 8 < 4.15 else base
    P.append(Prop("wide pipe", [Cyl(2, (4, 1.5), 1.35, 0, 16, band((86, 108, 104)), "FK_Conduit"), [Cyl(2, (4, 1.5), 1.6, z, z + .7, (118, 136, 128), "FK_Conduit") for z in (0, 8)], [Box(2.2, 0, z, 5.8, .8, z + .6, (58, 72, 74)) for z in (4, 12)]], sides=2))
    P.append(Prop("wide pipe foot", [Cyl(2, (4, 1.5), 1.35, 0, 16, band((86, 108, 104)), "FK_Conduit"), Cyl(2, (4, 1.5), 1.9, 0, 1, (104, 118, 112), "FK_Conduit"), Cyl(2, (4, 1.5), 1.6, 8, 8.7, (118, 136, 128), "FK_Conduit"), Cyl(1, (4, 5), 1.0, 2.6, 3.2, (206, 92, 62)), Cyl(1, (4, 5), .5, 2.8, 3.25, (120, 48, 40)),
             Box(5.4, .4, 5.6, 6.6, 1.6, 7.6, (96, 110, 104), "FK_JunctionBox"), Ball((6, 1.7, 7), .25, AMBER, keep=True)], sides=2))
    P.append(Prop("warm pipe", [Cyl(2, (4, 1.5), 1.35, 0, 16, band((132, 92, 66)), "FK_Conduit"), [Cyl(2, (4, 1.5), 1.6, z, z + .7, (164, 122, 88), "FK_Conduit") for z in (0, 8)], [Box(2.2, 0, z, 5.8, .8, z + .6, (58, 72, 74)) for z in (4, 12)]], sides=2))
    P.append(Prop("pipe run", [[Cyl(0, (1, z), r, 0, 8, lambda p, n, c=c: mul(c, 1.4) if p[0] % 4 < .5 else c, "FK_Conduit") for z, r, c in ((.95, .9, (88, 108, 104)), (2.7, .6, (134, 94, 68)), (4.1, .7, (72, 92, 92)))], Box(3.6, 0, 0, 4.3, 2, 5, (56, 70, 72), "FK_SteelGirder")], sides=2))
    P.append(Prop("shop recess", [Box(0, 0, 9.4, 8, 3.6, 10.4, lambda p, n: (72, 88, 88) if n[2] > .5 else (112, 126, 120), "FK_CorrugatedSteel"), Box(.6, .4, 9.1, 7.4, 3.2, 9.45, (255, 226, 160), "FK_FluorescentTube", keep=True), [Box(x, 0, 0, x + .7, 3.6, 9.5, plate((78, 94, 92), 3), "FK_ConcreteColumn") for x in (0, 7.3)]], sides=2))
    return P
