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
#include <string.h>
#include "SiberCityLib/AreaChanges.h"
#include "StandardLib/Objects.h"
#include "TestLib/Assert.h"
#include "TestCityHelpers.h"


#define TEST_PICTURES		".." _FS_ ".." _FS_ ".." _FS_ "Pictures"
#define TEST_SCREEN_WIDTH	640
#define TEST_SCREEN_HEIGHT	480
#define TEST_SCREEN_TICKS	1600


//////////////////////////////////////////////////////////////////////////
//
// How brightly a screen lights grey at a place iX and iY fine cells from the corner of its prop and iUp over that, by what's in
// psColour then.
//
//////////////////////////////////////////////////////////////////////////
static int32 GetLightOn(CAreaGlow* pcGlow, SInt32Vec2 sCorner, int32 iDepth, int32 iX, int32 iY, int32 iUp, ARGB32* psColour)
{
	int32	iAt;

	*psColour = GetColour(0x505050);
	iAt = iDepth + (iX + iY) * DEPTH_UNITS;
	pcGlow->LightPixels(psColour, &iAt, sCorner.x + (iX - iY) * 5, sCorner.y + (iX + iY) * 5 / 2 - iUp * FINE_HEIGHT, 1);
	return Get8BitRedColour(*psColour) + Get8BitGreenColour(*psColour) + Get8BitBlueColour(*psColour) - 3 * 0x50;
}


