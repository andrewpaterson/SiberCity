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
#include <stdio.h>
#include "SiberCityLib/CityNumbers.h"
#include "SiberCityLib/PersonThings.h"
#include "PaintingFiles.h"
#include "PeopleSheets.h"
#include "PaintedFigure.h"
#include "PeopleGuides.h"
#include "PythonMath.h"
#include "Sheet.h"


#define THING_LEFT		14
#define THING_UP		18
#define THING_WIDE		28
#define THING_HIGH		28
#define THING_SHEETS	5
#define THINGS_ON_SHEET	4
#define THING_CELL		32			//On what's painted, and 64 high, with those from behind under those from in front.
#define THING_CELL_HIGH	64
#define THING_ACROSS	2			//Where a model's corner is in its cell.
#define THING_DOWN		18
#define PILE_SHEET		2			//The pile of clothes was painted large, beside itself small.
#define PILE_LEFT		30
#define PILE_LESS		5
#define PILE_LEAST		12
#define SHRINK_SAMPLES	4
#define CRATE_DEEP		.44			//From its middle to its front, to its side, and from its bottom to its top.
#define CRATE_HALF		.64
#define CRATE_HIGH		.92
#define CRATE_EDGE		.09
#define PAN_SIDES		14
#define PAN_MIDDLE		1.22			//From the hand.
#define PAN_WIDE		.66
#define ARC_FORWARD		1.02			//From the hands: see gaiArcAcross in PeoplePictures.cpp.
#define ARC_UP			-.42
#define MASK_ROWS		9
#define MASK_SIDES		5
#define MASK_ROUND		1.15			//How far round the face it goes, each way.
#define MASK_WIDE		.80
#define MASK_HIGH		.70
#define MASK_LOW		.64
#define MASK_HINGE		.05
#define MASK_RAISED		.42				//How much higher it is when it's turned up, clear of the eyes.
#define MASK_BAND		16


