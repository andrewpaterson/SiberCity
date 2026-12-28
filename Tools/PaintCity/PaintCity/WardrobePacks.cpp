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


#define PACK_BACK		-(.46 + .34)	//How far behind the spine a pack's front is.
#define BOX_ROWS		14
#define BOX_ACROSS		10
#define BOX_DEEP		4
#define BLANKET_ROWS	26
#define BLANKET_ACROSS	8
#define NUM_STYLES(as)	((int32)(sizeof(as) / sizeof(SGarment)))


//A box on the trunk: how far up it, how far out of its front, and half how wide.
struct SPackBox
{
	float64	fLow;
	float64	fHigh;
	float64	fNear;
	float64	fFar;
	float64	fHalf;
	uint8	uiTag;
	float64	fRadius;
	uint16	uiBone;
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static SFloat64Vec3 GetOnTrunk(const SWearer* psWearer, float64 fUp, float64 fForward, float64 y)
{
	return Sum(psWearer->psArms->GetTrunk(fUp, fForward), Vec(0, y, 0));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeBox(CFigure* pcFigure, const SWearer* psWearer, const SPackBox& sBox)
{
	const float64	afForward[BOX_DEEP] = {sBox.fNear, (sBox.fNear * 2 + sBox.fFar) / 3, (sBox.fNear + sBox.fFar * 2) / 3, sBox.fFar};
	float64			t;
	int32			iRow;
	int32			i;
	int32			j;

	for (iRow = 0; iRow <= BOX_ROWS; iRow++)
	{
		t = sBox.fLow + (sBox.fHigh - sBox.fLow) * iRow / BOX_ROWS;
		for (i = 0; i <= BOX_ACROSS; i++)
		{
			for (j = 0; j < BOX_DEEP; j++)
			{
				pcFigure->Ball(GetOnTrunk(psWearer, t, afForward[j], sBox.fHalf * (i / 5.0 - 1)), sBox.fRadius, sBox.uiTag, sBox.uiBone, (t - sBox.fLow) / (sBox.fHigh - sBox.fLow));
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeRucksack(CFigure* pcFigure, const SWearer* psWearer)
{
	MakeBox(pcFigure, psWearer, {.28, .92, PACK_BACK + .18, PACK_BACK - .20, .46, BT_Cloth, .22, BB_Pack});
	MakeBox(pcFigure, psWearer, {.32, .50, PACK_BACK - .30, PACK_BACK - .40, .30, BT_Cloth, .16, BB_Pocket});
	pcFigure->Limb(GetOnTrunk(psWearer, .98, PACK_BACK, -.5), GetOnTrunk(psWearer, .98, PACK_BACK, .5), .20, .20, BT_Trim, BB_Roll);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static uint8 MarkRucksack(const SWearer* psWearer, const SFigurePoint* psPoint)
{
	return ((psPoint->uiBone == BB_Pack) && (.62 < psPoint->fAlong) && (psPoint->fAlong < .72)) ? BT_Dark : BT_None;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeRadioPack(CFigure* pcFigure, const SWearer* psWearer)
{
	MakeBox(pcFigure, psWearer, {.34, .94, PACK_BACK + .20, PACK_BACK - .16, .44, BT_Metal, .16, BB_Pack});
	pcFigure->Limb(GetOnTrunk(psWearer, .9, PACK_BACK, -.42), GetOnTrunk(psWearer, 1.62, PACK_BACK - .10, -.46), .06, .045, BT_Dark, BB_Aerial);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static uint8 MarkRadioPack(const SWearer* psWearer, const SFigurePoint* psPoint)
{
	if (psPoint->uiBone != BB_Pack)
	{
		return BT_None;
	}
	if ((psPoint->n.x < -.6) && (.60 < psPoint->fAlong) && (psPoint->fAlong < .84) && (fabs(psPoint->p.y) < .30))
	{
		return (psPoint->p.y > .05) ? BT_Light : BT_Dark;
	}
	return ((psPoint->n.x < -.5) && (.20 < psPoint->fAlong) && (psPoint->fAlong < .40)) ? BT_Dark : BT_None;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeCouriersBox(CFigure* pcFigure, const SWearer* psWearer)
{
	MakeBox(pcFigure, psWearer, {.26, 1.06, PACK_BACK + .20, PACK_BACK - .56, .58, BT_Cloth, .14, BB_Pack});
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static uint8 MarkCouriersBox(const SWearer* psWearer, const SFigurePoint* psPoint)
{
	return ((psPoint->uiBone == BB_Pack) && (.44 < psPoint->fAlong) && (psPoint->fAlong < .60)) ? BT_Light : BT_None;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeToolRoll(CFigure* pcFigure, const SWearer* psWearer)
{
	pcFigure->Limb(GetOnTrunk(psWearer, .18, PACK_BACK + .24, -.72), GetOnTrunk(psWearer, .30, PACK_BACK + .24, .72), .25, .25, BT_Cloth, BB_Roll);
	pcFigure->Limb(GetOnTrunk(psWearer, .2, -.2, -.8), GetOnTrunk(psWearer, .95, .46, .55), .06, .06, BT_Dark, BB_Strap);
	pcFigure->Limb(GetOnTrunk(psWearer, .3, PACK_BACK + .2, .62), GetOnTrunk(psWearer, .62, PACK_BACK + .2, .80), .07, .07, BT_Metal, BB_Spanner);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static uint8 MarkToolRoll(const SWearer* psWearer, const SFigurePoint* psPoint)
{
	return ((psPoint->uiBone == BB_Roll) && (PyMod(psPoint->fAlong * 4, 1) < .22)) ? BT_Dark : BT_None;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeBabySling(CFigure* pcFigure, const SWearer* psWearer)
{
	const SFigureArms*	psArms;
	int32				y;

	psArms = psWearer->psArms;
	const SSlab	asSling[] = {{psArms->GetTrunk(.30, .62), .34, .30}, {psArms->GetTrunk(.62, .66), .30, .28}};
	pcFigure->Slabs(asSling, 2, BT_Cloth, BB_Sling);
	pcFigure->Ball(Sum(psArms->GetTrunk(.80, .66), Vec(0, .06, 0)), .27, BT_Skin, BB_Baby);
	for (y = -1; y <= 1; y += 2)
	{
		pcFigure->Limb(GetOnTrunk(psWearer, .5, .5, y * .4), GetOnTrunk(psWearer, .98, .1, y * .62), .09, .09, BT_Cloth, BB_Strap);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static uint8 MarkBabySling(const SWearer* psWearer, const SFigurePoint* psPoint)
{
	return ((psPoint->uiBone == BB_Baby) && (psPoint->n.z > .5)) ? BT_Trim : BT_None;
}


//////////////////////////////////////////////////////////////////////////
//
// Over someone who's lying down.
//
//////////////////////////////////////////////////////////////////////////
static void MakeBlanket(CFigure* pcFigure, const SWearer* psWearer)
{
	float64	x;
	float64	fWide;
	int32	i;
	int32	j;

	for (i = 0; i < BLANKET_ROWS; i++)
	{
		x = (-.9 + i * .19) * psWearer->psBuild->GetHip() / 3.84;
		fWide = ((i < 12) ? .82 : .70) * pow(psWearer->psBuild->fShoulders / 1.12, .5);
		for (j = 0; j <= BLANKET_ACROSS; j++)
		{
			pcFigure->Ball(Vec(x, fWide * (j / 4.0 - 1), .42), .34 + .12 * (1 - fabs(j / 4.0 - 1)), BT_Cloth, BB_Blanket, i / 25.0);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static uint8 MarkBlanket(const SWearer* psWearer, const SFigurePoint* psPoint)
{
	return (psPoint->fAlong < .10) ? BT_Trim : BT_None;
}


static const SGarment	gasPacks[] =
{
	{"rucksack", MakeRucksack, MarkRucksack},
	{"radio pack", MakeRadioPack, MarkRadioPack},
	{"courier's box", MakeCouriersBox, MarkCouriersBox},
	{"tool roll", MakeToolRoll, MarkToolRoll},
	{"baby sling", MakeBabySling, MarkBabySling},
	{"blanket", MakeBlanket, MarkBlanket},
};


const SWardrobe	gsPacks = {"Pack", gasPacks, NUM_STYLES(gasPacks), NUM_STYLES(gasPacks)};