//////////////////////////////////////////////////////////////////////////
//
// Whichever way it's turned, one lights what's in front of it and not what's behind it, and as brightly from the back as from the
// front.  Off, it lights nothing.
//
//////////////////////////////////////////////////////////////////////////
static void TestScreensTurn(CCityMaker* pcMaker, CPictureStore* pcStore, uint16 uiProp)
{
	static const int32	aaiFront[PATTERN_TURNS][2] = {{0, 1}, {-1, 0}, {0, -1}, {1, 0}};
	CChangingPictures	cChanging;
	SChangingPicture*	psChanging;
	SPropPicture*		psPicture;
	CAreaGlow			cGlow;
	SInt32Vec2			sSize;
	SInt32Vec2			sMiddle;
	SInt32Vec2			sCorner;
	ARGB32				sColour;
	ARGB32				sOther;
	int32				aiFront[PATTERN_TURNS];
	int32				iDepth;
	int32				iUnlike;
	int32				i;
	size				uiPicture;
	uint8				uiTurn;

	cChanging.Init(pcStore, pcMaker->mcGrid.GetPropTable());
	cGlow.Init(pcStore, pcMaker->mcGrid.GetPropTable(), TEST_SCREEN_WIDTH, TEST_SCREEN_HEIGHT);
	sCorner.Init(TEST_SCREEN_WIDTH / 2, TEST_SCREEN_HEIGHT / 2);
	for (uiTurn = 0; uiTurn < PATTERN_TURNS; uiTurn++)
	{
		uiPicture = pcStore->NumPatternPictures() + pcStore->GetPropPictures()->Find(uiProp, uiTurn);
		psPicture = pcStore->GetProp(uiPicture);
		sSize = pcMaker->mcGrid.GetPropTable()->Get(uiProp)->asSizes[uiTurn];
		sMiddle.Init(sSize.x / 2, sSize.y / 2);
		iDepth = (800 + 800) * DEPTH_UNITS;
		cGlow.Clear();
		cGlow.Add(uiPicture, SInt32Vec2(sCorner.x + psPicture->sCorner.x, sCorner.y + psPicture->sCorner.y), SInt32Vec3(800, 800, 0), 0, SInt32Vec3(100, 100, 0));
		AssertSize(1, cGlow.NumLights());
		cGlow.FindReaches();
		AssertInt(0, GetLightOn(&cGlow, sCorner, iDepth, sMiddle.x + aaiFront[uiTurn][0] * 6, sMiddle.y + aaiFront[uiTurn][1] * 6, 2, &sColour));		//Its room isn't known yet.
		cGlow.GetLight(0)->uiCells = UINT64_MAX;
		AssertTrue(cGlow.GetSignNow(cGlow.GetLight(0))->bScreen);
		AssertInt(uiTurn, cGlow.GetSignNow(cGlow.GetLight(0))->uiTurn);
		cGlow.FindReaches();
		aiFront[uiTurn] = 0;
		for (i = 0; i < 4; i++)
		{
			aiFront[uiTurn] += GetLightOn(&cGlow, sCorner, iDepth, sMiddle.x + aaiFront[uiTurn][0] * (6 + i), sMiddle.y + aaiFront[uiTurn][1] * (6 + i), 2, &sColour);
			AssertInt(0, GetLightOn(&cGlow, sCorner, iDepth, sMiddle.x - aaiFront[uiTurn][0] * (5 + i), sMiddle.y - aaiFront[uiTurn][1] * (5 + i), 2, &sOther));
		}
		AssertTrue(aiFront[uiTurn] > 60);

		//Under its floor and over the ceiling there's none of it.
		AssertInt(0, GetLightOn(&cGlow, sCorner, iDepth, sMiddle.x + aaiFront[uiTurn][0] * 6, sMiddle.y + aaiFront[uiTurn][1] * 6, -5, &sColour));

		psChanging = cChanging.Get(cGlow.GetFront(cGlow.GetLight(0)));
		if (GetScreenKind(uiProp) == SN_Programme)
		{
			AssertPointer(psChanging, psChanging);
			AssertInt(PC_Programme, psChanging->eChange);
			cGlow.SetFrame(0, 1, psChanging);
			cGlow.FindReaches();
			AssertInt(0, GetLightOn(&cGlow, sCorner, iDepth, sMiddle.x + aaiFront[uiTurn][0] * 6, sMiddle.y + aaiFront[uiTurn][1] * 6, 2, &sColour));
			iUnlike = 0;
			for (i = 0; i < PROGRAMME_SCENES; i++)
			{
				sOther = sColour;
				cGlow.SetFrame(0, 2 + i, psChanging);
				cGlow.FindReaches();
				AssertTrue(GetLightOn(&cGlow, sCorner, iDepth, sMiddle.x + aaiFront[uiTurn][0] * 6, sMiddle.y + aaiFront[uiTurn][1] * 6, 2, &sColour) > 0);
				iUnlike += (sColour != sOther) ? 1 : 0;
			}
			AssertInt(PROGRAMME_SCENES, iUnlike);
		}
	}
	AssertTrue(abs(aiFront[CS_North] - aiFront[CS_South]) * 3 < aiFront[CS_North]);
	AssertTrue(abs(aiFront[CS_West] - aiFront[CS_East]) * 3 < aiFront[CS_West]);
	cGlow.Kill();
	cChanging.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Which of an area's game cells a screen in it lights, one screen at a time: only those of the room that it's in.
//
//////////////////////////////////////////////////////////////////////////
static void CheckScreensKeepToRooms(CCityMaker* pcMaker, CPictureStore* pcStore, CAreaGlow* pcAll, int32* piScreens, int32* piLit)
{
	CAreaGlow	cGlow;
	SAreaLight*	psLight;
	SRoomCell*	psCell;
	SInt32Vec2	sCorner;
	ARGB32		sColour;
	uint16		uiRoom;
	size		ui;
	int32		iOutside;
	int32		iFloor;
	int32		x;
	int32		y;

	cGlow.Init(pcStore, pcMaker->mcGrid.GetPropTable(), TEST_SCREEN_WIDTH, TEST_SCREEN_HEIGHT);
	iOutside = 0;
	for (ui = 0; ui < pcAll->NumLights(); ui++)
	{
		psLight = pcAll->GetLight(ui);
		if (!pcAll->GetSignNow(psLight)->bScreen)
		{
			continue;
		}
		(*piScreens)++;
		cGlow.Clear();
		cGlow.Add(psLight->uiPicture, psLight->sPlace, psLight->sFine, psLight->iGround, SInt32Vec3(psLight->uiX, psLight->uiY, psLight->uiLevel));
		if (cGlow.NumLights() == 0)
		{
			continue;
		}
		cGlow.GetLight(0)->uiCells = psLight->uiCells;
		cGlow.GetLight(0)->uiSouth = psLight->uiSouth;
		cGlow.GetLight(0)->uiEast = psLight->uiEast;
		cGlow.FindReaches();
		sCorner.Init(psLight->sPlace.x - pcStore->GetProp(psLight->uiPicture)->sCorner.x, psLight->sPlace.y - pcStore->GetProp(psLight->uiPicture)->sCorner.y);
		psCell = pcMaker->mcRooms.GetCell(psLight->uiX, psLight->uiY, psLight->uiLevel / LEVELS_IN_STOREY);
		uiRoom = (psCell != NULL) ? psCell->uiRoom : (uint16)CITY_NONE;
		iFloor = -psLight->iGround;
		for (y = -26; y <= 26; y++)
		{
			for (x = -26; x <= 26; x++)
			{
				if (((psLight->sFine.x + x) % PATTERN_SIZE == 0) || ((psLight->sFine.y + y) % PATTERN_SIZE == 0))
				{
					continue;		//That's the line between two of them, and pixels aren't as fine as that.
				}
				if (GetLightOn(&cGlow, sCorner, psLight->iDepth, x, y, iFloor, &sColour) > 0)
				{
					(*piLit)++;
					psCell = pcMaker->mcRooms.GetCell((psLight->sFine.x + x) >> PATTERN_SHIFT, (psLight->sFine.y + y) >> PATTERN_SHIFT, psLight->uiLevel / LEVELS_IN_STOREY);
					iOutside += (((psCell != NULL) ? psCell->uiRoom : (uint16)CITY_NONE) != uiRoom) ? 1 : 0;
				}
			}
		}
	}
	AssertInt(0, iOutside);
	cGlow.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Over some minutes a screen that shows a programme or text is off just when nobody's up in its room, and a television has all of
// its scenes.  Neon tubes are out, faint, dim and lit, never lettered, and no two do the same.
//
//////////////////////////////////////////////////////////////////////////
static void CheckOverTime(CAreaChanges* pcChanges, Ptr<CCityArea> pArea, CCitySimulation* pcSimulation, int32* piScenes, int32* piTubes, int32* piFailing)
{
	CArrayTemplate<uint32>	auiSeen;		//A bit for each frame, and
	CArrayTemplate<uint32>	auiMixed;		//a number that goes by all of them in their order.
	SChangingPicture*		psPicture;
	SAreaChange*			psChange;
	size					ui;
	size					uiOther;
	int32					iWrong;
	int32					iTick;
	int32					iSeen;
	int32					i;
	bool					bOff;

	auiSeen.Init();
	auiSeen.AddNum(pcChanges->NumChanges() + 1);
	auiSeen.Zero();
	auiMixed.Init();
	auiMixed.AddNum(pcChanges->NumChanges() + 1);
	auiMixed.Zero();
	iWrong = 0;
	for (iTick = 0; iTick < TEST_SCREEN_TICKS; iTick++)
	{
		pcChanges->Choose(pArea, pcSimulation, iTick);
		for (ui = 0; ui < pcChanges->NumChanges(); ui++)
		{
			psChange = pcChanges->GetChange(ui);
			psPicture = pcChanges->GetPicture(psChange);
			*auiSeen.Get(ui) |= 1u << psChange->iFrame;
			*auiMixed.Get(ui) = *auiMixed.Get(ui) * 31 + (uint32)psChange->iFrame;
			if ((psPicture->eChange == PC_Programme) || (psPicture->eChange == PC_Screen))
			{
				bOff = psChange->iFrame == ((psPicture->eChange == PC_Programme) ? 1 : 1 + SCREEN_FRAMES);
				iWrong += (bOff == ((psChange->uiRoom == CITY_NONE) || pcSimulation->GetBehaviour()->IsRoomLit(psChange->uiRoom))) ? 1 : 0;
			}
		}
	}
	AssertInt(0, iWrong);
	for (ui = 0; ui < pcChanges->NumChanges(); ui++)
	{
		psChange = pcChanges->GetChange(ui);
		psPicture = pcChanges->GetPicture(psChange);
		if ((psPicture->eChange == PC_Programme) && (*auiSeen.Get(ui) != 2))
		{
			iSeen = 0;
			for (i = 0; i < PROGRAMME_SCENES; i++)
			{
				iSeen += (*auiSeen.Get(ui) >> (2 + i)) & 1;
			}
			AssertTrue(iSeen >= PROGRAMME_SCENES - 1);		//Which one's next is left to chance.
			AssertInt(0, *auiSeen.Get(ui) >> (2 + PROGRAMME_SCENES));
			(*piScenes)++;
		}
		if ((psPicture->eChange != PC_Neon) || !psPicture->bTube || (*auiSeen.Get(ui) == 1))
		{
			continue;
		}
		(*piTubes)++;
		*piFailing += ((*auiSeen.Get(ui) & (1u << NEON_FAINT)) != 0) ? 1 : 0;
		AssertInt(0, *auiSeen.Get(ui) & ~(3u | (1u << NEON_DIM) | (1u << NEON_FAINT)));
		for (uiOther = 0; uiOther < ui; uiOther++)
		{
			AssertTrue((*auiMixed.Get(uiOther) != *auiMixed.Get(ui)) || (pcChanges->GetChange(uiOther)->uiOwn == psChange->uiOwn));
		}
	}
	auiMixed.Kill();
	auiSeen.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void TestScreensInCity(CCityMaker* pcMaker, CPictureStore* pcStore)
{
	Ptr<CCitySimulation>	pSimulation;
	Ptr<CCityArea>			pArea;
	CAreaChanges			cChanges;
	SInt32Vec2				sMiddle;
	int32					iScreens;
	int32					iLit;
	int32					iScenes;
	int32					iTubes;
	int32					iFailing;
	int32					i;

	pSimulation = OPMalloc<CCitySimulation>(pcMaker, 20 * 60);
	for (i = 0; i < 40; i++)
	{
		pSimulation->Tick();
	}
	pArea = OTMalloc<CCityArea>(&pcMaker->mcGrid, pcStore, TEST_SCREEN_WIDTH, TEST_SCREEN_HEIGHT);
	cChanges.Init(&pcMaker->mcGrid, pcStore, &pcMaker->mcRooms);
	iScreens = 0;
	iLit = 0;
	iScenes = 0;
	iTubes = 0;
	iFailing = 0;
	for (i = 0; i < 48; i++)
	{
		sMiddle.Init(20 + i % 6 * 18, 20 + i / 6 * 13);
		pArea->Choose(sMiddle, 1 + i % 3 * 2, SInt32Vec2(0, 0), CITY_AREA_OWN_GROUND);
		cChanges.Find(pArea);
		CheckScreensKeepToRooms(pcMaker, pcStore, pArea->GetGlow(), &iScreens, &iLit);
		if (i % 3 != 1)
		{
			CheckOverTime(&cChanges, pArea, &pSimulation, &iScenes, &iTubes, &iFailing);
		}
	}
	gcLogger.Info2("Screens ", IntToString(iScreens), " lit ", IntToString(iLit), " places; televisions on ", IntToString(iScenes), ", tubes that change ", IntToString(iTubes), " and are faint ", IntToString(iFailing), NULL);
	AssertTrue(iScreens > 40);
	AssertTrue(iLit > iScreens * 60);
	AssertTrue(iScenes > 3);
	AssertTrue((iTubes > 1) && (iFailing > 0));
	cChanges.Kill();
	pArea = NULL;
	pSimulation = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestScreenLight(void)
{
	CCityMaker		cMaker;
	CPictureStore	cStore;

	BeginTests();
	ObjectsInit();
	ImageChannelDescriptorInit();
	gcObjects.DisableValidation();
	cMaker.Init();
	cMaker.Make(4, 128, 128);
	cStore.Init(&cMaker.mcGrid, &cMaker.mcPictures, TEST_PICTURES);
	TestScreensTurn(&cMaker, &cStore, PR_Television);
	TestScreensTurn(&cMaker, &cStore, PR_Television2);
	TestScreensTurn(&cMaker, &cStore, PR_BigTelevision);
	TestScreensTurn(&cMaker, &cStore, PR_HomeTerminal);
	TestScreensTurn(&cMaker, &cStore, PR_Jukebox);
	TestScreensInCity(&cMaker, &cStore);
	cStore.Kill();
	cMaker.Kill();
	gcObjects.EnableValidation();
	gcObjects.ValidateObjectsConsistency();
	ImageChannelDescriptorKill();
	ObjectsKill(false);
	TestStatistics();
}
