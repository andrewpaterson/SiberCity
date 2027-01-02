/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela SiberCityLib

Codaphela SiberCityLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela SiberCityLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela SiberCityLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include <math.h>
#include "BaseLib/Numbers.h"
#include "AreaChanges.h"
#include "CityNumbers.h"
#include "Props.h"
#include "WeldSparks.h"


//All in ticks, of 20 a second.
#define GAME_TICKS			4		//How long each picture of a game is there while somebody plays it.
#define GAME_WAITS			6		//How many of its pictures' time a machine waits for a coin.
#define GAME_ROW_STEP		4		//Fine cells from a cabinet to the next.
#define GAME_FAR			9		//Half fine cells from a machine's middle to whoever plays, and as many more as its longer side is fine cells.
#define BOOTH_DOOR_FAR		(5 * WALK_UNITS)	//Whoever goes into a toilet in an alley or comes out of it is this far from its middle while its door is half open,
#define BOOTH_DOOR_NEAR		WALK_UNITS			//or as near as this.
#define BOOTH_LEFT			(PATTERN_SIZE * WALK_UNITS)		//Once they're as far as this they've nothing more to do with it.
#define DRUM_TICKS			4		//How long a drum with washing in it is as it is, before it's turned a little further.
#define PINBALL_TICKS		3		//How long each picture of a pinball machine is there while somebody plays it, and
#define PINBALL_LURE_TICKS	10		//while nobody does.
#define WINDOW_ROUND		1200	//The least time between a window that's used going on and going on again.
#define NEON_ROUND			300		//Between bouts of flickering.
#define NEON_BOUT			44
#define NEON_LETTER_TICKS	14		//For each part of a sign to come on after the one before it.
#define NEON_LETTER_ROUND	220
#define NEON_LETTER_BLINK	8		//At the end of a round it goes out and on again, for this long each, and
#define NEON_LETTER_BLINKS	32		//for this long in all.
#define NEON_BUZZ_FAINT		23		//One that buzzes is nearly out one time in so many.
#define NEON_FAILING_ROUND	320		//A tube that's failing is out for half of this, or up to twice as long.
#define NEON_FAILING_FLASH	14
#define NEON_STARTS			26
#define SHOP_ROUND			400
#define SHOP_TICKS			9
#define BEACON_ROUND		36
#define BEACON_ON			12
#define SCREEN_TICKS		7
#define SCENE_TICKS			9		//A television's picture may change this often, and
#define SCENE_CHANGES		4		//does one time in so many, or after
#define SCENE_MOST			12		//as many without.
#define MOSS_TICKS			40
#define EMBER_TICKS			100		//From how bright what glows is to that again, at the least, and up to half as long again.  It's never quite the same, as
#define EMBER_OTHER_TICKS	37		//it goes up and down a little this often as well.
#define SHOW_BETWEEN		4		//Ticks that a big screen has none of its pictures.


//What's alike doesn't all behave alike: which of these sorts something is says whether it changes, and those below
//CHANGE_SORTS that no line speaks of never do.
#define CHANGE_SORTS		12
#define WINDOWS_USED		5		//Somebody's in and out of the first of them: the first for 2 tenths of the time and each after for one more.
#define SHOPS_FAILING		1		//The first has a tube that's going, and
#define SHOPS_SHOWING		5		//the others up to here have something on their screens.
#define FANS_TURNING		9
#define NEON_FLICKERING		5
#define NEON_LETTERED		8		//The parts of those from there to here come on one after another.
#define NEON_BUZZING		9
#define TUBES_FLICKERING	3
#define TUBES_FAILING		4
#define TUBES_BUZZING		5


