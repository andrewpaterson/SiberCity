/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela SiberCity

Codaphela SiberCity is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela SiberCity is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela SiberCity.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include <math.h>
#include "BaseLib/FileUtil.h"
#include "BaseLib/TextFile.h"
#include "SiberCityLib/AreaSways.h"
#include "SiberCityLib/CityMaker.h"
#include "SiberCityLib/PropBoxes.h"
#include "StandardLib/Objects.h"
#include "TestCityHelpers.h"


#define SWAYS_WIDE		64
#define SWAYS_HIGH		80
#define SWAYS_LATER		20000
#define SWAYS_SEEN		40		//How different, of 255, any of a pixel's colours has to be.
#define SWAYS_MEAN		40		//Moments, a quarter of a second apart.
#define SWAYS_LAYERS	TEST_PICTURES _FS_ SWAY_FOLDER
#define SWAYS_TREES		60
#define SWAYS_SHRUBS	5
#define SWAYS_HEALTHS	5
#define SWAYS_LAYERED	((SWAYS_TREES + SWAYS_SHRUBS) * SWAYS_HEALTHS)
#define SWAYS_HANGING	13
#define SWAYS_PLANTS	39
#define SWAYS_CITY		160
#define SWAYS_AREA_WIDE	400
#define SWAYS_AREA_HIGH	300
#define SWAYS_LOW		100		//The height of an area that's the middle of the other one.


//The trunk, and a branch to each side of it, in the first turn.
static const char	gszSwaysTree[] =
	"turn layer depth joint-x joint-y joint-near middle-x middle-y middle-near weight sheet-x sheet-y wide high left top corner-x corner-y\n"
	"1 24 -100 0.0 0.0 0.0 0.0 0.0 0.0 0 80 0 30 10 17 70 -9 -60\n"
	"1 2 -100 32.0 50.0 0.0 14.0 38.0 -1.5 600 10 0 20 20 4 28 -9 -60\n"
	"1 0 0 32.0 77.0 0.0 32.0 20.0 0.0 0 0 0 4 70 30 8 -9 -60\n"
	"1 1 120 32.0 40.0 0.0 50.0 24.0 1.9 400 40 0 20 20 40 14 -9 -60\n";


//One that's as strong all the time.
class CTestWind : public CSwayWind
{
public:
	SFloat32Vec2	msWind;