//What people carry, and what lies about.  What's carried hangs from where the hands are, and what lies about from the ground it's on.
struct SThingModel
{
	const char*	szName;
	void		(*fMake)(CFigure* pcFigure);
	SPaint		asColours[BT_Max];		//By EBodyTag.
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeBundle(CFigure* pcFigure, const SFloat64Vec3& sHead, const SFloat64Vec3& sFrom, const SFloat64Vec3& sTo)
{
	pcFigure->Limb(sFrom, sTo, .40, .34, BT_Cloth);
	pcFigure->Ball(sHead, .38, BT_Skin);
	pcFigure->Ball(Vec(sHead.x - .10, sHead.y * 1.10, sHead.z + .10), .36, BT_Hair);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeBabyHeld(CFigure* pcFigure)
{
	MakeBundle(pcFigure, Vec(.05, -.72, .30), Vec(.05, -.30, .12), Vec(.05, .62, .06));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeBabyLying(CFigure* pcFigure)
{
	MakeBundle(pcFigure, Vec(-.78, 0, .40), Vec(-.25, 0, .34), Vec(.75, 0, .30));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeFood(CFigure* pcFigure)
{
	const SSlab	asBox[] = {{Vec(0, -.22, .12), .22, .20}, {Vec(0, -.22, .62), .22, .20}};

	pcFigure->Slabs(asBox, 2, BT_Trim);
	pcFigure->Limb(Vec(.05, .34, .14), Vec(.05, .34, .46), .19, .19, BT_Metal);
	pcFigure->Ball(Vec(.05, .34, .60), .12, BT_Light);
}


//////////////////////////////////////////////////////////////////////////
//
// On a plate.
//
//////////////////////////////////////////////////////////////////////////
static void MakeMeal(CFigure* pcFigure)
{
	float64	x;
	float64	y;
	int32	i;
	int32	j;

	for (i = -6; i <= 6; i++)
	{
		for (j = -6; j <= 6; j++)
		{
			x = i * .52 / 6;
			y = j * .52 / 6;
			if (x * x + y * y <= .52 * .52)
			{
				pcFigure->Ball(Vec(x, y, .10), .09, BT_Light);
			}
		}
	}
	pcFigure->Ball(Vec(.05, .12, .22), .24, BT_Trim);
	pcFigure->Ball(Vec(-.10, -.18, .20), .22, BT_Metal);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeBag(CFigure* pcFigure)
{
	const SSlab	asBag[] = {{Vec(0, 0, .10), .46, .26}, {Vec(0, 0, .85), .50, .28}};

	pcFigure->Slabs(asBag, 2, BT_Cloth);
	pcFigure->Ball(Vec(.05, -.22, 1.10), .20, BT_Metal);
	pcFigure->Ball(Vec(.02, .18, 1.08), .18, BT_Trim);
	pcFigure->Limb(Vec(0, -.38, 1.0), Vec(0, .38, 1.0), .05, .05, BT_Dark);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeRubbish(CFigure* pcFigure)
{
	pcFigure->Ball(Vec(.1, .30, .16), .20, BT_Light);
	pcFigure->Ball(Vec(-.25, -.15, .14), .18, BT_Trim);
	pcFigure->Ball(Vec(.30, -.28, .10), .13, BT_Metal);
	pcFigure->Limb(Vec(-.35, .25, .08), Vec(-.05, .55, .08), .09, .09, BT_Dark);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeSack(CFigure* pcFigure)
{
	const SSlab	asSack[] = {{Vec(0, 0, .34), .62, .42}, {Vec(0, 0, .85), .46, .36}};

	pcFigure->Slabs(asSack, 2, BT_Dark);
	pcFigure->Ball(Vec(0, 0, 1.28), .15, BT_Dark);
	pcFigure->Ball(Vec(.05, .10, 1.42), .10, BT_Dark);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeWashing(CFigure* pcFigure)
{
	pcFigure->Ball(Vec(0, -.30, .28), .34, BT_Cloth);
	pcFigure->Ball(Vec(.1, .28, .26), .33, BT_Trim);
	pcFigure->Ball(Vec(-.12, .05, .50), .30, BT_Light);
	pcFigure->Ball(Vec(.32, .02, .22), .24, BT_Metal);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeDrink(CFigure* pcFigure)
{
	pcFigure->Limb(Vec(.10, .10, .06), Vec(.10, .10, .46), .20, .22, BT_Light);
	pcFigure->Limb(Vec(.10, .10, .62), Vec(.10, .10, .66), .23, .23, BT_Metal);
	pcFigure->Limb(Vec(.10, .10, -.06), Vec(.10, .10, -.02), .22, .22, BT_Dark);
}


//////////////////////////////////////////////////////////////////////////
//
// A steel case with ribbed sides, a frame along its edges and a tag at each end.
//
//////////////////////////////////////////////////////////////////////////
static void MakeCrate(CFigure* pcFigure)
{
	float64	x;
	float64	y;
	float64	z;
	int32	i;
	int32	j;

	for (i = 0; i <= 6; i++)
	{
		z = CRATE_EDGE + i * (CRATE_HIGH - CRATE_EDGE * 2) / 6;
		for (j = 0; j <= 8; j++)
		{
			x = -CRATE_DEEP + j * CRATE_DEEP / 4;
			pcFigure->Limb(Vec(x, -CRATE_HALF, z), Vec(x, CRATE_HALF, z), CRATE_EDGE, CRATE_EDGE, (uint8)((i % 3 == 1) ? BT_Dark : BT_Cloth));
		}
	}
	for (i = -1; i <= 1; i += 2)
	{
		x = i * (CRATE_DEEP + .02);
		for (j = -1; j <= 1; j += 2)
		{
			y = j * (CRATE_HALF + .02);
			pcFigure->Limb(Vec(x, y, .04), Vec(x, y, CRATE_HIGH - .12), .07, .07, BT_Metal);
			z = (j < 0) ? .04 : CRATE_HIGH;
			pcFigure->Limb(Vec(x, -CRATE_HALF + .12, z), Vec(x, CRATE_HALF, z), .07, .07, BT_Metal);
			pcFigure->Limb(Vec(-CRATE_DEEP + .12, i * CRATE_HALF, z), Vec(CRATE_DEEP, i * CRATE_HALF, z), .07, .07, BT_Metal);
		}
		pcFigure->Ball(Vec(i * (CRATE_DEEP + .06), .26, .50), .12, BT_Trim);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// From the hand, along its handle, whose head's across that.
//
//////////////////////////////////////////////////////////////////////////
static void MakeHammer(CFigure* pcFigure, const SFloat64Vec3& sAlong, const SFloat64Vec3& sAcross)
{
	pcFigure->Limb(Scale(sAlong, -.18), Scale(sAlong, 1.10), .09, .09, BT_Cloth);
	pcFigure->Limb(Sum(Scale(sAlong, 1.18), Scale(sAcross, -.40)), Sum(Scale(sAlong, 1.18), Scale(sAcross, .38)), .19, .22, BT_Metal);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeHammerUp(CFigure* pcFigure)
{
	MakeHammer(pcFigure, Vec(-.17, 0, .98), Vec(.98, 0, .17));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeHammerHalf(CFigure* pcFigure)
{
	MakeHammer(pcFigure, Vec(.64, 0, .77), Vec(.77, 0, -.64));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeHammerDown(CFigure* pcFigure)
{
	MakeHammer(pcFigure, Vec(.98, 0, -.17), Vec(-.17, 0, -.98));
}


//////////////////////////////////////////////////////////////////////////
//
// A steel pan on a handle.
//
//////////////////////////////////////////////////////////////////////////
static void MakePan(CFigure* pcFigure)
{
	float64	a;
	int32	i;

	pcFigure->Limb(Vec(-.05, 0, 0), Vec(.62, 0, .06), .09, .09, BT_Dark);
	for (i = 0; i < PAN_SIDES; i++)
	{
		a = i * 2 * FIGURE_PI / PAN_SIDES;
		pcFigure->Limb(Vec(PAN_MIDDLE + cos(a) * .30, sin(a) * .30, -.16), Vec(PAN_MIDDLE + cos(a) * PAN_WIDE, sin(a) * PAN_WIDE, .16), .12, .08, BT_Metal);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeFullPan(CFigure* pcFigure)
{
	float64	a;
	int32	i;

	MakePan(pcFigure);
	for (i = 0; i < PAN_SIDES; i++)
	{
		a = i * 2 * FIGURE_PI / PAN_SIDES;
		pcFigure->Ball(Vec(PAN_MIDDLE + cos(a) * .28, sin(a) * .28, .14), .13, (uint8)((i % 3 == 0) ? BT_Trim : BT_Light));
	}
	pcFigure->Ball(Vec(PAN_MIDDLE, 0, .20), .15, BT_Light);
}


//////////////////////////////////////////////////////////////////////////
//
// With what's in it in the air.
//
//////////////////////////////////////////////////////////////////////////
static void MakeTossedPan(CFigure* pcFigure)
{
	MakePan(pcFigure);
	pcFigure->Ball(Vec(PAN_MIDDLE - .05, .05, .70), .20, BT_Light);
	pcFigure->Ball(Vec(PAN_MIDDLE + .12, -.16, .95), .19, BT_Light);
	pcFigure->Ball(Vec(PAN_MIDDLE - .08, .12, 1.22), .14, BT_Trim);
	pcFigure->Ball(Vec(PAN_MIDDLE + .18, .26, .78), .11, BT_Trim);
	pcFigure->Ball(Vec(PAN_MIDDLE, 0, .22), .15, BT_Light);
}


//////////////////////////////////////////////////////////////////////////
//
// With paper on it, tipped towards whoever has it.
//
//////////////////////////////////////////////////////////////////////////
static void MakeBoard(CFigure* pcFigure)
{
	float64	t;
	int32	i;

	for (i = 0; i <= 8; i++)
	{
		t = i / 8.0;
		pcFigure->Limb(Vec(.02 + t * .86, -.46, .04 + t * .40), Vec(.02 + t * .86, .46, .04 + t * .40), .08, .08, BT_Cloth);
		pcFigure->Limb(Vec(.02 + t * .72, -.34, .14 + t * .34), Vec(.02 + t * .72, .34, .14 + t * .34), .07, .07, BT_Light);
	}
	pcFigure->Limb(Vec(.84, -.14, .54), Vec(.84, .14, .54), .10, .10, BT_Metal);
}


//////////////////////////////////////////////////////////////////////////
//
// A duster, flat under the hand, with a hem.
//
//////////////////////////////////////////////////////////////////////////
static void MakeCloth(CFigure* pcFigure)
{
	float64	x;
	float64	y;
	int32	i;
	int32	j;

	for (i = -2; i <= 2; i++)
	{
		for (j = -3; j <= 3; j++)
		{
			x = .12 + i * .20;
			y = j * .20 + ((i % 2 != 0) ? .05 : 0);
			pcFigure->Ball(Vec(x, y, -.20 + ((abs(i) + abs(j)) % 2) * .05), .17, (uint8)(((i == -2) || (j == 3)) ? BT_Trim : BT_Light));
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeParcel(CFigure* pcFigure)
{
	float64	x;
	float64	z;
	int32	i;
	int32	j;
	bool	bEdge;

	for (i = 0; i <= 9; i++)
	{
		z = -.10 + i * .09;
		for (j = 0; j <= 9; j++)
		{
			x = -.20 + j * .10;
			bEdge = ((i == 0) || (i == 9)) && ((j == 0) || (j == 9));
			pcFigure->Limb(Vec(x, -.50, z), Vec(x, .50, z), .06, .06, bEdge ? BT_Dark : BT_Cloth);
		}
		pcFigure->Limb(Vec(.72, -.05, z), Vec(.72, .05, z), .06, .06, BT_Trim);
		pcFigure->Limb(Vec(-.22, -.05, z), Vec(-.22, .05, z), .06, .06, BT_Trim);
		for (j = -1; j <= 1; j += 2)
		{
			pcFigure->Ball(Vec(.71, j * .52, z), .06, BT_Dark);
			pcFigure->Ball(Vec(-.21, j * .52, z), .06, BT_Dark);
		}
	}
	pcFigure->Limb(Vec(-.20, 0, .74), Vec(.70, 0, .74), .07, .07, BT_Trim);
}


//////////////////////////////////////////////////////////////////////////
//
// A welder's, for both hands, with a guard and its hose going down behind it.
//
//////////////////////////////////////////////////////////////////////////
static void MakeTorch(CFigure* pcFigure)
{
	pcFigure->Limb(Vec(-.42, 0, .24), Vec(.30, 0, .04), .17, .16, BT_Cloth);
	pcFigure->Limb(Vec(.30, -.16, .10), Vec(.30, .16, .10), .15, .15, BT_Dark);
	pcFigure->Limb(Vec(.36, 0, .02), Vec(.86, 0, -.30), .13, .10, BT_Metal);
	pcFigure->Limb(Vec(-.42, 0, .24), Vec(-.66, .06, -.20), .09, .09, BT_Dark);
	pcFigure->Limb(Vec(-.66, .06, -.20), Vec(-.52, .12, -.90), .09, .09, BT_Dark);
}


//////////////////////////////////////////////////////////////////////////
//
// What's at the end of it when it's lit: how big the arc is, and where its sparks fly and fall.
//
//////////////////////////////////////////////////////////////////////////
static void MakeArc(CFigure* pcFigure, float64 fSize, const SFloat64Vec3* asSparks, int32 iSparks)
{
	SFloat64Vec3	sTip;
	int32			i;

	sTip = Vec(ARC_FORWARD, 0, ARC_UP);
	pcFigure->Ball(sTip, fSize, BT_Skin);
	for (i = -1; i <= 1; i += 2)
	{
		pcFigure->Limb(sTip, Sum(sTip, Vec(0, 0, i * fSize * 1.7)), .10, .09, BT_Skin);
		pcFigure->Limb(sTip, Sum(sTip, Vec(-i * fSize * 1.2, i * fSize * 1.2, 0)), .10, .09, BT_Skin);
	}
	pcFigure->Ball(Sum(sTip, Vec(fSize * .5, 0, fSize * .3)), fSize * .72, BT_Light);
	for (i = 0; i < iSparks; i++)
	{
		pcFigure->Ball(Sum(sTip, Scale(asSparks[i], .62)), .11, BT_Hair);
		pcFigure->Limb(Sum(sTip, Scale(asSparks[i], .88)), Sum(sTip, asSparks[i]), .10, .11, BT_Trim);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeArcLit(CFigure* pcFigure)
{
	const SFloat64Vec3	asSparks[] = {{.56, .60, .30}, {.38, -.85, -.06}, {.07, .66, -.17}, {.46, -.29, -.38}, {-.30, .72, .50}, {.29, .09, -.32}, {.26, -.74, -.68}};

	MakeArc(pcFigure, .32, asSparks, 7);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeArcBright(CFigure* pcFigure)
{
	const SFloat64Vec3	asSparks[] = {{.60, .57, .38}, {.29, -.65, .41}, {.69, -.09, .09}, {-.07, .69, -.12}, {.12, -.42, -.53}, {.15, .18, -.26}, {-.29, -.60, .43}, {.35, .29, -.12}, {.52, -.56, -.24}};

	MakeArc(pcFigure, .38, asSparks, 9);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeArcDim(CFigure* pcFigure)
{
	const SFloat64Vec3	asSparks[] = {{.40, -.37, -.45}, {.09, .33, -.27}, {.28, .12, -.28}, {.10, -.96, -.60}};

	MakeArc(pcFigure, .22, asSparks, 4);
}


//////////////////////////////////////////////////////////////////////////
//
// A welder's, from the middle of the head: a curved plate from the brow to the chin with a window in it, on a band.  It's
// turned up over the brow by fUp, and is fRaised higher.
//
//////////////////////////////////////////////////////////////////////////
static void MakeMask(CFigure* pcFigure, float64 fUp, float64 fRaised)
{
	SFloat64Vec3	sAt;
	float64			a;
	float64			x;
	float64			y;
	float64			z;
	int32			i;
	int32			j;
	bool			bWindow;

	for (i = 0; i < MASK_ROWS; i++)
	{
		for (j = -MASK_SIDES; j <= MASK_SIDES; j++)
		{
			a = j * MASK_ROUND / MASK_SIDES;
			z = MASK_HIGH - i * (MASK_HIGH + MASK_LOW) / (MASK_ROWS - 1);
			bWindow = ((i == 2) || (i == 3)) && (abs(j) <= 2);
			x = MASK_WIDE * cos(a) - PyGreater(0, -z - .30) * .35 + (bWindow ? .10 : 0);		//In at the chin.
			y = MASK_WIDE * sin(a);
			z -= MASK_HINGE;
			sAt = Vec(x * cos(fUp) - z * sin(fUp), y, MASK_HINGE + fRaised + x * sin(fUp) + z * cos(fUp));
			pcFigure->Ball(sAt, .15, (uint8)(bWindow ? BT_Light : (((i == 0) || (i == MASK_ROWS - 1)) ? BT_Metal : BT_Dark)));
		}
	}
	for (j = 0; j < MASK_BAND; j++)
	{
		a = MASK_ROUND + j * (2 * FIGURE_PI - 2 * MASK_ROUND) / MASK_BAND;
		pcFigure->Ball(Vec(MASK_WIDE * cos(a), MASK_WIDE * sin(a), .10), .10, BT_Cloth);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeMaskDown(CFigure* pcFigure)
{
	MakeMask(pcFigure, 0, 0);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeMaskUp(CFigure* pcFigure)
{
	MakeMask(pcFigure, PyRadians(96), MASK_RAISED);
}


//////////////////////////////////////////////////////////////////////////
//
// Tipped, to pour.
//
//////////////////////////////////////////////////////////////////////////
static void MakeBottle(CFigure* pcFigure)
{
	pcFigure->Limb(Vec(-.10, 0, .36), Vec(.56, 0, .16), .21, .21, BT_Cloth);
	pcFigure->Limb(Vec(.56, 0, .16), Vec(.94, 0, .04), .11, .09, BT_Metal);
	pcFigure->Limb(Vec(.14, 0, .29), Vec(.34, 0, .23), .23, .23, BT_Trim);
	pcFigure->Limb(Vec(1.04, 0, -.06), Vec(1.06, 0, -.56), .06, .06, BT_Light);
}


//////////////////////////////////////////////////////////////////////////
//
// Canvas, full of coins and notes, tied at its neck and with a bank's band round it.
//
//////////////////////////////////////////////////////////////////////////
static void MakeCashBag(CFigure* pcFigure)
{
	const SSlab	asLow[] = {{Vec(0, 0, .06), .50, .36}, {Vec(0, 0, .42), .54, .40}};
	const SSlab	asBand[] = {{Vec(0, 0, .46), .56, .42}, {Vec(0, 0, .60), .55, .41}};
	const SSlab	asHigh[] = {{Vec(0, 0, .64), .52, .38}, {Vec(0, 0, .92), .26, .20}};

	pcFigure->Slabs(asLow, 2, BT_Cloth);
	pcFigure->Slabs(asBand, 2, BT_Trim);
	pcFigure->Slabs(asHigh, 2, BT_Cloth);
	pcFigure->Ball(Vec(0, 0, .98), .13, BT_Dark);
	pcFigure->Ball(Vec(.03, .04, 1.14), .17, BT_Cloth);
}


//////////////////////////////////////////////////////////////////////////
//
// Shut, with its band round it, as it is when it's put down.
//
//////////////////////////////////////////////////////////////////////////
static void MakeCarriedMedicBag(CFigure* pcFigure)
{
	const SSlab	asLow[] = {{Vec(0, 0, .06), .56, .28}, {Vec(0, 0, .34), .56, .28}};
	const SSlab	asBand[] = {{Vec(0, 0, .42), .58, .30}, {Vec(0, 0, .52), .58, .30}};
	const SSlab	asHigh[] = {{Vec(0, 0, .60), .56, .28}, {Vec(0, 0, .80), .50, .24}};

	pcFigure->Slabs(asLow, 2, BT_Cloth);
	pcFigure->Slabs(asBand, 2, BT_Trim);
	pcFigure->Slabs(asHigh, 2, BT_Cloth);
	pcFigure->Limb(Vec(0, -.24, .92), Vec(0, -.16, 1.1), .06, .06, BT_Dark);
	pcFigure->Limb(Vec(0, -.16, 1.1), Vec(0, .16, 1.1), .06, .06, BT_Dark);
	pcFigure->Limb(Vec(0, .16, 1.1), Vec(0, .24, .92), .06, .06, BT_Dark);
}


//////////////////////////////////////////////////////////////////////////
//
// A basketball.
//
//////////////////////////////////////////////////////////////////////////
static void MakeBall(CFigure* pcFigure)
{
	pcFigure->Ball(Vec(0, 0, .30), .32, BT_Trim);
	pcFigure->Ball(Vec(.20, -.16, .30), .10, BT_Dark);
	pcFigure->Ball(Vec(-.18, .20, .38), .10, BT_Dark);
}


//////////////////////////////////////////////////////////////////////////
//
// A courier's: stiff board with a lid, its handle folded up, and a noodle bar's stripe round it.
//
//////////////////////////////////////////////////////////////////////////
static void MakeFoodBox(CFigure* pcFigure)
{
	float64	x;
	float64	z;
	int32	i;
	int32	j;

	for (i = 0; i <= 6; i++)
	{
		z = -.12 + i * .10;
		for (j = 0; j <= 7; j++)
		{
			x = -.16 + j * .10;
			pcFigure->Limb(Vec(x, -.42, z), Vec(x, .42, z), .06, .06, (i == 6) ? BT_Trim : ((i == 3) ? BT_Light : BT_Cloth));
		}
	}
	pcFigure->Limb(Vec(.18, -.24, .50), Vec(.18, -.14, .74), .06, .06, BT_Dark);
	pcFigure->Limb(Vec(.18, .24, .50), Vec(.18, .14, .74), .06, .06, BT_Dark);
	pcFigure->Limb(Vec(.18, -.14, .74), Vec(.18, .14, .74), .06, .06, BT_Dark);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeToyBall(CFigure* pcFigure)
{
	int32	i;

	pcFigure->Ball(Vec(.20, 0, .10), .36, BT_Cloth);
	for (i = 0; i < 12; i++)
	{
		pcFigure->Ball(Vec(.20 + cos(i * .5236) * .30, sin(i * .5236) * .30, .10 + cos(i * .5236) * .12), .12, BT_Trim);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeToyDoll(CFigure* pcFigure)
{
	pcFigure->Limb(Vec(.20, 0, -.10), Vec(.20, 0, .34), .30, .14, BT_Cloth);
	pcFigure->Limb(Vec(.20, -.32, .30), Vec(.20, .32, .30), .08, .08, BT_Skin);
	pcFigure->Ball(Vec(.20, 0, .60), .22, BT_Skin);
	pcFigure->Ball(Vec(.12, 0, .70), .22, BT_Hair);
	pcFigure->Limb(Vec(.22, -.10, -.36), Vec(.22, -.10, -.10), .08, .08, BT_Trim);
	pcFigure->Limb(Vec(.22, .10, -.36), Vec(.22, .10, -.10), .08, .08, BT_Trim);
}


//////////////////////////////////////////////////////////////////////////
//
// Of tin, with a light in its chest and a key in its back.
//
//////////////////////////////////////////////////////////////////////////
static void MakeToyRobot(CFigure* pcFigure)
{
	const SSlab	asBody[] = {{Vec(.20, 0, .0), .18, .26}, {Vec(.20, 0, .38), .18, .26}};
	const SSlab	asHead[] = {{Vec(.20, 0, .48), .14, .17}, {Vec(.20, 0, .76), .14, .17}};

	pcFigure->Slabs(asBody, 2, BT_Cloth);
	pcFigure->Slabs(asHead, 2, BT_Metal);
	pcFigure->Ball(Vec(.36, 0, .24), .09, BT_Light);
	pcFigure->Limb(Vec(.20, -.36, .34), Vec(.30, -.36, .02), .08, .08, BT_Metal);
	pcFigure->Limb(Vec(.20, .36, .34), Vec(.30, .36, .02), .08, .08, BT_Metal);
	pcFigure->Limb(Vec(.20, -.14, -.30), Vec(.20, -.14, .0), .10, .10, BT_Dark);
	pcFigure->Limb(Vec(.20, .14, -.30), Vec(.20, .14, .0), .10, .10, BT_Dark);
	pcFigure->Limb(Vec(-.06, -.10, .24), Vec(-.06, .10, .24), .07, .07, BT_Trim);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeToyCar(CFigure* pcFigure)
{
	int32	i;

	pcFigure->Limb(Vec(.20, -.40, .08), Vec(.20, .40, .08), .18, .18, BT_Cloth);
	pcFigure->Limb(Vec(.20, -.14, .26), Vec(.20, .18, .26), .14, .14, BT_Light);
	for (i = -1; i <= 1; i += 2)
	{
		pcFigure->Ball(Vec(.36, i * .28, -.06), .10, BT_Dark);
		pcFigure->Ball(Vec(.04, i * .28, -.06), .10, BT_Dark);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A thick case for two thumbs, with a small window of lights to chase.
//
//////////////////////////////////////////////////////////////////////////
static void MakeHandheldGame(CFigure* pcFigure)
{
	int32	i;

	for (i = 0; i <= 4; i++)
	{
		pcFigure->Limb(Vec(.08 + i * .08, -.32, .06 + i * .05), Vec(.08 + i * .08, .32, .06 + i * .05), .08, .08, BT_Cloth);
	}
	pcFigure->Limb(Vec(.20, -.12, .24), Vec(.20, .12, .24), .08, .08, BT_Dark);
	pcFigure->Ball(Vec(.20, -.04, .30), .05, BT_Light);
	pcFigure->Ball(Vec(.20, .08, .30), .05, BT_Light);
	pcFigure->Ball(Vec(.20, -.26, .22), .06, BT_Trim);
	pcFigure->Ball(Vec(.20, .26, .22), .06, BT_Trim);
}


//////////////////////////////////////////////////////////////////////////
//
// Level, from behind the hand to well past it, or stood on its butt.
//
//////////////////////////////////////////////////////////////////////////
static void MakeCue(CFigure* pcFigure)
{
	pcFigure->Limb(Vec(-.80, 0, .07), Vec(.10, 0, .04), .08, .07, BT_Dark);
	pcFigure->Limb(Vec(.10, 0, .04), Vec(1.22, 0, 0), .07, .05, BT_Cloth);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeCueUp(CFigure* pcFigure)
{
	pcFigure->Limb(Vec(.06, 0, -.70), Vec(.06, 0, -.10), .07, .08, BT_Dark);
	pcFigure->Limb(Vec(.06, 0, -.10), Vec(.06, 0, 1.55), .07, .05, BT_Cloth);
}


//In the order of EPersonThing in PersonThings.h.  The colours are none, skin, hair, cloth, trim, dark, metal and light.
static const SThingModel	gasThings[] =
{
	{"baby held", MakeBabyHeld, {{}, {206, 152, 118}, {74, 52, 40}, {196, 188, 160}}},
	{"baby lying", MakeBabyLying, {{}, {206, 152, 118}, {74, 52, 40}, {82, 128, 132}}},
	{"food", MakeFood, {{}, {}, {}, {}, {214, 118, 52}, {}, {112, 122, 124}, {196, 188, 160}}},
	{"meal", MakeMeal, {{}, {}, {}, {}, {214, 118, 52}, {}, {92, 124, 82}, {188, 190, 178}}},
	{"bag", MakeBag, {{}, {}, {}, {150, 118, 78}, {150, 62, 52}, {34, 38, 42}, {92, 124, 82}}},
	{"rubbish", MakeRubbish, {{}, {}, {}, {}, {150, 62, 52}, {150, 118, 78}, {112, 122, 124}, {196, 188, 160}}},
	{"sack", MakeSack, {{}, {}, {}, {}, {}, {46, 52, 56}}},
	{"washing", MakeWashing, {{}, {}, {}, {82, 128, 132}, {150, 62, 52}, {}, {112, 122, 124}, {196, 188, 160}}},
	{"drink", MakeDrink, {{}, {}, {}, {}, {}, {34, 38, 42}, {112, 122, 124}, {222, 104, 150}}},
	{"crate", MakeCrate, {{}, {}, {}, {72, 100, 104}, {222, 150, 60}, {40, 54, 58}, {140, 152, 154}}},
	{"hammer up", MakeHammerUp, {{}, {}, {}, {150, 86, 48}, {}, {}, {150, 162, 172}}},
	{"hammer half", MakeHammerHalf, {{}, {}, {}, {150, 86, 48}, {}, {}, {150, 162, 172}}},
	{"hammer down", MakeHammerDown, {{}, {}, {}, {150, 86, 48}, {}, {}, {150, 162, 172}}},
	{"pan", MakeFullPan, {{}, {}, {}, {}, {222, 96, 48}, {52, 58, 66}, {92, 104, 116}, {236, 196, 104}}},
	{"pan tossed", MakeTossedPan, {{}, {}, {}, {}, {222, 96, 48}, {52, 58, 66}, {92, 104, 116}, {236, 196, 104}}},
	{"board", MakeBoard, {{}, {}, {}, {92, 72, 52}, {}, {}, {150, 162, 172}, {206, 208, 196}}},
	{"cloth", MakeCloth, {{}, {}, {}, {}, {112, 128, 84}, {}, {}, {168, 182, 128}}},
	{"parcel", MakeParcel, {{}, {}, {}, {176, 130, 82}, {222, 196, 134}, {112, 78, 48}}},
	{"torch", MakeTorch, {{}, {}, {}, {178, 88, 40}, {}, {40, 46, 54}, {150, 162, 172}}},
	{"torch lit", MakeArcLit, {{}, {120, 206, 255}, {255, 236, 160}, {}, {255, 160, 48}, {}, {}, {236, 252, 255}}},
	{"bottle", MakeBottle, {{}, {}, {}, {46, 112, 88}, {206, 196, 150}, {}, {92, 150, 122}, {238, 168, 70}}},
	{"medic bag", MakeCarriedMedicBag, {{}, {}, {}, {140, 46, 46}, {204, 208, 198}, {34, 38, 42}}},
	{"cash bag", MakeCashBag, {{}, {}, {}, {186, 166, 120}, {120, 92, 56}, {96, 74, 46}}},
	{"torch bright", MakeArcBright, {{}, {150, 222, 255}, {255, 244, 190}, {}, {255, 176, 60}, {}, {}, {255, 255, 255}}},
	{"torch dim", MakeArcDim, {{}, {84, 160, 226}, {255, 210, 110}, {}, {232, 120, 40}, {}, {}, {190, 236, 255}}},
	{"torch ready", MakeTorch, {{}, {}, {}, {178, 88, 40}, {}, {40, 46, 54}, {150, 162, 172}}},
	{"mask down", MakeMaskDown, {{}, {}, {}, {112, 70, 44}, {}, {70, 78, 88}, {116, 128, 138}, {70, 190, 130}}},
	{"mask up", MakeMaskUp, {{}, {}, {}, {112, 70, 44}, {}, {70, 78, 88}, {116, 128, 138}, {70, 190, 130}}},
	{"ball", MakeBall, {{}, {}, {}, {}, {214, 108, 44}, {120, 58, 34}}},
	{"food box", MakeFoodBox, {{}, {}, {}, {208, 188, 146}, {186, 62, 48}, {52, 46, 42}, {}, {230, 118, 58}}},
	{"toy ball", MakeToyBall, {{}, {}, {}, {200, 64, 56}, {226, 206, 150}}},
	{"toy doll", MakeToyDoll, {{}, {214, 160, 124}, {112, 66, 40}, {176, 84, 132}, {60, 64, 72}}},
	{"toy robot", MakeToyRobot, {{}, {}, {}, {66, 122, 172}, {216, 178, 72}, {60, 66, 74}, {164, 174, 178}, {255, 190, 70}}},
	{"toy car", MakeToyCar, {{}, {}, {}, {206, 150, 52}, {}, {34, 36, 40}, {}, {150, 196, 204}}},
	{"handheld game", MakeHandheldGame, {{}, {}, {}, {176, 58, 50}, {222, 206, 160}, {30, 32, 36}, {}, {255, 96, 60}}},
	{"cue", MakeCue, {{}, {}, {}, {204, 168, 112}, {}, {74, 42, 36}}},
	{"cue up", MakeCueUp, {{}, {}, {}, {204, 168, 112}, {}, {74, 42, 36}}},
};


#define NUM_THINGS	((int32)(sizeof(gasThings) / sizeof(SThingModel)))


//////////////////////////////////////////////////////////////////////////
//
// Its colours in the sheet's left half, and in its right half how near each pixel is, as a part of a person's is.
//
//////////////////////////////////////////////////////////////////////////
static void DrawThing(CSheet* pcSheet, int32 iThing, bool bBack)
{
	const SThingModel*	psThing;
	const SPaint*		psColour;
	CFigurePicture		cPicture;
	CFigure				cFigure;
	SFigureView			sView;
	SFigurePixel*		psPixel;
	float64				fShade;
	int32				iNear;
	int32				ySheet;
	int32				x;
	int32				y;
	size				ui;

	psThing = &gasThings[iThing];
	cFigure.Init();
	psThing->fMake(&cFigure);
	sView = {bBack, THING_WIDE, THING_HIGH, THING_LEFT, THING_UP, Vec(0, 0, 0)};
	DrawFigure(&cPicture, &cFigure, &sView);
	cPicture.Shade();
	for (ui = 0; ui < cPicture.NumSeen(); ui++)
	{
		psPixel = cPicture.GetSeen(ui, &x, &y);
		if ((x == 0) || (y == 0) || (x == THING_WIDE - 1) || (y == THING_HIGH - 1))
		{
			printf("%s goes to the edge\n", psThing->szName);
		}
		fShade = (psPixel->uiTag == BT_Light) ? PyLesser(1.2, .45 + psPixel->fBright * .8) : psPixel->fShade;
		iNear = Greater(1, Lesser(255, (int32)(PERSON_NEAR_AT_JOINT + GetSouthEast(psPixel, y, THING_UP) * PERSON_NEAR + .5)));
		psColour = &psThing->asColours[psPixel->uiTag];
		ySheet = (bBack ? THING_HIGH : 0) + y;
		pcSheet->SetPaint(iThing * THING_WIDE + x, ySheet, Truncate(PyLesser(255, psColour->r * fShade), PyLesser(255, psColour->g * fShade), PyLesser(255, psColour->b * fShade)));
		pcSheet->SetPaint((NUM_THINGS + iThing) * THING_WIDE + x, ySheet, Rgb(iNear, iNear, iNear));
	}
	cPicture.Kill();
	cFigure.Kill();
}


//A pixel of a thing's model as it's on the sheet: its colour, and how near it is.
struct SThingPixel
{
	SPaint	sPaint;
	int32	iNear;
};


typedef CPixelMap<SThingPixel>	CThingPixels;


//What came back painted larger than it'd be, and how big that is.
struct SSmallerThing
{
	int32	iThing;
	int32	iWide;
	int32	iHigh;
};


static const int32			gaaiThingSheets[THING_SHEETS][THINGS_ON_SHEET] = {{0, 1, 3, 2}, {4, 5, 6, 8}, {7, -1, -1, -1}, {9, -1, -1, -1}, {TH_FoodBox, TH_ToyBall, TH_Doll, TH_ClockworkRobot}};
static const int32			gaiModelled[] = {0, 1, 5};			//What came back as no more than the model, or as something else.
static const SSmallerThing	gasSmaller[] = {{2, 7, 9}, {3, 11, 6}};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static CThingPixels GetThingModel(CSheet* pcSheet, int32 iThing, bool bBack)
{
	CThingPixels	cModel;
	int32			x;
	int32			y;
	int32			ySheet;

	for (y = 0; y < THING_HIGH; y++)
	{
		ySheet = (bBack ? THING_HIGH : 0) + y;
		for (x = 0; x < THING_WIDE; x++)
		{
			if (!pcSheet->IsClear(iThing * THING_WIDE + x, ySheet))
			{
				cModel.Set(x, y, {pcSheet->GetPaint(iThing * THING_WIDE + x, ySheet), pcSheet->GetPaint((NUM_THINGS + iThing) * THING_WIDE + x, ySheet).r});
			}
		}
	}
	return cModel;
}


//////////////////////////////////////////////////////////////////////////
//
// By red, then green, then blue.
//
//////////////////////////////////////////////////////////////////////////
static bool IsPaintBefore(const SPaint& a, const SPaint& b)
{
	if (a.r != b.r)
	{
		return a.r < b.r;
	}
	return (a.g != b.g) ? (a.g < b.g) : (a.b < b.b);
}


//////////////////////////////////////////////////////////////////////////
//
// A quarter of the size, from the middle of its lowest row.
//
//////////////////////////////////////////////////////////////////////////
static CPixels MakePileSmall(const CPixels& cPile)
{
	CPixelMap<CPaints>	cCells;
	CPixels				cSmall;
	CPaints				cPaints;
	SPoint				sAt;
	SPoint				sFrom;

	sFrom = {cPile.GetLeft(), cPile.GetTop()};
	for (const SPixelOf<SPaint>& s : cPile)
	{
		sAt = {(s.x - sFrom.x) / PILE_LESS, (s.y - sFrom.y) / PILE_LESS};
		if (!cCells.Has(sAt))
		{
			cCells.Set(sAt, CPaints());
		}
		cCells.Get(sAt)->Add(s.t);
	}
	for (const SPixelOf<CPaints>& s : cCells)
	{
		if (s.t.Num() >= PILE_LEAST)
		{
			cPaints = s.t;
			cPaints.Sort(IsPaintBefore);
			cSmall.Set(s.At(), cPaints[cPaints.Num() / 2]);
		}
	}
	return cSmall.Move(-(cSmall.GetRight() / 2), -cSmall.GetLow());
}


//////////////////////////////////////////////////////////////////////////
//
// The usual colour of what a pixel's made of when a picture's shrunk, or false if most of that's clear.
//
//////////////////////////////////////////////////////////////////////////
static bool ShrinkPixel(SPaint* psDest, const CPixels& cPixels, int32 i, int32 j, int32 iWide, int32 iHigh)
{
	const SPaint*	psPaint;
	SPaint			sSum;
	SPoint			sFrom;
	SPoint			sSize;
	int32			iNum;
	int32			u;
	int32			v;

	sFrom = {cPixels.GetLeft(), cPixels.GetTop()};
	sSize = SPoint{cPixels.GetRight() + 1, cPixels.GetLow() + 1} - sFrom;
	sSum = Rgb(0, 0, 0);
	iNum = 0;
	for (u = 0; u < SHRINK_SAMPLES; u++)
	{
		for (v = 0; v < SHRINK_SAMPLES; v++)
		{
			psPaint = cPixels.Get(sFrom.x + (int32)((i + (u + .5) / SHRINK_SAMPLES) * sSize.x / iWide), sFrom.y + (int32)((j + (v + .5) / SHRINK_SAMPLES) * sSize.y / iHigh));
			if (psPaint != NULL)
			{
				sSum = Rgb(sSum.r + psPaint->r, sSum.g + psPaint->g, sSum.b + psPaint->b);
				iNum++;
			}
		}
	}
	if (iNum <= SHRINK_SAMPLES * SHRINK_SAMPLES / 2 - 1)
	{
		return false;
	}
	*psDest = Rgb(sSum.r / iNum, sSum.g / iNum, sSum.b / iNum);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// In the middle of where it was, and on the same ground.
//
//////////////////////////////////////////////////////////////////////////
static CPixels Shrink(const CPixels& cPixels, int32 iWide, int32 iHigh)
{
	CPixels	cSmall;
	SPaint	sPaint;
	int32	i;
	int32	j;

	for (i = 0; i < iWide; i++)
	{
		for (j = 0; j < iHigh; j++)
		{
			if (ShrinkPixel(&sPaint, cPixels, i, j, iWide, iHigh))
			{
				cSmall.Set(PyFloor(cPixels.GetLeft() + cPixels.GetRight() + 1 - iWide, 2) + i, cPixels.GetLow() + 1 - iHigh + j, sPaint);
			}
		}
	}
	return cSmall;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static CPixels TakePile(const CPixels& cSheet, const CThingPixels& cModel, bool bBack)
{
	CPixels	cPile;
	int32	yFrom;

	yFrom = bBack ? THING_CELL_HIGH : 0;
	for (const SPixelOf<SPaint>& s : cSheet)
	{
		if ((s.x >= PILE_LEFT) && (s.y >= yFrom - (bBack ? 4 : 0)) && (s.y < yFrom + THING_CELL_HIGH - 4))
		{
			cPile.Set(s.At(), s.t);
		}
	}
	return MakePileSmall(cPile).Move(PyFloor(cModel.GetLeft() + cModel.GetRight() + 1, 2), cModel.GetLow());
}


//////////////////////////////////////////////////////////////////////////
//
// Whatever's biggest round where its model was, without the line round it, which the game draws.
//
//////////////////////////////////////////////////////////////////////////
static CPixels TakePaintedThing(const CPixels& cSheet, const CThingPixels& cModel, const SPoint& sCorner)
{
	CPixels	cNear;
	CPixels	cThing;
	SPoint	sMiddle;
	int32	iModel;

	sMiddle = {0, 0};
	for (const SPixelOf<SThingPixel>& s : cModel)
	{
		sMiddle = sMiddle + s.At();
	}
	iModel = (int32)cModel.Num();
	sMiddle = sCorner + SPoint{sMiddle.x / iModel, sMiddle.y / iModel};
	for (const SPixelOf<SPaint>& s : cSheet)
	{
		if ((abs(s.x - sMiddle.x) < 15) && (abs(s.y - sMiddle.y) < 13))
		{
			cNear.Set(s.At(), s.t);
		}
	}
	KeepBiggest(&cNear);
	for (const SPixelOf<SPaint>& s : cNear)
	{
		if ((MostOf(s.t) > 30) || !IsAtEdge(cNear, s.x, s.y))
		{
			cThing.Set(s.At() - sCorner, s.t);
		}
	}
	return cThing;
}


//////////////////////////////////////////////////////////////////////////
//
// In place of its model, and each pixel as near as what's nearest of that.
//
//////////////////////////////////////////////////////////////////////////
static void PutThing(CSheet* pcSheet, int32 iThing, bool bBack, const CPixels& cThing, const CThingPixels& cModel)
{
	int32	iNear;
	int32	ySheet;
	int32	x;
	int32	y;

	ySheet = bBack ? THING_HIGH : 0;
	for (y = 0; y < THING_HIGH; y++)
	{
		for (x = 0; x < THING_WIDE; x++)
		{
			pcSheet->Set(iThing * THING_WIDE + x, ySheet + y, COLOUR_CLEAR);
			pcSheet->Set((NUM_THINGS + iThing) * THING_WIDE + x, ySheet + y, COLOUR_CLEAR);
		}
	}
	for (const SPixelOf<SPaint>& s : cThing)
	{
		iNear = FindNearest(cModel, s.At())->t.iNear;
		pcSheet->SetPaint(iThing * THING_WIDE + s.x, ySheet + s.y, s.t);
		pcSheet->SetPaint((NUM_THINGS + iThing) * THING_WIDE + s.x, ySheet + s.y, Rgb(iNear, iNear, iNear));
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool IsModelled(int32 iThing)
{
	for (int32 i : gaiModelled)
	{
		if (i == iThing)
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void CutThing(CSheet* pcSheet, const CPixels& cPainted, int32 iSheet, int32 iCell, bool bBack)
{
	CThingPixels	cModel;
	CPixels			cThing;
	int32			iThing;

	iThing = gaaiThingSheets[iSheet][iCell];
	if ((iThing < 0) || IsModelled(iThing))
	{
		return;
	}
	cModel = GetThingModel(pcSheet, iThing, bBack);
	if (iSheet == PILE_SHEET)
	{
		cThing = TakePile(cPainted, cModel, bBack);
	}
	else
	{
		cThing = TakePaintedThing(cPainted, cModel, {iCell * THING_CELL + THING_ACROSS, (bBack ? THING_CELL_HIGH : 0) + THING_DOWN});
	}
	for (const SSmallerThing& s : gasSmaller)
	{
		if (s.iThing == iThing)
		{
			cThing = Shrink(cThing, s.iWide, s.iHigh);
		}
	}
	PutThing(pcSheet, iThing, bBack, cThing, cModel);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void DrawThings(CSheet* pcSheet)
{
	int32	i;

	pcSheet->Init(THING_WIDE * NUM_THINGS * 2, THING_HIGH * 2);
	pcSheet->Fill(COLOUR_CLEAR);
	for (i = 0; i < NUM_THINGS; i++)
	{
		DrawThing(pcSheet, i, false);
		DrawThing(pcSheet, i, true);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool MakePeopleThings(int iArguments, char** aszArguments)
{
	CSheet	cSheet;
	CPixels	cPainted;
	char	szName[MOST_PATH];
	int32	iSheet;
	int32	i;
	bool	bResult;

	DrawThings(&cSheet);
	bResult = true;
	for (iSheet = 0; iSheet < THING_SHEETS; iSheet++)
	{
		snprintf(szName, sizeof(szName), PEOPLE_PAINTED_FOLDER "painted/things %d a x.png", (int)iSheet);
		if (!ReadPixels(&cPainted, szName))
		{
			bResult = false;
			continue;
		}
		for (i = 0; i < THINGS_ON_SHEET * 2; i++)
		{
			CutThing(&cSheet, cPainted, iSheet, i / 2, i % 2 != 0);
		}
	}
	bResult = bResult && cSheet.SaveChanged(PICTURES_FOLDER "People/Things.png");
	cSheet.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Its model from one side, with a line round it.
//
//////////////////////////////////////////////////////////////////////////
static void AddThingModel(CPixels* pcPage, const CThingPixels& cModel, const SPoint& sCorner)
{
	for (const SPixelOf<SThingPixel>& s : cModel)
	{
		for (const SPoint& sBeside : gasLeftFirst)
		{
			if (!cModel.Has(s.At() + sBeside))
			{
				pcPage->Set(s.At() + sBeside + sCorner, PAINTED_OUTLINE);
			}
		}
	}
	for (const SPixelOf<SThingPixel>& s : cModel)
	{
		pcPage->Set(s.At() + sCorner, s.t.sPaint);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Four to a sheet, from in front and under that from behind.
//
//////////////////////////////////////////////////////////////////////////
bool MakeThingGuides(void)
{
	CSheet	cSheet;
	CPixels	cPage;
	char	szName[PAINTING_NAME];
	int32	iSheet;
	int32	iThing;
	int32	i;
	bool	bResult;

	DrawThings(&cSheet);
	bResult = true;
	for (iSheet = 0; iSheet < THING_SHEETS; iSheet++)
	{
		cPage = CPixels();
		for (i = 0; i < THINGS_ON_SHEET * 2; i++)
		{
			iThing = gaaiThingSheets[iSheet][i / 2];
			if (iThing >= 0)
			{
				AddThingModel(&cPage, GetThingModel(&cSheet, iThing, i % 2 != 0), {i / 2 * THING_CELL + THING_ACROSS, i % 2 * THING_CELL_HIGH + THING_DOWN});
			}
		}
		snprintf(szName, PAINTING_NAME, "guides/things %d x", (int)iSheet);
		bResult = SavePage(cPage, THING_CELL * THINGS_ON_SHEET, THING_CELL_HIGH * 2, szName) && bResult;
	}
	cSheet.Kill();
	return bResult;
}

