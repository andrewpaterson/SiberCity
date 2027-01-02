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
#include "BaseLib/Logger.h"
#include "BaseLib/StringHelper.h"
#include "SiberCityLib/AreaPanes.h"
#include "SiberCityLib/CityChance.h"
#include "SiberCityLib/CityMaker.h"
#include "SiberCityLib/SashDrawer.h"
#include "StandardLib/Objects.h"
#include "SupportLib/ImageChannel.h"
#include "TestCityHelpers.h"


#define OPEN_AREA_WIDE		500
#define OPEN_AREA_HIGH		360


//What a home's floor has.
#define BARS_FLOOR_SOME		0x01	//A window with bars,
#define BARS_FLOOR_NOT_ALL	0x02	//one without,
#define BARS_FLOOR_ESCAPE	0x04	//and one that a fire escape goes past.


//////////////////////////////////////////////////////////////////////////
//
// They're together by room, each is on a side of a cell of it that isn't inside, and a cell's never opens.
//
//////////////////////////////////////////////////////////////////////////
static void TestWindowsFound(CCity* pcCity)
{
	CCityWindows*	pcWindows;
	SCityWindow*	psWindow;
	SRoomCell*		psCell;
	size			ui;
	uint16			uiRoom;
	int32			aiOpens[WN_Tilts + 1];
	int32			iWrong;
	bool			bCell;

	pcWindows = pcCity->GetWindows();
	memset(aiOpens, 0, sizeof(aiOpens));
	iWrong = 0;
	uiRoom = 0;
	for (ui = 0; ui < pcWindows->NumWindows(); ui++)
	{
		psWindow = pcWindows->Get(ui);
		psCell = pcCity->GetRooms()->GetCell(psWindow->uiX, psWindow->uiY, psWindow->uiStorey);
		iWrong += ((psCell == NULL) || (psCell->uiRoom != psWindow->uiRoom) || (psWindow->uiRoom < uiRoom)) ? 1 : 0;
		iWrong += (pcWindows->Find(psWindow->uiRoom, psWindow->uiX, psWindow->uiY, (ECitySide)psWindow->uiSide) != ui) ? 1 : 0;
		iWrong += ((psWindow->uiGlazing == GZ_Shop) && (psWindow->uiOpens != WN_Shut)) ? 1 : 0;
		bCell = (pcCity->GetRooms()->GetRoom(psWindow->uiRoom)->uiKind == RK_Cell) || (pcCity->GetRooms()->GetRoom(psWindow->uiRoom)->uiKind == RK_PrisonCell);
		iWrong += (bCell && ((psWindow->uiOpens != WN_Shut) || ((psWindow->uiFlags & WINDOW_BARRED) == 0))) ? 1 : 0;
		aiOpens[psWindow->uiOpens]++;
		uiRoom = psWindow->uiRoom;
	}
	AssertInt(0, iWrong);
	AssertTrue(aiOpens[WN_Shut] > 100);
	AssertTrue(aiOpens[WN_Swings] > 1000);
	AssertTrue(aiOpens[WN_Slides] > 500);
	AssertTrue(aiOpens[WN_Tilts] > 50);
}


//////////////////////////////////////////////////////////////////////////
//
// Whose floors a window is on for its bars: a home's, or what its lot's units share.
//
//////////////////////////////////////////////////////////////////////////
static size GetBarsUnit(CCity* pcCity, const SCityWindow* psWindow)
{
	uint16	uiHome;

	uiHome = pcCity->GetRooms()->GetRoom(psWindow->uiRoom)->uiHome;
	return (uiHome != CITY_NONE) ? (size)uiHome : pcCity->GetRooms()->NumHomes() + pcCity->GetLayout()->GetCell(psWindow->uiX, psWindow->uiY)->uiLot;
}


