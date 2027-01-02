/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela TestSiberCityLib

Codaphela TestSiberCityLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela TestSiberCityLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela TestSiberCityLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include "BaseLib/FileUtil.h"
#include "SiberCityLib/ChangingPictures.h"
#include "SiberCityLib/CityArea.h"
#include "SiberCityLib/CityMaker.h"
#include "SiberCityLib/GroundSlabs.h"
#include "SiberCityLib/LineBuilder.h"
#include "StandardLib/Objects.h"
#include "SupportLib/ImageChannel.h"
#include "TestLib/Assert.h"
#include "TestCityHelpers.h"


#define TEST_SLAB_PICTURES	"Output" _FS_ "GroundSlabs"
#define TEST_SLAB_BLUE		20		//Of the first slab, and one more for each after it.


//////////////////////////////////////////////////////////////////////////
//
// The slabs' pictures but for the last uiMissing of them.  Each pixel says
// where it is, in blocks of iBlock, and on which slab.
//
//////////////////////////////////////////////////////////////////////////
void SaveTestSlabs(size uiMissing, int32 iBlock)
{
	CFileUtil		cFileUtil;
	CColourPicture	cPicture;
	CChars			szFileName;
	size			ui;
	int32			i;

	cFileUtil.RemoveDir(TEST_SLAB_PICTURES);
	cFileUtil.TouchDir(TEST_SLAB_PICTURES _FS_ "Grounds");
	for (ui = 0; ui < NumGroundSlabs() - uiMissing; ui++)
	{
		cPicture.Init(SLAB_WIDTH, SLAB_HEIGHT);
		for (i = 0; i < SLAB_WIDTH * SLAB_HEIGHT; i++)
		{
			cPicture.Set(i % SLAB_WIDTH, i / SLAB_WIDTH, Set32BitColour((uint32)(i % SLAB_WIDTH / iBlock * iBlock), (uint32)(i / SLAB_WIDTH / iBlock * iBlock), (uint32)(TEST_SLAB_BLUE + ui), (uint32)255));
		}
		GetPaintedFileName(&szFileName, TEST_SLAB_PICTURES, "Grounds", gasGroundSlabs[ui].szName);
		AssertTrue(cPicture.Save(szFileName.Text()));
		szFileName.Kill();
		cPicture.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The weights of a kind's slabs are out of GetChance's hundred.
//
//////////////////////////////////////////////////////////////////////////
void TestGroundSlabWeights(void)
{
	size	ui;
	size	uiOther;
	int32	iSum;

	for (ui = 0; ui < NumGroundSlabs(); ui++)
	{
		iSum = 0;
		for (uiOther = 0; uiOther < NumGroundSlabs(); uiOther++)
		{
			iSum += (gasGroundSlabs[uiOther].uiKind == gasGroundSlabs[ui].uiKind) ? gasGroundSlabs[uiOther].iWeight : 0;
		}
		AssertInt(100, iSum);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The parts nine game cells show are one slab with nothing cut or moved,
// or the same seen in a mirror.
//
//////////////////////////////////////////////////////////////////////////
void TestGroundSlabParts(void)
{
	CGroundSlabs	cSlabs;
	SInt32Vec2		sPlace;
	size			uiPart;
	ARGB32			sColour;
	int32			aiUses[2];
	int32			iMirrored;
	int32			iWrong;
	int32			iAcross;
	int32			iDown;
	int32			i;
	int32			x;
	int32			y;

	cSlabs.Init(NULL);
	AssertSize(0, cSlabs.NumParts());
	AssertFalse(cSlabs.HasSlabs(FK_Asphalt));
	AssertSize(SLAB_NONE, cSlabs.Find(FK_Asphalt, 5, 5));
	cSlabs.Kill();
	SaveTestSlabs(1, 1);
	cSlabs.Init(TEST_SLAB_PICTURES);
	AssertSize(0, cSlabs.NumParts());
	cSlabs.Kill();

	SaveTestSlabs(0, 1);
	cSlabs.Init(TEST_SLAB_PICTURES);
	AssertSize(NumGroundSlabs() * 2 * SLAB_PARTS, cSlabs.NumParts());
	AssertTrue(cSlabs.HasSlabs(FK_Asphalt));
	AssertFalse(cSlabs.HasSlabs(FK_TactilePaving));
	AssertSize(SLAB_NONE, cSlabs.Find(FK_TactilePaving, 5, 5));
	aiUses[0] = 0;
	aiUses[1] = 0;
	iWrong = 0;
	for (y = 0; y < 30; y++)
	{
		for (x = 0; x < 30; x++)
		{
			uiPart = cSlabs.Find(FK_Asphalt, x, y);
			iMirrored = (int32)(uiPart / SLAB_PARTS) % 2;
			aiUses[iMirrored]++;
			sPlace = GetScreenPlace(x % SLAB_CELLS, y % SLAB_CELLS, 0);
			for (i = 0; i < GROUND_WIDTH * GROUND_HEIGHT; i++)
			{
				iAcross = SLAB_WIDTH / 2 + sPlace.x - GROUND_WIDTH / 2 + i % GROUND_WIDTH;
				iDown = sPlace.y + i / GROUND_WIDTH;
				sColour = Set32BitColour((uint32)((iMirrored == 1) ? (SLAB_WIDTH - 1 - iAcross) : iAcross), (uint32)iDown, (uint32)(TEST_SLAB_BLUE + uiPart / (2 * SLAB_PARTS)), (uint32)255);
				iWrong += (cSlabs.Get(uiPart)[i] != sColour) ? 1 : 0;
			}
		}
	}
	AssertInt(0, iWrong);
	AssertTrue(aiUses[0] > 200);
	AssertTrue(aiUses[1] > 200);
	cSlabs.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A city's roads and roofs show slabs and what's under a building doesn't,
// and its area is as the store draws them.  A slab is as near as the ground is.
//
//////////////////////////////////////////////////////////////////////////
void TestGroundSlabsInCity(void)
{
	CCity			cCity;
	CPictureStore	cStore;
	Ptr<CCityArea>	pArea;
	CColourPicture	cExpected;
	CDepthPicture	cDepths;
	CDepthPicture	cSlabDepths;
	SInt32Vec2		sPlace;
	size			uiPicture;
	size			uiShown;
	int32			iLevel;
	int32			iTop;
	int32			iSlabs;
	int32			iCovered;
	int32			iWrong;
	int32			iRoads;
	int32			iRoofs;
	int32			x;
	int32			y;

	SaveTestSlabs(0, 40);
	cCity.Init();
	MakeCity(&cCity, 4, 96, 96, 40);
	cStore.Init(cCity.GetGrid(), cCity.GetPictures(), TEST_SLAB_PICTURES);
	AssertSize(0, cStore.GetPainting()->NumFinished());
	iSlabs = 0;
	iCovered = 0;
	iRoads = 0;
	iRoofs = 0;
	iWrong = 0;
	uiPicture = 0;
	uiShown = 0;
	for (y = 0; y < 96; y++)
	{
		for (x = 0; x < 96; x++)
		{
			iLevel = cCity.GetGrid()->GetGroundLevel(x, y);
			AssertTrue(cStore.FindCell(x, y, iLevel, &uiPicture, &sPlace));
			AssertTrue(cStore.FindShownCell(x, y, iLevel, &uiShown, &sPlace));
			iWrong += cStore.HasSlab(uiPicture) ? 1 : 0;
			if (cCity.GetGrid()->GetPattern(x, y, iLevel + 1).uiPattern != PATTERN_AIR)
			{
				iCovered += cStore.HasSlab(uiShown) ? 1 : 0;
			}
			iTop = iLevel;
			while (cCity.GetGrid()->GetPattern(x, y, iTop + 1).uiPattern != PATTERN_AIR)
			{
				iTop++;
			}
			if ((iTop > iLevel) && cStore.FindShownCell(x, y, iTop, &uiShown, &sPlace))
			{
				iRoofs += cStore.HasSlab(uiShown) ? 1 : 0;
			}
			if ((cCity.GetLayout()->GetGround(x, y) == CG_Arterial) || (cCity.GetLayout()->GetGround(x, y) == CG_Street))
			{
				iRoads++;
				iSlabs += cStore.HasSlab(uiShown) ? 1 : 0;
				if (iRoads % 40 == 1)
				{
					AssertInt((int32)uiPicture, (int32)cStore.GetShape(uiShown));
					AssertInt(cStore.GetColours(uiShown)->GetWidth(), cStore.GetSize(uiShown).x);
					AssertInt(cStore.GetColours(uiShown)->GetHeight(), cStore.GetSize(uiShown).y);
					cDepths.Init();
					cSlabDepths.Init();
					cStore.DrawDepths(&cDepths, uiPicture);
					cStore.DrawDepths(&cSlabDepths, uiShown);
					AssertInt(cDepths.GetHeight(), cSlabDepths.GetHeight());
					AssertInt(cDepths.Get(40, 60), cSlabDepths.Get(40, 60));
					cSlabDepths.Kill();
					cDepths.Kill();
				}
			}
		}
	}
	AssertInt(0, iWrong);
	AssertInt(0, iCovered);
	AssertTrue(iRoads > 500);
	AssertInt(iRoads, iSlabs);
	AssertTrue(iRoofs > 200);

	pArea = OTMalloc<CCityArea>(cCity.GetGrid(), &cStore, 320, 240);
	sPlace.Init(48, 48);
	pArea->Show(sPlace, 40);
	DrawExpectedArea(cCity.GetGrid(), &cStore, pArea, &cExpected);
	AssertInt(0, CountDifferentPixels(pArea, &cExpected));
	cExpected.Kill();
	pArea = NULL;
	cStore.Kill();
	cCity.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The canal's bed has slabs with its water out, though it's under the ground and its picture's of water.  With its water it has none.
//
//////////////////////////////////////////////////////////////////////////
void TestBedSlabs(void)
{
	CCity			cCity;
	CPictureStore	cStore;
	SInt32Vec2		sPlace;
	size			uiPicture;
	size			uiShown;
	size			uiFirst;
	int32			iBeds;
	int32			iSlabs;
	int32			iSame;
	int32			iWrong;
	int32			iLevel;
	int32			x;
	int32			y;

	cCity.Init();
	MakeCity(&cCity, 1, 512, 512);
	SaveTestSlabs(0, 1);
	cStore.Init(cCity.GetGrid(), cCity.GetPictures(), TEST_SLAB_PICTURES);
	iBeds = 0;
	iSlabs = 0;
	iSame = 0;
	iWrong = 0;
	uiFirst = 0;
	for (y = 0; y < cCity.GetLayout()->GetDepth(); y += 2)
	{
		for (x = 0; x < cCity.GetLayout()->GetWidth(); x += 2)
		{
			iLevel = cCity.GetGrid()->GetGroundLevel(x, y) - CANAL_UNDER;
			if (!IsCanalWater(cCity.GetLayout(), x, y) || !cStore.FindShownCell(x, y, iLevel, &uiPicture, &sPlace))
			{
				continue;
			}
			iBeds++;
			iWrong += cStore.HasSlab(uiPicture) ? 1 : 0;
			uiShown = uiPicture;
			if (cStore.FindDryPart(&uiShown, x, y))
			{
				iSlabs += cStore.HasSlab(uiShown) ? 1 : 0;
				uiFirst = (uiFirst == 0) ? uiShown : uiFirst;
				iSame += (uiShown == uiFirst) ? 1 : 0;
				iWrong += ((cStore.GetSize(uiShown).x == cStore.GetColours(uiShown)->GetWidth()) && (cStore.GetSize(uiShown).y == cStore.GetColours(uiShown)->GetHeight())) ? 0 : 1;
			}
		}
	}
	AssertTrue(iBeds > 200);
	AssertInt(iBeds, iSlabs);
	AssertTrue(iSame < iBeds / 10);
	AssertInt(0, iWrong);
	cStore.Kill();
	cCity.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A glass roof's panes go out, though they're a slab's, and no other slab changes.
//
//////////////////////////////////////////////////////////////////////////
void TestLitRoofs(void)
{
	CCity				cCity;
	CPictureStore		cStore;
	CChangingPictures	cChanging;
	SChangingPicture*	psChanging;
	STurnedPattern		sTop;
	SInt32Vec2			sPlace;
	size				uiShown;
	int32				iLit;
	int32				iDark;
	int32				iWrong;
	int32				iTop;
	int32				x;
	int32				y;

	cCity.Init();
	MakeCity(&cCity, 1);
	SaveTestSlabs(0, 40);	//Some of each is as orange as a lit pane.
	cStore.Init(cCity.GetGrid(), cCity.GetPictures(), TEST_SLAB_PICTURES);
	cChanging.Init(&cStore, cCity.GetGrid()->GetPropTable());
	iLit = 0;
	iDark = 0;
	iWrong = 0;
	uiShown = 0;
	for (y = 0; y < cCity.GetLayout()->GetDepth(); y += 2)
	{
		for (x = 0; x < cCity.GetLayout()->GetWidth(); x += 2)
		{
			iTop = cCity.GetGrid()->GetLevels(x, y) - 1;
			sTop = cCity.GetGrid()->GetPattern(x, y, iTop);
			if ((sTop.uiPattern == PATTERN_AIR) || !cStore.FindShownCell(x, y, iTop, &uiShown, &sPlace) || !cStore.HasSlab(uiShown))
			{
				continue;
			}
			psChanging = cChanging.Get(uiShown);
			if (cStore.HasLitSlab(uiShown))
			{
				iLit++;
				iWrong += ((psChanging == NULL) || (psChanging->eChange != PC_Window)) ? 1 : 0;
			}
			else
			{
				iDark++;
				iWrong += (psChanging != NULL) ? 1 : 0;
			}
		}
	}
	AssertInt(0, iWrong);
	AssertTrue(iLit > 20);
	AssertTrue(iDark > 1000);
	cChanging.Kill();
	cStore.Kill();
	cCity.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestGroundSlabs(void)
{
	BeginTests();
	ObjectsInit();
	ImageChannelDescriptorInit();

	TestGroundSlabWeights();
	TestGroundSlabParts();
	TestGroundSlabsInCity();
	TestBedSlabs();
	TestLitRoofs();

	ImageChannelDescriptorKill();
	ObjectsKill(false);
	TestStatistics();
}