//////////////////////////////////////////////////////////////////////////
//
// By where in the city something is, its level being from the ground.  Both levels of a storey have the same, as a
// window or a fan is on both.
//
//////////////////////////////////////////////////////////////////////////
uint32 GetOwnNumber(uint16 uiX, uint16 uiY, uint16 uiLevel)
{
	return MixNumber(((uint32)uiX << 20) ^ ((uint32)uiY << 8) ^ (uint32)(uiLevel / LEVELS_IN_STOREY));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CAreaChanges::Init(CCityGrid* pcGrid, CPictureStore* pcStore, CCityRooms* pcRooms)
{
	mpcRooms = pcRooms;
	mpcStore = pcStore;
	mpcGrid = pcGrid;
	mbPlayers = true;
	mcPictures.Init(pcStore, pcGrid->GetPropTable());
	masChanges.Init();
	masLights.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CAreaChanges::Kill(void)
{
	masLights.Kill();
	masChanges.Kill();
	mcPictures.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CAreaChanges::NumChanges(void) const { return masChanges.NumElements(); }
SAreaChange* CAreaChanges::GetChange(size uiChange) { return masChanges.Get(uiChange); }
SChangingPicture* CAreaChanges::GetPicture(SAreaChange* psChange) { return mcPictures.Get(psChange->uiPicture); }		//Only until the next is asked for: there may be more of them then.


//////////////////////////////////////////////////////////////////////////
//
// All there are in the area, whose pictures have just been chosen.
//
//////////////////////////////////////////////////////////////////////////
void CAreaChanges::Find(Ptr<CCityArea> pArea)
{
	SAreaPicture*		psShown;
	SChangingPicture*	psPicture;
	SRoomCell*			psCell;
	SAreaChange			sChange;
	size				ui;

	masChanges.ReInit();
	mbPlayers = true;
	pArea->GetDrawer()->MakeFrames(&mcPictures);
	for (ui = 0; ui < pArea->NumShown(); ui++)
	{
		psShown = pArea->GetShown(ui);
		psPicture = mcPictures.Get(psShown->uiWhole);
		if (psPicture == NULL)
		{
			continue;
		}
		sChange.uiPicture = psShown->uiWhole;
		sChange.uiShown = ui;
		sChange.uiX = psShown->uiX;
		sChange.uiY = psShown->uiY;
		sChange.uiLevel = psShown->uiLevel;
		sChange.uiProp = (uint16)(mpcStore->IsProp(psShown->uiPicture) ? mpcStore->GetProp(psShown->uiPicture)->uiProp : (uint16)PR_Max);
		psCell = ((psPicture->eChange == PC_Shop) || (psPicture->eChange == PC_Screen) || (psPicture->eChange == PC_Programme) || IsPlayed(psPicture->eChange)) ? mpcRooms->GetCell(psShown->uiX, psShown->uiY, psShown->uiLevel / LEVELS_IN_STOREY) : NULL;
		sChange.uiRoom = (psCell != NULL) ? psCell->uiRoom : CITY_NONE;
		sChange.uiOwn = GetOwnNumber(psShown->uiX, psShown->uiY, psShown->uiLevel);
		if (psPicture->eChange == PC_Window)
		{
			FindRoomBehind(&sChange);
		}
		sChange.iFrame = -1;
		sChange.uiSpot = HOME_SPOTS_NONE;
		sChange.uiWho = STANDING_NOBODY;
		sChange.sSize.Init(0, 0);
		if (IsPlayed(psPicture->eChange))
		{
			FindGame(&sChange, psShown);
			mbPlayers = false;
		}
		masChanges.Add(&sChange);
	}
	FindLights(pArea->GetGlow());
}


//////////////////////////////////////////////////////////////////////////
//
// Whose light a window's is.  All of a roof's glass over one room goes on and off together, and so does all that a building has if nobody knows its rooms.
//
//////////////////////////////////////////////////////////////////////////
void CAreaChanges::FindRoomBehind(SAreaChange* psChange)
{
	uint16	uiLot;

	psChange->uiRoom = mpcRooms->GetRoomBehind(psChange->uiX, psChange->uiY, psChange->uiLevel / LEVELS_IN_STOREY);
	uiLot = mpcRooms->GetLotAt(psChange->uiX, psChange->uiY);
	if ((psChange->uiRoom == CITY_NONE) && (uiLot != CITY_NONE) && ((psChange->uiProp != PR_Max) || (psChange->uiLevel + 1 == mpcGrid->GetLevels(psChange->uiX, psChange->uiY))))
	{
		psChange->uiOwn = GetOwnNumber(uiLot, 0, 0);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The game cells round a lamp that no room's in, a building's yard as well as the street, and the walls of the others that are lit
// from there.
//
//////////////////////////////////////////////////////////////////////////
void CAreaChanges::FindOutside(SAreaLight* psLight)
{
	uint64	uiBit;
	int32	iStorey;
	int32	x;
	int32	y;
	int32	i;

	iStorey = psLight->uiLevel / LEVELS_IN_STOREY;
	psLight->uiCells = 0;
	psLight->uiSouth = 0;
	psLight->uiEast = 0;
	for (i = 0; i < GLOW_ROOM * GLOW_ROOM; i++)
	{
		x = psLight->uiX - psLight->uiBeforeX + i % GLOW_ROOM;
		y = psLight->uiY - psLight->uiBeforeY + i / GLOW_ROOM;
		uiBit = 1ULL << i;
		if (mpcRooms->GetRoomAt(x, y, iStorey) == CITY_NONE)
		{
			psLight->uiCells |= uiBit;
			continue;
		}
		psLight->uiSouth |= (mpcRooms->GetRoomAt(x, y + 1, iStorey) == CITY_NONE) ? uiBit : 0;
		psLight->uiEast |= (mpcRooms->GetRoomAt(x + 1, y, iStorey) == CITY_NONE) ? uiBit : 0;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Which room a screen is in, or CITY_NONE, and which of the game cells round it are of that room.
//
//////////////////////////////////////////////////////////////////////////
uint16 CAreaChanges::FindRoom(SAreaLight* psLight)
{
	uint16		uiRoom;
	uint64		uiBit;
	int32		iStorey;
	int32		x;
	int32		y;
	int32		i;

	iStorey = psLight->uiLevel / LEVELS_IN_STOREY;
	uiRoom = mpcRooms->GetRoomAt(psLight->uiX, psLight->uiY, iStorey);
	psLight->uiCells = 0;
	psLight->uiSouth = 0;
	psLight->uiEast = 0;
	for (i = 0; i < GLOW_ROOM * GLOW_ROOM; i++)
	{
		x = psLight->uiX - psLight->uiBeforeX + i % GLOW_ROOM;
		y = psLight->uiY - psLight->uiBeforeY + i / GLOW_ROOM;
		uiBit = 1ULL << i;
		if (mpcRooms->GetRoomAt(x, y, iStorey) == uiRoom)
		{
			psLight->uiCells |= uiBit;
			psLight->uiSouth |= ((uiRoom != CITY_NONE) && (mpcRooms->GetCell(x, y + 1, iStorey) == NULL)) ? uiBit : 0;
			psLight->uiEast |= ((uiRoom != CITY_NONE) && (mpcRooms->GetCell(x + 1, y, iStorey) == NULL)) ? uiBit : 0;
		}
	}
	return uiRoom;
}


//////////////////////////////////////////////////////////////////////////
//
// What's as it is by who uses it: one of an arcade's machines, a washer or a dryer, a toilet in an alley, or a vending machine.
//
//////////////////////////////////////////////////////////////////////////
bool IsPlayed(EPictureChange eChange) { return (eChange == PC_Game) || (eChange == PC_TableGame) || (eChange == PC_Pinball) || (eChange == PC_Drum) || (eChange == PC_Booth) || (eChange == PC_Vending); }


//////////////////////////////////////////////////////////////////////////
//
// Two of them may be in a game cell, so what's its own goes by its fine cell: the next one along a row has another game.
//
//////////////////////////////////////////////////////////////////////////
void CAreaChanges::FindGame(SAreaChange* psChange, SAreaPicture* psShown)
{
	SCityProp*	psProps;
	SInt32Vec3	sFine;
	size		uiProps;
	size		ui;

	psChange->sFine.Init(psShown->uiX * PATTERN_SIZE, psShown->uiY * PATTERN_SIZE);
	psChange->sSize = mpcGrid->GetPropTable()->Get(psChange->uiProp)->asSizes[mpcStore->GetProp(psShown->uiPicture)->uiTurn];
	uiProps = mpcGrid->GetProps(psShown->uiX, psShown->uiY, &psProps);
	for (ui = 0; ui < uiProps; ui++)
	{
		sFine = mpcGrid->GetPropPlace(psShown->uiX, psShown->uiY, &psProps[ui]);
		if ((psProps[ui].uiProp == psChange->uiProp) && ((sFine.x + sFine.y) * DEPTH_UNITS == psShown->iDepth))
		{
			psChange->sFine.Init(sFine.x, sFine.y);
		}
	}
	psChange->uiOwn = (uint32)(psChange->sFine.x / GAME_ROW_STEP + psChange->sFine.y / GAME_ROW_STEP * 3) + ((psChange->uiRoom != CITY_NONE) ? psChange->uiRoom : 0);
}


//////////////////////////////////////////////////////////////////////////
//
// The nearest place to each machine that one's played from, once somebody's there to ask.
//
//////////////////////////////////////////////////////////////////////////
void CAreaChanges::FindPlayers(CCitySimulation* pcSimulation)
{
	CCityHomes*		pcHomes;
	SAreaChange*	psChange;
	SRoomSpot*		psSpot;
	SInt32Vec2		sFine;
	size			ui;
	uint32			uiSpot;
	int32			iFar;
	int32			iNearest;

	if (mbPlayers || (pcSimulation == NULL))
	{
		return;
	}
	mbPlayers = true;
	pcHomes = pcSimulation->GetBehaviour()->GetParts()->pcHomes;
	for (ui = 0; ui < masChanges.NumElements(); ui++)
	{
		psChange = masChanges.Get(ui);
		if (!IsPlayed(GetPicture(psChange)->eChange))
		{
			continue;
		}
		iNearest = GAME_FAR + Greater(psChange->sSize.x, psChange->sSize.y);
		for (uiSpot = 0; uiSpot < pcHomes->NumSpots(); uiSpot++)
		{
			psSpot = pcHomes->GetSpot(uiSpot);
			if ((psSpot->uiProp != GetPlainProp(psChange->uiProp)) || (psSpot->uiRoom != psChange->uiRoom))
			{
				continue;
			}
			sFine = GetPlaceFine(psSpot->sPlace);
			iFar = abs(sFine.x * 2 + 1 - psChange->sFine.x * 2 - psChange->sSize.x) + abs(sFine.y * 2 + 1 - psChange->sFine.y * 2 - psChange->sSize.y);
			if (iFar < iNearest)
			{
				iNearest = iFar;
				psChange->uiSpot = uiSpot;
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The signs and screens that light it.  Each changes as its picture does, as it has the same number of its own.
//
//////////////////////////////////////////////////////////////////////////
void CAreaChanges::FindLights(CAreaGlow* pcGlow)
{
	SAreaLight*	psLight;
	SAreaChange	sChange;
	size		ui;

	masLights.ReInit();
	for (ui = 0; ui < pcGlow->NumLights(); ui++)
	{
		psLight = pcGlow->GetLight(ui);
		if (pcGlow->GetSignNow(psLight)->bLamp)
		{
			FindOutside(psLight);
			continue;
		}
		sChange.uiRoom = pcGlow->GetSignNow(psLight)->bScreen ? FindRoom(psLight) : (uint16)CITY_NONE;
		sChange.uiPicture = pcGlow->GetFront(psLight);
		if (mcPictures.Get(sChange.uiPicture) != NULL)
		{
			sChange.uiShown = ui;
			sChange.uiX = psLight->uiX;
			sChange.uiY = psLight->uiY;
			sChange.uiLevel = psLight->uiLevel;
			sChange.uiProp = PR_Max;
			sChange.uiOwn = GetOwnNumber(psLight->uiX, psLight->uiY, psLight->uiLevel);
			sChange.iFrame = -1;
			sChange.uiSpot = HOME_SPOTS_NONE;
			sChange.uiWho = STANDING_NOBODY;
			masLights.Add(&sChange);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// How far something is from the others like it, in ticks, and which of the sorts it is.
//
//////////////////////////////////////////////////////////////////////////
static int32 GetLate(uint32 uiOwn) { return (int32)((uiOwn >> 8) & 0xffff); }
static int32 GetSort(uint32 uiOwn) { return (int32)(uiOwn % CHANGE_SORTS); }


//////////////////////////////////////////////////////////////////////////
//
// One that nobody's known to be behind: it's used, or it never changes.
//
//////////////////////////////////////////////////////////////////////////
int32 GetWindowFrame(uint32 uiOwn, int32 iTick)
{
	int32	iRound;
	int32	iAt;

	iRound = WINDOW_ROUND + (int32)((uiOwn >> 4) % (3 * WINDOW_ROUND));
	iAt = (iTick + GetLate(uiOwn)) % iRound;
	return ((GetSort(uiOwn) < WINDOWS_USED) && (iAt < iRound * (2 + GetSort(uiOwn)) / 10)) ? 1 : 0;
}


//////////////////////////////////////////////////////////////////////////
//
// A shop that's lit.
//
//////////////////////////////////////////////////////////////////////////
int32 GetShopFrame(uint32 uiOwn, int32 iTick)
{
	int32	iAt;

	if (GetSort(uiOwn) < SHOPS_FAILING)
	{
		iAt = (iTick + GetLate(uiOwn)) % (SHOP_ROUND + (int32)((uiOwn >> 5) % SHOP_ROUND));
		return (iAt < NEON_BOUT) ? (int32)(MixNumber(uiOwn + (uint32)(iAt / 2)) & 1) * 2 : 0;
	}
	return ((GetSort(uiOwn) < SHOPS_SHOWING) && (MixNumber(uiOwn + (uint32)(iTick / SHOP_TICKS)) % 3 == 0)) ? 1 : 0;
}


//////////////////////////////////////////////////////////////////////////
//
// One whose current is never quite steady: darker for a moment, again and again, and now and then nearly out.
//
//////////////////////////////////////////////////////////////////////////
static int32 GetBuzzFrame(uint32 uiOwn, int32 iTick)
{
	uint32	uiMix;

	uiMix = MixNumber(uiOwn + (uint32)iTick);
	if (MixNumber(uiOwn ^ (uint32)(iTick / 3)) % NEON_BUZZ_FAINT == 0)
	{
		return NEON_FAINT;
	}
	return ((uiMix & 3) == 0) ? NEON_DIM : 0;
}


//////////////////////////////////////////////////////////////////////////
//
// A tube that's at its end: it's out, with a flash now and then, goes on and off fast as it tries to start, and then buzzes for a
// while until it's out again.
//
//////////////////////////////////////////////////////////////////////////
static int32 GetFailingFrame(uint32 uiOwn, int32 iTick)
{
	int32	iRound;
	int32	iAt;
	uint32	uiMix;

	iRound = NEON_FAILING_ROUND + (int32)((uiOwn >> 5) % NEON_FAILING_ROUND);
	iAt = (iTick + GetLate(uiOwn)) % iRound;
	if (iAt < iRound / 2)
	{
		return (MixNumber(uiOwn + (uint32)(iAt / 2)) % NEON_FAILING_FLASH == 0) ? NEON_FAINT : 1;
	}
	if (iAt < iRound / 2 + NEON_STARTS)
	{
		uiMix = MixNumber(uiOwn + (uint32)(iAt / 2)) % 5;
		return (uiMix < 2) ? 1 : ((uiMix < 4) ? NEON_FAINT : 0);
	}
	return GetBuzzFrame(uiOwn, iTick);
}


//////////////////////////////////////////////////////////////////////////
//
// A tube has no letters to come on one after another.  There are many in a row, so fewer of them change.
//
//////////////////////////////////////////////////////////////////////////
static int32 GetNeonFrame(uint32 uiOwn, int32 iTick, bool bTube)
{
	int32	iAt;

	if (GetSort(uiOwn) < (bTube ? TUBES_FLICKERING : NEON_FLICKERING))
	{
		iAt = (iTick + GetLate(uiOwn)) % (NEON_ROUND + (int32)((uiOwn >> 5) % NEON_ROUND));
		return (iAt < NEON_BOUT) ? (int32)(MixNumber(uiOwn + (uint32)(iAt / 3)) & 1) : 0;
	}
	if (bTube && (GetSort(uiOwn) < TUBES_BUZZING))
	{
		return (GetSort(uiOwn) < TUBES_FAILING) ? GetFailingFrame(uiOwn, iTick) : GetBuzzFrame(uiOwn, iTick);
	}
	if (bTube)
	{
		return 0;
	}
	if (GetSort(uiOwn) < NEON_LETTERED)
	{
		iAt = (iTick + GetLate(uiOwn)) % NEON_LETTER_ROUND;
		if (iAt < NEON_LETTERS * NEON_LETTER_TICKS)
		{
			return 1 + iAt / NEON_LETTER_TICKS;
		}
		return ((iAt >= NEON_LETTER_ROUND - NEON_LETTER_BLINKS) && (((iAt / NEON_LETTER_BLINK) & 1) != 0)) ? 1 : 0;
	}
	return (GetSort(uiOwn) < NEON_BUZZING) ? GetBuzzFrame(uiOwn, iTick) : 0;
}


//////////////////////////////////////////////////////////////////////////
//
// What's on a television: each scene for a while, some long and some short.
//
//////////////////////////////////////////////////////////////////////////
static int32 GetScene(uint32 uiOwn, int32 iTick)
{
	uint32	uiAt;
	int32	i;

	uiAt = uiOwn + (uint32)(iTick / SCENE_TICKS);
	for (i = 0; (i < SCENE_MOST) && (MixNumber(uiAt - (uint32)i) % SCENE_CHANGES != 0); i++)
	{
	}
	return (int32)(MixNumber((uiAt - (uint32)i) ^ 0x5bd1e995) % PROGRAMME_SCENES);
}


//////////////////////////////////////////////////////////////////////////
//
// Slowly duller and brighter.
//
//////////////////////////////////////////////////////////////////////////
static int32 GetEmberFrame(uint32 uiOwn, int32 iTick)
{
	float32	fAt;
	float32	fDull;

	fAt = (float32)((iTick + GetLate(uiOwn)) % (EMBER_TICKS * EMBER_OTHER_TICKS * 6)) * ONCE_ROUND;
	fDull = 0.5f + 0.35f * sinf(fAt / (float32)(EMBER_TICKS + (int32)(uiOwn % 3) * (EMBER_TICKS / 4))) + 0.15f * sinf(fAt / (float32)EMBER_OTHER_TICKS);
	return Greater(0, Lesser((int32)(fDull * EMBER_FRAMES), EMBER_FRAMES - 1));
}


//////////////////////////////////////////////////////////////////////////
//
// One that a room has is as its switch has it.  Nobody knows what's behind the others, so some of them turn.
//
//////////////////////////////////////////////////////////////////////////
int32 CAreaChanges::GetFanFrame(SAreaChange* psChange, CCitySimulation* pcSimulation, int32 iTick, int32 iFrames)
{
	CFansNow*	pcNow;
	uint32		uiFan;

	pcNow = pcSimulation->GetBehaviour()->GetFans();
	uiFan = (psChange->uiProp == PR_AirConditioner) ? pcNow->GetFans()->Find(psChange->uiX, psChange->uiY, FN_Cooler, psChange->uiLevel) : pcNow->GetFans()->Find(psChange->uiX, psChange->uiY, FN_Wall, (uint16)(psChange->uiLevel / LEVELS_IN_STOREY * LEVELS_IN_STOREY));
	if ((uiFan != CITY_FAN_NONE) && (pcNow->GetFans()->Get(uiFan)->uiRoom != CITY_NONE))
	{
		return pcNow->GetTurned(uiFan, pcSimulation->GetBehaviour()->GetTicks()) * iFrames / FAN_ROUND;
	}
	return (GetSort(psChange->uiOwn) < FANS_TURNING) ? (iTick / (1 + GetSort(psChange->uiOwn) % 2) + GetLate(psChange->uiOwn)) % iFrames : 0;
}


//////////////////////////////////////////////////////////////////////////
//
// Somebody who plays goes from one picture of a game to the next, over and over.  With nobody at it a machine shows how it goes at half the
// pace, and then waits for a coin for a while.
//
//////////////////////////////////////////////////////////////////////////
int32 GetGameStep(uint32 uiOwn, int32 iTick, bool bPlayed)
{
	int32	iAt;

	iAt = iTick + GetLate(MixNumber(uiOwn));
	if (bPlayed)
	{
		return iAt / GAME_TICKS % GAME_STEPS;
	}
	iAt = iAt / (GAME_TICKS * 2) % (GAME_STEPS + GAME_WAITS);
	return Lesser(iAt, GAME_WAITING);
}


//////////////////////////////////////////////////////////////////////////
//
// Which of a pinball machine's PINBALL_FRAMES one that's on shows.  The ball goes round while somebody plays, and the lamps go round,
// slowly, while nobody does: it has no screen to show how it's played on.
//
//////////////////////////////////////////////////////////////////////////
int32 GetPinballFrame(uint32 uiOwn, int32 iTick, bool bPlayed)
{
	int32	iAt;

	iAt = iTick + GetLate(MixNumber(uiOwn));
	if (bPlayed)
	{
		return 1 + PINBALL_LURES + iAt / PINBALL_TICKS % PINBALL_STEPS;
	}
	return 1 + iAt / PINBALL_LURE_TICKS % PINBALL_LURES;
}


//////////////////////////////////////////////////////////////////////////
//
// A machine's off while the room's dark.
//
//////////////////////////////////////////////////////////////////////////
int32 CAreaChanges::GetGameFrame(SAreaChange* psChange, CCitySimulation* pcSimulation, int32 iTick)
{
	CCityBehaviour*	pcPeople;
	EPictureChange	eChange;
	bool			bPlayed;

	pcPeople = pcSimulation->GetBehaviour();
	eChange = GetPicture(psChange)->eChange;
	if ((psChange->uiRoom != CITY_NONE) && !pcPeople->GetRoomsNow()->IsLit(psChange->uiRoom))
	{
		return (eChange == PC_Pinball) ? 1 + PINBALL_OFF : 0;
	}
	bPlayed = (psChange->uiSpot != HOME_SPOTS_NONE) && (pcPeople->GetWhoIsAt(psChange->uiSpot) != STANDING_NOBODY);
	switch (eChange)
	{
	case PC_Pinball:
		return 1 + GetPinballFrame(psChange->uiOwn, iTick, bPlayed);

	case PC_TableGame:
		return 1 + GetGameStep(psChange->uiOwn, iTick, bPlayed);

	default:
		return 1 + (int32)(psChange->uiOwn % AVG_Max) * GAME_FRAMES + GetGameStep(psChange->uiOwn, iTick, bPlayed);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Which of a washer's or a dryer's drums go, a bit for each.  Whoever stands before one of two is the first of them if the other's
// numbered after it.
//
//////////////////////////////////////////////////////////////////////////
int32 CAreaChanges::FindGoing(SAreaChange* psChange, CCityBehaviour* pcPeople)
{
	CCityHomes*			pcHomes;
	SRoomSpot*			psSpot;
	uint32				uiFirst;
	uint8				uiTurn;
	int32				iGoing;
	int32				iDrum;
	int32				i;

	if (psChange->uiSpot == HOME_SPOTS_NONE)
	{
		return 0;
	}
	pcHomes = pcPeople->GetParts()->pcHomes;
	uiFirst = psChange->uiSpot - pcHomes->GetSpot(psChange->uiSpot)->uiPlace;
	uiTurn = pcHomes->GetSpot(psChange->uiSpot)->uiFacing;
	iGoing = 0;
	for (i = 0; i < GetDrumKind(psChange->uiProp)->iDrums; i++)
	{
		if (uiFirst + (uint32)i >= pcHomes->NumSpots())
		{
			continue;
		}
		psSpot = pcHomes->GetSpot(uiFirst + (uint32)i);
		if ((psSpot->uiProp == psChange->uiProp) && (psSpot->uiPlace == i) && pcPeople->GetShops()->IsMachineOn(psSpot->sPlace))
		{
			iDrum = ((uiTurn == CS_South) || (uiTurn == CS_West)) ? GetDrumKind(psChange->uiProp)->iDrums - 1 - i : i;
			iGoing |= 1 << iDrum;
		}
	}
	return iGoing;
}


//////////////////////////////////////////////////////////////////////////
//
// The EBoothDoor of a toilet in an alley.  It's open for whoever steps in or out, and engaged while they're in there.  They've left it as
// far as anybody else knows before they're drawn outside, so whoever it was is remembered.
//
//////////////////////////////////////////////////////////////////////////
int32 CAreaChanges::FindBoothDoor(SAreaChange* psChange, CCityBehaviour* pcPeople)
{
	SPersonShown	sShown;
	SRoomSpot*		psSpot;
	SInt32Vec3		sPlace;
	uint16			uiWho;
	int32			iFar;

	if (psChange->uiSpot == HOME_SPOTS_NONE)
	{
		return BD_Free;
	}
	uiWho = pcPeople->GetWhoIsAt(psChange->uiSpot);
	psChange->uiWho = (uiWho != STANDING_NOBODY) ? uiWho : psChange->uiWho;
	if (psChange->uiWho == STANDING_NOBODY)
	{
		return BD_Free;
	}
	psSpot = pcPeople->GetSpot(psChange->uiSpot);
	if (pcPeople->GetPeopleShown()->IsSteppingOver(psChange->uiWho, &sPlace))
	{
		iFar = Greater(abs(sPlace.x - psSpot->sBody.x), abs(sPlace.y - psSpot->sBody.y));
		if ((uiWho != STANDING_NOBODY) || (iFar < BOOTH_LEFT))
		{
			return ((iFar > BOOTH_DOOR_FAR) || (iFar < BOOTH_DOOR_NEAR)) ? BD_Half : BD_Open;
		}
	}
	return ((uiWho != STANDING_NOBODY) && pcPeople->GetPeopleShown()->FindShown(uiWho, &sShown) && sShown.bInside) ? BD_Engaged : BD_Free;
}


//////////////////////////////////////////////////////////////////////////
//
// Which frame it's on.  A window, a shop or a screen is lit by who's in the room.  What else is alike doesn't all behave alike:
// most signs never change.
//
//////////////////////////////////////////////////////////////////////////
int32 CAreaChanges::GetFrame(SAreaChange* psChange, CCitySimulation* pcSimulation, int32 iTick)
{
	ETrafficLight		eLight;
	SChangingPicture*	psPicture;
	uint32				uiOwn;
	CCityRoomAir*		pcAir;
	int32				iAt;
	uint16				uiWelder;

	psPicture = GetPicture(psChange);
	uiOwn = psChange->uiOwn;
	switch (psPicture->eChange)
	{
	case PC_Window:
		if (psChange->uiRoom != CITY_NONE)
		{
			return pcSimulation->GetBehaviour()->GetRoomsNow()->IsLit(psChange->uiRoom) ? 0 : 1;
		}
		return GetWindowFrame(uiOwn, iTick);

	case PC_Shop:
		if ((psChange->uiRoom != CITY_NONE) && !pcSimulation->GetBehaviour()->GetRoomsNow()->IsLit(psChange->uiRoom))
		{
			return psPicture->iFrames - 1;
		}
		return GetShopFrame(uiOwn, iTick);

	case PC_Fan:
		return GetFanFrame(psChange, pcSimulation, iTick, psPicture->iFrames);

	case PC_Neon:
		return GetNeonFrame(uiOwn, iTick, psPicture->bTube);

	case PC_Screen:
		if ((psChange->uiRoom != CITY_NONE) && !pcSimulation->GetBehaviour()->GetRoomsNow()->IsLit(psChange->uiRoom))
		{
			return 1 + SCREEN_FRAMES;
		}
		return 1 + (iTick / SCREEN_TICKS + GetLate(uiOwn)) % SCREEN_FRAMES;

	case PC_Programme:
		return ((psChange->uiRoom != CITY_NONE) && !pcSimulation->GetBehaviour()->GetRoomsNow()->IsLit(psChange->uiRoom)) ? 1 : 2 + GetScene(uiOwn, iTick);

	case PC_Show:
		//Both its halves are alike.
		iAt = iTick + psPicture->iLate;
		return ((iAt % SHOW_TICKS) < SHOW_BETWEEN) ? SCREEN_SHOWS : (iAt / SHOW_TICKS) % SCREEN_SHOWS;

	case PC_Moss:
		return (iTick / MOSS_TICKS + GetLate(uiOwn)) % MOSS_FRAMES;

	case PC_Ember:
		//A cooker's rings are only on while somebody's at it.
		return pcSimulation->GetBehaviour()->GetRoomAir()->IsHeatOn(psChange->uiX, psChange->uiY, psChange->uiProp, psChange->uiLevel) ? GetEmberFrame(uiOwn, iTick) : EMBER_OUT;

	case PC_Weld:
		//The screen shows what's done at a bench by it.
		pcAir = pcSimulation->GetBehaviour()->GetRoomAir();
		uiWelder = (psChange->uiProp == PR_WeldingScreen) ? pcAir->GetWelderNear(psChange->uiX, psChange->uiY, psChange->uiLevel) : pcAir->GetWelder(psChange->uiX, psChange->uiY, psChange->uiLevel);
		return GetWeldArc(uiWelder, pcSimulation->GetBehaviour()->GetTicks());

	case PC_Game:
	case PC_TableGame:
	case PC_Pinball:
		return GetGameFrame(psChange, pcSimulation, iTick);

	case PC_Drum:
		return GetDrumFrame(FindGoing(psChange, pcSimulation->GetBehaviour()), iTick / DRUM_TICKS % DRUM_TURNS);

	case PC_Booth:
		return FindBoothDoor(psChange, pcSimulation->GetBehaviour());

	case PC_Vending:
		return ((psChange->uiSpot != HOME_SPOTS_NONE) && pcSimulation->GetBehaviour()->GetMachines()->IsSoldOut(psChange->uiSpot)) ? 1 : 0;

	case PC_Lamp:
		return pcSimulation->GetBehaviour()->IsDark() ? 0 : 1;

	case PC_Beacon:
		return ((iTick + GetLate(uiOwn)) % BEACON_ROUND < BEACON_ON) ? 0 : 1;

	case PC_TrafficLight:
		//What's seen of one is what those who are going north see.
		return pcSimulation->GetTraffic()->GetLights()->Find(psChange->uiX, psChange->uiY, CS_North, &eLight) ? 1 + eLight : 0;

	case PC_RailSignal:
		return pcSimulation->GetRailway()->IsClear(SInt32Vec2(psChange->uiX, psChange->uiY)) ? 1 : 2;

	default:
		return 0;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The frame of each of them that the area draws next, and is lit by.  Returns how many of them aren't as they were.
//
//////////////////////////////////////////////////////////////////////////
int32 CAreaChanges::Choose(Ptr<CCityArea> pArea, CCitySimulation* pcSimulation, int32 iTick)
{
	SAreaChange*	psChange;
	size			ui;
	int32			iFrame;
	int32			iChanged;

	FindPlayers(pcSimulation);
	iChanged = 0;
	for (ui = 0; ui < masChanges.NumElements(); ui++)
	{
		psChange = masChanges.Get(ui);
		iFrame = GetFrame(psChange, pcSimulation, iTick);
		if (iFrame != psChange->iFrame)
		{
			psChange->iFrame = iFrame;
			pArea->GetDrawer()->GetLook(psChange->uiShown)->uiLook = (size)iFrame + 1;
			iChanged++;
		}
	}
	ChooseLights(pArea->GetGlow(), pcSimulation, iTick);
	return iChanged;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CAreaChanges::ChooseLights(CAreaGlow* pcGlow, CCitySimulation* pcSimulation, int32 iTick)
{
	SAreaChange*	psChange;
	size			ui;
	int32			iFrame;

	for (ui = 0; ui < masLights.NumElements(); ui++)
	{
		psChange = masLights.Get(ui);
		iFrame = GetFrame(psChange, pcSimulation, iTick);
		if (iFrame != psChange->iFrame)
		{
			psChange->iFrame = iFrame;
			pcGlow->SetFrame(psChange->uiShown, iFrame, GetPicture(psChange));
		}
	}
}
