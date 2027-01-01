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
#include "SiberCityLib/CityMaker.h"
#include "StandardLib/Objects.h"
#include "SiberCityLib/TableRows.h"
#include "TestLib/Assert.h"
#include "TestCityHelpers.h"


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
static void TestScreensTurn(CCity* pcCity, CPictureStore* pcStore, uint16 uiProp)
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

	cChanging.Init(pcStore, pcCity->GetGrid()->GetPropTable());
	cGlow.Init(pcStore, pcCity->GetGrid()->GetPropTable(), TEST_SCREEN_WIDTH, TEST_SCREEN_HEIGHT);
	sCorner.Init(TEST_SCREEN_WIDTH / 2, TEST_SCREEN_HEIGHT / 2);
	for (uiTurn = 0; uiTurn < PATTERN_TURNS; uiTurn++)
	{
		uiPicture = pcStore->NumPatternPictures() + pcStore->GetPropPictures()->Find(uiProp, uiTurn);
		psPicture = pcStore->GetProp(uiPicture);
		sSize = pcCity->GetGrid()->GetPropTable()->Get(uiProp)->asSizes[uiTurn];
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
			AssertNotNull(psChanging);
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
static void CheckScreensKeepToRooms(CCity* pcCity, CPictureStore* pcStore, CAreaGlow* pcAll, int32* piScreens, int32* piLit)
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

	cGlow.Init(pcStore, pcCity->GetGrid()->GetPropTable(), TEST_SCREEN_WIDTH, TEST_SCREEN_HEIGHT);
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
		psCell = pcCity->GetRooms()->GetCell(psLight->uiX, psLight->uiY, psLight->uiLevel / LEVELS_IN_STOREY);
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
					psCell = pcCity->GetRooms()->GetCell((psLight->sFine.x + x) >> PATTERN_SHIFT, (psLight->sFine.y + y) >> PATTERN_SHIFT, psLight->uiLevel / LEVELS_IN_STOREY);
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
			*auiSeen.Get(ui) |= 1u << (psChange->iFrame & 31);		//There are more of a game's, but they aren't asked about.
			*auiMixed.Get(ui) = *auiMixed.Get(ui) * 31 + (uint32)psChange->iFrame;
			if ((psPicture->eChange == PC_Programme) || (psPicture->eChange == PC_Screen))
			{
				bOff = psChange->iFrame == ((psPicture->eChange == PC_Programme) ? 1 : 1 + SCREEN_FRAMES);
				iWrong += (bOff == ((psChange->uiRoom == CITY_NONE) || pcSimulation->GetBehaviour()->GetRoomsNow()->IsLit(psChange->uiRoom))) ? 1 : 0;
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
static void TestScreensInCity(CCity* pcCity, CPictureStore* pcStore)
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

	pSimulation = OPMalloc<CCitySimulation>(pcCity, 20 * 60);
	for (i = 0; i < 40; i++)
	{
		pSimulation->Tick();
	}
	pArea = OTMalloc<CCityArea>(pcCity->GetGrid(), pcStore, TEST_SCREEN_WIDTH, TEST_SCREEN_HEIGHT);
	cChanges.Init(pcCity->GetGrid(), pcStore, pcCity->GetRooms());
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
		CheckScreensKeepToRooms(pcCity, pcStore, pArea->GetGlow(), &iScreens, &iLit);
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
// A lamp lights the ground all round it and less the further off that is, nothing that's over it, and nothing at all unless the lamps
// are on.  Each is lit, whatever its design is and whichever way it's turned.
//
//////////////////////////////////////////////////////////////////////////
static void TestLampsShine(CCity* pcCity, CPictureStore* pcStore)
{
	static const uint16	auiLamps[] = {PR_LampPost, PR_LampPost2, PR_LampPost3, PR_LampsAcross, PR_ParkLamp, PR_WallLamp, PR_LampString, PR_LampString + 1};
	static const int32	aaiRound[4][2] = {{1, 0}, {0, 1}, {-1, 0}, {0, -1}};
	CAreaGlow			cGlow;
	SPropPicture*		psPicture;
	SSignLight*			psLamp;
	SInt32Vec2			sCorner;
	SInt32Vec2			sAt;		//The lamp, from the prop's corner in fine cells.
	ARGB32				sColour;
	size				uiPicture;
	size				ui;
	uint8				uiTurn;
	int32				iAside;
	int32				iHigh;
	int32				iDepth;
	int32				iNear;
	int32				iFar;
	int32				i;

	cGlow.Init(pcStore, pcCity->GetGrid()->GetPropTable(), TEST_SCREEN_WIDTH, TEST_SCREEN_HEIGHT);
	sCorner.Init(TEST_SCREEN_WIDTH / 2, TEST_SCREEN_HEIGHT / 2);
	iDepth = (800 + 800) * DEPTH_UNITS;
	for (ui = 0; ui < NUM_ROWS(auiLamps); ui++)
	{
		AssertTrue(GetLampReach(auiLamps[ui]) > 0);
		for (uiTurn = 0; uiTurn < PATTERN_TURNS; uiTurn++)
		{
			uiPicture = pcStore->NumPatternPictures() + pcStore->GetPropPictures()->Find(auiLamps[ui], uiTurn);
			psPicture = pcStore->GetProp(uiPicture);
			cGlow.Clear();
			cGlow.SetLamps(true);
			cGlow.Add(uiPicture, SInt32Vec2(sCorner.x + psPicture->sCorner.x, sCorner.y + psPicture->sCorner.y), SInt32Vec3(800, 800, 0), 0, SInt32Vec3(100, 100, 0));
			AssertSize(1, cGlow.NumLights());
			cGlow.GetLight(0)->uiCells = UINT64_MAX;
			psLamp = cGlow.GetSignNow(cGlow.GetLight(0));
			AssertTrue(psLamp->bLamp && psLamp->bLit);
			iAside = (psPicture->sCorner.x + psLamp->sMiddle.x) / 5;
			sAt.Init((psLamp->iDepth / DEPTH_UNITS + iAside) / 2, (psLamp->iDepth / DEPTH_UNITS - iAside) / 2);
			iHigh = (psLamp->iDepth / DEPTH_UNITS * 5 / 2 - psPicture->sCorner.y - psLamp->sMiddle.y) / FINE_HEIGHT;
			cGlow.FindReaches();
			for (i = 0; i < 4; i++)
			{
				iNear = GetLightOn(&cGlow, sCorner, iDepth, sAt.x + aaiRound[i][0] * 3, sAt.y + aaiRound[i][1] * 3, iHigh - GetLampReach(auiLamps[ui]) / 2, &sColour);
				iFar = GetLightOn(&cGlow, sCorner, iDepth, sAt.x + aaiRound[i][0] * 9, sAt.y + aaiRound[i][1] * 9, iHigh - GetLampReach(auiLamps[ui]) / 2, &sColour);
				AssertTrue(iNear > iFar);
				AssertTrue(iFar > 0);
				AssertInt(0, GetLightOn(&cGlow, sCorner, iDepth, sAt.x + aaiRound[i][0] * 3, sAt.y + aaiRound[i][1] * 3, iHigh + 5, &sColour));
			}
			cGlow.SetLamps(false);
			cGlow.FindReaches();
			AssertInt(0, GetLightOn(&cGlow, sCorner, iDepth, sAt.x + 3, sAt.y, iHigh - 8, &sColour));
		}
	}
	AssertInt(0, GetLampReach(PR_DeadParkLamp));
	AssertInt(0, GetLampReach(PR_FloorLamp));
	AssertInt(0, GetLampReach(PR_TrafficLight));
	cGlow.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A building site's floodlight lights the ground in front of it and none of what's behind, whichever way it's turned: its face is only
// seen from two of the four.  It's off by day as the other lamps are.
//
//////////////////////////////////////////////////////////////////////////
static void TestFloodlightsShineOneWay(CCity* pcCity, CPictureStore* pcStore)
{
	static const uint16	auiLamps[] = {PR_LightMast, PR_TrestleLamp};
	static const int32	aaiFront[PATTERN_TURNS][2] = {{0, 1}, {-1, 0}, {0, -1}, {1, 0}};		//By CS_North, CS_East, CS_South and CS_West.
	CAreaGlow			cGlow;
	SPropPicture*		psPicture;
	SSignLight*			psLamp;
	SInt32Vec2			sCorner;
	SInt32Vec2			sAt;
	ARGB32				sColour;
	size				uiPicture;
	size				ui;
	uint8				uiTurn;
	int32				iAside;
	int32				iHigh;
	int32				iDepth;
	int32				iAhead;
	int32				iFurther;
	int32				iReach;
	int32				i;

	cGlow.Init(pcStore, pcCity->GetGrid()->GetPropTable(), TEST_SCREEN_WIDTH, TEST_SCREEN_HEIGHT);
	sCorner.Init(TEST_SCREEN_WIDTH / 2, TEST_SCREEN_HEIGHT / 2);
	iDepth = (800 + 800) * DEPTH_UNITS;
	for (ui = 0; ui < NUM_ROWS(auiLamps); ui++)
	{
		iReach = GetLampReach(auiLamps[ui]);
		AssertTrue(IsFloodlight(auiLamps[ui]) && (iReach > 0));
		for (uiTurn = 0; uiTurn < PATTERN_TURNS; uiTurn++)
		{
			uiPicture = pcStore->NumPatternPictures() + pcStore->GetPropPictures()->Find(auiLamps[ui], uiTurn);
			psPicture = pcStore->GetProp(uiPicture);
			cGlow.Clear();
			cGlow.SetLamps(true);
			cGlow.Add(uiPicture, SInt32Vec2(sCorner.x + psPicture->sCorner.x, sCorner.y + psPicture->sCorner.y), SInt32Vec3(800, 800, 0), 0, SInt32Vec3(100, 100, 0));
			AssertSize(1, cGlow.NumLights());
			cGlow.GetLight(0)->uiCells = UINT64_MAX;
			psLamp = cGlow.GetSignNow(cGlow.GetLight(0));
			AssertTrue(psLamp->bLamp && psLamp->bBeam && psLamp->bLit);
			AssertInt(uiTurn, psLamp->uiTurn);
			iAside = (psPicture->sCorner.x + psLamp->sMiddle.x) / 5;
			sAt.Init((psLamp->iDepth / DEPTH_UNITS + iAside) / 2, (psLamp->iDepth / DEPTH_UNITS - iAside) / 2);
			iHigh = (psLamp->iDepth / DEPTH_UNITS * 5 / 2 - psPicture->sCorner.y - psLamp->sMiddle.y) / FINE_HEIGHT;
			AssertTrue((iHigh >= 6) && (iHigh <= 20));
			cGlow.FindReaches();

			//On the ground, as far in front of it as it's up, and further.
			iAhead = GetLightOn(&cGlow, sCorner, iDepth, sAt.x + aaiFront[uiTurn][0] * iHigh, sAt.y + aaiFront[uiTurn][1] * iHigh, 0, &sColour);
			iFurther = GetLightOn(&cGlow, sCorner, iDepth, sAt.x + aaiFront[uiTurn][0] * (iReach * 2 / 3), sAt.y + aaiFront[uiTurn][1] * (iReach * 2 / 3), 0, &sColour);
			AssertTrue(iAhead > 20);
			AssertTrue((iFurther > 0) && (iFurther < iAhead));
			AssertTrue(Get8BitRedColour(sColour) >= Get8BitBlueColour(sColour));
			AssertInt(0, GetLightOn(&cGlow, sCorner, iDepth, sAt.x - aaiFront[uiTurn][0] * iHigh, sAt.y - aaiFront[uiTurn][1] * iHigh, 0, &sColour));
			AssertInt(0, GetLightOn(&cGlow, sCorner, iDepth, sAt.x - aaiFront[uiTurn][0] * 4, sAt.y - aaiFront[uiTurn][1] * 4, 0, &sColour));
			for (i = -1; i <= 1; i += 2)
			{
				//To each side of it there's none, and to each side of where it points there's less.
				AssertInt(0, GetLightOn(&cGlow, sCorner, iDepth, sAt.x + aaiFront[uiTurn][1] * i * iHigh * 2, sAt.y + aaiFront[uiTurn][0] * i * iHigh * 2, 0, &sColour));
				AssertTrue(GetLightOn(&cGlow, sCorner, iDepth, sAt.x + aaiFront[uiTurn][0] * iHigh + aaiFront[uiTurn][1] * i * iHigh, sAt.y + aaiFront[uiTurn][1] * iHigh + aaiFront[uiTurn][0] * i * iHigh, 0, &sColour) < iAhead);
			}
			AssertInt(0, GetLightOn(&cGlow, sCorner, iDepth, sAt.x + aaiFront[uiTurn][0] * 4, sAt.y + aaiFront[uiTurn][1] * 4, iHigh + 5, &sColour));
			cGlow.SetLamps(false);
			cGlow.FindReaches();
			AssertInt(0, GetLightOn(&cGlow, sCorner, iDepth, sAt.x + aaiFront[uiTurn][0] * iHigh, sAt.y + aaiFront[uiTurn][1] * iHigh, 0, &sColour));
		}
	}
	AssertFalse(IsFloodlight(PR_LampPost));
	AssertFalse(IsFloodlight(PR_LightTower));
	cGlow.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// In a city they light the street, the yards and the fronts of what's beside them, and not the insides of rooms.  With the lamps off again it all looks
// as it did.
//
//////////////////////////////////////////////////////////////////////////
static void TestLampsInCity(CCity* pcCity, CPictureStore* pcStore)
{
	CArrayTemplate<uint32>	auiOff;
	CArrayTemplate<uint32>	auiOn;
	Ptr<CCityArea>			pArea;
	CAreaChanges			cChanges;
	SAreaLight*				psLight;
	size					ui;
	int32					iLamps;
	int32					iLit;
	int32					iInside;
	int32					iYards;		//Game cells of a building's lot that nothing's built on, which are lit as the street is.
	int32					iWalls;
	int32					i;
	int32					iCell;
	SInt32Vec2				sCell;

	pArea = OTMalloc<CCityArea>(pcCity->GetGrid(), pcStore, TEST_SCREEN_WIDTH, TEST_SCREEN_HEIGHT);
	cChanges.Init(pcCity->GetGrid(), pcStore, pcCity->GetRooms());
	iYards = 0;
	iLamps = 0;
	iLit = 0;
	iInside = 0;
	iWalls = 0;
	for (i = 0; i < 12; i++)
	{
		pArea->Choose(SInt32Vec2(20 + i % 4 * 27, 20 + i / 4 * 26), LEVELS_IN_STOREY, SInt32Vec2(0, 0), CITY_AREA_OWN_GROUND);
		cChanges.Find(pArea);
		for (ui = 0; ui < pArea->GetGlow()->NumLights(); ui++)
		{
			psLight = pArea->GetGlow()->GetLight(ui);
			if (!pArea->GetGlow()->GetSignNow(psLight)->bLamp)
			{
				continue;
			}
			iLamps++;
			iWalls += ((psLight->uiSouth | psLight->uiEast) != 0) ? 1 : 0;
			for (iCell = 0; iCell < GLOW_ROOM * GLOW_ROOM; iCell++)
			{
				sCell.Init(psLight->uiX - psLight->uiBeforeX + iCell % GLOW_ROOM, psLight->uiY - psLight->uiBeforeY + iCell / GLOW_ROOM);
				if (((psLight->uiCells >> iCell) & 1) != 0)
				{
					iInside += (pcCity->GetRooms()->GetRoomAt(sCell.x, sCell.y, psLight->uiLevel / LEVELS_IN_STOREY) != CITY_NONE) ? 1 : 0;
					iYards += (pcCity->GetRooms()->GetCell(sCell.x, sCell.y, psLight->uiLevel / LEVELS_IN_STOREY) != NULL) ? 1 : 0;
				}
			}
		}
		pArea->Draw();
		KeepColours(pArea->GetImage(), &auiOff);
		pArea->GetGlow()->SetLamps(true);
		pArea->Draw();
		iLit += CountChangedColours(pArea->GetImage(), &auiOff);
		KeepColours(pArea->GetImage(), &auiOn);
		pArea->Draw();		//With the light that was kept.
		AssertInt(0, CountChangedColours(pArea->GetImage(), &auiOn));
		auiOn.Kill();
		pArea->GetGlow()->SetLamps(false);
		pArea->Draw();
		AssertInt(0, CountChangedColours(pArea->GetImage(), &auiOff));
		auiOff.Kill();
	}
	gcLogger.Info2("Lamps ", IntToString(iLamps), " lit ", IntToString(iLit), " pixels, ", IntToString(iWalls), " of them the front of something, and ", IntToString(iYards), " game cells of yards", NULL);
	AssertTrue(iLamps >= 12);
	AssertTrue(iYards > 0);
	AssertTrue(iLit > iLamps * 1000);
	AssertTrue(iWalls > 0);
	AssertInt(0, iInside);
	cChanges.Kill();
	pArea = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestScreenLight(void)
{
	CCity			cCity;
	CPictureStore	cStore;

	BeginTests();
	ObjectsInit();
	ImageChannelDescriptorInit();
	gcObjects.DisableValidation();
	cCity.Init();
	MakeCity(&cCity, 4, 128, 128);
	cStore.Init(cCity.GetGrid(), cCity.GetPictures(), TEST_PICTURES);
	TestScreensTurn(&cCity, &cStore, PR_Television);
	TestScreensTurn(&cCity, &cStore, PR_Television2);
	TestScreensTurn(&cCity, &cStore, PR_BigTelevision);
	TestScreensTurn(&cCity, &cStore, PR_HomeTerminal);
	TestScreensTurn(&cCity, &cStore, PR_Jukebox);
	TestScreensInCity(&cCity, &cStore);
	TestLampsShine(&cCity, &cStore);
	TestFloodlightsShineOneWay(&cCity, &cStore);
	TestLampsInCity(&cCity, &cStore);
	cStore.Kill();
	cCity.Kill();
	gcObjects.EnableValidation();
	gcObjects.ValidateObjectsConsistency();
	ImageChannelDescriptorKill();
	ObjectsKill(false);
	TestStatistics();
}
