/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela PaintCity

Codaphela PaintCity is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela PaintCity is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela PaintCity.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include <string.h>
#include "PaintedGarments.h"
#include "PythonMath.h"


#define ROPES			11
#define DRESS_ROWS		15
#define DRESS_ACROSS	11
#define HEM_ROWS		13
#define HEM_ROUND		18
#define THIGH_STRAPS	3


static const float64	gafThighStraps[THIGH_STRAPS] = {.40, .62, .84};		//How far down each is.


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool IsOf(const SFigurePoint* psPoint, EBodyBone eBone)
{
	return GetBonePart(psPoint->uiBone) == eBone;
}


//////////////////////////////////////////////////////////////////////////
//
// Between a leg's joints, part of the way down each thigh and as far across from the left one to the right.
//
//////////////////////////////////////////////////////////////////////////
static SFloat64Vec3 GetBetweenThighs(const SWearer* psWearer, float64 fDown, float64 fAcross)
{
	const SLegJoints*	psRight;
	const SLegJoints*	psLeft;

	psRight = &psWearer->psLegs->asSides[0];
	psLeft = &psWearer->psLegs->asSides[1];
	return Mix(Mix(psLeft->sHip, psLeft->sKnee, fDown), Mix(psRight->sHip, psRight->sKnee, fDown), fAcross);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeHouseRobe(CFigure* pcFigure, const SWearer* psWearer)
{
	MakeSeat(pcFigure, psWearer, BT_Cloth, .03, .02);
	MakeSkirt(pcFigure, psWearer, .45, 1.80, .05, .05);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static uint8 MarkHouseRobe(const SWearer* psWearer, const SFigurePoint* psPoint)
{
	if (IsOf(psPoint, BB_Skirt) && (psPoint->n.x > .3) && (fabs(psPoint->p.y) < .05))
	{
		return BT_Dark;
	}
	return (IsOf(psPoint, BB_Skirt) && (psPoint->fAlong > .95)) ? BT_Trim : BT_None;
}


//////////////////////////////////////////////////////////////////////////
//
// A skirt all round, over both thighs however far apart they are.
//
//////////////////////////////////////////////////////////////////////////
static void MakeChildDressRound(CFigure* pcFigure, const SWearer* psWearer)
{
	float64	t;
	float64	u;
	int32	i;
	int32	j;

	for (i = 0; i < DRESS_ROWS; i++)
	{
		t = i / 14.0;
		for (j = 0; j < DRESS_ACROSS; j++)
		{
			u = j / 10.0;
			pcFigure->Ball(Sum(GetBetweenThighs(psWearer, t, u), Vec(0, (u - .5) * .30 * t, 0)), .38 + .09 * t, BT_Cloth, BB_Skirt, t);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeChildDress(CFigure* pcFigure, const SWearer* psWearer)
{
	SFloat64Vec3	sHip;
	SFloat64Vec3	sKnee;
	float64			fDown;
	float64			t;
	float64			g;
	int32			i;
	int32			j;

	MakeThighs(pcFigure, psWearer, .26, .25, BT_Dark);
	MakeSkirt(pcFigure, psWearer, .44, 1.0, .30);
	MakeChildDressRound(pcFigure, psWearer);

	//And standing out all round at the hem, unless they're sitting on it.
	sHip = GetBetweenThighs(psWearer, 0, .5);
	sKnee = GetBetweenThighs(psWearer, 1, .5);
	fDown = sHip.z - sKnee.z;
	if ((fDown > .65 * Length(Less(sHip, sKnee))) && (fDown > .5))
	{
		for (i = 0; i < HEM_ROWS; i++)
		{
			t = .15 + .85 * i / 12;
			for (j = 0; j < HEM_ROUND; j++)
			{
				g = j * FIGURE_PI / 9;
				pcFigure->Ball(Sum(GetBetweenThighs(psWearer, t, .5), Vec(cos(g) * .52 * t, sin(g) * .52 * t, 0)), .36, BT_Cloth, BB_Skirt, t);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeLitCoatSkirt(CFigure* pcFigure, const SWearer* psWearer)
{
	FindGarment(WS_Middle, "coat")->fMake(pcFigure, psWearer);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static uint8 MarkLitCoatSkirt(const SWearer* psWearer, const SFigurePoint* psPoint)
{
	if (IsOf(psPoint, BB_Skirt) && (psPoint->fAlong > .97) && (psPoint->n.z < -.45))
	{
		return BT_Light;
	}
	if ((IsOf(psPoint, BB_Skirt) || IsOf(psPoint, BB_Seat)) && (psPoint->uiTag == BT_Cloth) && (psPoint->n.x > .1) && (fabs(psPoint->p.y) < .38))
	{
		return (fabs(psPoint->p.y) > .26) ? BT_Light : BT_Dark;
	}
	return BT_None;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeTightLegs(CFigure* pcFigure, const SWearer* psWearer)
{
	MakeSeat(pcFigure, psWearer, BT_Cloth, -.02, -.02);
	MakeThighs(pcFigure, psWearer, .35, .29);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static uint8 MarkTightLegs(const SWearer* psWearer, const SFigurePoint* psPoint)
{
	return (IsOf(psPoint, BB_Seat) && (psPoint->n.z > .6)) ? BT_Dark : BT_None;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeStrappedTrousers(CFigure* pcFigure, const SWearer* psWearer)
{
	const SLegJoints*	psLeg;
	int32				iSide;

	MakeSeat(pcFigure, psWearer, BT_Cloth);
	MakeThighs(pcFigure, psWearer, .38, .32);
	for (iSide = 0; iSide < FIGURE_SIDES; iSide++)
	{
		psLeg = &psWearer->psLegs->asSides[iSide];
		for (float64 t : gafThighStraps)
		{
			pcFigure->Limb(Mix(psLeg->sHip, psLeg->sKnee, t), Mix(psLeg->sHip, psLeg->sKnee, t + .07), .43, .42, BT_Steel, gauiSideBones[iSide] | BB_Strap);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Leather, with studs.
//
//////////////////////////////////////////////////////////////////////////
static uint8 MarkStrappedTrousers(const SWearer* psWearer, const SFigurePoint* psPoint)
{
	if (IsOf(psPoint, BB_Strap))
	{
		return (((int32)((atan2(psPoint->n.y, psPoint->n.x) + 4) * 3.2) % 2) != 0) ? BT_Gun : BT_Steel;
	}
	return BT_None;
}


//////////////////////////////////////////////////////////////////////////
//
// Padded shorts, and mesh from there to the boots.
//
//////////////////////////////////////////////////////////////////////////
static void MakeMeshLegs(CFigure* pcFigure, const SWearer* psWearer)
{
	MakeSeat(pcFigure, psWearer, BT_Cloth, .05, .04);
	MakeThighs(pcFigure, psWearer, .40, .38, BT_Cloth, .42, BT_Mesh);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeLongShorts(CFigure* pcFigure, const SWearer* psWearer)
{
	MakeSeat(pcFigure, psWearer, BT_Cloth, .05, .03);
	MakeThighs(pcFigure, psWearer, .42, .40, BT_Cloth, .98);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeLitCoat(CFigure* pcFigure, const SWearer* psWearer)
{
	FindGarment(WS_Top, "coat")->fMake(pcFigure, psWearer);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static uint8 MarkLitCoat(const SWearer* psWearer, const SFigurePoint* psPoint)
{
	if (IsOf(psPoint, BB_Trunk) && (psPoint->n.x > .2) && (fabs(psPoint->p.y) < .38))
	{
		return (fabs(psPoint->p.y) > .26) ? BT_Light : BT_Dark;
	}
	return (IsOf(psPoint, BB_Collar) && (psPoint->fAlong > .8)) ? BT_Light : BT_None;
}


//////////////////////////////////////////////////////////////////////////
//
// Up to under the arms.
//
//////////////////////////////////////////////////////////////////////////
static void MakeWrappedTowel(CFigure* pcFigure, const SWearer* psWearer)
{
	FindGarment(WS_Top, "bare")->fMake(pcFigure, psWearer);
	MakeBody(pcFigure, psWearer, {.05, .05, 1.08, BT_Cloth, -.10, .74, 0});
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeTightSuit(CFigure* pcFigure, const SWearer* psWearer)
{
	MakeBody(pcFigure, psWearer, {-.03, -.03, psWearer->psBuild->bWoman ? .86 : .94, BT_Cloth, -.10, .98, .12});
	MakeSleeves(pcFigure, psWearer, {.31, .28, .23, BT_Cloth, 1, BT_Dark, .24});
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static uint8 MarkTightSuit(const SWearer* psWearer, const SFigurePoint* psPoint)
{
	if (IsOf(psPoint, BB_Trunk) && (psPoint->n.x > .5) && (.20 < fabs(psPoint->p.y)) && (fabs(psPoint->p.y) < .30))
	{
		return BT_Light;
	}
	if (IsOf(psPoint, BB_Trunk) && (fabs(psPoint->n.y) > .78))
	{
		return BT_Dark;
	}
	return (IsOf(psPoint, BB_Collar) && (psPoint->fAlong > .7)) ? BT_Light : BT_None;
}


//////////////////////////////////////////////////////////////////////////
//
// Open over something dark, with a high collar, and the gang's sign on the back.
//
//////////////////////////////////////////////////////////////////////////
static void MakeGangJacket(CFigure* pcFigure, const SWearer* psWearer)
{
	MakeBody(pcFigure, psWearer, {0, 0, .98, BT_Dark, -.10, .98, 0});
	MakeBody(pcFigure, psWearer, {.11, .11, 1.06, BT_Cloth, .10, .98, .24});
	MakeSleeves(pcFigure, psWearer, {.41, .37, .31, BT_Cloth, .92, BT_Skin, .24});
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static uint8 MarkGangJacket(const SWearer* psWearer, const SFigurePoint* psPoint)
{
	float64	fUp;
	float64	fSign;

	if (IsOf(psPoint, BB_Trunk) && (psPoint->uiTag == BT_Cloth) && (psPoint->n.x > .2) && (fabs(psPoint->p.y) < .40))
	{
		return (fabs(psPoint->p.y) > .33) ? BT_Metal : BT_Dark;
	}
	fUp = GetUpTrunk(psWearer, psPoint->p);
	if (IsOf(psPoint, BB_Trunk) && (psPoint->uiTag == BT_Cloth) && (psPoint->n.x < -.5) && (.42 < fUp) && (fUp < .78) && (fabs(psPoint->p.y) < .42))
	{
		fSign = PyMod(psPoint->p.y * 2.1 + fUp * 2, .5);
		return ((.06 < fSign) && (fSign < .30)) ? BT_Light : BT_Dark;
	}
	if (IsOf(psPoint, BB_Upper) && (.40 < psPoint->fAlong) && (psPoint->fAlong < .58) && (psPoint->uiTag == BT_Cloth))
	{
		return BT_Light;
	}
	if ((IsOf(psPoint, BB_Collar) && (psPoint->fAlong > .9)) || (IsOf(psPoint, BB_Fore) && (psPoint->fAlong > .86) && (psPoint->uiTag == BT_Cloth)))
	{
		return BT_Metal;
	}
	return BT_None;
}


//////////////////////////////////////////////////////////////////////////
//
// A sleeveless body of something solid, and mesh to the wrists over the arms.
//
//////////////////////////////////////////////////////////////////////////
static void MakeMeshTop(CFigure* pcFigure, const SWearer* psWearer)
{
	MakeBody(pcFigure, psWearer, {0, 0, .98, BT_Cloth, -.10, .92, 0});
	MakeSleeves(pcFigure, psWearer, {.29, .26, .21, BT_Mesh, 1, BT_Skin, .24});
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static uint8 MarkMeshTop(const SWearer* psWearer, const SFigurePoint* psPoint)
{
	if (IsOf(psPoint, BB_Trunk) && (psPoint->n.x > .3) && (fabs(psPoint->p.y) < .05))
	{
		return BT_Metal;
	}
	return (IsOf(psPoint, BB_Trunk) && (psPoint->fAlong < .05)) ? BT_Dark : BT_None;
}


//////////////////////////////////////////////////////////////////////////
//
// Shaved on the right, and hanging in ropes on the left and behind.
//
//////////////////////////////////////////////////////////////////////////
static void MakeDreads(CFigure* pcFigure, const SWearer* psWearer)
{
	float64	r;
	float64	g;
	float64	x;
	float64	y;
	int32	i;

	r = psWearer->psBuild->fHead;
	FindGarment(WS_Head, "short hair")->fMake(pcFigure, psWearer);
	for (i = 0; i < ROPES; i++)
	{
		g = PyRadians(80 + i * 17);
		y = -sin(g + .5) * r * 1.02;
		x = cos(g) * r * .92;
		if (y <= .42 * r)
		{
			pcFigure->Limb(Vec(x, y, r * .62), Vec(x * 1.14 - .05, y * 1.22 - .03, -1.28 + .05 * (i % 3)), .15, .10, BT_Hair, (uint16)(BB_Rope + i));
		}
	}
	for (i = 0; i < 6; i++)
	{
		pcFigure->Ball(Vec(.42 * r - .22 * i * r, -.16 * r, r * (.98 - .02 * i)), .21, BT_Hair, BB_Crest, i / 6.0);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static uint8 MarkDreads(const SWearer* psWearer, const SFigurePoint* psPoint)
{
	if (IsOf(psPoint, BB_Hair) && (psPoint->p.y > .30 * psWearer->psBuild->fHead))
	{
		return BT_Under;
	}
	return FindGarment(WS_Head, "tied hair")->fMark(psWearer, psPoint);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool KeepDreads(const SWearer* psWearer, uint16 uiBone, const SFloat64Vec3& p)
{
	return FindGarment(WS_Head, "tied hair")->fKeep(psWearer, uiBone, p);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeHouseRobeTop(CFigure* pcFigure, const SWearer* psWearer)
{
	FindGarment(WS_Top, "robe")->fMake(pcFigure, psWearer);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static uint8 MarkHouseRobeTop(const SWearer* psWearer, const SFigurePoint* psPoint)
{
	return FindGarment(WS_Top, "robe")->fMark(psWearer, psPoint);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeChildDressTop(CFigure* pcFigure, const SWearer* psWearer)
{
	FindGarment(WS_Top, "dress")->fMake(pcFigure, psWearer);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static uint8 MarkChildDressTop(const SWearer* psWearer, const SFigurePoint* psPoint)
{
	return FindGarment(WS_Top, "dress")->fMark(psWearer, psPoint);
}


struct SPaintedGarment
{
	EWardrobeSlot	eSlot;
	SGarment		sGarment;
};


//Some have the name of one that anybody wears, and are worn in place of it.
static const SPaintedGarment	gasPaintedGarments[] =
{
	{WS_Middle, {"house robe", MakeHouseRobe, MarkHouseRobe, BT_Cloth}},
	{WS_Middle, {"child dress", MakeChildDress, NULL, BT_Dark}},
	{WS_Middle, {"lit coat", MakeLitCoatSkirt, MarkLitCoatSkirt, BT_Dark}},
	{WS_Middle, {"tight legs", MakeTightLegs, MarkTightLegs, BT_Cloth}},
	{WS_Middle, {"strapped trousers", MakeStrappedTrousers, MarkStrappedTrousers, BT_Cloth}},
	{WS_Middle, {"mesh legs", MakeMeshLegs, NULL, BT_Mesh}},
	{WS_Middle, {"long shorts", MakeLongShorts, NULL, BT_Skin}},

	{WS_Top, {"house robe", MakeHouseRobeTop, MarkHouseRobeTop}},
	{WS_Top, {"child dress", MakeChildDressTop, MarkChildDressTop}},
	{WS_Top, {"lit coat", MakeLitCoat, MarkLitCoat}},
	{WS_Top, {"wrapped towel", MakeWrappedTowel, NULL}},
	{WS_Top, {"tight suit", MakeTightSuit, MarkTightSuit}},
	{WS_Top, {"gang jacket", MakeGangJacket, MarkGangJacket}},
	{WS_Top, {"mesh top", MakeMeshTop, MarkMeshTop}},

	{WS_Head, {"dreads", MakeDreads, MarkDreads, BT_None, KeepDreads}},
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const SGarment* FindPaintedGarment(EWardrobeSlot eSlot, const char* szName)
{
	for (const SPaintedGarment& s : gasPaintedGarments)
	{
		if ((s.eSlot == eSlot) && (strcmp(s.sGarment.szName, szName) == 0))
		{
			return &s.sGarment;
		}
	}
	return FindGarment(eSlot, szName);
}

