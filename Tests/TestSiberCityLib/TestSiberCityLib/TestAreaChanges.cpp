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
#include "SiberCityLib/AreaDoors.h"
#include "SiberCityLib/CityMaker.h"
#include "SiberCityLib/CitySimulation.h"
#include "BaseLib/FileUtil.h"
#include "BaseLib/Logger.h"
#include "BaseLib/StringHelper.h"
#include "StandardLib/Objects.h"
#include "SupportLib/ImageChannel.h"
#include "TestLib/Assert.h"
#include "TestCityHelpers.h"


#define TEST_MOSS_PICTURES	"Output" _FS_ "MossPictures"
#define TEST_LAMP_OUT			41		//The most of a railway signal's lamp's red, green and blue while it's out.
#define TEST_LAMP_LEAST			12		//Pixels of one.
#define TEST_GAME_DARK		110		//What's no brighter on a table game's screen is black or the dark blue of its threads.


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
void CheckOnlyMossMoves(SChangingPicture* psPicture)
{
	size	ui;
	int32	iGrey;

	iGrey = 0;
	for (ui = 0; ui < psPicture->asColours.NumElements(); ui++)
	{
		iGrey += (*psPicture->asColours.Get(ui) == GetColour(0x8c8c90)) ? 1 : 0;
	}
	AssertInt(0, iGrey);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestMossCreeps(CCity* pcCity)
{
	CFileUtil			cFileUtil;
	CPictureStore		cStore;
	CChangingPictures	cPictures;
	CPropPictures		cGuides;
	CColourPicture		cSheet;
	CChars				szFileName;
	size				uiThing;
	int32				x;
	int32				y;

	cFileUtil.RemoveDir(TEST_MOSS_PICTURES);
	cFileUtil.TouchDir(TEST_MOSS_PICTURES _FS_ "Props");
	cGuides.Init(pcCity->GetGrid()->GetPropTable(), TEST_MOSS_PICTURES);
	for (uiThing = 0; (uiThing < cGuides.NumThings()) && (cGuides.GetThing(uiThing)->uiProp != PR_MossPicture); uiThing++)
	{
	}
	AssertTrue(uiThing < cGuides.NumThings());
	cSheet.Init();
	cGuides.DrawSheet(&cSheet, uiThing);
	for (y = 0; y < cSheet.GetHeight(); y++)
	{
		for (x = 0; x < cSheet.GetWidth(); x++)
		{
			if (cSheet.Get(x, y) != COLOUR_CLEAR)
			{
				cSheet.Set(x, y, GetColour((y % 5 == 0) ? 0x8c8c90 : ((y % 7 < 3) ? 0x54b068 : 0x265862)));		//Some of it's grey, that never moves.
			}
		}
	}
	cGuides.GetFileName(&szFileName, "Props", uiThing);
	AssertTrue(cSheet.Save(szFileName.Text()));
	szFileName.Kill();
	cSheet.Kill();
	cGuides.Kill();

	cStore.Init(pcCity->GetGrid(), pcCity->GetPictures(), TEST_MOSS_PICTURES);
	cPictures.Init(&cStore, pcCity->GetGrid()->GetPropTable());
	CheckChangingProp(&cPictures, &cStore, PR_MossPicture, PC_Moss, MOSS_FRAMES);
	CheckOnlyMossMoves(cPictures.Get(cStore.NumPatternPictures() + cStore.GetPropPictures()->Find(PR_MossPicture, 0)));
	cPictures.Kill();
	cStore.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestChangingProps(CCity* pcCity)
{
	CPictureStore		cStore;
	CChangingPictures	cPictures;

	cStore.Init(pcCity->GetGrid(), pcCity->GetPictures(), NULL);
	cPictures.Init(&cStore, pcCity->GetGrid()->GetPropTable());
	CheckChangingProp(&cPictures, &cStore, PR_Antenna, PC_Beacon, 2);
	CheckChangingProp(&cPictures, &cStore, PR_PublicTerminal, PC_Screen, 1 + SCREEN_FRAMES + 1);
	CheckChangingProp(&cPictures, &cStore, PR_Sign, PC_Neon, NEON_FRAMES);
	CheckChangingProp(&cPictures, &cStore, PR_Sign + PROP_SIGNS - 1, PC_Neon, NEON_FRAMES);
	CheckChangingProp(&cPictures, &cStore, PR_BladeSign, PC_Neon, NEON_FRAMES);
	CheckChangingProp(&cPictures, &cStore, PR_TallSign + PROP_TALL_SIGNS - 1, PC_Neon, NEON_FRAMES);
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
// Its glass is all that changes, whichever side it's seen from, and none of it gives light once it's out.
//
//////////////////////////////////////////////////////////////////////////
static void TestLampsGoOut(CCity* pcCity)
{
	const uint16		auiProps[] = {PR_LampPost, PR_LampPost2, PR_LampPost3, PR_ParkLamp, PR_WallLamp};
	CPictureStore		cStore;
	CChangingPictures	cPictures;
	SChangingPicture*	psPicture;
	size				uiPixels;
	size				ui;
	int32				iTurn;
	int32				iWrong;
	int32				i;

	cStore.Init(pcCity->GetGrid(), pcCity->GetPictures(), TEST_PICTURES);
	cPictures.Init(&cStore, pcCity->GetGrid()->GetPropTable());
	for (i = 0; i < (int32)(sizeof(auiProps) / sizeof(auiProps[0])); i++)
	{
		for (iTurn = 0; iTurn < PATTERN_TURNS; iTurn++)
		{
			psPicture = cPictures.Get(cStore.NumPatternPictures() + cStore.GetPropPictures()->Find(auiProps[i], (uint8)iTurn));
			if (psPicture == NULL)
			{
				AssertInt(PR_WallLamp, auiProps[i]);		//Its back has no glass.
				continue;
			}
			AssertInt(PC_Lamp, psPicture->eChange);
			AssertInt(2, psPicture->iFrames);
			uiPixels = psPicture->asPixels.NumElements();
			iWrong = 0;
			for (ui = 0; ui < uiPixels; ui++)
			{
				iWrong += IsLampLight(*psPicture->asColours.Get(ui)) ? 0 : 1;
				iWrong += (GetBrightest(*psPicture->asColours.Get(uiPixels + ui)) > 130) ? 1 : 0;
			}
			AssertInt(0, iWrong);
		}
	}
	cPictures.Kill();
	cStore.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The street's are lit in the dark hours, and every one is out by day.
//
//////////////////////////////////////////////////////////////////////////
static void TestLampsByTheHour(CCity* pcCity)
{
	const int32				aiHours[] = {3, 12, 22};
	CPictureStore			cStore;
	CAreaChanges			cChanges;
	Ptr<CCitySimulation>	pSimulation;
	Ptr<CCityArea>			pArea;
	SAreaChange*			psChange;
	size					ui;
	int32					iLamps;
	int32					iWrong;
	int32					i;

	cStore.Init(pcCity->GetGrid(), pcCity->GetPictures(), TEST_PICTURES);
	gcObjects.DisableValidation();
	pArea = OTMalloc<CCityArea>(pcCity->GetGrid(), &cStore, 856, 480);
	cChanges.Init(pcCity->GetGrid(), &cStore, pcCity->GetRooms());
	pArea->Show(SInt32Vec2(pcCity->GetGrid()->GetWidth() / 2, pcCity->GetGrid()->GetDepth() / 2), 1);
	cChanges.Find(pArea);
	for (i = 0; i < (int32)(sizeof(aiHours) / sizeof(aiHours[0])); i++)
	{
		pSimulation = OPMalloc<CCitySimulation>(pcCity, aiHours[i] * 60, 0);
		cChanges.Choose(pArea, &pSimulation, 100);
		iLamps = 0;
		iWrong = 0;
		for (ui = 0; ui < cChanges.NumChanges(); ui++)
		{
			psChange = cChanges.GetChange(ui);
			if (cChanges.GetPicture(psChange)->eChange == PC_Lamp)
			{
				iLamps++;
				iWrong += (psChange->iFrame == ((aiHours[i] == 12) ? 1 : 0)) ? 0 : 1;
			}
		}
		AssertTrue(iLamps > 0);
		AssertInt(0, iWrong);
		pSimulation = NULL;
	}
	cChanges.Kill();
	pArea = NULL;
	cStore.Kill();
	gcObjects.EnableValidation();
}


//////////////////////////////////////////////////////////////////////////
//
// As it's painted, whichever side it's seen from: only one of its lamps is ever lit, the green one and then the red one.
//
//////////////////////////////////////////////////////////////////////////
static void TestRailSignal(CCity* pcCity)
{
	CPictureStore		cStore;
	CChangingPictures	cPictures;
	SChangingPicture*	psPicture;
	ARGB32				sColour;
	size				uiPixels;
	size				ui;
	int32				iTurn;
	int32				iFrame;
	int32				iRed;
	int32				iGreen;

	cStore.Init(pcCity->GetGrid(), pcCity->GetPictures(), TEST_PICTURES);
	cPictures.Init(&cStore, pcCity->GetGrid()->GetPropTable());
	CheckChangingProp(&cPictures, &cStore, PR_RailSignal, PC_RailSignal, 3);
	for (iTurn = 0; iTurn < PATTERN_TURNS; iTurn++)
	{
		psPicture = cPictures.Get(cStore.NumPatternPictures() + cStore.GetPropPictures()->Find(PR_RailSignal, (uint8)iTurn));
		uiPixels = psPicture->asPixels.NumElements();
		for (iFrame = 1; iFrame < psPicture->iFrames; iFrame++)
		{
			iRed = 0;
			iGreen = 0;
			for (ui = 0; ui < uiPixels; ui++)
			{
				sColour = *psPicture->asColours.Get(iFrame * uiPixels + ui);
				iRed += (Get8BitRedColour(sColour) > 2 * TEST_LAMP_OUT) ? 1 : 0;
				iGreen += (Get8BitGreenColour(sColour) > 2 * TEST_LAMP_OUT) ? 1 : 0;
			}
			AssertTrue((iFrame == 1) ? (iGreen >= TEST_LAMP_LEAST) : (iRed >= TEST_LAMP_LEAST));
			AssertTrue((iFrame == 1) ? (iRed == iGreen) : (iRed > iGreen));
		}
	}
	cPictures.Kill();
	cStore.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether another that changes is seen at a pixel too: just as near, as a tube beside a sign may be where the one ends and the other starts.
//
//////////////////////////////////////////////////////////////////////////
static bool IsAnotherSeen(CAreaChanges* pcChanges, Ptr<CCityArea> pArea, size uiChange, SInt32Vec2 sAt)
{
	SAreaPicture*	psShown;
	CDepthPicture*	pcDepths;
	SInt32Vec2		sOwn;
	size			ui;

	for (ui = 0; ui < pcChanges->NumChanges(); ui++)
	{
		psShown = pArea->GetShown(pcChanges->GetChange(ui)->uiShown);
		pcDepths = pArea->GetDepths()->GetPicture(psShown->uiPicture);
		sOwn.Init(sAt.x - psShown->sPlace.x, sAt.y - psShown->sPlace.y);
		if ((ui != uiChange) && (sOwn.x >= 0) && (sOwn.y >= 0) && (sOwn.x < pcDepths->GetWidth()) && (sOwn.y < pcDepths->GetHeight()) &&
			pArea->GetDepths()->IsSeen(psShown->uiPicture, psShown->sPlace.x, psShown->sPlace.y, psShown->iDepth, sOwn.x, sOwn.y))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// How many of the pixels that change and are seen aren't the colour of the frame that's shown, in a room's near walls too.
//
//////////////////////////////////////////////////////////////////////////
static int32 CountWrongFrames(CAreaChanges* pcChanges, Ptr<CCityArea> pArea)
{
	CArrayTemplate<uint32>	auiColours;
	SChangingPicture*		psPicture;
	SAreaChange*			psChange;
	SAreaPicture*			psShown;
	SChangingPixel*			psPixel;
	SInt32Vec2				sAt;
	ARGB32					sColour;
	size					ui;
	size					uiPixel;
	int32					iWrong;

	KeepColours(pArea->GetImage(), &auiColours);
	iWrong = 0;
	for (ui = 0; ui < pcChanges->NumChanges(); ui++)
	{
		psChange = pcChanges->GetChange(ui);
		psPicture = pcChanges->GetPicture(psChange);
		psShown = pArea->GetShown(psChange->uiShown);
		for (uiPixel = 0; uiPixel < psPicture->asPixels.NumElements(); uiPixel++)
		{
			psPixel = psPicture->asPixels.Get(uiPixel);
			sAt.Init(psShown->sPlace.x + psPixel->uiX, psShown->sPlace.y + psPixel->uiY);
			if (pArea->GetDepths()->IsSeen(psShown->uiPicture, psShown->sPlace.x, psShown->sPlace.y, psShown->iDepth, psPixel->uiX, psPixel->uiY))
			{
				sColour = *psPicture->asColours.Get((size)psChange->iFrame * psPicture->asPixels.NumElements() + uiPixel);
				pArea->GetGlow()->Light(sAt.x, sAt.y, &sColour);
				iWrong += ((*auiColours.Get((size)sAt.y * pArea->GetWidth() + sAt.x) != (sColour & 0xffffff)) && !IsAnotherSeen(pcChanges, pArea, ui, sAt)) ? 1 : 0;		//KeepColours leaves their alphas out.
			}
		}
	}
	auiColours.Kill();
	return iWrong;
}


//////////////////////////////////////////////////////////////////////////
//
// How the light that signs shed would have a grey, at each pixel.
//
//////////////////////////////////////////////////////////////////////////
static void KeepLight(Ptr<CCityArea> pArea, CArrayTemplate<uint32>* pauiDest)
{
	ARGB32	sGrey;
	uint32	uiLit;
	int32	x;
	int32	y;

	pauiDest->Init();
	for (y = 0; y < pArea->GetHeight(); y++)
	{
		for (x = 0; x < pArea->GetWidth(); x++)
		{
			sGrey = 0xff808080;
			pArea->GetGlow()->Light(x, y, &sGrey);
			uiLit = (uint32)sGrey;
			pauiDest->Add(&uiLit);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether two colours are the same but for a step of each of their parts: a light can change by less than what's kept of it.
//
//////////////////////////////////////////////////////////////////////////
static bool IsAlmost(uint32 uiFirst, uint32 uiSecond)
{
	return (abs((int32)Get8BitRedColour((ARGB32)uiFirst) - (int32)Get8BitRedColour((ARGB32)uiSecond)) <= 1) && (abs((int32)Get8BitGreenColour((ARGB32)uiFirst) - (int32)Get8BitGreenColour((ARGB32)uiSecond)) <= 1) &&
		(abs((int32)Get8BitBlueColour((ARGB32)uiFirst) - (int32)Get8BitBlueColour((ARGB32)uiSecond)) <= 1);
}


//////////////////////////////////////////////////////////////////////////
//
// Those that aren't some of anything that changes, and that no sign lights otherwise than before.
//
//////////////////////////////////////////////////////////////////////////
static int32 CountOthersChanged(CAreaChanges* pcChanges, Ptr<CCityArea> pArea, CArrayTemplate<uint32>* pauiBefore, CArrayTemplate<uint32>* pauiLight)
{
	CArrayTemplate<uint32>	auiNow;
	CArrayTemplate<uint32>	auiLit;
	CArrayTemplate<uint8>	auiMay;
	SChangingPicture*		psPicture;
	SAreaPicture*			psShown;
	SInt32Vec2				sAt;
	size					ui;
	size					uiPixel;
	int32					iChanged;

	KeepColours(pArea->GetImage(), &auiNow);
	KeepLight(pArea, &auiLit);
	auiMay.Init();
	auiMay.Resize(auiNow.NumElements());
	auiMay.Zero();
	for (ui = 0; ui < pcChanges->NumChanges(); ui++)
	{
		psPicture = pcChanges->GetPicture(pcChanges->GetChange(ui));
		psShown = pArea->GetShown(pcChanges->GetChange(ui)->uiShown);
		for (uiPixel = 0; uiPixel < psPicture->asPixels.NumElements(); uiPixel++)
		{
			sAt.Init(psShown->sPlace.x + psPicture->asPixels.Get(uiPixel)->uiX, psShown->sPlace.y + psPicture->asPixels.Get(uiPixel)->uiY);
			if ((sAt.x >= 0) && (sAt.y >= 0) && (sAt.x < pArea->GetWidth()) && (sAt.y < pArea->GetHeight()))
			{
				*auiMay.Get((size)sAt.y * pArea->GetWidth() + sAt.x) = 1;
			}
		}
	}
	iChanged = 0;
	for (ui = 0; ui < auiNow.NumElements(); ui++)
	{
		iChanged += (!IsAlmost(*auiNow.Get(ui), *pauiBefore->Get(ui)) && (*auiMay.Get(ui) == 0) && (*auiLit.Get(ui) == *pauiLight->Get(ui))) ? 1 : 0;
	}
	auiMay.Kill();
	auiLit.Kill();
	auiNow.Kill();
	return iChanged;
}


//////////////////////////////////////////////////////////////////////////
//
// Drawn on every tick, an area is the same as when it's drawn on only the
// last of them; only the pixels of what changes ever do, and
// what it lights; and what hasn't changed isn't drawn again.
//
//////////////////////////////////////////////////////////////////////////
void TestAreaChangesDraw(CCity* pcCity)
{
	CPictureStore			cStore;
	Ptr<CCitySimulation>	pSimulation;
	CAreaChanges			cChanges;
	CArrayTemplate<uint32>	auiBefore;
	CArrayTemplate<uint32>	auiLight;
	CArrayTemplate<uint32>	auiEach;
	Ptr<CCityArea>			pArea;
	SInt32Vec2				sMiddle;
	size					uiMost;
	int32					iTick;
	int32					iTotal;
	int32					iX;
	int32					iY;

	cStore.Init(pcCity->GetGrid(), pcCity->GetPictures(), NULL);
	pSimulation = OPMalloc<CCitySimulation>(pcCity, 0, 1);
	cChanges.Init(pcCity->GetGrid(), &cStore, pcCity->GetRooms());
	//Every object is checked each time one is added in a debug build, which is too slow for an area's pictures, so they're
	//checked once at the end.
	gcObjects.DisableValidation();
	pArea = OTMalloc<CCityArea>(pcCity->GetGrid(), &cStore, 480, 320);

	//The busiest of a few places.
	uiMost = 0;
	sMiddle.Init(0, 0);
	for (iY = 100; iY < 500; iY += 90)
	{
		for (iX = 100; iX < 500; iX += 90)
		{
			pArea->Show(SInt32Vec2(iX, iY), CITY_LEVELS_MAX);
			cChanges.Find(pArea);
			if (cChanges.NumChanges() > uiMost)
			{
				uiMost = cChanges.NumChanges();
				sMiddle.Init(iX, iY);
			}
		}
	}
	AssertTrue(uiMost > 5);

	pArea->Show(sMiddle, CITY_LEVELS_MAX);
	KeepColours(pArea->GetImage(), &auiBefore);
	KeepLight(pArea, &auiLight);
	cChanges.Find(pArea);
	AssertSize(uiMost, cChanges.NumChanges());

	iTotal = 0;
	for (iTick = 0; iTick < 1000; iTick++)
	{
		iTotal += cChanges.Choose(pArea, &pSimulation, iTick);
	}
	AssertTrue(iTotal > 10);
	AssertInt(0, cChanges.Choose(pArea, &pSimulation, 999));
	pArea->Draw();
	AssertTrue(CountChangedColours(pArea->GetImage(), &auiBefore) > 0);
	AssertInt(0, CountOthersChanged(&cChanges, pArea, &auiBefore, &auiLight));
	KeepColours(pArea->GetImage(), &auiEach);
	AssertInt(0, CountWrongFrames(&cChanges, pArea));

	pArea->Show(sMiddle, CITY_LEVELS_MAX);
	AssertInt(0, CountChangedColours(pArea->GetImage(), &auiBefore));
	cChanges.Find(pArea);
	cChanges.Choose(pArea, &pSimulation, 999);
	pArea->Draw();
	AssertInt(0, CountChangedColours(pArea->GetImage(), &auiEach));

	auiEach.Kill();
	auiLight.Kill();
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
// All of the glass over a room, and a skylight on its roof, is lit when the room is and not when it isn't.  Where nobody knows the rooms, all
// of a building's is the same.
//
//////////////////////////////////////////////////////////////////////////
static void TestRoofsGoTogether(CCity* pcCity)
{
	CPictureStore			cStore;
	CAreaChanges			cChanges;
	Ptr<CCitySimulation>	pSimulation;
	Ptr<CCityArea>			pArea;
	CArrayInt				aiFrames;		//By lot, one more than the frame of all its glass that no room's under.
	SAreaChange*			psChange;
	SInt32Vec2				sMiddle;
	size					ui;
	uint16					uiLot;
	int32					iWrong;
	int32					iLit;
	int32					iDark;
	int32					iSkylights;

	cStore.Init(pcCity->GetGrid(), pcCity->GetPictures(), NULL);
	pSimulation = OPMalloc<CCitySimulation>(pcCity, 21 * 60);
	cChanges.Init(pcCity->GetGrid(), &cStore, pcCity->GetRooms());
	gcObjects.DisableValidation();
	pArea = OTMalloc<CCityArea>(pcCity->GetGrid(), &cStore, 960, 640);
	aiFrames.Init();
	aiFrames.AddNum(pcCity->GetRooms()->NumLots());
	aiFrames.Zero();
	iWrong = 0;
	iLit = 0;
	iDark = 0;
	iSkylights = 0;
	for (sMiddle.Init(0, 40); sMiddle.y < pcCity->GetLayout()->GetDepth(); sMiddle.y += 60)
	{
		for (sMiddle.x = 40; sMiddle.x < pcCity->GetLayout()->GetWidth(); sMiddle.x += 60)
		{
			pArea->Choose(sMiddle, CITY_LEVELS_MAX, SInt32Vec2(0, 0), CITY_AREA_OWN_GROUND);
			cChanges.Find(pArea);
			cChanges.Choose(pArea, &pSimulation, 1000);
			for (ui = 0; ui < cChanges.NumChanges(); ui++)
			{
				psChange = cChanges.GetChange(ui);
				if ((cChanges.GetPicture(psChange)->eChange != PC_Window) || (psChange->uiLevel + 1 != pcCity->GetGrid()->GetLevels(psChange->uiX, psChange->uiY)))
				{
					continue;
				}
				iSkylights += (psChange->uiProp == PR_Skylight) ? 1 : 0;
				iLit += (psChange->iFrame == 0) ? 1 : 0;
				iDark += (psChange->iFrame == 1) ? 1 : 0;
				if (psChange->uiRoom != CITY_NONE)
				{
					iWrong += (pSimulation->GetBehaviour()->GetRoomsNow()->IsLit(psChange->uiRoom) != (psChange->iFrame == 0)) ? 1 : 0;
					continue;
				}
				uiLot = pcCity->GetRooms()->GetLotAt(psChange->uiX, psChange->uiY);
				if (uiLot != CITY_NONE)
				{
					iWrong += ((aiFrames.GetValue(uiLot) != 0) && (aiFrames.GetValue(uiLot) != psChange->iFrame + 1)) ? 1 : 0;
					aiFrames.SetValue(uiLot, psChange->iFrame + 1);
				}
			}
		}
	}
	AssertInt(0, iWrong);
	AssertTrue(iLit > 20);
	AssertTrue(iDark > 20);
	AssertTrue(iSkylights > 5);

	aiFrames.Kill();
	gcObjects.EnableValidation();
	gcObjects.ValidateObjectsConsistency();
	pArea = NULL;
	cChanges.Kill();
	pSimulation = NULL;
	cStore.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// What's some of a picture or ground with a slab on it isn't a prop, though
// it comes after them.
//
//////////////////////////////////////////////////////////////////////////
void TestPartsDontChange(CCity* pcCity)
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

	cStore.Init(pcCity->GetGrid(), pcCity->GetPictures(), NULL);
	cChanging.Init(&cStore, pcCity->GetGrid()->GetPropTable());
	uiParts = 0;
	uiProps = 0;
	uiChanging = 0;
	for (y = 0; y < pcCity->GetGrid()->GetDepth(); y++)
	{
		for (x = 0; x < pcCity->GetGrid()->GetWidth(); x++)
		{
			if (cStore.FindShownCell(x, y, pcCity->GetGrid()->GetGroundLevel(x, y), &uiPart, &sPlace) && cStore.FindPart(&uiPart, RP_Cut))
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
// Doors slide open for whoever goes through them and shut behind them: nobody's in a doorway that isn't open, and once
// they're all shut the area's as it was, and as near.  With bLift it's where there's a lift, which people walk into and out of.
//
//////////////////////////////////////////////////////////////////////////
void TestAreaDoors(bool bLift)
{
	CCity					cCity;
	CPictureStore			cStore;
	Ptr<CCitySimulation>	pSimulation;
	CAreaDoors				cDoors;
	CArrayTemplate<uint32>	auiBefore;
	CArrayTemplate<int32>	aiDepths;
	Ptr<CCityArea>			pArea;
	CCityWalkers*			pcWalkers;
	SCityWalker*			psWalker;
	SAreaDoor*				psDoor;
	SRoomCore*				psCore;
	SLiftWalk				sWalk;
	SInt32Vec2				sMiddle;
	size					ui;
	size					uiDepths;
	int32					iTick;
	int32					iOpened;
	int32					iInDoorways;
	int32					iInLifts;
	int32					iShutOn;
	int32					iMostChanged;
	bool					bOpen;

	cCity.Init();
	MakeCity(&cCity, bLift ? 10 : 4, 128, 128);
	cStore.Init(cCity.GetGrid(), cCity.GetPictures(), NULL);
	pSimulation = OPMalloc<CCitySimulation>(&cCity, 8 * 60);
	pcWalkers = pSimulation->GetBehaviour()->GetWalkers();
	cDoors.Init(&cStore);
	gcObjects.DisableValidation();
	pArea = OTMalloc<CCityArea>(cCity.GetGrid(), &cStore, 960, 640);
	sMiddle.Init(cCity.GetGrid()->GetWidth() / 2, cCity.GetGrid()->GetDepth() / 2);
	for (ui = 0; bLift && (ui < pSimulation->GetWays()->GetDoors()->NumCores()); ui++)
	{
		psCore = pSimulation->GetWays()->GetCore(ui);
		if (psCore->bLift && (psCore->eLiftSide == CS_East) && (psCore->sLift.x > 40) && (psCore->sLift.x < 88) && (psCore->sLift.y > 40) && (psCore->sLift.y < 88))
		{
			sMiddle = psCore->sLift;
		}
	}
	pSimulation->GetBehaviour()->SetShown(sMiddle, 24);
	pArea->Show(sMiddle, 2);
	cDoors.Find(pArea);
	AssertTrue(cDoors.NumDoors() > 5);
	KeepColours(pArea->GetImage(), &auiBefore);
	uiDepths = (size)pArea->GetWidth() * pArea->GetHeight();
	aiDepths.Init();
	aiDepths.AddNum(uiDepths);
	memcpy(aiDepths.GetData(), pArea->GetDepths()->GetRow(0), uiDepths * sizeof(int32));

	iOpened = 0;
	iInDoorways = 0;
	iInLifts = 0;
	iShutOn = 0;
	iMostChanged = 0;
	bOpen = false;
	for (iTick = 0; (iTick < 1200) || !bOpen || ((iTick < 36000) && ((iInDoorways <= 50) || (bLift && (iInLifts <= 10)))); iTick++)		//Until one's open at the end of it, and enough people have been through them.
	{
		pSimulation->Tick();
		iOpened += cDoors.Choose(pArea, &pSimulation, iTick);
		for (ui = 0; ui < pcWalkers->NumWalking(); ui++)
		{
			psWalker = pcWalkers->Get(pcWalkers->GetWalking(ui));
			if (pcWalkers->GetLifts()->FindIn(pcWalkers->GetWalking(ui), 0, &sWalk))
			{
				psDoor = cDoors.FindDoor(SInt32Vec2(sWalk.sPlace.x / WALK_UNITS, sWalk.sPlace.y / WALK_UNITS), sWalk.iStorey);
				iInDoorways += (psDoor != NULL) ? 1 : 0;
				iInLifts += (psDoor != NULL) ? 1 : 0;
				iShutOn += ((psDoor != NULL) && (psDoor->iOpen < DOOR_SLIDE_TICKS / 2)) ? 1 : 0;
			}
			if (!pcWalkers->IsSeen(pcWalkers->GetWalking(ui)))
			{
				continue;
			}
			psDoor = cDoors.FindDoor(SInt32Vec2(psWalker->sPlace.x / WALK_UNITS, psWalker->sPlace.y / WALK_UNITS), psWalker->iStorey);
			iInDoorways += (psDoor != NULL) ? 1 : 0;
			iShutOn += ((psDoor != NULL) && (psDoor->iOpen < DOOR_SLIDE_TICKS / 2)) ? 1 : 0;
		}
		bOpen = false;
		for (ui = 0; ui < cDoors.NumDoors(); ui++)
		{
			bOpen = bOpen || (cDoors.GetDoor(ui)->iOpen > 0);
		}
		if ((iTick % 50 == 0) || (bOpen && (iMostChanged <= 100)))
		{
			pArea->Draw();
			iMostChanged = Greater(iMostChanged, CountChangedColours(pArea->GetImage(), &auiBefore));
		}
	}
	gcLogger.Info2(IntToString((int32)cDoors.NumDoors()), " doors in the area, drawn ", IntToString(iOpened), " times; ", IntToString(iInDoorways), " times somebody was in a doorway, ", IntToString(iShutOn), " of them with it shut and ", IntToString(iInLifts), " a lift's", NULL);
	AssertTrue(iOpened > 100);
	AssertTrue(iInDoorways > 50);
	AssertTrue(!bLift || (iInLifts > 10));
	AssertTrue(iShutOn * 50 <= iInDoorways + 500);		//Somebody may slip through as it opens or shuts: up to 10 ticks of it in 20 cities.
	AssertTrue(iMostChanged > 100);

	//Nobody wants them any more.
	for (ui = 0; ui < cDoors.NumDoors(); ui++)
	{
		cDoors.GetDoor(ui)->iWanted = iTick - DOOR_LINGERS - 1;
	}
	for (ui = 0; ui < pcWalkers->NumWalking(); ui++)
	{
		pcWalkers->Get(pcWalkers->GetWalking(ui))->uiLeg = WK_None;
	}
	for (ui = 0; ui < pcWalkers->GetLifts()->GetCars()->NumCars(); ui++)
	{
		pcWalkers->GetLifts()->GetCars()->GetCar(ui)->uiState = LC_Shut;
	}
	AssertTrue(cDoors.Choose(pArea, &pSimulation, iTick + DOOR_SLIDE_TICKS) > 0);
	pArea->Draw();
	AssertInt(0, CountChangedColours(pArea->GetImage(), &auiBefore));
	AssertInt(0, memcmp(aiDepths.GetData(), pArea->GetDepths()->GetRow(0), uiDepths * sizeof(int32)));

	aiDepths.Kill();
	auiBefore.Kill();
	gcObjects.EnableValidation();
	gcObjects.ValidateObjectsConsistency();
	pArea = NULL;
	cDoors.Kill();
	pSimulation = NULL;
	cStore.Kill();
	cCity.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// How much an area's signs light grey everywhere in it.
//
//////////////////////////////////////////////////////////////////////////
static int64 SumLight(Ptr<CCityArea> pArea)
{
	ARGB32	sColour;
	int64	iSum;
	int32	x;
	int32	y;

	pArea->Draw();
	iSum = 0;
	for (y = 0; y < pArea->GetHeight(); y++)
	{
		for (x = 0; x < pArea->GetWidth(); x++)
		{
			sColour = GetColour(0x3c3c3c);
			pArea->GetGlow()->Light(x, y, &sColour);
			iSum += Get8BitRedColour(sColour) + Get8BitGreenColour(sColour) + Get8BitBlueColour(sColour) - 3 * 0x3c;
		}
	}
	return iSum;
}


//////////////////////////////////////////////////////////////////////////
//
// A sign lights nothing when it's out, more with each part of it that comes on, and as much as ever once they all have.  Who
// goes by is lit less the further they are in front of it.
//
//////////////////////////////////////////////////////////////////////////
static void TestAreaChangesLight(CCity* pcCity)
{
	CPictureStore		cStore;
	CChangingPictures	cPictures;
	Ptr<CCityArea>		pArea;
	CAreaGlow*			pcGlow;
	SChangingPicture*	psPicture;
	SAreaLight*			psLight;
	SSignLight*			psSign;
	ARGB32				sColour;
	int64				aiBright[3];		//Of grey in front of all the signs, each further than the one before.
	int32				iDepth;
	int64				iPainted;
	int64				iSum;
	int64				iLast;
	SInt32Vec2			sMiddle;
	size				ui;
	int32				iFrame;
	int32				iNeon;
	int32				i;

	cStore.Init(pcCity->GetGrid(), pcCity->GetPictures(), NULL);
	cPictures.Init(&cStore, pcCity->GetGrid()->GetPropTable());
	gcObjects.DisableValidation();
	pArea = OTMalloc<CCityArea>(pcCity->GetGrid(), &cStore, 480, 320);
	pcGlow = pArea->GetGlow();
	iNeon = 0;
	memset(aiBright, 0, sizeof(aiBright));
	for (sMiddle.Init(100, 100); (sMiddle.y < 500) && (iNeon < 40); sMiddle.y += 45)
	{
		for (sMiddle.x = 100; (sMiddle.x < 500) && (iNeon < 40); sMiddle.x += 45)
		{
			pArea->Choose(sMiddle, CITY_LEVELS_MAX, SInt32Vec2(0, 0), CITY_AREA_OWN_GROUND);
			iPainted = SumLight(pArea);
			if ((pcGlow->NumLights() == 0) || (iPainted == 0))
			{
				continue;
			}
			iLast = -1;
			for (iFrame = 1; iFrame <= NEON_LETTERS + 1; iFrame++)
			{
				for (ui = 0; ui < pcGlow->NumLights(); ui++)
				{
					psPicture = cPictures.Get(pcGlow->GetLight(ui)->uiPicture);
					if ((psPicture != NULL) && (psPicture->eChange == PC_Neon))		//A lamp doesn't change.
					{
						pcGlow->SetFrame(ui, iFrame % (NEON_LETTERS + 1), psPicture);
						iNeon += (iFrame == 1) ? 1 : 0;
					}
				}
				iSum = SumLight(pArea);
				AssertTrue(iSum >= iLast);
				iLast = iSum;
			}
			AssertTrue(iLast == iPainted);

			for (ui = 0; ui < pcGlow->NumLights(); ui++)
			{
				psLight = pcGlow->GetLight(ui);
				psSign = pcGlow->GetSignNow(psLight);
				if ((psLight->sPlace.x + psSign->sMiddle.x < 0) || (psLight->sPlace.x + psSign->sMiddle.x >= 480) || (psLight->sPlace.y + psSign->sMiddle.y < 0) || (psLight->sPlace.y + psSign->sMiddle.y >= 320))
				{
					continue;
				}
				for (i = 0; i < 3; i++)
				{
					sColour = GetColour(0x3c3c3c);
					iDepth = psLight->iDepth + psSign->iDepth + i * 8 * DEPTH_UNITS;
					pcGlow->LightPixels(&sColour, &iDepth, psLight->sPlace.x + psSign->sMiddle.x, psLight->sPlace.y + psSign->sMiddle.y, 1);
					aiBright[i] += GetBrightest(sColour);
				}
			}
		}
	}
	AssertTrue(iNeon >= 40);
	AssertTrue(aiBright[0] > aiBright[1]);
	AssertTrue(aiBright[1] > aiBright[2]);

	gcObjects.EnableValidation();
	gcObjects.ValidateObjectsConsistency();
	pArea = NULL;
	cPictures.Kill();
	cStore.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The rings of one are out until somebody cooks at it.
//
//////////////////////////////////////////////////////////////////////////
static void TestCookerGlows(CCity* pcCity, CCitySimulation* pcSimulation, CPictureStore* pcStore)
{
	Ptr<CCityArea>	pArea;
	CAreaChanges	cChanges;
	SAreaChange*	psChange;
	SHeatSource*	psSource;
	size			ui;
	int32			iFound;
	int32			i;

	psSource = NULL;
	for (ui = 0; (ui < pcSimulation->GetBehaviour()->GetHeats()->NumSources()) && (psSource == NULL); ui++)
	{
		psSource = pcSimulation->GetBehaviour()->GetHeats()->Get((uint32)ui);
		psSource = ((psSource->uiProp == PR_Cooker) || (psSource->uiProp == PR_HotPlate) || (psSource->uiProp == PR_Kitchenette)) ? psSource : NULL;
	}
	AssertNotNull(psSource);
	pArea = OTMalloc<CCityArea>(pcCity->GetGrid(), pcStore, 856, 480);
	cChanges.Init(pcCity->GetGrid(), pcStore, pcCity->GetRooms());
	pArea->Show(SInt32Vec2(psSource->uiX, psSource->uiY), psSource->uiLevel + 1);
	cChanges.Find(&pArea);
	for (i = 0; i < 2; i++)
	{
		psSource->bOn = i == 1;
		cChanges.Choose(&pArea, pcSimulation, 100);
		iFound = 0;
		for (ui = 0; ui < cChanges.NumChanges(); ui++)
		{
			psChange = cChanges.GetChange(ui);
			if ((psChange->uiX == psSource->uiX) && (psChange->uiY == psSource->uiY) && (psChange->uiProp == psSource->uiProp) && (cChanges.GetPicture(psChange)->eChange == PC_Ember))
			{
				AssertBool(i == 1, psChange->iFrame < EMBER_OUT);
				iFound++;
			}
		}
		AssertInt(1, iFound);
	}
	psSource->bOn = false;
	cChanges.Kill();
	pArea = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Only a few pixels of each glow, redder as they're duller, and they change by a frame at a time and not all together.
//
//////////////////////////////////////////////////////////////////////////
static void TestEmbers(CCity* pcCity)
{
	const uint16			auiProps[] = {PR_Cooker, PR_Kitchenette, PR_StockPots, PR_Boiler, PR_BarrelTable, PR_HotPlate};
	CPictureStore			cStore;
	CAreaChanges			cChanges;
	CChangingPictures		cPictures;
	Ptr<CCitySimulation>	pSimulation;
	Ptr<CCityArea>			pArea;
	SChangingPicture*		psChanging;
	SAreaChange*			psChange;
	SCityProp*				psProps;
	SInt32Vec2				sCell;
	CArrayInt				aiFrames;
	ARGB32					sBefore;
	ARGB32					sColour;
	size					uiPixels;
	size					uiProps;
	size					ui;
	int32					iWrong;
	int32					iJumps;
	int32					iMoved;
	int32					iTogether;
	int32					iEmbers;
	int32					iLit;
	int32					iMoving;
	int32					iTick;
	int32					i;
	int32					x;
	int32					y;

	cStore.Init(pcCity->GetGrid(), pcCity->GetPictures(), TEST_PICTURES);
	cPictures.Init(&cStore, pcCity->GetGrid()->GetPropTable());
	for (i = 0; i < (int32)(sizeof(auiProps) / sizeof(auiProps[0])); i++)
	{
		AssertTrue(HasEmbers(auiProps[i]));
		psChanging = cPictures.Get(cStore.NumPatternPictures() + cStore.GetPropPictures()->Find(auiProps[i], CS_North));
		AssertTrue(psChanging != NULL);
		AssertInt(PC_Ember, psChanging->eChange);
		AssertInt(EMBER_OUT + 1, psChanging->iFrames);
		uiPixels = psChanging->asPixels.NumElements();
		AssertTrue((uiPixels >= 4) && (uiPixels <= 80));
		iWrong = 0;
		for (ui = uiPixels; ui < uiPixels * EMBER_FRAMES; ui++)
		{
			sBefore = *psChanging->asColours.Get(ui - uiPixels);
			sColour = *psChanging->asColours.Get(ui);
			iWrong += (Get8BitRedColour(sColour) >= Get8BitRedColour(sBefore)) ? 1 : 0;
			iWrong += (Get8BitGreenColour(sColour) * Get8BitRedColour(sBefore) > (Get8BitGreenColour(sBefore) + 3) * Get8BitRedColour(sColour)) ? 1 : 0;
		}
		for (; ui < psChanging->asColours.NumElements(); ui++)
		{
			iWrong += (Get8BitRedColour(*psChanging->asColours.Get(ui)) >= 64) ? 1 : 0;
		}
		AssertInt(0, iWrong);
	}
	AssertFalse(HasEmbers(PR_Furnace));
	cPictures.Kill();

	sCell.Init(-1, -1);
	for (y = 0; y < pcCity->GetGrid()->GetDepth(); y++)
	{
		for (x = 0; (x < pcCity->GetGrid()->GetWidth()) && (sCell.x == -1); x++)
		{
			uiProps = pcCity->GetGrid()->GetProps(x, y, &psProps);
			for (ui = 0; ui < uiProps; ui++)
			{
				if (((psProps[ui].uiProp == PR_StockPots) || (psProps[ui].uiProp == PR_Boiler)) && (psProps[ui].uiLevel == pcCity->GetGrid()->GetGroundLevel(x, y)))
				{
					sCell.Init(x, y);
				}
			}
		}
	}
	AssertTrue(sCell.x != -1);
	gcObjects.DisableValidation();
	pSimulation = OPMalloc<CCitySimulation>(pcCity, 8 * 60, 0);
	pArea = OTMalloc<CCityArea>(pcCity->GetGrid(), &cStore, 856, 480);
	cChanges.Init(pcCity->GetGrid(), &cStore, pcCity->GetRooms());
	pArea->Show(sCell, 1);
	cChanges.Find(pArea);
	aiFrames.Init();
	iJumps = 0;
	iMoved = 0;
	iTogether = 0;
	iEmbers = 0;
	iLit = 0;
	for (iTick = 0; iTick < 400; iTick++)
	{
		cChanges.Choose(pArea, &pSimulation, iTick);
		iEmbers = 0;
		iMoving = 0;
		for (ui = 0; ui < cChanges.NumChanges(); ui++)
		{
			psChange = cChanges.GetChange(ui);
			if (cChanges.GetPicture(psChange)->eChange != PC_Ember)
			{
				continue;
			}
			if ((GetHeatKind(psChange->uiProp) != NULL) && GetHeatKind(psChange->uiProp)->bManned)
			{
				iLit += (psChange->iFrame != EMBER_OUT) ? 1 : 0;	//There's nobody to cook.
				continue;
			}
			if (iTick == 0)
			{
				aiFrames.Add(psChange->iFrame);
			}
			i = abs(psChange->iFrame - aiFrames.GetValue(iEmbers));
			iJumps += (i > 1) ? 1 : 0;
			iMoving += (i > 0) ? 1 : 0;
			aiFrames.SetValue(iEmbers, psChange->iFrame);
			iEmbers++;
		}
		iMoved += (iMoving > 0) ? 1 : 0;
		iTogether += ((iEmbers > 2) && (iMoving == iEmbers)) ? 1 : 0;
	}
	AssertTrue(iEmbers > 0);
	AssertInt(0, iJumps);
	AssertInt(0, iTogether);
	AssertTrue(iMoved > 20);
	AssertInt(0, iLit);
	aiFrames.Kill();
	TestCookerGlows(pcCity, &pSimulation, &cStore);
	gcObjects.EnableValidation();
	gcObjects.ValidateObjectsConsistency();
	cChanges.Kill();
	pArea = NULL;
	pSimulation = NULL;
	cStore.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// What a machine of the city's day can draw: a few flat colours on black.  Every picture of a game is unlike the one
// before it, and every game unlike the others.
//
//////////////////////////////////////////////////////////////////////////
static void TestGames(void)
{
	CColourPicture	cScreen;
	CColourPicture	cBefore;
	CColourPicture	cOther;
	CArrayInt		aiColours;
	int32			iGame;
	int32			iStep;
	int32			iBlack;
	int32			iChanged;
	int32			iUnlike;
	int32			iPixels;
	int32			i;

	cScreen.Init(GAME_WIDTH, GAME_HEIGHT);
	cBefore.Init(GAME_WIDTH, GAME_HEIGHT);
	cOther.Init(GAME_WIDTH, GAME_HEIGHT);
	iPixels = GAME_WIDTH * GAME_HEIGHT;
	for (iGame = 0; iGame < AVG_Max; iGame++)
	{
		DrawGame(&cBefore, iGame, GAME_STEPS - 1);
		aiColours.Init();
		for (iStep = 0; iStep < GAME_FRAMES; iStep++)
		{
			DrawGame(&cScreen, iGame, iStep);
			DrawGame(&cOther, (iGame + 1) % AVG_Max, iStep);
			iBlack = 0;
			iChanged = 0;
			iUnlike = 0;
			for (i = 0; i < iPixels; i++)
			{
				iBlack += (GetBrightest(cScreen.Get(i % GAME_WIDTH, i / GAME_WIDTH)) < 16) ? 1 : 0;
				iChanged += (cScreen.Get(i % GAME_WIDTH, i / GAME_WIDTH) != cBefore.Get(i % GAME_WIDTH, i / GAME_WIDTH)) ? 1 : 0;
				iUnlike += (cScreen.Get(i % GAME_WIDTH, i / GAME_WIDTH) != cOther.Get(i % GAME_WIDTH, i / GAME_WIDTH)) ? 1 : 0;
				if (aiColours.Find((int32)cScreen.Get(i % GAME_WIDTH, i / GAME_WIDTH)) == ARRAY_ELEMENT_NOT_FOUND)
				{
					aiColours.Add((int32)cScreen.Get(i % GAME_WIDTH, i / GAME_WIDTH));
				}
			}
			AssertTrue(iBlack * 5 > iPixels * 2);
			AssertTrue((iChanged >= 2) && (iUnlike >= 2));
			cBefore.Copy(&cScreen);
		}
		AssertTrue((aiColours.NumElements() >= 2) && (aiColours.NumElements() <= 6));
		aiColours.Kill();
	}
	cOther.Kill();
	cBefore.Kill();
	cScreen.Kill();

	//Somebody who plays never waits for a coin, and a machine that nobody's at does.
	iChanged = 0;
	iUnlike = 0;
	for (i = 0; i < 1000; i++)
	{
		iChanged += (GetGameStep(7, i, true) == GAME_WAITING) ? 1 : 0;
		iUnlike += (GetGameStep(7, i, false) == GAME_WAITING) ? 1 : 0;
	}
	AssertInt(0, iChanged);
	AssertTrue((iUnlike > 200) && (iUnlike < 700));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void AddColours(CArrayInt* paiColours, CColourPicture* pcPicture)
{
	int32	x;
	int32	y;

	for (y = 0; y < pcPicture->GetHeight(); y++)
	{
		for (x = 0; x < pcPicture->GetWidth(); x++)
		{
			if (paiColours->Find((int32)pcPicture->Get(x, y)) == ARRAY_ELEMENT_NOT_FOUND)
			{
				paiColours->Add((int32)pcPicture->Get(x, y));
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// How many of a picture's pixels are of a colour that isn't one of those, how many aren't as another picture has them, and how bright
// all of it is.
//
//////////////////////////////////////////////////////////////////////////
static int32 CountOtherColours(CColourPicture* pcPicture, CArrayInt* paiColours, CColourPicture* pcBefore, int32* piChanged, int32* piBright)
{
	int32	iOthers;
	int32	x;
	int32	y;

	iOthers = 0;
	*piChanged = 0;
	*piBright = 0;
	for (y = 0; y < pcPicture->GetHeight(); y++)
	{
		for (x = 0; x < pcPicture->GetWidth(); x++)
		{
			iOthers += (paiColours->Find((int32)pcPicture->Get(x, y)) == ARRAY_ELEMENT_NOT_FOUND) ? 1 : 0;
			*piChanged += (pcPicture->Get(x, y) != pcBefore->Get(x, y)) ? 1 : 0;
			*piBright += GetBrightest(pcPicture->Get(x, y));
		}
	}
	return iOthers;
}


//////////////////////////////////////////////////////////////////////////
//
// The table's game is as the cabinets' are: a few flat colours on a screen that's mostly dark, and no picture of it like the one before.
//
//////////////////////////////////////////////////////////////////////////
static void TestTableGame(void)
{
	CColourPicture	cScreen;
	CColourPicture	cBefore;
	CArrayInt		aiColours;
	int32			iStep;
	int32			iDark;
	int32			iChanged;
	int32			x;
	int32			y;

	cScreen.Init(TABLE_GAME_WIDTH, TABLE_GAME_HEIGHT);
	cBefore.Init(TABLE_GAME_WIDTH, TABLE_GAME_HEIGHT);
	DrawTableGame(&cBefore, GAME_STEPS - 1);
	aiColours.Init();
	for (iStep = 0; iStep < GAME_FRAMES; iStep++)
	{
		DrawTableGame(&cScreen, iStep);
		iDark = 0;
		iChanged = 0;
		for (y = 0; y < TABLE_GAME_HEIGHT; y++)
		{
			for (x = 0; x < TABLE_GAME_WIDTH; x++)
			{
				iDark += (GetBrightest(cScreen.Get(x, y)) < TEST_GAME_DARK) ? 1 : 0;
				iChanged += (cScreen.Get(x, y) != cBefore.Get(x, y)) ? 1 : 0;
			}
		}
		AssertTrue(iDark * 5 > TABLE_GAME_WIDTH * TABLE_GAME_HEIGHT * 2);
		AssertTrue(iChanged >= 2);
		AddColours(&aiColours, &cScreen);
		cBefore.Copy(&cScreen);
	}
	AssertTrue((aiColours.NumElements() >= 3) && (aiColours.NumElements() <= 6));
	aiColours.Kill();
	cBefore.Kill();
	cScreen.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A pinball machine has no screen.  Nothing on one that's off is lit.  Some of its lamps are while nobody plays, others in each of those
// pictures, and there's no ball.  A ball goes round while somebody does, the reels of its back never go down, and they end as much higher
// as the ball scores.  Somebody who plays never sees the lamps go round by themselves.
//
//////////////////////////////////////////////////////////////////////////
static void TestPinball(void)
{
	CColourPicture	cBed;
	CColourPicture	cBedBefore;
	CColourPicture	cGlass;
	CColourPicture	cGlassBefore;
	CArrayInt		aiOff;
	CArrayInt		aiIdle;
	CArrayInt		aiFrames;
	int32			iFrame;
	int32			iChanged;
	int32			iBright;
	int32			iOff;		//How bright the glass of one that's off is.
	int32			i;

	cBed.Init(PINBALL_BED_WIDTH, PINBALL_BED_HEIGHT);
	cBedBefore.Init(PINBALL_BED_WIDTH, PINBALL_BED_HEIGHT);
	cGlass.Init(GAME_WIDTH, GAME_HEIGHT);
	cGlassBefore.Init(GAME_WIDTH, GAME_HEIGHT);
	aiOff.Init();
	aiIdle.Init();
	DrawPinballBed(&cBed, PINBALL_OFF);
	AddColours(&aiOff, &cBed);
	for (iFrame = 0; iFrame <= PINBALL_LURES; iFrame++)
	{
		DrawPinballBed(&cBed, iFrame);
		AddColours(&aiIdle, &cBed);
	}
	DrawPinballGlass(&cGlassBefore, PINBALL_OFF);
	CountOtherColours(&cGlassBefore, &aiOff, &cGlassBefore, &iChanged, &iOff);

	DrawPinballBed(&cBedBefore, PINBALL_LURES);
	for (iFrame = 1; iFrame <= PINBALL_LURES; iFrame++)
	{
		DrawPinballBed(&cBed, iFrame);
		AssertTrue(CountOtherColours(&cBed, &aiOff, &cBedBefore, &iChanged, &iBright) >= 8);
		AssertTrue(iChanged >= 8);
		AssertInt(0, CountOtherColours(&cBed, &aiIdle, &cBedBefore, &iChanged, &iBright));
		DrawPinballGlass(&cGlass, iFrame);
		CountOtherColours(&cGlass, &aiOff, &cGlassBefore, &iChanged, &iBright);
		AssertTrue((iChanged >= 4) && (iBright > iOff));
		AssertInt(GetPinballScore(PINBALL_FRAMES - 1), GetPinballScore(iFrame));
		cBedBefore.Copy(&cBed);
		cGlassBefore.Copy(&cGlass);
	}

	DrawPinballBed(&cBedBefore, PINBALL_FRAMES - 1);
	DrawPinballGlass(&cGlassBefore, PINBALL_FRAMES - 1);
	for (iFrame = 1 + PINBALL_LURES; iFrame < PINBALL_FRAMES; iFrame++)
	{
		DrawPinballBed(&cBed, iFrame);
		AssertInt(4, CountOtherColours(&cBed, &aiIdle, &cBedBefore, &iChanged, &iBright));		//The ball.
		AssertTrue(iChanged >= 4);
		DrawPinballGlass(&cGlass, iFrame);
		CountOtherColours(&cGlass, &aiOff, &cGlassBefore, &iChanged, &iBright);
		AssertTrue((iChanged >= 4) && (iBright > iOff));
		AssertTrue((iFrame == 1 + PINBALL_LURES) || (GetPinballScore(iFrame) >= GetPinballScore(iFrame - 1)));
		cBedBefore.Copy(&cBed);
		cGlassBefore.Copy(&cGlass);
	}
	AssertInt(GetPinballScore(1 + PINBALL_LURES) + PINBALL_HITS * 10, GetPinballScore(PINBALL_FRAMES - 1));
	aiIdle.Kill();
	aiOff.Kill();
	cGlassBefore.Kill();
	cGlass.Kill();
	cBedBefore.Kill();
	cBed.Kill();

	aiFrames.Init();
	for (i = 0; i < 1000; i++)
	{
		iFrame = GetPinballFrame(7, i, true);
		AssertTrue((iFrame > PINBALL_LURES) && (iFrame < PINBALL_FRAMES));
		aiFrames.AddIfUnique(iFrame);
		iFrame = GetPinballFrame(7, i, false);
		AssertTrue((iFrame >= 1) && (iFrame <= PINBALL_LURES));
		aiFrames.AddIfUnique(iFrame);
	}
	AssertSize(PINBALL_FRAMES - 1, aiFrames.NumElements());
	aiFrames.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// How many colours one frame of a changing picture has, and how many of its pixels are of a colour that none of its frames from iFrom to
// iTo has.
//
//////////////////////////////////////////////////////////////////////////
static int32 CountFrameColours(SChangingPicture* psPicture, int32 iFrame, int32 iFrom, int32 iTo, int32* piOthers)
{
	CArrayInt	aiColours;
	CArrayInt	aiThose;
	size		uiPixels;
	size		ui;
	int32		iColours;
	int32		i;

	uiPixels = psPicture->asPixels.NumElements();
	aiColours.Init();
	aiThose.Init();
	for (ui = 0; ui < uiPixels; ui++)
	{
		aiColours.AddIfUnique((int32)*psPicture->asColours.Get(iFrame * uiPixels + ui));
		for (i = iFrom; i <= iTo; i++)
		{
			aiThose.AddIfUnique((int32)*psPicture->asColours.Get(i * uiPixels + ui));
		}
	}
	*piOthers = 0;
	for (ui = 0; ui < uiPixels; ui++)
	{
		*piOthers += (aiThose.Find((int32)*psPicture->asColours.Get(iFrame * uiPixels + ui)) == ARRAY_ELEMENT_NOT_FOUND) ? 1 : 0;
	}
	iColours = (int32)aiColours.NumElements();
	aiThose.Kill();
	aiColours.Kill();
	return iColours;
}


//////////////////////////////////////////////////////////////////////////
//
// A table game's screen is its top, and a pinball machine's bed slopes: whichever way round either is, what's drawn is on all of it.
// Every colour of each picture of the table's game is seen.  The ball's seen in each of a pinball machine's pictures from the two sides
// that its back doesn't hide some of its bed from, and in most of them from the others.
//
//////////////////////////////////////////////////////////////////////////
static void CheckArcadePictures(CCity* pcCity, CPictureStore* pcStore)
{
	CChangingPictures	cPictures;
	SChangingPicture*	psPicture;
	CColourPicture		cScreen;
	CArrayInt			aiDrawn;
	uint8				uiTurn;
	int32				iStep;
	int32				iOthers;
	int32				iBalls;
	int32				iWhole;

	cPictures.Init(pcStore, pcCity->GetGrid()->GetPropTable());
	cScreen.Init(TABLE_GAME_WIDTH, TABLE_GAME_HEIGHT);
	iWhole = 0;
	for (uiTurn = 0; uiTurn < PATTERN_TURNS; uiTurn++)
	{
		psPicture = cPictures.Get(pcStore->NumPatternPictures() + pcStore->GetPropPictures()->Find(PR_TableGame, uiTurn));
		AssertTrue(psPicture != NULL);
		AssertInt(PC_TableGame, psPicture->eChange);
		AssertInt(1 + GAME_FRAMES, psPicture->iFrames);
		AssertTrue(psPicture->asPixels.NumElements() > TABLE_GAME_WIDTH * TABLE_GAME_HEIGHT * 3 / 4);
		for (iStep = 0; iStep < GAME_FRAMES; iStep++)
		{
			DrawTableGame(&cScreen, iStep);
			aiDrawn.Init();
			AddColours(&aiDrawn, &cScreen);
			AssertInt((int32)aiDrawn.NumElements(), CountFrameColours(psPicture, 1 + iStep, 0, 0, &iOthers));
			aiDrawn.Kill();
		}

		psPicture = cPictures.Get(pcStore->NumPatternPictures() + pcStore->GetPropPictures()->Find(PR_Pinball, uiTurn));
		AssertTrue(psPicture != NULL);
		AssertInt(PC_Pinball, psPicture->eChange);
		AssertInt(1 + PINBALL_FRAMES, psPicture->iFrames);
		AssertTrue(psPicture->asPixels.NumElements() > PINBALL_BED_WIDTH * PINBALL_BED_HEIGHT / 2);
		iBalls = 0;
		for (iStep = 0; iStep < PINBALL_STEPS; iStep++)
		{
			CountFrameColours(psPicture, 2 + PINBALL_LURES + iStep, 1, 1 + PINBALL_LURES, &iOthers);
			iBalls += (iOthers > 0) ? 1 : 0;
		}
		if (psPicture->asPixels.NumElements() > PINBALL_BED_WIDTH * PINBALL_BED_HEIGHT + GAME_WIDTH * GAME_HEIGHT)
		{
			AssertInt(PINBALL_STEPS, iBalls);
			iWhole++;
		}
		else
		{
			AssertTrue(iBalls >= PINBALL_STEPS / 2);
		}
	}
	AssertInt(PATTERN_TURNS / 2, iWhole);
	cScreen.Kill();
	cPictures.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The table games or the pinball machines of an arcade: each has somewhere of its own to play it from.  One's off while the room's dark,
// and shows what's played on it, or what it does while it waits, by whether somebody's there.
//
//////////////////////////////////////////////////////////////////////////
static void CheckMachines(CCity* pcCity, CPictureStore* pcStore, CCitySimulation* pcSimulation, uint16 uiProp, EPictureChange eChange)
{
	CAreaChanges	cChanges;
	Ptr<CCityArea>	pArea;
	SAreaChange*	psChange;
	SCityProp*		psProps;
	SInt32Vec3		sCell;
	size			uiProps;
	size			ui;
	size			uiOther;
	int32			iMachines;
	int32			iShared;
	int32			x;
	int32			y;
	bool			bPlayed;

	sCell.Init(-1, -1, 0);
	for (y = 0; y < pcCity->GetGrid()->GetDepth(); y++)
	{
		for (x = 0; (x < pcCity->GetGrid()->GetWidth()) && (sCell.x == -1); x++)
		{
			uiProps = pcCity->GetGrid()->GetProps(x, y, &psProps);
			for (ui = 0; ui < uiProps; ui++)
			{
				if (psProps[ui].uiProp == uiProp)
				{
					sCell.Init(x, y, psProps[ui].uiLevel - pcCity->GetGrid()->GetGroundLevel(x, y));
				}
			}
		}
	}
	AssertTrue(sCell.x != -1);
	pArea = OTMalloc<CCityArea>(pcCity->GetGrid(), pcStore, 856, 480);
	cChanges.Init(pcCity->GetGrid(), pcStore, pcCity->GetRooms());
	pArea->Show(SInt32Vec2(sCell.x, sCell.y), sCell.z + LEVELS_IN_STOREY);
	cChanges.Find(pArea);
	cChanges.Choose(pArea, pcSimulation, 100);
	iMachines = 0;
	iShared = 0;
	for (ui = 0; ui < cChanges.NumChanges(); ui++)
	{
		psChange = cChanges.GetChange(ui);
		if (cChanges.GetPicture(psChange)->eChange != eChange)
		{
			continue;
		}
		iMachines++;
		AssertInt(uiProp, psChange->uiProp);
		AssertTrue(psChange->uiSpot != HOME_SPOTS_NONE);
		bPlayed = pcSimulation->GetBehaviour()->GetWhoIsAt(psChange->uiSpot) != STANDING_NOBODY;
		if (!pcSimulation->GetBehaviour()->GetRoomsNow()->IsLit(psChange->uiRoom))
		{
			AssertInt((eChange == PC_Pinball) ? 1 + PINBALL_OFF : 0, psChange->iFrame);
		}
		else if (eChange == PC_Pinball)
		{
			AssertInt(1 + GetPinballFrame(psChange->uiOwn, 100, bPlayed), psChange->iFrame);
		}
		else
		{
			AssertInt(1 + GetGameStep(psChange->uiOwn, 100, bPlayed), psChange->iFrame);
		}
		for (uiOther = 0; uiOther < ui; uiOther++)
		{
			iShared += ((cChanges.GetChange(uiOther)->uiProp == uiProp) && (cChanges.GetChange(uiOther)->uiSpot == psChange->uiSpot)) ? 1 : 0;
		}
	}
	AssertTrue(iMachines > 0);
	AssertInt(0, iShared);
	cChanges.Kill();
	pArea = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Each cabinet in an arcade has a game of its own on all of its glass if that's seen, one unlike the next one's, and somewhere to play it
// from.  It's off while the room's dark.
//
//////////////////////////////////////////////////////////////////////////
static void TestArcade(CCity* pcCity)
{
	CPictureStore			cStore;
	CAreaChanges			cChanges;
	Ptr<CCitySimulation>	pSimulation;
	Ptr<CCityArea>			pArea;
	SAreaChange*			psChange;
	SAreaChange*			psOther;
	SCityProp*				psProps;
	SInt32Vec3				sCell;
	size					uiProps;
	size					ui;
	size					uiOther;
	int32					iCabinets;
	int32					iAlike;
	int32					iBeside;
	int32					x;
	int32					y;

	sCell.Init(-1, -1, 0);
	for (y = 0; y < pcCity->GetGrid()->GetDepth(); y++)
	{
		for (x = 0; (x < pcCity->GetGrid()->GetWidth()) && (sCell.x == -1); x++)
		{
			uiProps = pcCity->GetGrid()->GetProps(x, y, &psProps);
			for (ui = 0; ui < uiProps; ui++)
			{
				if ((psProps[ui].uiProp == PR_GameCabinet) && !IsSeenSide(GetPropTurn(&psProps[ui])))
				{
					sCell.Init(x, y, psProps[ui].uiLevel - pcCity->GetGrid()->GetGroundLevel(x, y));
				}
			}
		}
	}
	AssertTrue(sCell.x != -1);
	cStore.Init(pcCity->GetGrid(), pcCity->GetPictures(), TEST_PICTURES);
	gcObjects.DisableValidation();
	pSimulation = OPMalloc<CCitySimulation>(pcCity, 8 * 60, 0);
	pArea = OTMalloc<CCityArea>(pcCity->GetGrid(), &cStore, 856, 480);
	cChanges.Init(pcCity->GetGrid(), &cStore, pcCity->GetRooms());
	pArea->Show(SInt32Vec2(sCell.x, sCell.y), sCell.z + LEVELS_IN_STOREY);
	cChanges.Find(pArea);
	cChanges.Choose(pArea, &pSimulation, 100);
	iCabinets = 0;
	iAlike = 0;
	iBeside = 0;
	for (ui = 0; ui < cChanges.NumChanges(); ui++)
	{
		psChange = cChanges.GetChange(ui);
		if (cChanges.GetPicture(psChange)->eChange != PC_Game)
		{
			continue;
		}
		iCabinets++;
		AssertInt(PR_GameCabinet, psChange->uiProp);
		AssertInt(1 + AVG_Max * GAME_FRAMES, cChanges.GetPicture(psChange)->iFrames);
		AssertTrue(cChanges.GetPicture(psChange)->asPixels.NumElements() > GAME_WIDTH * GAME_HEIGHT * 3 / 4);
		AssertTrue(psChange->uiSpot != HOME_SPOTS_NONE);
		if (pSimulation->GetBehaviour()->GetRoomsNow()->IsLit(psChange->uiRoom))
		{
			AssertInt((int32)(psChange->uiOwn % AVG_Max), (psChange->iFrame - 1) / GAME_FRAMES);
		}
		else
		{
			AssertInt(0, psChange->iFrame);
		}
		for (uiOther = 0; uiOther < cChanges.NumChanges(); uiOther++)
		{
			psOther = cChanges.GetChange(uiOther);
			if ((uiOther != ui) && (psOther->uiProp == PR_GameCabinet) && (abs(psOther->sFine.x - psChange->sFine.x) + abs(psOther->sFine.y - psChange->sFine.y) <= PATTERN_SIZE / 2) && (psOther->uiLevel == psChange->uiLevel))
			{
				iBeside++;
				iAlike += (psOther->uiOwn % AVG_Max == psChange->uiOwn % AVG_Max) ? 1 : 0;
			}
		}
	}
	AssertTrue(iCabinets > 0);
	AssertTrue(iBeside > 0);
	AssertInt(0, iAlike);
	cChanges.Kill();
	pArea = NULL;
	CheckArcadePictures(pcCity, &cStore);
	CheckMachines(pcCity, &cStore, &pSimulation, PR_TableGame, PC_TableGame);
	CheckMachines(pcCity, &cStore, &pSimulation, PR_Pinball, PC_Pinball);
	pSimulation = NULL;
	gcObjects.EnableValidation();
	gcObjects.ValidateObjectsConsistency();
	cStore.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestAreaChanges(void)
{
	CCity		cCity;

	BeginTests();
	ObjectsInit();
	ImageChannelDescriptorInit();

	cCity.Init();
	MakeCity(&cCity, 4);
	TestChangingProps(&cCity);
	TestRailSignal(&cCity);
	TestLampsGoOut(&cCity);
	TestLampsByTheHour(&cCity);
	TestMossCreeps(&cCity);
	TestPartsDontChange(&cCity);
	TestAreaChangesDraw(&cCity);
	TestRoofsGoTogether(&cCity);
	TestAreaChangesLight(&cCity);
	TestEmbers(&cCity);
	TestGames();
	TestTableGame();
	TestPinball();
	TestArcade(&cCity);
	TestAreaDoors(false);
	TestAreaDoors(true);
	cCity.Kill();

	ImageChannelDescriptorKill();
	ObjectsKill(false);
	TestStatistics();
}
