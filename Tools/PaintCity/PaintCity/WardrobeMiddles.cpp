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
#include "PythonMath.h"
#include "Wardrobe.h"


#define NUM_STYLES(as)	((int32)(sizeof(as) / sizeof(SGarment)))


static const float64	gafStraps[] = {.40, .62, .84};		//How far down a thigh each is.


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool IsPart(const SFigurePoint* psPoint, EBodyBone eBone)
{
	return GetBonePart(psPoint->uiBone) == eBone;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool IsBeltOf(const SWearer* psWearer, const SFigurePoint* psPoint)
{
	return IsPart(psPoint, BB_Seat) && IsBelt(psWearer, psPoint->p);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static uint8 MarkBelt(const SWearer* psWearer, const SFigurePoint* psPoint)
{
	return IsBeltOf(psWearer, psPoint) ? BT_Dark : BT_None;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeCargoTrousers(CFigure* pcFigure, const SWearer* psWearer)
{
	const SLegJoints*	psLeg;
	int32				iSide;

	MakeSeat(pcFigure, psWearer, BT_Cloth, .04, .02);
	MakeThighs(pcFigure, psWearer, .46, .40);
	for (iSide = 0; iSide < FIGURE_SIDES; iSide++)
	{
		psLeg = &psWearer->psLegs->asSides[iSide];
		pcFigure->Ball(Sum(Mix(psLeg->sHip, psLeg->sKnee, .62), Vec(0, gaiSides[iSide] * .26, 0)), .30, BT_Cloth, BB_Pocket);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static uint8 MarkCargoTrousers(const SWearer* psWearer, const SFigurePoint* psPoint)
{
	if (IsPart(psPoint, BB_Pocket) && (psPoint->n.z > .35))
	{
		return BT_Trim;
	}
	return MarkBelt(psWearer, psPoint);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeSlimTrousers(CFigure* pcFigure, const SWearer* psWearer)
{
	MakeSeat(pcFigure, psWearer, BT_Cloth);
	MakeThighs(pcFigure, psWearer, .40, .32);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeSuitTrousers(CFigure* pcFigure, const SWearer* psWearer)
{
	MakeSeat(pcFigure, psWearer, BT_Cloth, .02);
	MakeThighs(pcFigure, psWearer, .43, .37);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeShorts(CFigure* pcFigure, const SWearer* psWearer)
{
	MakeSeat(pcFigure, psWearer, BT_Cloth, .05, .03);
	MakeThighs(pcFigure, psWearer, .46, .47, BT_Cloth, .66);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static uint8 MarkShorts(const SWearer* psWearer, const SFigurePoint* psPoint)
{
	return (IsPart(psPoint, BB_Leg) && (psPoint->fAlong > .90)) ? BT_Trim : BT_None;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakePlainSkirt(CFigure* pcFigure, const SWearer* psWearer)
{
	MakeBareThighs(pcFigure, psWearer);
	MakeSkirt(pcFigure, psWearer, .44, .78, .16);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static uint8 MarkSkirt(const SWearer* psWearer, const SFigurePoint* psPoint)
{
	if (IsPart(psPoint, BB_Skirt) && (psPoint->fAlong > .92))
	{
		return BT_Trim;
	}
	return MarkBelt(psWearer, psPoint);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeWorkTrousers(CFigure* pcFigure, const SWearer* psWearer)
{
	int32	iSide;

	MakeSeat(pcFigure, psWearer, BT_Cloth, .05, .04);
	MakeThighs(pcFigure, psWearer, .47, .41);
	for (iSide = 0; iSide < FIGURE_SIDES; iSide++)
	{
		pcFigure->Ball(Sum(psWearer->psLegs->asSides[iSide].sKnee, Vec(.10, 0, .02)), .36, BT_Dark, BB_Pad);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static uint8 MarkWorkTrousers(const SWearer* psWearer, const SFigurePoint* psPoint)
{
	if ((psPoint->uiBone == (LEFT_BONE | BB_Leg)) && (.38 < psPoint->fAlong) && (psPoint->fAlong < .58) && (psPoint->n.x > .1))
	{
		return BT_Trim;
	}
	return MarkBelt(psWearer, psPoint);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeTowel(CFigure* pcFigure, const SWearer* psWearer)
{
	MakeBareThighs(pcFigure, psWearer);
	MakeSkirt(pcFigure, psWearer, .45, .90, .06);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static uint8 MarkTowel(const SWearer* psWearer, const SFigurePoint* psPoint)
{
	return (IsPart(psPoint, BB_Skirt) && (.80 < psPoint->fAlong) && (psPoint->fAlong < .90)) ? BT_Trim : BT_None;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeTightTrousers(CFigure* pcFigure, const SWearer* psWearer)
{
	MakeSeat(pcFigure, psWearer, BT_Cloth, -.02, -.02);
	MakeThighs(pcFigure, psWearer, .35, .29);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static uint8 MarkTightTrousers(const SWearer* psWearer, const SFigurePoint* psPoint)
{
	if (IsPart(psPoint, BB_Leg) && (fabs(psPoint->n.y) > .86))
	{
		return BT_Light;
	}
	return MarkBelt(psWearer, psPoint);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeStrappedTrousers(CFigure* pcFigure, const SWearer* psWearer)
{
	const SLegJoints*	psLeg;
	int32				iSide;
	size				ui;

	MakeSeat(pcFigure, psWearer, BT_Cloth);
	MakeThighs(pcFigure, psWearer, .38, .32);
	for (iSide = 0; iSide < FIGURE_SIDES; iSide++)
	{
		psLeg = &psWearer->psLegs->asSides[iSide];
		for (ui = 0; ui < sizeof(gafStraps) / sizeof(float64); ui++)
		{
			pcFigure->Limb(Mix(psLeg->sHip, psLeg->sKnee, gafStraps[ui]), Mix(psLeg->sHip, psLeg->sKnee, gafStraps[ui] + .07), .43, .42, BT_Metal, gauiSideBones[iSide] | BB_Strap);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static uint8 MarkStrappedTrousers(const SWearer* psWearer, const SFigurePoint* psPoint)
{
	if (IsBeltOf(psWearer, psPoint))
	{
		return (PyRemainder((int32)floor(psPoint->p.y * 6), 2) != 0) ? BT_Metal : BT_Dark;
	}
	if (IsPart(psPoint, BB_Strap) && (PyRemainder((int32)floor(psPoint->p.y * 7 + psPoint->p.x * 7), 2) != 0))
	{
		return BT_Dark;
	}
	return BT_None;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeMeshLeggings(CFigure* pcFigure, const SWearer* psWearer)
{
	MakeSeat(pcFigure, psWearer, BT_Cloth, .05, .04);
	MakeThighs(pcFigure, psWearer, .40, .38, BT_Cloth, .42);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static uint8 MarkMeshLeggings(const SWearer* psWearer, const SFigurePoint* psPoint)
{
	return IsPart(psPoint, BB_Thigh) ? MarkMesh(psPoint->p) : MarkBelt(psWearer, psPoint);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeBare(CFigure* pcFigure, const SWearer* psWearer)
{
	MakeSeat(pcFigure, psWearer, BT_Skin, -.02, -.02, .30);
	MakeThighs(pcFigure, psWearer, .36, .29, BT_Skin);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeCoat(CFigure* pcFigure, const SWearer* psWearer)
{
	MakeSeat(pcFigure, psWearer, BT_Under, .02);
	MakeThighs(pcFigure, psWearer, .40, .36, BT_Under);
	MakeSkirt(pcFigure, psWearer, .50, 1.18, .18, .09);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static uint8 MarkCoat(const SWearer* psWearer, const SFigurePoint* psPoint)
{
	if ((IsPart(psPoint, BB_Skirt) || IsPart(psPoint, BB_Seat)) && (psPoint->uiTag == BT_Cloth) && (psPoint->n.x > .1) && (fabs(psPoint->p.y) < .26))
	{
		return (psPoint->p.y < -.15) ? BT_Light : BT_Under;
	}
	return BT_None;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeRobe(CFigure* pcFigure, const SWearer* psWearer)
{
	MakeSeat(pcFigure, psWearer, BT_Under);
	MakeThighs(pcFigure, psWearer, .38, .34, BT_Under);
	MakeSkirt(pcFigure, psWearer, .47, 1.10, .12, .05);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static uint8 MarkRobe(const SWearer* psWearer, const SFigurePoint* psPoint)
{
	return (IsPart(psPoint, BB_Skirt) && (psPoint->n.x > .3) && (fabs(psPoint->p.y) < .05)) ? BT_Dark : BT_None;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeDress(CFigure* pcFigure, const SWearer* psWearer)
{
	MakeBareThighs(pcFigure, psWearer);
	MakeSkirt(pcFigure, psWearer, .42, 1.02, .30);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static uint8 MarkDress(const SWearer* psWearer, const SFigurePoint* psPoint)
{
	return (IsPart(psPoint, BB_Skirt) && (psPoint->fAlong > .90)) ? BT_Trim : BT_None;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeBoilerSuit(CFigure* pcFigure, const SWearer* psWearer)
{
	MakeSeat(pcFigure, psWearer, BT_Cloth, .06, .05, .44);
	MakeThighs(pcFigure, psWearer, .47, .42);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static uint8 MarkBoilerSuit(const SWearer* psWearer, const SFigurePoint* psPoint)
{
	return (IsPart(psPoint, BB_Knee) && (psPoint->fAlong > .35)) ? BT_Light : BT_None;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeArmour(CFigure* pcFigure, const SWearer* psWearer)
{
	const SLegJoints*	psLeg;
	int32				iSide;

	MakeSeat(pcFigure, psWearer, BT_Dark, .05, .03);
	MakeThighs(pcFigure, psWearer, .40, .36, BT_Dark);
	for (iSide = 0; iSide < FIGURE_SIDES; iSide++)
	{
		psLeg = &psWearer->psLegs->asSides[iSide];
		pcFigure->Limb(Mix(psLeg->sHip, psLeg->sKnee, .30), Mix(psLeg->sHip, psLeg->sKnee, .78), .46, .42, BT_Cloth, BB_Plate);
		pcFigure->Ball(Sum(psLeg->sKnee, Vec(.08, 0, 0)), .38, BT_Cloth, BB_KneeCap);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static uint8 MarkArmour(const SWearer* psWearer, const SFigurePoint* psPoint)
{
	return IsBeltOf(psWearer, psPoint) ? BT_Metal : BT_None;
}


//////////////////////////////////////////////////////////////////////////
//
// A band round each leg under the knee, as there is round the arms.
//
//////////////////////////////////////////////////////////////////////////
static void MakePrisonOveralls(CFigure* pcFigure, const SWearer* psWearer)
{
	MakeSeat(pcFigure, psWearer, BT_Cloth, .08, .07, .44);
	MakeThighs(pcFigure, psWearer, .48, .43);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static uint8 MarkPrisonOveralls(const SWearer* psWearer, const SFigurePoint* psPoint)
{
	return (IsPart(psPoint, BB_Knee) && (psPoint->fAlong > .35)) ? BT_Dark : BT_None;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeWarderUniform(CFigure* pcFigure, const SWearer* psWearer)
{
	MakeSeat(pcFigure, psWearer, BT_Cloth, .04, .03, .40);
	MakeThighs(pcFigure, psWearer, .44, .38);
}


static const SGarment	gasMiddles[] =
{
	{"cargo trousers", MakeCargoTrousers, MarkCargoTrousers, BT_Cloth},
	{"slim trousers", MakeSlimTrousers, MarkBelt, BT_Cloth},
	{"suit trousers", MakeSuitTrousers, MarkBelt, BT_Cloth},
	{"shorts", MakeShorts, MarkShorts, BT_Skin},
	{"skirt", MakePlainSkirt, MarkSkirt, BT_Skin},
	{"work trousers", MakeWorkTrousers, MarkWorkTrousers, BT_Cloth},
	{"tight trousers", MakeTightTrousers, MarkTightTrousers, BT_Cloth},
	{"mesh leggings", MakeMeshLeggings, MarkMeshLeggings, BT_Skin},
	{"strapped trousers", MakeStrappedTrousers, MarkStrappedTrousers, BT_Cloth},
	{"towel", MakeTowel, MarkTowel, BT_Skin},
	{"bare", MakeBare, NULL, BT_Skin},

	//Only ever worn with the top that has the same name.
	{"coat", MakeCoat, MarkCoat, BT_Under},
	{"dress", MakeDress, MarkDress, BT_Skin},
	{"robe", MakeRobe, MarkRobe, BT_Under},
	{"boiler suit", MakeBoilerSuit, MarkBoilerSuit, BT_Cloth},
	{"armour", MakeArmour, MarkArmour, BT_Cloth},
	{"prison overalls", MakePrisonOveralls, MarkPrisonOveralls, BT_Cloth},
	{"warder uniform", MakeWarderUniform, NULL, BT_Cloth},
	{"enforcer armour", MakeArmour, MarkArmour, BT_Cloth},
};


const SWardrobe	gsMiddles = {"Middle", gasMiddles, NUM_STYLES(gasMiddles), NUM_STYLES(gasMiddles)};

