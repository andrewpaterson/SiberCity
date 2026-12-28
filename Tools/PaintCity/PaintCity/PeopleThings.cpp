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
#define THING_SHEETS	4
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


static const int32			gaaiThingSheets[THING_SHEETS][THINGS_ON_SHEET] = {{0, 1, 3, 2}, {4, 5, 6, 8}, {7, -1, -1, -1}, {9, -1, -1, -1}};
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

