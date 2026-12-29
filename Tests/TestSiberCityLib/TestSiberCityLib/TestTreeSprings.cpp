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
#include "SiberCityLib/CityLayout.h"
#include "SiberCityLib/TreeSprings.h"
#include "StandardLib/Objects.h"
#include "TestLib/Assert.h"


#define SPRINGS_WIDE	64
#define SPRINGS_HIGH	80
#define SPRINGS_FOOT	77
#define SPRINGS_LATER	20000
#define SPRINGS_FARTHEST	14
#define SPRINGS_LAYERS		".." _FS_ ".." _FS_ ".." _FS_ "Pictures" _FS_ "Layers"
#define SPRINGS_TREES		24
#define SPRINGS_HEALTHS		5


//The trunk, and a branch to each side of it, in the first turn.
static const char	gszSpringsTree[] =
	"turn layer depth joint-x joint-y middle-x middle-y weight sheet-x sheet-y wide high left top corner-x corner-y\n"
	"1 24 -100 0.0 0.0 0.0 0.0 0 80 0 30 10 17 70 -9 -60\n"
	"1 2 -100 32.0 50.0 14.0 38.0 600 10 0 20 20 4 28 -9 -60\n"
	"1 0 0 32.0 77.0 32.0 20.0 0 0 0 4 70 30 8 -9 -60\n"
	"1 1 120 32.0 40.0 50.0 24.0 400 40 0 20 20 40 14 -9 -60\n";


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
	pcView->Init(&cPlaces, &cSheet, 0);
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
	CChars				szText;

	cPlaces.Init();
	AssertTrue(cPlaces.Read(gszSpringsTree));
	AssertInt(4, cPlaces.NumLayers(0));
	AssertInt(0, cPlaces.NumLayers(1));
	AssertInt(TREE_LAYER_GROUND, cPlaces.Get(0, 0)->iLayer);
	AssertInt(2, cPlaces.Get(0, 1)->iLayer);
	AssertInt(TREE_LAYER_TRUNK, cPlaces.Get(0, 2)->iLayer);
	AssertNull(cPlaces.Get(0, 4));
	psPlace = cPlaces.Get(0, 3);
	AssertInt(120, psPlace->iDepth);
	AssertInt(24, (int32)psPlace->sMiddle.y);
	AssertInt(400, psPlace->iWeight);
	AssertInt(40, psPlace->sSheet.x);
	AssertInt(20, psPlace->sSize.y);
	AssertInt(14, psPlace->sPlace.y);
	AssertInt(-60, psPlace->sCorner.y);

	szText.Init();
	cPlaces.Write(&szText);
	AssertString(gszSpringsTree, szText.Text());
	szText.Kill();

	AssertFalse(cPlaces.Read(""));
	AssertFalse(cPlaces.Read("turn layer\n"));
	AssertFalse(cPlaces.Read("turn layer\n1 2 3\n"));
	AssertFalse(cPlaces.Read("turn layer\n5 0 0 1 1 1 1 0 0 0 4 4 0 0 0 0\n"));
	AssertFalse(cPlaces.Read("turn layer\n1 0 0 1 1 1 1 0 250 0 40 4 0 0 0 0\n"));
	AssertFalse(cPlaces.Read("turn layer\n1 0 0 1 1 1 1 0 0 0 4 4 0 0 0 0\nthe rest\n"));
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
	AssertInt(4, cView.NumLayers());
	AssertInt(60, cView.GetSize().x);
	AssertInt(SPRINGS_HIGH, cView.GetSize().y);
	AssertInt((int32)(COLOUR_OPAQUE | 3), (int32)cPicture.Get(4, 28));
	AssertInt((int32)TREE_LAYER_EDGE, (int32)cPicture.Get(3, 28));
	AssertInt(0x0c, (int32)(cPicture.Get(3, 28) & 0xff));	//Red.
	AssertInt((int32)COLOUR_CLEAR, (int32)cPicture.Get(2, 28));
	AssertInt((int32)COLOUR_CLEAR, (int32)cPicture.Get(3, 27));
	AssertInt((int32)(COLOUR_OPAQUE | 1), (int32)cPicture.Get(30, 20));
	AssertInt((int32)(COLOUR_OPAQUE | 25), (int32)cPicture.Get(20, 79));
	AssertInt((int32)COLOUR_CLEAR, (int32)cPicture.Get(16, 79));
	AssertInt((int32)(COLOUR_OPAQUE | 25), (int32)cPicture.Get(31, 78));
	AssertInt((int32)(COLOUR_OPAQUE | 2), (int32)cPicture.Get(40, 14));

	AssertInt(SPRINGS_HIGH, (int32)cView.Get(3)->mafSways.NumElements());
	AssertTrue(*cView.Get(3)->mafSways.Get(16) > *cView.Get(3)->mafSways.Get(32));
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
	AssertInt(0, GetFarthest(&cSprings, 1));
	AssertInt(0, GetFarthest(&cSprings, 2));
	AssertInt(0, GetFarthest(&cSprings, 3));
	AssertInt(0, cSprings.GetRise(3));
	cSprings.Kill();

	cWind.mfStrength = 1.1f;
	cSprings.Init(&cView, SInt32Vec2(5, 5), false);
	cSprings.MoveTo(&cWind, SPRINGS_LATER);
	iRight = GetFarthest(&cSprings, 3);
	AssertTrue(iRight > 0);
	AssertTrue(GetFarthest(&cSprings, 1) > 0);
	AssertTrue((GetFarthest(&cSprings, 2) > 0) && (GetFarthest(&cSprings, 2) < iRight));
	AssertInt(0, cSprings.GetShift(2, SPRINGS_FOOT));
	AssertInt(0, GetFarthest(&cSprings, 0));
	cSprings.Kill();

	cWind.mfStrength = -1.1f;
	cSprings.Init(&cView, SInt32Vec2(5, 5), false);
	cSprings.MoveTo(&cWind, SPRINGS_LATER);
	AssertTrue(abs(GetFarthest(&cSprings, 3) + iRight) <= 1);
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
		iFarthest = Greater(iFarthest, abs(GetFarthest(&cOften, 3)));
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
// Each of a tree's turns has a trunk and branches, all of which are on its sheet, and even a strong wind moves none of them far.
//
//////////////////////////////////////////////////////////////////////////
static void AssertTreeLayers(CTreeLayerPlaces* pcPlaces, CColourPicture* pcSheet)
{
	CTreeLayerView	cView;
	CTreeSprings	cSprings;
	CTestWind		cWind;
	int32			iTrunks;
	int32			iFarthest;
	int32			iTurn;
	int32			iTime;
	int32			i;
	int32			y;

	cWind.mbGusts = true;
	cWind.mfStrength = 1.1f;
	for (iTurn = 0; iTurn < TREE_LAYER_TURNS; iTurn++)
	{
		cView.Init(pcPlaces, pcSheet, iTurn);
		cSprings.Init(&cView, SInt32Vec2(iTurn, 5), false);
		iTrunks = 0;
		iFarthest = 0;
		for (i = 0; i < cView.NumLayers(); i++)
		{
			iTrunks += (cView.Get(i)->sPlace.iLayer == TREE_LAYER_TRUNK) ? 1 : 0;
			AssertTrue((i == 0) || (cView.Get(i)->sPlace.iDepth >= cView.Get(i - 1)->sPlace.iDepth));
		}
		for (iTime = 0; iTime < SPRINGS_LATER / 4; iTime += 100)
		{
			cSprings.MoveTo(&cWind, iTime);
			for (i = 0; i < cView.NumLayers(); i++)
			{
				for (y = cView.Get(i)->sPlace.sPlace.y; y < cView.Get(i)->sPlace.sPlace.y + cView.Get(i)->sPlace.sSize.y; y++)
				{
					iFarthest = Greater(iFarthest, abs(cSprings.GetShift(i, y)));
				}
			}
		}
		AssertInt(1, iTrunks);
		AssertTrue(cView.NumLayers() >= 4);
		AssertTrue((iFarthest > 0) && (iFarthest < SPRINGS_FARTHEST));
		cSprings.Kill();
		cView.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The city's trees, in all their healths.
//
//////////////////////////////////////////////////////////////////////////
void TestTreeLayersPictures(void)
{
	CTreeLayerPlaces	cPlaces;
	CArrayChars			aszNames;
	CFileUtil			cFileUtil;
	CTextFile			cText;
	CColourPicture		cSheet;
	CChars				szFile;
	size				ui;

	ObjectsInit();
	aszNames.Init();
	cFileUtil.FindFilesWithExtension(SPRINGS_LAYERS, "txt", &aszNames);
	AssertInt(SPRINGS_TREES * SPRINGS_HEALTHS, (int32)aszNames.NumElements());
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
		AssertTrue(cSheet.LoadSized(szFile.Text(), TREE_LAYER_SHEET * TREE_LAYER_TURNS, TREE_LAYER_SHEET));
		AssertTreeLayers(&cPlaces, &cSheet);
		cSheet.Kill();
		cPlaces.Kill();
		cText.Kill();
		szFile.Kill();
	}
	aszNames.Kill();
	ObjectsKill();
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
	AssertInt(0, GetFarthest(&cBare, 2));
	AssertTrue(GetFarthest(&cBare, 3) > 0);
	AssertTrue(GetFarthest(&cBare, 3) < GetFarthest(&cLeafy, 3));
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
	TestTreeLayersPictures();

	TestStatistics();
}
