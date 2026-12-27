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
#include "SiberCityLib/AreaChanges.h"
#include "SiberCityLib/CityMaker.h"
#include "SiberCityLib/CitySimulation.h"
#include "SiberCityLib/PlumePictures.h"
#include "StandardLib/Objects.h"
#include "SupportLib/ImageChannel.h"
#include "TestLib/Assert.h"


void	KeepColours(Ptr<CImage> pImage, CArrayTemplate<uint32>* pauiDest);
int32	CountChangedColours(Ptr<CImage> pImage, CArrayTemplate<uint32>* pauiBefore);


//////////////////////////////////////////////////////////////////////////
//
// The first frame is the picture as it was, every other is unlike it, and
// each pixel kept is one that does change.
//
//////////////////////////////////////////////////////////////////////////
void CheckChangingProp(CChangingPictures* pcPictures, CPictureStore* pcStore, uint16 uiProp, EPictureChange eChange, int32 iFrames)
{
	SChangingPicture*	psPicture;
	SPropPicture*		psProp;
	SChangingPixel*		psPixel;
	size				uiPicture;
	size				uiPixels;
	size				ui;
	int32				iFrame;
	int32				iUnlike;
	int32				iChanged;
	int32				iStill;

	uiPicture = pcStore->GetPropPictures()->Find(uiProp, 0);
	psProp = pcStore->GetPropPictures()->Get(uiPicture);
	psPicture = pcPictures->Get(pcStore->NumPatternPictures() + uiPicture);
	AssertTrue(psPicture != NULL);
	AssertInt(eChange, psPicture->eChange);
	AssertInt(iFrames, psPicture->iFrames);
	uiPixels = psPicture->asPixels.NumElements();
	AssertTrue(uiPixels > 0);
	AssertSize(uiPixels * iFrames, psPicture->asColours.NumElements());

	iUnlike = 0;
	for (ui = 0; ui < uiPixels; ui++)
	{
		psPixel = psPicture->asPixels.Get(ui);
		iUnlike += (*psPicture->asColours.Get(ui) == psProp->cColours.Get(psPixel->uiX, psPixel->uiY)) ? 0 : 1;
	}
	AssertInt(0, iUnlike);
	iStill = 0;
	for (iFrame = 1; iFrame < iFrames; iFrame++)
	{
		iChanged = 0;
		for (ui = 0; ui < uiPixels; ui++)
		{
			iChanged += (*psPicture->asColours.Get(iFrame * uiPixels + ui) != *psPicture->asColours.Get(ui)) ? 1 : 0;
		}
		iStill += (iChanged > 0) ? 0 : 1;
	}
	AssertTrue(iStill <= ((eChange == PC_Fan) ? 3 : ((eChange == PC_Show) ? SCREEN_SHOWS - 1 : 0)));		//A guide's fan is the same after some of a turn, and all its shows are.
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestChangingProps(CCityMaker* pcMaker)
{
	CPictureStore		cStore;
	CChangingPictures	cPictures;

	cStore.Init(&pcMaker->mcGrid, &pcMaker->mcPictures, NULL);
	cPictures.Init(&cStore, pcMaker->mcGrid.GetPropTable());
	CheckChangingProp(&cPictures, &cStore, PR_Antenna, PC_Beacon, 2);
	CheckChangingProp(&cPictures, &cStore, PR_PublicTerminal, PC_Screen, 1 + SCREEN_FRAMES);
	CheckChangingProp(&cPictures, &cStore, PR_Sign, PC_Neon, 1 + NEON_LETTERS);
	CheckChangingProp(&cPictures, &cStore, PR_Sign + PROP_SIGNS - 1, PC_Neon, 1 + NEON_LETTERS);
	CheckChangingProp(&cPictures, &cStore, PR_BladeSign, PC_Neon, 1 + NEON_LETTERS);
	CheckChangingProp(&cPictures, &cStore, PR_TallSign + PROP_TALL_SIGNS - 1, PC_Neon, 1 + NEON_LETTERS);
	CheckChangingProp(&cPictures, &cStore, PR_BigScreen, PC_Show, SCREEN_SHOWS + 1);
	CheckChangingProp(&cPictures, &cStore, PR_BigScreen + 2 * SCREEN_SHOWS - 1, PC_Show, SCREEN_SHOWS + 1);
	CheckChangingProp(&cPictures, &cStore, PR_AirConditioner, PC_Fan, FAN_TURNS);
	AssertTrue(cPictures.Get(cStore.NumPatternPictures() + cStore.GetPropPictures()->Find(PR_Bin, 0)) == NULL);
	AssertTrue(cPictures.Get(cStore.NumPatternPictures() + cStore.GetPropPictures()->Find(PR_Tree, 0)) == NULL);
	AssertTrue(cPictures.Get(cStore.NumPatternPictures() + cStore.GetPropPictures()->Find(PR_Balcony, 0)) == NULL);
	cPictures.Kill();
	cStore.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Drawn on every tick, an area is the same as when it's drawn on only the
// last of them; only the pixels of what changes ever do; and what hasn't
// changed isn't drawn again.
//
//////////////////////////////////////////////////////////////////////////
void TestAreaChangesDraw(CCityMaker* pcMaker)
{
	CPictureStore			cStore;
	Ptr<CCitySimulation>	pSimulation;
	CAreaChanges			cChanges;
	CArrayTemplate<uint32>	auiBefore;
	CArrayTemplate<uint32>	auiEach;
	Ptr<CCityArea>			pArea;
	SInt32Vec2				sMiddle;
	size					ui;
	size					uiMost;
	int32					iPixels;
	int32					iTick;
	int32					iTotal;
	int32					iX;
	int32					iY;
	int32					iOutside;

	cStore.Init(&pcMaker->mcGrid, &pcMaker->mcPictures, NULL);
	pSimulation = OPMalloc<CCitySimulation>(pcMaker, 0, 1);
	cChanges.Init(&pcMaker->mcGrid, &cStore, &pcMaker->mcRooms);
	//Every object is checked each time one is added in a debug build, which is too slow for an area's pictures, so they're
	//checked once at the end.
	gcObjects.DisableValidation();
	pArea = OTMalloc<CCityArea>(&pcMaker->mcGrid, &cStore, 480, 320, BD_Max);

	//The busiest of a few places.
	uiMost = 0;
	sMiddle.Init(0, 0);
	for (iY = 100; iY < 500; iY += 90)
	{
		for (iX = 100; iX < 500; iX += 90)
		{
			AssertTrue(pArea->Show(SInt32Vec2(iX, iY), CITY_LEVELS_MAX));
			cChanges.Find(pArea);
			if (cChanges.NumChanges() > uiMost)
			{
				uiMost = cChanges.NumChanges();
				sMiddle.Init(iX, iY);
			}
		}
	}
	AssertTrue(uiMost > 5);

	AssertTrue(pArea->Show(sMiddle, CITY_LEVELS_MAX));
	KeepColours(pArea->GetImage(), &auiBefore);
	cChanges.Find(pArea);
	AssertSize(uiMost, cChanges.NumChanges());
	iPixels = 0;
	iOutside = 0;
	for (ui = 0; ui < cChanges.NumChanges(); ui++)
	{
		iPixels += cChanges.GetChange(ui)->iPixels;
		iOutside += (cChanges.GetChange(ui)->iPixels <= (int32)cChanges.GetChange(ui)->psPicture->asPixels.NumElements()) ? 0 : 1;
	}
	AssertInt(0, iOutside);

	iTotal = 0;
	for (iTick = 0; iTick < 1000; iTick++)
	{
		iTotal += cChanges.Draw(pArea->GetImage(), &pSimulation, iTick);
	}
	AssertTrue(iTotal > 10);
	AssertInt(0, cChanges.Draw(pArea->GetImage(), &pSimulation, 999));
	AssertTrue(CountChangedColours(pArea->GetImage(), &auiBefore) <= iPixels);
	KeepColours(pArea->GetImage(), &auiEach);

	AssertTrue(pArea->Show(sMiddle, CITY_LEVELS_MAX));
	AssertInt(0, CountChangedColours(pArea->GetImage(), &auiBefore));
	cChanges.Find(pArea);
	cChanges.Draw(pArea->GetImage(), &pSimulation, 999);
	AssertInt(0, CountChangedColours(pArea->GetImage(), &auiEach));

	auiEach.Kill();
	auiBefore.Kill();
	gcObjects.EnableValidation();
	gcObjects.ValidateObjectsConsistency();
	pArea = NULL;
	cChanges.Kill();
	pSimulation = NULL;
	cStore.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Steam is thin and flames aren't, no frame is empty or like the one
// before it, and the last goes on to the first.
//
//////////////////////////////////////////////////////////////////////////
void TestPlumePictures(void)
{
	CPlumePictures	cPlumes;
	CColourPicture*	pcPicture;
	CColourPicture*	pcNext;
	int32			iKind;
	uint32			uiFrame;
	int32			iThin;
	int32			iUnlike;
	int32			x;
	int32			y;

	cPlumes.Init();
	for (iKind = 0; iKind < 2; iKind++)
	{
		for (uiFrame = 0; uiFrame < (uint32)((iKind == 0) ? STEAM_FRAMES : FLAME_FRAMES); uiFrame++)
		{
			pcPicture = (iKind == 0) ? cPlumes.GetSteam(uiFrame) : cPlumes.GetFlame(uiFrame);
			pcNext = (iKind == 0) ? cPlumes.GetSteam(uiFrame + 1) : cPlumes.GetFlame(uiFrame + 1);
			iThin = 0;
			iUnlike = 0;
			for (y = 0; y < pcPicture->GetHeight(); y++)
			{
				for (x = 0; x < pcPicture->GetWidth(); x++)
				{
					iThin += ((pcPicture->Get(x, y) != COLOUR_CLEAR) && ((pcPicture->Get(x, y) >> 24) != 255)) ? 1 : 0;
					iUnlike += (pcPicture->Get(x, y) != pcNext->Get(x, y)) ? 1 : 0;
				}
			}
			AssertInt((iKind == 0) ? (int32)pcPicture->NumDrawn() : 0, iThin);
			AssertTrue((pcPicture->NumDrawn() > 40) && (iUnlike > 10));
		}
	}
	AssertTrue(cPlumes.GetSteam(STEAM_FRAMES) == cPlumes.GetSteam(0));
	cPlumes.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// What's some of a picture or ground with a slab on it isn't a prop, though
// it comes after them.
//
//////////////////////////////////////////////////////////////////////////
void TestPartsDontChange(CCityMaker* pcMaker)
{
	CPictureStore		cStore;
	CChangingPictures	cChanging;
	SInt32Vec2			sPlace;
	size				uiPart;
	size				uiParts;
	size				uiProps;
	size				uiChanging;
	int32				x;
	int32				y;

	cStore.Init(&pcMaker->mcGrid, &pcMaker->mcPictures, NULL);
	cChanging.Init(&cStore, pcMaker->mcGrid.GetPropTable());
	uiParts = 0;
	uiProps = 0;
	uiChanging = 0;
	for (y = 0; y < pcMaker->mcGrid.GetDepth(); y++)
	{
		for (x = 0; x < pcMaker->mcGrid.GetWidth(); x++)
		{
			if (cStore.FindShownCell(x, y, pcMaker->mcGrid.GetGroundLevel(x, y), &uiPart, &sPlace) && cStore.FindPart(&uiPart, RP_Cut))
			{
				uiProps += cStore.IsProp(uiPart) ? 1 : 0;
				uiParts += cStore.IsPart(uiPart) ? 1 : 0;
				uiChanging += (cChanging.Get(uiPart) != NULL) ? 1 : 0;
			}
		}
	}
	AssertTrue(uiParts > 100);
	AssertSize(0, uiProps);
	AssertSize(0, uiChanging);
	cChanging.Kill();
	cStore.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestAreaChanges(void)
{
	CCityMaker	cMaker;

	BeginTests();
	ObjectsInit();
	ImageChannelDescriptorInit();

	cMaker.Init();
	cMaker.Make(1);
	TestChangingProps(&cMaker);
	TestPartsDontChange(&cMaker);
	TestAreaChangesDraw(&cMaker);
	TestPlumePictures();
	cMaker.Kill();

	ImageChannelDescriptorKill();
	ObjectsKill(false);
	TestStatistics();
}
