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
#include "SiberCityLib/CityLayout.h"
#include "PeopleSheets.h"
#include "PythonMath.h"
#include "Sheet.h"


#define THING_LEFT		14
#define THING_UP		18
#define THING_WIDE		28
#define THING_HIGH		28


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


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool MakePeopleThings(int iArguments, char** aszArguments)
{
	CSheet	cSheet;
	bool	bResult;
	int32	i;

	cSheet.Init(THING_WIDE * NUM_THINGS * 2, THING_HIGH * 2);
	cSheet.Fill(COLOUR_CLEAR);
	for (i = 0; i < NUM_THINGS; i++)
	{
		DrawThing(&cSheet, i, false);
		DrawThing(&cSheet, i, true);
	}
	bResult = cSheet.SaveChanged(PICTURES_FOLDER "People/Things.png");
	cSheet.Kill();
	return bResult;
}

