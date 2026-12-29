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
#include "SiberCityLib/CityLayout.h"
#include "SiberCityLib/TreeSprings.h"
#include "TestLib/Assert.h"


#define SPRINGS_WIDE	64
#define SPRINGS_HIGH	80
#define SPRINGS_FOOT	77
#define SPRINGS_LATER	20000
#define SPRINGS_FARTHEST	14


//The trunk, and a branch to each side of it, in the first turn.
static const char	gszSpringsTree[] =
	"turn layer depth joint-x joint-y middle-x middle-y weight sheet-x sheet-y wide high left top\n"
	"1 2 -100 32.0 50.0 14.0 38.0 600 10 0 20 20 4 28\n"
	"1 0 0 32.0 77.0 32.0 20.0 0 0 0 4 70 30 8\n"
	"1 1 120 32.0 40.0 50.0 24.0 400 40 0 20 20 40 14\n";


//Gusts from the left, or as strong all the time.
class CTestWind : public CTreeWind
{
public:
	float32	mfStrength;
	bool	mbGusts;

	float32	GetStrength(SInt32Vec2 sPlace, int64 iMilliseconds);
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
float32 CTestWind::GetStrength(SInt32Vec2 sPlace, int64 iMilliseconds)
{
	return mbGusts ? mfStrength * fmaxf(0.0f, sinf((iMilliseconds % 4000) * ONCE_ROUND / 4000.0f)) : mfStrength;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeView(CTreeLayerView* pcView)
{
	CTreeLayerPlaces	cPlaces;
	STreeLayerPlace*	psPlace;
	CColourPicture		cSheet;
	int32				x;
	int32				y;
	int32				i;

	cPlaces.Init();
	AssertTrue(cPlaces.Read(gszSpringsTree));
	cSheet.Init(TREE_LAYER_SHEET * TREE_LAYER_TURNS, TREE_LAYER_SHEET);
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
	pcView->Init(&cPlaces, &cSheet, 0, SInt32Vec2(SPRINGS_WIDE, SPRINGS_HIGH));
	cSheet.Kill();
	cPlaces.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The farthest any row of a layer goes to the right, or to the left if that's farther.
//
//////////////////////////////////////////////////////////////////////////
static int32 GetFarthest(CTreeSprings* pcSprings, int32 iLayer)
{
	int32	iFarthest;
	int32	y;

	iFarthest = 0;
	for (y = 0; y < SPRINGS_HIGH; y++)
	{
		iFarthest = (abs(pcSprings->GetShift(iLayer, y)) > abs(iFarthest)) ? pcSprings->GetShift(iLayer, y) : iFarthest;
	}
	return iFarthest;
}


//////////////////////////////////////////////////////////////////////////
//
// The layers are read in the order that they're drawn in, and a file that's wrong gives none.
//
//////////////////////////////////////////////////////////////////////////
void TestTreeLayerPlaces(void)
{
	CTreeLayerPlaces	cPlaces;
	STreeLayerPlace*	psPlace;

	cPlaces.Init();
	AssertTrue(cPlaces.Read(gszSpringsTree));
	AssertInt(3, cPlaces.NumLayers(0));
	AssertInt(0, cPlaces.NumLayers(1));
	AssertInt(2, cPlaces.Get(0, 0)->iLayer);
	AssertInt(TREE_LAYER_TRUNK, cPlaces.Get(0, 1)->iLayer);
	AssertNull(cPlaces.Get(0, 3));
	psPlace = cPlaces.Get(0, 2);
	AssertInt(120, psPlace->iDepth);
	AssertInt(24, (int32)psPlace->sMiddle.y);
	AssertInt(400, psPlace->iWeight);
	AssertInt(40, psPlace->sSheet.x);
	AssertInt(20, psPlace->sSize.y);
	AssertInt(14, psPlace->sPlace.y);

	AssertFalse(cPlaces.Read(""));
	AssertFalse(cPlaces.Read("turn layer\n"));
	AssertFalse(cPlaces.Read("turn layer\n1 2 3\n"));
	AssertFalse(cPlaces.Read("turn layer\n5 0 0 1 1 1 1 0 0 0 4 4 0 0\n"));
	AssertFalse(cPlaces.Read("turn layer\n1 0 0 1 1 1 1 0 250 0 40 4 0 0\n"));
	AssertFalse(cPlaces.Read("turn layer\n1 0 0 1 1 1 1 0 0 0 4 4 0 0\nthe rest\n"));
	AssertInt(0, cPlaces.NumLayers(0));
	cPlaces.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void AssertLayersName(const char* szExpected, const char* szProp)
{
	CChars	szName;

	GetTreeLayersName(&szName, szProp);
	AssertString(szExpected, szName.Text());
	szName.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestTreeLayersNames(void)
{
	AssertLayersName("birch", "birch lush");
	AssertLayersName("birch 2", "birch dying 2");
	AssertLayersName("street hook thorn", "street hook thorn dead");
	AssertLayersName("lamp", "lamp");
}


//////////////////////////////////////////////////////////////////////////
//
// Together they're the whole tree, with its edge only round the outside.
//
//////////////////////////////////////////////////////////////////////////
void TestTreeLayerView(void)
{
	CTreeLayerView	cView;
	CColourPicture	cPicture;

	MakeView(&cView);
	cPicture.Init(SPRINGS_WIDE, SPRINGS_HIGH);
	cView.Draw(&cPicture);
	AssertInt(3, cView.NumLayers());
	AssertInt((int32)(COLOUR_OPAQUE | 3), (int32)cPicture.Get(4, 28));
	AssertInt((int32)TREE_LAYER_EDGE, (int32)cPicture.Get(3, 28));
	AssertInt((int32)COLOUR_CLEAR, (int32)cPicture.Get(2, 28));
	AssertInt((int32)COLOUR_CLEAR, (int32)cPicture.Get(3, 27));
	AssertInt((int32)(COLOUR_OPAQUE | 1), (int32)cPicture.Get(30, 20));
	AssertInt((int32)(COLOUR_OPAQUE | 2), (int32)cPicture.Get(40, 14));

	AssertInt(SPRINGS_HIGH, (int32)cView.Get(2)->mafSways.NumElements());
	AssertTrue(*cView.Get(2)->mafSways.Get(16) > *cView.Get(2)->mafSways.Get(32));
	cPicture.Kill();
	cView.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// With no wind nothing moves, and one from the left moves everything to the right, but for the trunk's foot.  One from the right does the same the other way.
//
//////////////////////////////////////////////////////////////////////////
void TestTreeSpringsWind(void)
{
	CTreeLayerView	cView;
	CTreeSprings	cSprings;
	CTestWind		cWind;
	int32			iRight;

	MakeView(&cView);
	cWind.mbGusts = false;
	cWind.mfStrength = 0.0f;
	cSprings.Init(&cView, SInt32Vec2(5, 5), false);
	cSprings.MoveTo(&cWind, SPRINGS_LATER);
	AssertInt(0, GetFarthest(&cSprings, 0));
	AssertInt(0, GetFarthest(&cSprings, 1));
	AssertInt(0, GetFarthest(&cSprings, 2));
	AssertInt(0, cSprings.GetRise(2));
	cSprings.Kill();

	cWind.mfStrength = 1.1f;
	cSprings.Init(&cView, SInt32Vec2(5, 5), false);
	cSprings.MoveTo(&cWind, SPRINGS_LATER);
	iRight = GetFarthest(&cSprings, 2);
	AssertTrue(iRight > 0);
	AssertTrue(GetFarthest(&cSprings, 0) > 0);
	AssertTrue((GetFarthest(&cSprings, 1) > 0) && (GetFarthest(&cSprings, 1) < iRight));
	AssertInt(0, cSprings.GetShift(1, SPRINGS_FOOT));
	cSprings.Kill();

	cWind.mfStrength = -1.1f;
	cSprings.Init(&cView, SInt32Vec2(5, 5), false);
	cSprings.MoveTo(&cWind, SPRINGS_LATER);
	AssertTrue(abs(GetFarthest(&cSprings, 2) + iRight) <= 1);
	cSprings.Kill();
	cView.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Where a tree is depends on the time, and not on how often it's drawn.  One that's just come into view is where it would have been.
//
//////////////////////////////////////////////////////////////////////////
void TestTreeSpringsTime(void)
{
	CTreeLayerView	cView;
	CTreeSprings	cOften;
	CTreeSprings	cSeldom;
	CTreeSprings	cNew;
	CTestWind		cWind;
	int32			iFarthest;
	int32			iTime;
	int32			i;
	int32			y;

	MakeView(&cView);
	cWind.mbGusts = true;
	cWind.mfStrength = 1.1f;
	cOften.Init(&cView, SInt32Vec2(5, 5), false);
	cSeldom.Init(&cView, SInt32Vec2(5, 5), false);
	iFarthest = 0;
	for (iTime = 0; iTime <= SPRINGS_LATER; iTime += 7)
	{
		cOften.MoveTo(&cWind, iTime);
		iFarthest = Greater(iFarthest, abs(GetFarthest(&cOften, 2)));
		if (iTime % 2100 == 0)
		{
			cSeldom.MoveTo(&cWind, iTime);
			cNew.Init(&cView, SInt32Vec2(5, 5), false);
			cNew.MoveTo(&cWind, iTime);
			for (i = 0; i < cView.NumLayers(); i++)
			{
				AssertInt(cOften.GetRise(i), cSeldom.GetRise(i));
				for (y = 0; y < SPRINGS_HIGH; y++)
				{
					AssertInt(cOften.GetShift(i, y), cSeldom.GetShift(i, y));
					AssertTrue(abs(cOften.GetShift(i, y) - cNew.GetShift(i, y)) <= 1);
				}
			}
			cNew.Kill();
		}
	}
	AssertTrue((iFarthest > 1) && (iFarthest < SPRINGS_FARTHEST));
	cSeldom.Kill();
	cOften.Kill();
	cView.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Only a dead tree's branches move, and less far.
//
//////////////////////////////////////////////////////////////////////////
void TestTreeSpringsBare(void)
{
	CTreeLayerView	cView;
	CTreeSprings	cLeafy;
	CTreeSprings	cBare;
	CTestWind		cWind;

	MakeView(&cView);
	cWind.mbGusts = false;
	cWind.mfStrength = 1.5f;
	cLeafy.Init(&cView, SInt32Vec2(5, 5), false);
	cBare.Init(&cView, SInt32Vec2(5, 5), true);
	cLeafy.MoveTo(&cWind, SPRINGS_LATER);
	cBare.MoveTo(&cWind, SPRINGS_LATER);
	AssertInt(0, GetFarthest(&cBare, 1));
	AssertTrue(GetFarthest(&cBare, 2) > 0);
	AssertTrue(GetFarthest(&cBare, 2) < GetFarthest(&cLeafy, 2));
	cBare.Kill();
	cLeafy.Kill();
	cView.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestTreeSprings(void)
{
	BeginTests();

	TestTreeLayerPlaces();
	TestTreeLayersNames();
	TestTreeLayerView();
	TestTreeSpringsWind();
	TestTreeSpringsTime();
	TestTreeSpringsBare();

	TestStatistics();
}