	SFloat32Vec2	GetWind(SInt32Vec3 sPlace, int64 iMilliseconds);
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SFloat32Vec2 CTestWind::GetWind(SInt32Vec3 sPlace, int64 iMilliseconds) { return msWind; }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeView(CSwayView* pcView)
{
	CSwayPlaces		cPlaces;
	SSwayPlace*		psPlace;
	CColourPicture	cSheet;
	int32			x;
	int32			y;
	int32			i;

	cPlaces.Init();
	AssertTrue(cPlaces.Read(gszSwaysTree));
	cSheet.Init(SWAY_SHEET * SWAY_TURNS, SWAY_SHEET);
	for (i = 0; i < cPlaces.NumLayers(0); i++)
	{
		psPlace = cPlaces.Get(0, i);
		for (y = 0; y < psPlace->sSize.y; y++)
		{
			for (x = 0; x < psPlace->sSize.x; x++)
			{
				cSheet.Set(psPlace->sSheet.x + x, psPlace->sSheet.y + y, COLOUR_OPAQUE | (uint32)(psPlace->iLayer + 1));
			}
		}
	}
	AssertInt(SWAY_SHEET, cPlaces.GetSheetWide());
	pcView->Init(&cPlaces, &cSheet, 0);
	cSheet.Kill();
	cPlaces.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// How far the corner of a layer that goes the farthest has gone.
//
//////////////////////////////////////////////////////////////////////////
static SFloat32Vec3 GetFarthest(CSwayView* pcView, CSwaySprings* pcSprings, int32 iLayer)
{
	SFloat32Vec3	sFarthest;
	SFloat32Vec3	sMoved;
	size			ui;

	sFarthest.Init(0.0f, 0.0f, 0.0f);
	for (ui = 0; ui < pcView->Get(iLayer)->masCorners.NumElements(); ui++)
	{
		sMoved = pcSprings->GetMoved(iLayer, pcView->Get(iLayer)->masCorners.Get(ui));
		sFarthest = (sMoved.SquareMagnitude() > sFarthest.SquareMagnitude()) ? sMoved : sFarthest;
	}
	return sFarthest;
}


//////////////////////////////////////////////////////////////////////////
//
// The layers are read in the order that they're drawn in, and a file that's wrong gives none.
//
//////////////////////////////////////////////////////////////////////////
static void TestSwayPlaces(void)
{
	CSwayPlaces	cPlaces;
	SSwayPlace*	psPlace;
	CChars		szText;

	cPlaces.Init();
	AssertTrue(cPlaces.Read(gszSwaysTree));
	AssertInt(4, cPlaces.NumLayers(0));
	AssertInt(0, cPlaces.NumLayers(1));
	AssertInt(SWAY_STILL, cPlaces.Get(0, 0)->iLayer);
	AssertInt(2, cPlaces.Get(0, 1)->iLayer);
	AssertInt(SWAY_TRUNK, cPlaces.Get(0, 2)->iLayer);
	AssertNull(cPlaces.Get(0, 4));
	psPlace = cPlaces.Get(0, 3);
	AssertInt(120, psPlace->iDepth);
	AssertInt(24, (int32)psPlace->sMiddle.y);
	AssertInt(19, (int32)floorf(psPlace->fMiddleNear * 10.0f + 0.5f));
	AssertInt(400, psPlace->iWeight);
	AssertInt(40, psPlace->sSheet.x);
	AssertInt(20, psPlace->sSize.y);
	AssertInt(14, psPlace->sPlace.y);
	AssertInt(-60, psPlace->sCorner.y);

	szText.Init();
	cPlaces.Write(&szText);
	AssertString(gszSwaysTree, szText.Text());
	szText.Kill();

	AssertFalse(cPlaces.Read(""));
	AssertFalse(cPlaces.Read("turn layer\n"));
	AssertFalse(cPlaces.Read("turn layer\n1 2 3\n"));
	AssertFalse(cPlaces.Read("turn layer\n5 0 0 1 1 0 1 1 0 1 0 0 0 4 4 0 0 0 0\n"));
	AssertFalse(cPlaces.Read("turn layer\n1 0 0 1 1 0 1 1 0 1 1000 0 40 4 0 0 0 0\n"));
	AssertFalse(cPlaces.Read("turn layer\n1 0 0 1 1 0 1 1 0 1 0 250 4 40 0 0 0 0\n"));
	AssertFalse(cPlaces.Read("turn layer\n1 0 0 1 1 0 1 1 0 1 0 0 4 4 0 0 0 0\nthe rest\n"));
	AssertInt(0, cPlaces.NumLayers(0));
	AssertTrue(cPlaces.Read("turn layer\n1 0 0 1 1 0 1 1 0 1 250 0 6 4 0 0 0 0\n"));
	AssertInt(SWAY_SHEET, cPlaces.GetSheetWide());
	AssertTrue(cPlaces.Read("turn layer\n1 0 0 1 1 0 1 1 0 1 250 0 7 4 0 0 0 0\n"));
	AssertInt(SWAY_SHEET * 2, cPlaces.GetSheetWide());
	cPlaces.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void AssertLayersName(const char* szExpected, const char* szProp)
{
	CChars	szName;

	GetSwayName(&szName, szProp);
	AssertString(szExpected, szName.Text());
	szName.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void TestSwayNames(void)
{
	AssertLayersName("birch", "birch lush");
	AssertLayersName("birch 2", "birch dying 2");
	AssertLayersName("hook thorn 3", "hook thorn lush 3");
	AssertLayersName("street hook thorn", "street hook thorn dead");
	AssertLayersName("num num shrub", "num num shrub dying");
	AssertLayersName("box shrub", "box shrub dead");
	AssertLayersName("lamp", "lamp");
}


//////////////////////////////////////////////////////////////////////////
//
// A trunk with a root to its right that's a step higher.  It has an edge beside it, and none under either.
//
//////////////////////////////////////////////////////////////////////////
static void TestSwayRoots(void)
{
	const char* const	aszEdges[] =
	{
		"  ee    ",
		" e##e   ",
		" e##e   ",
		" e##ee  ",
		" e####e ",
		" e####  ",
		" e##    ",
		"  ##    ",
	};
	CSwayPlaces		cPlaces;
	CSwayView		cView;
	CColourPicture	cSheet;
	SSwayLayer*		psLayer;
	ARGB32			sPixel;
	int32			x;
	int32			y;

	cPlaces.Init();
	AssertTrue(cPlaces.Read("turn layer\n1 0 0 3.0 27.0 0.0 3.0 10.0 0.0 1 0 0 6 27 10 10 0 0\n"));
	cSheet.Init(SWAY_SHEET * SWAY_TURNS, SWAY_SHEET);
	for (y = 0; y < 27; y++)
	{
		for (x = 0; x < 6; x++)
		{
			if (((x == 1) || (x == 2)) || (((x == 3) || (x == 4)) && ((y == 23) || (y == 24))))
			{
				cSheet.Set(x, y, COLOUR_OPAQUE | 1);
			}
		}
	}
	cView.Init(&cPlaces, &cSheet, 0);
	psLayer = cView.Get(0);
	AssertInt(8, psLayer->sSize.x);
	AssertInt(29, psLayer->sSize.y);
	for (y = 0; y < 8; y++)
	{
		for (x = 0; x < 8; x++)
		{
			sPixel = *psLayer->masPixels.Get((size)((y == 0) ? 0 : (y + 20)) * 8 + x);
			AssertInt(aszEdges[y][x], (sPixel == COLOUR_CLEAR) ? ' ' : IsSwayEdge(sPixel) ? 'e' : '#');
		}
	}
	cView.Kill();
	cSheet.Kill();
	cPlaces.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Together they're the whole tree, with its edge only round the outside, and each is as near as it's said to be.
//
//////////////////////////////////////////////////////////////////////////
static void TestSwayView(void)
{
	CSwayView		cView;
	CSwayPicture	cPicture;
	SSwayLayer*		psLayer;
	int32			iFoot;

	MakeView(&cView);
	AssertInt(4, cView.NumLayers());
	AssertInt(60, cView.GetSize().x);
	AssertInt(SWAYS_HIGH, cView.GetSize().y);
	AssertInt(-9, cView.GetCorner().x);
	cView.SetDepth(0, 20, 79, 900);
	cPicture.Init();
	cPicture.Draw(&cView, NULL);
	AssertInt((int32)(COLOUR_OPAQUE | 3), (int32)cPicture.Get(SWAY_BESIDE + 4, SWAY_ABOVE + 28));
	AssertTrue(IsSwayEdge(cPicture.Get(SWAY_BESIDE + 3, SWAY_ABOVE + 28)));
	AssertInt((int32)COLOUR_CLEAR, (int32)cPicture.Get(SWAY_BESIDE + 2, SWAY_ABOVE + 28));
	AssertInt((int32)COLOUR_CLEAR, (int32)cPicture.Get(SWAY_BESIDE + 3, SWAY_ABOVE + 27));
	AssertInt((int32)(COLOUR_OPAQUE | 1), (int32)cPicture.Get(SWAY_BESIDE + 30, SWAY_ABOVE + 20));
	AssertInt((int32)(COLOUR_OPAQUE | 25), (int32)cPicture.Get(SWAY_BESIDE + 20, SWAY_ABOVE + 79));
	AssertInt((int32)COLOUR_CLEAR, (int32)cPicture.Get(SWAY_BESIDE + 16, SWAY_ABOVE + 79));
	AssertInt((int32)(COLOUR_OPAQUE | 25), (int32)cPicture.Get(SWAY_BESIDE + 31, SWAY_ABOVE + 78));
	AssertInt((int32)(COLOUR_OPAQUE | 2), (int32)cPicture.Get(SWAY_BESIDE + 40, SWAY_ABOVE + 14));

	iFoot = cView.GetFootDepth();
	AssertInt((77 - 60) * 2 * DEPTH_UNITS / 5, iFoot);
	AssertInt(iFoot, cPicture.GetDepth(SWAY_BESIDE + 30, SWAY_ABOVE + 20));
	AssertInt(iFoot + 120, cPicture.GetDepth(SWAY_BESIDE + 50, SWAY_ABOVE + 20));
	AssertInt(iFoot - 100, cPicture.GetDepth(SWAY_BESIDE + 5, SWAY_ABOVE + 30));
	AssertInt(900, cPicture.GetDepth(SWAY_BESIDE + 20, SWAY_ABOVE + 79));

	psLayer = cView.Get(3);
	AssertInt((psLayer->sQuads.x + 1) * (psLayer->sQuads.y + 1), (int32)psLayer->masCorners.NumElements());
	AssertTrue(psLayer->masCorners.Get((size)psLayer->sQuads.x)->fWeight > psLayer->masCorners.Get((size)psLayer->sQuads.y * (psLayer->sQuads.x + 1))->fWeight);
	AssertTrue((psLayer->sMiddle.x - psLayer->sMiddle.y > 3.5f) && (psLayer->sMiddle.x + psLayer->sMiddle.y > 1.8f) && (psLayer->sMiddle.z > 9.0f));
	cPicture.Kill();
	cView.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// With no wind it's the tree as it stands, to the pixel.  In one it isn't, but none of it goes missing and no holes come in it.
//
//////////////////////////////////////////////////////////////////////////
static void TestSwayPicture(void)
{
	CSwayView		cView;
	CSwaySprings	cSprings;
	CSwayPicture	cStanding;
	CSwayPicture	cBlown;
	CTestWind		cWind;
	ARGB32			sPixel;
	int32			iUnlike;
	int32			iHoles;
	int32			iBranch;	//Pixels of the nearest one.
	int32			iTime;
	int32			iLast;
	int32			iFirst;
	int32			iRow;
	int32			x;
	int32			y;

	MakeView(&cView);
	cStanding.Init();
	cBlown.Init();
	cStanding.Draw(&cView, NULL);
	cWind.msWind.Init(0.0f, 0.0f);
	cSprings.Init(&cView, SInt32Vec3(5, 5, 5), false);
	cSprings.MoveTo(&cWind, SWAYS_LATER);
	cBlown.Draw(&cView, &cSprings);
	iUnlike = 0;
	for (y = 0; y < cStanding.GetSize().y; y++)
	{
		for (x = 0; x < cStanding.GetSize().x; x++)
		{
			iUnlike += (cStanding.Get(x, y) != cBlown.Get(x, y)) ? 1 : 0;
			iUnlike += ((cStanding.Get(x, y) != COLOUR_CLEAR) && (cStanding.GetDepth(x, y) != cBlown.GetDepth(x, y))) ? 1 : 0;
		}
	}
	AssertInt(0, iUnlike);

	cWind.msWind.Init(6.0f, -3.0f);
	for (iTime = SWAYS_LATER + 1000; iTime < SWAYS_LATER + 6000; iTime += 250)		//It takes a moment to get going.
	{
		cSprings.MoveTo(&cWind, iTime);
		cBlown.Draw(&cView, &cSprings);
		iUnlike = 0;
		iHoles = 0;
		iBranch = 0;
		for (y = 0; y < cBlown.GetSize().y; y++)
		{
			iFirst = -1;
			iLast = -1;
			iRow = 0;
			for (x = 0; x < cBlown.GetSize().x; x++)
			{
				sPixel = cBlown.Get(x, y);
				iUnlike += (sPixel != cStanding.Get(x, y)) ? 1 : 0;
				if (sPixel == (COLOUR_OPAQUE | 2))
				{
					iFirst = (iFirst == -1) ? x : iFirst;
					iLast = x;
					iRow++;
				}
			}
			iBranch += iRow;
			iHoles += (iFirst != -1) ? iLast - iFirst + 1 - iRow : 0;
		}
		AssertTrue(iUnlike > 50);
		AssertInt(0, iHoles);
		AssertTrue((iBranch > 330) && (iBranch < 470));		//It's 400.
	}
	cSprings.Kill();
	cBlown.Kill();
	cStanding.Kill();
	cView.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// It goes the way that the wind does, whichever that is, but for the trunk's foot and what it stands in.
//
//////////////////////////////////////////////////////////////////////////
static void TestSwayWinds(void)
{
	static const SInt32Vec2	asWays[] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
	CSwayView		cView;
	CSwaySprings	cSprings;
	CSwayPicture	cPicture;
	CTestWind		cWind;
	SFloat32Vec3	sMean;
	SSwayLayer*		psTrunk;
	float32			afAlong[4];		//How far each layer goes with the wind, and across it, all told.
	float32			afAcross[4];
	int32			iNear;
	int32			iTime;
	int32			i;
	int32			iLayer;

	MakeView(&cView);
	cPicture.Init();
	for (i = 0; i < 4; i++)
	{
		cWind.msWind.Init((float32)asWays[i].x * 6.0f, (float32)asWays[i].y * 6.0f);
		cSprings.Init(&cView, SInt32Vec3(5, 5, 5), false);
		memset(afAlong, 0, sizeof(afAlong));
		memset(afAcross, 0, sizeof(afAcross));
		iNear = 0;
		psTrunk = cView.Get(2);
		for (iTime = SWAYS_LATER; iTime < SWAYS_LATER + SWAYS_MEAN * 250; iTime += 250)
		{
			cSprings.MoveTo(&cWind, iTime);
			for (iLayer = 0; iLayer < cView.NumLayers(); iLayer++)
			{
				sMean = GetFarthest(&cView, &cSprings, iLayer);
				afAlong[iLayer] += (sMean.x * asWays[i].x + sMean.y * asWays[i].y) / SWAYS_MEAN;
				afAcross[iLayer] += (sMean.x * asWays[i].y + sMean.y * asWays[i].x) / SWAYS_MEAN;
			}
			AssertTrue(cSprings.GetMoved(2, psTrunk->masCorners.Get(psTrunk->masCorners.NumElements() - 1)).Magnitude() == 0.0f);
			cPicture.Draw(&cView, &cSprings);
			iNear += cPicture.GetDepth(SWAY_BESIDE + 31, SWAY_ABOVE + 12) - cView.GetFootDepth();
		}
		AssertTrue((afAlong[0] == 0.0f) && (afAcross[0] == 0.0f));
		for (iLayer = 1; iLayer < cView.NumLayers(); iLayer++)
		{
			AssertTrue(afAlong[iLayer] > ((iLayer == 2) ? 0.05f : 0.1f));
			AssertTrue(fabsf(afAcross[iLayer]) < ((iLayer == 2) ? afAlong[iLayer] / 4.0f : afAlong[iLayer]));	//A branch swings aside, as it can't stretch.
		}
		AssertTrue((afAlong[1] > afAlong[2]) && (afAlong[3] > afAlong[2]));

		//Whoever looks is to the south east, so that's the way to them.
		AssertTrue((iNear != 0) && ((iNear > 0) == (asWays[i].x + asWays[i].y > 0)));
		cSprings.Kill();
	}
	cPicture.Kill();
	cView.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Where a tree is depends on the time, and not on how often it's drawn.  One that's just come into view is where it would have been.
//
//////////////////////////////////////////////////////////////////////////
static void TestSwayTime(void)
{
	CSwayView		cView;
	CSwaySprings	cOften;
	CSwaySprings	cSeldom;
	CSwaySprings	cNew;
	CTestWind		cWind;
	SFloat32Vec3	sOften;
	SFloat32Vec3	sLeast;
	SFloat32Vec3	sMost;
	int32			iTime;
	int32			i;

	MakeView(&cView);
	cWind.msWind.Init(4.0f, 1.0f);
	cOften.Init(&cView, SInt32Vec3(5, 5, 5), false);
	cSeldom.Init(&cView, SInt32Vec3(5, 5, 5), false);
	sLeast.Init(100.0f, 0.0f, 0.0f);
	sMost.Init(-100.0f, 0.0f, 0.0f);
	for (iTime = 0; iTime <= SWAYS_LATER; iTime += 7)
	{
		cOften.MoveTo(&cWind, iTime);
		sOften = GetFarthest(&cView, &cOften, 3);
		sLeast.x = fminf(sLeast.x, sOften.x);
		sMost.x = fmaxf(sMost.x, sOften.x);
		if (iTime % 2100 == 0)
		{
			cSeldom.MoveTo(&cWind, iTime);
			cNew.Init(&cView, SInt32Vec3(5, 5, 5), false);
			cNew.MoveTo(&cWind, iTime);
			for (i = 0; i < cView.NumLayers(); i++)
			{
				sOften = GetFarthest(&cView, &cOften, i);
				AssertTrue(sOften == GetFarthest(&cView, &cSeldom, i));
				sOften -= GetFarthest(&cView, &cNew, i);
				AssertTrue(sOften.Magnitude() < 0.15f);
			}
			cNew.Kill();
		}
	}
	AssertTrue(sMost.x - sLeast.x > 0.3f);		//Eddies move it, even where the wind's always the same.
	cSeldom.Kill();
	cOften.Kill();
	cView.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Only a dead tree's branches move, and less far.
//
//////////////////////////////////////////////////////////////////////////
static void TestSwayBare(void)
{
	CSwayView		cView;
	CSwaySprings	cLeafy;
	CSwaySprings	cBare;
	CTestWind		cWind;

	MakeView(&cView);
	cWind.msWind.Init(6.0f, 0.0f);
	cLeafy.Init(&cView, SInt32Vec3(5, 5, 5), false);
	cBare.Init(&cView, SInt32Vec3(5, 5, 5), true);
	cLeafy.MoveTo(&cWind, SWAYS_LATER);
	cBare.MoveTo(&cWind, SWAYS_LATER);
	AssertTrue(GetFarthest(&cView, &cBare, 2).Magnitude() == 0.0f);
	AssertTrue(GetFarthest(&cView, &cBare, 3).Magnitude() > 0.0f);
	AssertTrue(GetFarthest(&cView, &cBare, 3).Magnitude() < GetFarthest(&cView, &cLeafy, 3).Magnitude());
	cBare.Kill();
	cLeafy.Kill();
	cView.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Each of a tree's turns has a trunk and branches, all of which are on its sheet, and even a storm moves none of them far.
//
//////////////////////////////////////////////////////////////////////////
static void AssertTreeLayers(CSwayPlaces* pcPlaces, CColourPicture* pcSheet)
{
	CSwayView		cView;
	CSwaySprings	cSprings;
	CTestWind		cWind;
	SFloat32Vec3	sMoved;
	float32			fFarthest;
	int32			iTrunks;
	int32			iTurn;
	int32			iTime;
	int32			i;

	cWind.msWind.Init(12.0f, -2.0f);
	for (iTurn = 0; iTurn < SWAY_TURNS; iTurn++)
	{
		cView.Init(pcPlaces, pcSheet, iTurn);
		cSprings.Init(&cView, SInt32Vec3(iTurn, 5, 5), false);
		iTrunks = 0;
		fFarthest = 0.0f;
		for (i = 0; i < cView.NumLayers(); i++)
		{
			iTrunks += (cView.Get(i)->sPlace.iLayer == SWAY_TRUNK) ? 1 : 0;
			AssertTrue((i == 0) || (cView.Get(i)->sPlace.iDepth >= cView.Get(i - 1)->sPlace.iDepth));
		}
		for (iTime = 0; iTime < SWAYS_LATER / 4; iTime += 200)
		{
			cSprings.MoveTo(&cWind, iTime);
			for (i = 0; i < cView.NumLayers(); i++)
			{
				sMoved = GetFarthest(&cView, &cSprings, i);
				fFarthest = fmaxf(fFarthest, fabsf(sMoved.x - sMoved.y) * CELL_HALF_WIDTH / PATTERN_SIZE);
			}
		}
		AssertInt(1, iTrunks);
		AssertTrue(cView.NumLayers() >= 4);
		AssertTrue((fFarthest > 2.0f) && (fFarthest < SWAY_BESIDE));
		cSprings.Kill();
		cView.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The city's trees, in all their healths.
//
//////////////////////////////////////////////////////////////////////////
static void TestSwayPictures(void)
{
	CSwayPlaces		cPlaces;
	CArrayChars		aszNames;
	CFileUtil		cFileUtil;
	CTextFile		cText;
	CColourPicture	cSheet;
	CChars			szFile;
	size			ui;

	aszNames.Init();
	cFileUtil.FindFilesWithExtension(SWAYS_LAYERS, "txt", &aszNames);
	AssertInt(SWAYS_LAYERED, (int32)aszNames.NumElements());
	for (ui = 0; ui < aszNames.NumElements(); ui++)
	{
		szFile.Init(aszNames.GetText(ui));
		cText.Init();
		cPlaces.Init();
		cSheet.Init();
		AssertTrue(cText.Read(szFile.Text()));
		AssertTrue(cPlaces.Read(cText.Text()));
		szFile.RemoveFromEnd(4);
		szFile.Append(".png");
		AssertTrue(cSheet.LoadSized(szFile.Text(), cPlaces.GetSheetWide() * SWAY_TURNS, SWAY_SHEET));
		AssertTreeLayers(&cPlaces, &cSheet);
		cSheet.Kill();
		cPlaces.Kill();
		cText.Kill();
		szFile.Kill();
	}
	aszNames.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Those that anybody would see.
//
//////////////////////////////////////////////////////////////////////////
static int32 CountSeenChanges(Ptr<CImage> pImage, CArrayTemplate<uint32>* pauiBefore)
{
	CArrayTemplate<uint32>	auiNow;
	size					ui;
	int32					iShift;
	int32					iMost;
	int32					iSeen;

	KeepColours(pImage, &auiNow);
	iSeen = 0;
	for (ui = 0; ui < auiNow.NumElements(); ui++)
	{
		iMost = 0;
		for (iShift = 0; iShift < 24; iShift += 8)
		{
			iMost = Greater(iMost, abs((int32)((*auiNow.Get(ui) >> iShift) & 0xff) - (int32)((*pauiBefore->Get(ui) >> iShift) & 0xff)));
		}
		iSeen += (iMost >= SWAYS_SEEN) ? 1 : 0;
	}
	auiNow.Kill();
	return iSeen;
}


//////////////////////////////////////////////////////////////////////////
//
// The game cell in a city that most trees stand round.
//
//////////////////////////////////////////////////////////////////////////
static SInt32Vec2 FindTrees(CCityGrid* pcGrid)
{
	const SBoxedThing*	psThing;
	SCityProp*			psProps;
	SInt32Vec2			sMost;
	int32				iMost;
	int32				iTrees;
	int32				iX;
	int32				iY;
	int32				x;
	int32				y;
	size				uiProps;
	size				ui;

	iMost = -1;
	for (iY = 16; iY < SWAYS_CITY - 16; iY += 4)
	{
		for (iX = 16; iX < SWAYS_CITY - 16; iX += 4)
		{
			iTrees = 0;
			for (y = iY - 4; y < iY + 4; y++)
			{
				for (x = iX - 4; x < iX + 4; x++)
				{
					uiProps = pcGrid->GetProps(x, y, &psProps);
					for (ui = 0; ui < uiProps; ui++)
					{
						psThing = GetBoxedThing(psProps[ui].uiProp);
						iTrees += ((psThing != NULL) && (psThing->iWide == 2) && (psThing->uiProp == psProps[ui].uiProp) && (strstr(psThing->szName, " lush") != NULL)) ? 1 : 0;
					}
				}
			}
			if (iTrees > iMost)
			{
				iMost = iTrees;
				sMost.Init(iX, iY);
			}
		}
	}
	AssertTrue(iMost >= 2);
	return sMost;
}


//////////////////////////////////////////////////////////////////////////
//
// With no wind an area looks as it does without any of this, but for a few of the trees' edges and how their leaves catch a sign's light.  In the wind its trees move, and it's the same with threads
// as without.  They go on as they were when the area's chosen again, and are gone when it's somewhere else.
//
//////////////////////////////////////////////////////////////////////////
static void TestAreaSways(void)
{
	CCity					cCity;
	CPictureStore			cStore;
	CAreaSways				cSways;
	CAreaSways				cThreaded;
	CCityThreads			cThreads;
	CCityAir				cAir;
	Ptr<CCitySimulation>	pSimulation;
	Ptr<CCityArea>			pArea;
	CArrayTemplate<uint32>	auiStanding;
	CArrayTemplate<uint32>	auiBlown;
	SInt32Vec2				sMiddle;
	SAreaSway*				psFirst;
	size					uiSways;
	int32					iTime;

	cCity.Init();
	MakeCity(&cCity, 1, SWAYS_CITY, SWAYS_CITY, CITY_RELIEF);
	cStore.Init(cCity.GetGrid(), cCity.GetPictures(), TEST_PICTURES);
	pSimulation = OPMalloc<CCitySimulation>(&cCity, 840);
	sMiddle = FindTrees(cCity.GetGrid());
	pArea = OTMalloc<CCityArea>(cCity.GetGrid(), &cStore, SWAYS_AREA_WIDE, SWAYS_AREA_HIGH);
	pArea->Choose(sMiddle, CITY_AREA_ALL_LEVELS, SInt32Vec2(0, 0), CITY_AREA_OWN_GROUND);
	pArea->Draw();
	auiStanding.Init();
	auiBlown.Init();
	KeepColours(pArea->GetImage(), &auiStanding);

	cSways.Init(cCity.GetGrid(), &cStore, TEST_PICTURES);
	AssertInt(SWAYS_LAYERED + SWAYS_HANGING + SWAYS_PLANTS, (int32)cSways.NumKinds());
	cSways.Find(pArea, NULL);
	uiSways = cSways.NumSways();
	AssertTrue(uiSways >= 2);
	cSways.Choose(pArea, NULL, 0, NULL);
	pArea->Draw();
	AssertTrue(CountSeenChanges(pArea->GetImage(), &auiStanding) < (int32)uiSways * 150);

	cAir.Init(cCity.GetGrid(), false);
	for (iTime = 0; iTime <= 5000; iTime += 50)
	{
		cAir.MoveTo(iTime, sMiddle, pSimulation->GetTraffic());
	}
	cSways.Choose(pArea, &cAir, 5000, NULL);
	pArea->Draw();
	AssertTrue(CountChangedColours(pArea->GetImage(), &auiStanding) > 400);

	//One that begins now isn't quite where one that's gone on for a while is, so they both do.
	cThreads.Init(4);
	cSways.Kill();
	cSways.Init(cCity.GetGrid(), &cStore, TEST_PICTURES);
	cSways.Find(pArea, NULL);
	cSways.Choose(pArea, &cAir, 5000, NULL);
	pArea->Draw();
	KeepColours(pArea->GetImage(), &auiBlown);
	cThreaded.Init(cCity.GetGrid(), &cStore, TEST_PICTURES);
	cThreaded.Find(pArea, &cThreads);
	cThreaded.Choose(pArea, &cAir, 5000, &cThreads);
	pArea->Draw();
	AssertInt(0, CountChangedColours(pArea->GetImage(), &auiBlown));
	AssertInt(0, (int32)ObjectsNumThreadErrors());		//None but this one made objects, which a Debug build looks for.
	cThreaded.Kill();
	cThreads.Kill();

	psFirst = cSways.GetSway(0);
	pArea->Choose(sMiddle, CITY_AREA_ALL_LEVELS, SInt32Vec2(1, 0), CITY_AREA_OWN_GROUND);
	cSways.Find(pArea, NULL);
	AssertPointer(psFirst, cSways.GetSway(0));
	AssertTrue(psFirst->bBegun);
	pArea->Choose(SInt32Vec2(sMiddle.x, sMiddle.y), CITY_AREA_ALL_LEVELS, SInt32Vec2(0, 0), CITY_AREA_OWN_GROUND);
	cSways.Find(pArea, NULL);
	cSways.Choose(pArea, &cAir, 5000, NULL);
	pArea->Draw();
	AssertInt(0, CountChangedColours(pArea->GetImage(), &auiBlown));

	cAir.Kill();
	cSways.Kill();
	auiBlown.Kill();
	auiStanding.Kill();
	pArea = NULL;
	pSimulation = NULL;
	cStore.Kill();
	cCity.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void DrawStanding(CCity* pcCity, CPictureStore* pcStore, SInt32Vec2 sMiddle, SInt32Vec2 sOffset, int32 iHigh, CArrayTemplate<uint32>* pauiDest)
{
	CAreaSways		cSways;
	Ptr<CCityArea>	pArea;

	pArea = OTMalloc<CCityArea>(pcCity->GetGrid(), pcStore, SWAYS_AREA_WIDE, iHigh);
	pArea->Choose(sMiddle, CITY_AREA_ALL_LEVELS, sOffset, CITY_AREA_OWN_GROUND);
	cSways.Init(pcCity->GetGrid(), pcStore, TEST_PICTURES);
	cSways.Find(pArea, NULL);
	cSways.Choose(pArea, NULL, 0, NULL);
	pArea->Draw();
	KeepColours(pArea->GetImage(), pauiDest);
	cSways.Kill();
	pArea = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// A tree's crown is on the image as soon as it should be, though its foot is far below: a low image is the same as the middle of a high one.
//
//////////////////////////////////////////////////////////////////////////
static void TestSwaysPastEdge(void)
{
	CCity					cCity;
	CPictureStore			cStore;
	CArrayTemplate<uint32>	auiHigh;
	CArrayTemplate<uint32>	auiLow;
	SInt32Vec2				sMiddle;
	SInt32Vec2				sOffset;
	size					uiFrom;
	size					ui;
	int32					iUnlike;

	cCity.Init();
	MakeCity(&cCity, 1, SWAYS_CITY, SWAYS_CITY, CITY_RELIEF);
	cStore.Init(cCity.GetGrid(), cCity.GetPictures(), TEST_PICTURES);
	sMiddle = FindTrees(cCity.GetGrid());
	uiFrom = (size)SWAYS_AREA_WIDE * (SWAYS_AREA_HIGH - SWAYS_LOW) / 2;
	for (sOffset.Init(0, -200); sOffset.y <= 40; sOffset.y += 40)
	{
		DrawStanding(&cCity, &cStore, sMiddle, sOffset, SWAYS_AREA_HIGH, &auiHigh);
		DrawStanding(&cCity, &cStore, sMiddle, sOffset, SWAYS_LOW, &auiLow);
		iUnlike = 0;
		for (ui = 0; ui < auiLow.NumElements(); ui++)
		{
			iUnlike += (*auiLow.Get(ui) != *auiHigh.Get(uiFrom + ui)) ? 1 : 0;
		}
		AssertInt(0, iUnlike);
		auiLow.Kill();
		auiHigh.Kill();
	}
	cStore.Kill();
	cCity.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestSwaySprings(void)
{
	BeginTests();

	ObjectsInit();
	TestSwayPlaces();
	TestSwayNames();
	TestSwayView();
	TestSwayRoots();
	TestSwayPicture();
	TestSwayWinds();
	TestSwayTime();
	TestSwayBare();
	TestSwayPictures();
	TestAreaSways();
	TestSwaysPastEdge();
	ObjectsKill(false);

	TestStatistics();
}