//////////////////////////////////////////////////////////////////////////
//
// Most are at the ground and on shops, and there are plenty there that have none.  All of a home's or a shop's floor has
// them or none of it has.
//
//////////////////////////////////////////////////////////////////////////
static void TestWindowBars(CCity* pcCity)
{
	CArrayTemplate<uint8>	auiFloors;		//By home, and then what each lot's share, and storey, BARS_FLOOR_....
	SCityWindow*			psWindow;
	size					ui;
	int32					aiAll[4];		//High up, by a fire escape, at the ground, and shops'.
	int32					aiBarred[4];
	int32					iWhich;
	int32					iMixed;
	uint8					uiFloor;
	size					uiUnit;

	auiFloors.Init();
	auiFloors.AddNum((pcCity->GetRooms()->NumHomes() + pcCity->GetRooms()->NumLots()) * CHANCE_STOREYS);
	auiFloors.Zero();
	for (ui = 0; ui < pcCity->GetWindows()->NumWindows(); ui++)
	{
		psWindow = pcCity->GetWindows()->Get(ui);
		uiUnit = GetBarsUnit(pcCity, psWindow);
		if ((psWindow->uiGlazing != GZ_Office) && !IsCellKind(pcCity->GetRooms()->GetRoom(psWindow->uiRoom)->uiKind))
		{
			*auiFloors.Get(uiUnit * CHANCE_STOREYS + psWindow->uiStorey) |= (uint8)((((psWindow->uiFlags & WINDOW_BARRED) != 0) ? BARS_FLOOR_SOME : BARS_FLOOR_NOT_ALL) | (((psWindow->uiFlags & WINDOW_BY_ESCAPE) != 0) ? BARS_FLOOR_ESCAPE : 0));
		}
	}
	iMixed = 0;
	for (ui = 0; ui < auiFloors.NumElements(); ui++)
	{
		iMixed += ((*auiFloors.Get(ui) & (BARS_FLOOR_SOME | BARS_FLOOR_NOT_ALL)) == (BARS_FLOOR_SOME | BARS_FLOOR_NOT_ALL)) ? 1 : 0;
	}
	AssertInt(0, iMixed);

	memset(aiAll, 0, sizeof(aiAll));
	memset(aiBarred, 0, sizeof(aiBarred));
	for (ui = 0; ui < pcCity->GetWindows()->NumWindows(); ui++)
	{
		psWindow = pcCity->GetWindows()->Get(ui);
		if ((psWindow->uiGlazing == GZ_Office) || ((psWindow->uiGlazing != GZ_Shop) && (psWindow->uiOpens == WN_Shut)))
		{
			continue;
		}
		uiUnit = GetBarsUnit(pcCity, psWindow);
		uiFloor = *auiFloors.Get(uiUnit * CHANCE_STOREYS + psWindow->uiStorey);
		iWhich = (((psWindow->uiFlags & WINDOW_BY_ESCAPE) != 0) || ((uiFloor & BARS_FLOOR_ESCAPE) != 0)) ? 1 : 0;
		iWhich = ((psWindow->uiFlags & WINDOW_LOW) != 0) ? 2 : iWhich;
		iWhich = (psWindow->uiGlazing == GZ_Shop) ? 3 : iWhich;
		aiAll[iWhich]++;
		aiBarred[iWhich] += ((psWindow->uiFlags & WINDOW_BARRED) != 0) ? 1 : 0;
	}
	gcLogger.Info2("High up ", IntToString(aiBarred[0]), " of ", IntToString(aiAll[0]), " have bars, by fire escapes ", IntToString(aiBarred[1]), " of ", IntToString(aiAll[1]), ", at the ground ", IntToString(aiBarred[2]), " of ", IntToString(aiAll[2]), " and on shops ", IntToString(aiBarred[3]), " of ", IntToString(aiAll[3]), NULL);
	AssertTrue(aiAll[1] > 0);
	AssertTrue(aiBarred[0] * 100 < aiAll[0] * 6);
	AssertTrue(aiBarred[2] * 100 > aiAll[2] * 25);
	AssertTrue(aiBarred[2] * 100 < aiAll[2] * 75);
	AssertTrue(aiBarred[3] * 100 > aiAll[3] * 20);
	auiFloors.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// One takes WINDOW_OPEN ticks to open, and goes back from where it is if it's shut before then.
//
//////////////////////////////////////////////////////////////////////////
static void TestWindowMoves(CCity* pcCity)
{
	CWindowsNow	cNow;
	uint32		uiWindow;
	uint16		uiRoom;

	uiWindow = 0;
	while ((uiWindow < pcCity->GetWindows()->NumWindows()) && (pcCity->GetWindows()->Get(uiWindow)->uiOpens != WN_Swings))
	{
		uiWindow++;
	}
	AssertTrue(uiWindow < pcCity->GetWindows()->NumWindows());
	if (uiWindow == pcCity->GetWindows()->NumWindows())
	{
		return;
	}
	uiRoom = pcCity->GetWindows()->Get(uiWindow)->uiRoom;
	cNow.Init();
	cNow.Make(pcCity->GetWindows(), pcCity->GetRooms()->NumRooms(), 5);
	AssertInt(0, cNow.GetOpen(uiWindow, 5));
	AssertInt(0, cNow.NumOpenIn(uiRoom));
	cNow.Open(uiWindow, true, 100);
	AssertInt(0, cNow.GetOpen(uiWindow, 100));
	AssertInt(6, cNow.GetOpen(uiWindow, 106));
	cNow.Open(uiWindow, true, 106);
	AssertInt(6, cNow.GetOpen(uiWindow, 106));
	AssertInt(1, cNow.NumOpenIn(uiRoom));
	cNow.Open(uiWindow, false, 106);
	AssertInt(6, cNow.GetOpen(uiWindow, 106));
	AssertInt(2, cNow.GetOpen(uiWindow, 110));
	AssertInt(0, cNow.GetOpen(uiWindow, 112));
	AssertInt(0, cNow.GetOpen(uiWindow, 1000));
	AssertInt(0, cNow.NumOpenIn(uiRoom));
	cNow.Open(uiWindow, true, 1000);
	AssertInt(WINDOW_OPEN, cNow.GetOpen(uiWindow, 1000 + WINDOW_OPEN));
	AssertInt(WINDOW_OPEN, cNow.GetOpen(uiWindow, 9000));
	cNow.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Every window that's drawn of a room is one of the city's, and opens as that does.  Shut, nothing's drawn that isn't when there are none that open.
// Open, more is, in the same places however many threads there are, and what's drawn goes no further from the wall than a sash is wide.
//
//////////////////////////////////////////////////////////////////////////
static void TestOpenDrawn(CCity* pcCity)
{
	CPictureStore			cStore;
	CCityThreads			cThreads;
	CAreaPanes				cPanes;
	Ptr<CCitySimulation>	pSimulation;
	Ptr<CCityArea>			pOne;
	Ptr<CCityArea>			pMany;
	CArrayTemplate<uint32>	auiShut;
	CArrayTemplate<uint32>	auiOpen;
	CWindowsNow*			pcNow;
	SCityWindow*			psWindow;
	SAreaPane*				psPane;
	EGlazing				eGlazing;
	SInt32Vec2				sMiddle;
	uint32					uiWindow;
	size					ui;
	int32					iChanged;
	int32					iPart;
	int32					iWrong;
	int32					iFound;
	int32					iSide;

	cStore.Init(pcCity->GetGrid(), pcCity->GetPictures(), TEST_PICTURES);
	pSimulation = OPMalloc<CCitySimulation>(pcCity, 13 * 60);
	pcNow = pSimulation->GetBehaviour()->GetWindows();
	cThreads.Init(8);
	cPanes.Init(&cStore, pcCity->GetRooms());
	gcObjects.DisableValidation();
	pOne = OTMalloc<CCityArea>(pcCity->GetGrid(), &cStore, OPEN_AREA_WIDE, OPEN_AREA_HIGH);
	pMany = OTMalloc<CCityArea>(pcCity->GetGrid(), &cStore, OPEN_AREA_WIDE, OPEN_AREA_HIGH, &cThreads);
	iWrong = 0;
	iFound = 0;
	iChanged = 0;
	iPart = 0;
	for (sMiddle.Init(24, 24); sMiddle.y < 128; sMiddle.y += 32)
	{
		for (sMiddle.x = 24; sMiddle.x < 128; sMiddle.x += 32)
		{
			pOne->Choose(sMiddle, CITY_AREA_ALL_LEVELS, SInt32Vec2(0, 0), CITY_AREA_OWN_GROUND);
			pMany->Choose(sMiddle, CITY_AREA_ALL_LEVELS, SInt32Vec2(0, 0), CITY_AREA_OWN_GROUND);
			cPanes.Find(pMany, &cThreads);
			cPanes.Choose(&pSimulation, 1000, NULL);
			for (ui = 0; ui < cPanes.NumPanes(); ui++)
			{
				psPane = cPanes.GetPane(ui);
				for (iSide = 0; (iSide < CS_Max) && (psPane->uiRoom != CITY_NONE); iSide++)
				{
					eGlazing = cPanes.GetGlass(psPane->uiPicture)->sGlass.asGlazing[iSide].eGlazing;
					if ((eGlazing == GZ_None) || (eGlazing == GZ_Roof))
					{
						continue;
					}
					iFound++;
					if (psPane->auiWindows[iSide] == CITY_WINDOW_NONE)
					{
						iWrong++;
						continue;
					}
					psWindow = pcCity->GetWindows()->Get(psPane->auiWindows[iSide]);
					iWrong += ((psWindow->uiOpens != psPane->asOpenings[iSide].eOpens) && ((psWindow->uiFlags & WINDOW_BARRED) == 0)) ? 1 : 0;
				}
			}
			pMany->Draw(&cPanes);
			KeepColours(pMany->GetImage(), &auiShut);
			for (uiWindow = 0; uiWindow < pcCity->GetWindows()->NumWindows(); uiWindow++)
			{
				pcNow->Open(uiWindow, pcCity->GetWindows()->Get(uiWindow)->uiOpens != WN_Shut, pSimulation->GetBehaviour()->GetTicks() - WINDOW_OPEN / 2);
			}
			cPanes.Choose(&pSimulation, 1000, NULL);
			pOne->Draw(&cPanes);
			pMany->Draw(&cPanes);
			iPart += CountChangedColours(pMany->GetImage(), &auiShut);
			KeepColours(pOne->GetImage(), &auiOpen);
			AssertInt(0, CountChangedColours(pMany->GetImage(), &auiOpen));
			for (uiWindow = 0; uiWindow < pcCity->GetWindows()->NumWindows(); uiWindow++)
			{
				pcNow->Open(uiWindow, false, pSimulation->GetBehaviour()->GetTicks() - WINDOW_OPEN * 4);
			}
			cPanes.Choose(&pSimulation, 1000, NULL);
			pMany->Draw(&cPanes);
			iChanged += CountChangedColours(pMany->GetImage(), &auiShut);
			auiOpen.Kill();
			auiShut.Kill();
		}
	}
	AssertInt(0, iWrong);
	AssertTrue(iFound > 300);
	AssertTrue(iPart > 5000);
	AssertInt(0, iChanged);
	gcObjects.EnableValidation();
	pMany = NULL;
	pOne = NULL;
	cPanes.Kill();
	cThreads.Kill();
	pSimulation = NULL;
	cStore.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Half of one that's slid is over its other half, and nothing's where it was.  Bars are a hand apart, on two rails, and only over the glass.
//
//////////////////////////////////////////////////////////////////////////
static void TestSlidAndBars(void)
{
	SPaneBox	sPane;
	SGlazing	sGlazing;
	ARGB32		sGlass;
	int32		iClear;
	int32		iTwice;
	int32		iBars;
	int32		x;
	int32		y;

	sPane.iLeft = 0;
	sPane.iRight = 36;
	sPane.iTop = 36;
	sPane.iEnd = 54;
	sGlass = SetAlpha(GetColour(0x101218), 115);
	iClear = 0;
	iTwice = 0;
	for (x = 0; x < 36; x++)
	{
		iClear += (GetSlidAt(&sPane, WINDOW_OPEN, x, 40, sGlass) == COLOUR_CLEAR) ? 1 : 0;
		iTwice += ((GetSlidAt(&sPane, WINDOW_OPEN, x, 40, sGlass) != sGlass) && (Get8BitAlphaColour(GetSlidAt(&sPane, WINDOW_OPEN, x, 40, sGlass)) > 115)) ? 1 : 0;
	}
	AssertInt(18, iClear);
	AssertInt(18, iTwice);

	FindGlazing(&sGlazing, BS_RivetedPanels, WO_Window, WF_Pair, true);
	iBars = 0;
	for (y = 0; y < GLASS_HEIGHT; y++)
	{
		for (x = 0; x < GLASS_WIDTH; x++)
		{
			iBars += (GetBarAt(&sGlazing, x, y) != COLOUR_CLEAR) ? 1 : 0;
			AssertBool(true, (GetBarAt(&sGlazing, x, y) == COLOUR_CLEAR) || sGlazing.IsGlass(x, y));
		}
	}
	AssertInt(2 * (2 * 10 + 16 * 2), iBars);
}


//////////////////////////////////////////////////////////////////////////
//
// A town has only a few homes that a fire escape goes past, so they're counted in several.
//
//////////////////////////////////////////////////////////////////////////
static void TestBarsByEscapes(void)
{
	CCity					cCity;
	CArrayTemplate<uint8>	auiSeen;		//By home and storey.
	SCityWindow*			psWindow;
	uint8*					puiSeen;
	size					ui;
	uint32					uiSeed;
	int32					iFloors;
	int32					iBarred;
	uint16					uiHome;

	iFloors = 0;
	iBarred = 0;
	for (uiSeed = 5; uiSeed < 12; uiSeed++)
	{
		cCity.Init();
		MakeCity(&cCity, uiSeed, 192, 192, 40);
		auiSeen.Init();
		auiSeen.AddNum(cCity.GetRooms()->NumHomes() * CHANCE_STOREYS);
		auiSeen.Zero();
		for (ui = 0; ui < cCity.GetWindows()->NumWindows(); ui++)
		{
			psWindow = cCity.GetWindows()->Get(ui);
			uiHome = cCity.GetRooms()->GetRoom(psWindow->uiRoom)->uiHome;
			if ((uiHome == CITY_NONE) || ((psWindow->uiFlags & (WINDOW_BY_ESCAPE | WINDOW_LOW)) != WINDOW_BY_ESCAPE))
			{
				continue;
			}
			puiSeen = auiSeen.Get((size)uiHome * CHANCE_STOREYS + psWindow->uiStorey);
			iFloors += (*puiSeen == 0) ? 1 : 0;
			iBarred += ((*puiSeen == 0) && ((psWindow->uiFlags & WINDOW_BARRED) != 0)) ? 1 : 0;
			*puiSeen = 1;
		}
		auiSeen.Kill();
		cCity.Kill();
	}
	gcLogger.Info2("Of ", IntToString(iFloors), " floors of homes by fire escapes ", IntToString(iBarred), " have bars", NULL);
	AssertTrue(iFloors > 20);
	AssertTrue(iBarred * 100 > iFloors * 35);		//60 of 100 are meant to.
	AssertTrue(iBarred * 100 < iFloors * 85);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void TestWindowsOpen(void)
{
	CCity		cCity;

	BeginTests();

	ObjectsInit();
	ImageChannelDescriptorInit();
	TestSlidAndBars();
	cCity.Init();
	MakeCity(&cCity, 1, 192, 192, 40);
	TestWindowsFound(&cCity);
	TestWindowBars(&cCity);
	TestWindowMoves(&cCity);
	TestOpenDrawn(&cCity);
	cCity.Kill();
	TestBarsByEscapes();
	ImageChannelDescriptorKill();
	ObjectsKill(false);

	TestStatistics();
}

