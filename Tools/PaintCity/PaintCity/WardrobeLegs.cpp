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


//A boot, from how far down the shin it starts, and its sole.
struct SBootCut
{
	float64	fHigh;
	float64	fTop;		//Radii.
	float64	fAnkle;
	float64	fSole;
	uint8	uiFoot;
};


//////////////////////////////////////////////////////////////////////////
//
// From the knees down. The shin is whatever the middle says is on it.
//
//////////////////////////////////////////////////////////////////////////
static void MakeLegs(CFigure* pcFigure, const SWearer* psWearer, const SBootCut& sCut, float64 fKnee, float64 fShin)
{
	const SLegJoints*	psLeg;
	uint16				uiSide;
	int32				iSide;

	for (iSide = 0; iSide < FIGURE_SIDES; iSide++)
	{
		psLeg = &psWearer->psLegs->asSides[iSide];
		uiSide = gauiSideBones[iSide];
		pcFigure->Limb(psLeg->sKnee, psLeg->sAnkle, fKnee, fShin, BT_Shin, uiSide | BB_Shin);
		if (sCut.fHigh < 1)
		{
			pcFigure->Limb(Mix(psLeg->sKnee, psLeg->sAnkle, sCut.fHigh), psLeg->sAnkle, sCut.fTop, sCut.fAnkle, sCut.uiFoot, uiSide | BB_Boot);
		}
		pcFigure->Limb(psLeg->sHeel, psLeg->sToe, sCut.fSole + .02, sCut.fSole - .03, sCut.uiFoot, uiSide | BB_Foot);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeHeavyBoots(CFigure* pcFigure, const SWearer* psWearer)
{
	MakeLegs(pcFigure, psWearer, {.52, .37, .35, .28, BT_Dark}, .33, .25);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeTrainers(CFigure* pcFigure, const SWearer* psWearer)
{
	MakeLegs(pcFigure, psWearer, {.90, .24, .22, .25, BT_Trim}, .33, .25);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeShoes(CFigure* pcFigure, const SWearer* psWearer)
{
	MakeLegs(pcFigure, psWearer, {.93, .22, .21, .21, BT_Dark}, .33, .25);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeStrappedBoots(CFigure* pcFigure, const SWearer* psWearer)
{
	MakeLegs(pcFigure, psWearer, {.12, .37, .33, .27, BT_Dark}, .33, .25);
}


//////////////////////////////////////////////////////////////////////////
//
// And sandals, which are marks on them.
//
//////////////////////////////////////////////////////////////////////////
static void MakeBareFeet(CFigure* pcFigure, const SWearer* psWearer)
{
	MakeLegs(pcFigure, psWearer, {1.1, 0, 0, .20, BT_Skin}, .31, .23);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeArmour(CFigure* pcFigure, const SWearer* psWearer)
{
	MakeLegs(pcFigure, psWearer, {.06, .40, .37, .29, BT_Cloth}, .33, .25);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static uint8 MarkStrappedBoots(const SWearer* psWearer, const SFigurePoint* psPoint)
{
	float64	f;

	f = PyMod(psPoint->fAlong * 2.6, 1);
	return ((GetBonePart(psPoint->uiBone) == BB_Boot) && (.25 < f) && (f < .55)) ? BT_Metal : BT_None;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static uint8 MarkTrainers(const SWearer* psWearer, const SFigurePoint* psPoint)
{
	return ((GetBonePart(psPoint->uiBone) == BB_Foot) && (psPoint->n.z < -.1)) ? BT_Dark : BT_None;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static uint8 MarkSandals(const SWearer* psWearer, const SFigurePoint* psPoint)
{
	return ((GetBonePart(psPoint->uiBone) == BB_Foot) && ((psPoint->n.z < 0) || ((.45 < psPoint->fAlong) && (psPoint->fAlong < .65)))) ? BT_Dark : BT_None;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static uint8 MarkArmour(const SWearer* psWearer, const SFigurePoint* psPoint)
{
	if ((GetBonePart(psPoint->uiBone) == BB_Boot) && (.10 < psPoint->fAlong) && (psPoint->fAlong < .26))
	{
		return BT_Light;
	}
	return (GetBonePart(psPoint->uiBone) == BB_Foot) ? BT_Dark : BT_None;
}


static const SGarment	gasLegsWorn[] =
{
	{"heavy boots", MakeHeavyBoots, NULL},
	{"trainers", MakeTrainers, MarkTrainers},
	{"shoes", MakeShoes, NULL},
	{"strapped boots", MakeStrappedBoots, MarkStrappedBoots},
	{"sandals", MakeBareFeet, MarkSandals},
	{"bare", MakeBareFeet, NULL},
	{"armour", MakeArmour, MarkArmour},
};


const SWardrobe	gsLegsWorn = {"Legs", gasLegsWorn, NUM_STYLES(gasLegsWorn), NUM_STYLES(gasLegsWorn)};

