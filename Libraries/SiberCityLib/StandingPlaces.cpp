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
#include "BaseLib/HashOf.h"
#include "BaseLib/IntegerHelper.h"
#include "CityPlaces.h"
#include "StandingPlaces.h"
#include "SavedItems.h"


#define WALL_FAR			6		//Fine cells that somebody goes over to a wall for at most,
#define WALL_THICK			3		//and that are past the last of the floor before what's behind it, or more.
#define STAND_FAR			14		//Fine cells that they'd go for a place from where they are,
#define STAND_FURTHEST		28		//or if there's none as near as that.
#define STAND_FROM_DOOR		5		//Nobody stands as near as this to a street door, on the pavement before it,
#define STAND_FROM_ROOM		2		//or as near as this to the next room.
#define STAND_OPEN_WORSE	6		//How much further they'd go to have their back to something.


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CStandingPlaces::Init(void)
{
	mpcWays = NULL;
	mpcPaths = NULL;
	mpcTraffic = NULL;
	mcWhos.Init();
	mcFronts.Init();
	masStanders.Init();
	muiTick = 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CStandingPlaces::Kill(void)
{
	masStanders.Kill();
	mcFronts.Kill();
	mcWhos.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CStandingPlaces::Write(CFileWriter* pcFile) { return WriteItems(pcFile, &masStanders); }
bool CStandingPlaces::Read(CFileReader* pcFile)
{
	uint16	uiWho;

	ReturnOnFalse(ReadAllItems(pcFile, &masStanders));
	mcWhos.ReInit();
	for (uiWho = 0; uiWho < masStanders.NumElements(); uiWho++)
	{
		if (masStanders.Get(uiWho)->bMine)
		{
			mcWhos.Put(&masStanders.Get(uiWho)->sPlace, &uiWho);
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Nobody has a place yet.
//
//////////////////////////////////////////////////////////////////////////
void CStandingPlaces::Make(CCityHomes* pcHomes, CIndoorWays* pcWays, CFootPaths* pcPaths, CCityTraffic* pcTraffic, size uiPeople)
{
	SStandingPlace	sNone;
	uint32			uiSpot;
	size			ui;

	mpcWays = pcWays;
	mpcPaths = pcPaths;
	mpcTraffic = pcTraffic;
	mcWhos.ReInit();
	mcFronts.ReInit();
	masStanders.ReInit();
	muiTick = 0;
	for (uiSpot = 0; uiSpot < pcHomes->NumSpots(); uiSpot++)
	{
		if (pcHomes->GetSpot(uiSpot)->uiUse != SU_Floor)
		{
			mcFronts.Put(&pcHomes->GetSpot(uiSpot)->sPlace, &uiSpot);
		}
	}
	sNone.sPlace.Init(0, 0);
	sNone.bMine = false;
	sNone.uiSettled = 0;
	sNone.uiSpare = 0;
	sNone.uiSince = 0;
	sNone.sBy.sPlace = sNone.sPlace;
	sNone.sBy.uiWall = CS_Max;
	sNone.sBy.uiFar = 0;
	sNone.sBy.uiFloor = 0;
	sNone.sBy.bKnown = false;
	for (ui = 0; ui < uiPeople; ui++)
	{
		masStanders.Add(&sNone);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// It's theirs, and the one that they had isn't.  False, and they've none, if somebody else has it.
//
//////////////////////////////////////////////////////////////////////////
bool CStandingPlaces::Take(uint16 uiWho, SPlace sPlace)
{
	SStandingPlace*	psStander;

	psStander = masStanders.Get(uiWho);
	if (psStander->bMine && psStander->sPlace.Is(sPlace))
	{
		return true;
	}
	Leave(uiWho);
	if (mcWhos.HasKey(&sPlace))
	{
		return false;
	}
	mcWhos.Put(&sPlace, &uiWho);
	psStander->sPlace = sPlace;
	psStander->bMine = true;
	psStander->uiSettled = 0;
	psStander->uiSince = muiTick;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// How long they've stood where they do, in ticks: 0 if the place isn't theirs.
//
//////////////////////////////////////////////////////////////////////////
void CStandingPlaces::SetTick(uint32 uiTick) { muiTick = uiTick; }
uint32 CStandingPlaces::GetStood(uint16 uiWho) { return masStanders.Get(uiWho)->bMine ? muiTick - masStanders.Get(uiWho)->uiSince : 0; }


//////////////////////////////////////////////////////////////////////////
//
// Whoever's settled where they stand doesn't look for a better place, unless it's for one that's further from others.
//
//////////////////////////////////////////////////////////////////////////
void CStandingPlaces::Settle(uint16 uiWho, int32 iApart) { masStanders.Get(uiWho)->uiSettled = (uint8)Greater(masStanders.Get(uiWho)->uiSettled, iApart); }
bool CStandingPlaces::IsSettled(uint16 uiWho, int32 iApart) { return masStanders.Get(uiWho)->bMine && (masStanders.Get(uiWho)->uiSettled >= iApart); }


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CStandingPlaces::Leave(uint16 uiWho)
{
	SStandingPlace*	psStander;

	psStander = masStanders.Get(uiWho);
	if (psStander->bMine)
	{
		mcWhos.Remove(&psStander->sPlace);
		psStander->bMine = false;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// False if they've none.
//
//////////////////////////////////////////////////////////////////////////
bool CStandingPlaces::GetMine(uint16 uiWho, SPlace* psDest)
{
	*psDest = masStanders.Get(uiWho)->sPlace;
	return masStanders.Get(uiWho)->bMine;
}


//////////////////////////////////////////////////////////////////////////
//
// Whose it is, or STANDING_NOBODY.
//
//////////////////////////////////////////////////////////////////////////
uint16 CStandingPlaces::GetWho(SPlace sPlace)
{
	uint16*	puiWho;

	puiWho = mcWhos.Get(&sPlace);
	return (puiWho != NULL) ? *puiWho : (uint16)STANDING_NOBODY;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether it's where something's used from.
//
//////////////////////////////////////////////////////////////////////////
bool CStandingPlaces::IsFront(SPlace sPlace) { return mcFronts.HasKey(&sPlace); }


//////////////////////////////////////////////////////////////////////////
//
// Whether nothing but people would be in the way there: in a room, on a pavement, or in a prison's yard.
//
//////////////////////////////////////////////////////////////////////////
bool CStandingPlaces::CanStand(SPlace sPlace)
{
	SInt32Vec2	sCell;

	if (mpcWays->GetRoomAt(sPlace) != CITY_NONE)
	{
		return mpcWays->GetFloors()->CanStand(sPlace);
	}
	if (mpcWays->GetDoors()->GetDoorOf(sPlace) != CITY_NONE)
	{
		return (GetPlaceStorey(sPlace) == 0) && mpcPaths->GetRoom()->CanStandInPrison(GetPlaceFine(sPlace));
	}
	sCell = GetPlaceCell(sPlace);
	return (GetPlaceStorey(sPlace) == 0) && mpcPaths->IsWalkable(sCell.x, sCell.y) && !IsOnCrossing(sPlace) && mpcPaths->GetRoom()->CanStand(GetPlaceFine(sPlace));
}
bool CStandingPlaces::IsOnCrossing(SPlace sPlace) { return (GetPlaceStorey(sPlace) == 0) && (mpcWays->GetRoomAt(sPlace) == CITY_NONE) && (mpcTraffic != NULL) && mpcTraffic->GetNetwork()->IsOnCrossing(GetPlaceCell(sPlace)); }


//////////////////////////////////////////////////////////////////////////
//
// Whether nobody else's place is nearer than that.
//
//////////////////////////////////////////////////////////////////////////
bool CStandingPlaces::IsFreeOfOthers(uint16 uiWho, SPlace sPlace, int32 iApart)
{
	SInt32Vec2	sFine;
	uint16		uiOther;
	int32		iStorey;
	int32		x;
	int32		y;

	sFine = GetPlaceFine(sPlace);
	iStorey = GetPlaceStorey(sPlace);
	for (y = Greater(sFine.y - iApart + 1, 0); y < sFine.y + iApart; y++)
	{
		for (x = Greater(sFine.x - iApart + 1, 0); x < sFine.x + iApart; x++)
		{
			uiOther = GetWho(MakeCityPlace(SInt32Vec2(x, y), iStorey));
			if ((uiOther != STANDING_NOBODY) && (uiOther != uiWho))
			{
				return false;
			}
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether they'd be in nobody's way: not where something's used from, nor in the way from one room to the next.
//
//////////////////////////////////////////////////////////////////////////
bool CStandingPlaces::IsClear(uint16 uiWho, SPlace sPlace, uint16 uiRoom, int32 iApart)
{
	return (mpcWays->GetRoomAt(sPlace) == uiRoom) && IsFreeOfOthers(uiWho, sPlace, iApart) && IsOutOfTheWay(sPlace, uiRoom);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether it's floor of that room that nobody uses anything from, and clear of its doors.
//
//////////////////////////////////////////////////////////////////////////
bool CStandingPlaces::IsOutOfTheWay(SPlace sPlace, uint16 uiRoom)
{
	SInt32Vec2	sFine;
	SInt32Vec2	sStep;
	SPlace		sBeside;
	uint16		uiBeside;
	int32		iSide;

	if ((mpcWays->GetRoomAt(sPlace) != uiRoom) || IsFront(sPlace) || !CanStand(sPlace))
	{
		return false;
	}
	if (uiRoom == CITY_NONE)
	{
		return true;
	}
	sFine = GetPlaceFine(sPlace);
	if ((sFine.x < STAND_FROM_ROOM) || (sFine.y < STAND_FROM_ROOM))
	{
		return false;
	}
	for (iSide = 0; iSide < CS_Max; iSide++)
	{
		sStep = GetSideStep((ECitySide)iSide);
		sBeside = MakeCityPlace(SInt32Vec2(sFine.x + sStep.x * STAND_FROM_ROOM, sFine.y + sStep.y * STAND_FROM_ROOM), GetPlaceStorey(sPlace));
		uiBeside = mpcWays->GetRoomAt(sBeside);
		if ((uiBeside != uiRoom) && mpcWays->GetFloors()->CanStand(sBeside))
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether they could have their back to a wall, or to something that stands there.
//
//////////////////////////////////////////////////////////////////////////
bool CStandingPlaces::IsByWall(SPlace sPlace)
{
	SInt32Vec2	sFine;
	SInt32Vec2	sStep;
	int32		iSide;

	sFine = GetPlaceFine(sPlace);
	if ((sFine.x <= 0) || (sFine.y <= 0))
	{
		return false;
	}
	for (iSide = 0; iSide < CS_Max; iSide++)
	{
		sStep = GetSideStep((ECitySide)iSide);
		if (!CanStand(MakeCityPlace(SInt32Vec2(sFine.x + sStep.x, sFine.y + sStep.y), GetPlaceStorey(sPlace))))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// The best place about there that's nobody's, in the same room: near by, and against a wall if there's one.  For whoever has
// to be beside what's there it's as near as can be from iBeside fine cells on, wherever the walls are.  They stand closer to others,
// or go further, only where it's crowded.  False if there's none.
//
//////////////////////////////////////////////////////////////////////////
bool CStandingPlaces::FindFree(uint16 uiWho, SPlace sNear, SPlace* psDest, int32 iBeside)
{
	int32	iFirst;

	if (iBeside != 0)
	{
		return FindApart(uiWho, sNear, psDest, iBeside, STAND_FAR, STAND_PACKED, false);
	}
	iFirst = (mpcWays->GetRoomAt(sNear) == CITY_NONE) ? STAND_FROM_DOOR : 1;
	return FindApart(uiWho, sNear, psDest, iFirst, STAND_FAR, STAND_WIDE, true) || FindApart(uiWho, sNear, psDest, iFirst, STAND_FAR, STAND_APART, true) ||
		FindApart(uiWho, sNear, psDest, iFirst, STAND_FAR, STAND_PACKED, true) || FindApart(uiWho, sNear, psDest, STAND_FAR + 1, STAND_FURTHEST, STAND_PACKED, true);
}


//////////////////////////////////////////////////////////////////////////
//
// One from iFirst to iLast fine cells from there that's iApart from anybody else's.
//
//////////////////////////////////////////////////////////////////////////
bool CStandingPlaces::FindApart(uint16 uiWho, SPlace sNear, SPlace* psDest, int32 iFirst, int32 iLast, int32 iApart, bool bWall)
{
	SInt32Vec2	sFine;
	SPlace		sPlace;
	uint16		uiRoom;
	int32		iStorey;
	int32		iFar;
	int32		iWorse;
	int32		iBest;
	int32		x;
	int32		y;

	sFine = GetPlaceFine(sNear);
	iStorey = GetPlaceStorey(sNear);
	uiRoom = mpcWays->GetRoomAt(sNear);
	iBest = INT32_MAX;
	for (iFar = iFirst; (iFar <= iLast) && (iFar < iBest); iFar++)
	{
		for (y = Greater(sFine.y - iFar, 0); y <= sFine.y + iFar; y++)
		{
			for (x = Greater(sFine.x - iFar, 0); x <= sFine.x + iFar; x++)
			{
				if (Greater(abs(x - sFine.x), abs(y - sFine.y)) != iFar)
				{
					continue;
				}
				sPlace = MakeCityPlace(SInt32Vec2(x, y), iStorey);
				iWorse = iFar + (int32)(HashMix32(uiWho * 977u + (uint32)(y * 8191 + x)) & 3);
				if ((iWorse < iBest) && IsClear(uiWho, sPlace, uiRoom, iApart))
				{
					iWorse += (!bWall || IsByWall(sPlace)) ? 0 : STAND_OPEN_WORSE;
					if (iWorse < iBest)
					{
						iBest = iWorse;
						*psDest = sPlace;
					}
				}
			}
		}
	}
	return iBest != INT32_MAX;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether there's a wall there on that side, or floor.  Something that stands in the room isn't a wall.
//
//////////////////////////////////////////////////////////////////////////
void CStandingPlaces::LookToSide(SPlace sPlace, uint8 uiSide, SStandingBy* psDest)
{
	SInt32Vec2	sFine;
	SInt32Vec2	sStep;
	SPlace		sBeyond;
	int32		iStorey;
	int32		iFar;

	sFine = GetPlaceFine(sPlace);
	iStorey = GetPlaceStorey(sPlace);
	sStep = GetSideStep((ECitySide)uiSide);
	for (iFar = 0; (iFar <= WALL_FAR) && CanStand(MakeCityPlace(SInt32Vec2(sFine.x + sStep.x * (iFar + 1), sFine.y + sStep.y * (iFar + 1)), iStorey)); iFar++)
	{
	}
	psDest->uiFloor = (uint8)(psDest->uiFloor | ((iFar > 0) ? (1 << uiSide) : 0));
	if ((iFar > WALL_FAR) || ((psDest->uiWall != CS_Max) && (iFar >= psDest->uiFar)))
	{
		return;
	}
	sBeyond = MakeCityPlace(SInt32Vec2(sFine.x + sStep.x * (iFar + WALL_THICK), sFine.y + sStep.y * (iFar + WALL_THICK)), iStorey);
	if (mpcWays->GetRoomAt(sBeyond) != mpcWays->GetRoomAt(sPlace))
	{
		psDest->uiWall = uiSide;
		psDest->uiFar = (uint8)iFar;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Walls don't move, so it's only looked for where they stand somewhere else than the last time.
//
//////////////////////////////////////////////////////////////////////////
SStandingBy* CStandingPlaces::GetBy(uint16 uiWho, SPlace sPlace)
{
	SStandingBy*	psBy;
	SInt32Vec2		sFine;
	uint8			uiSide;

	psBy = &masStanders.Get(uiWho)->sBy;
	if (psBy->bKnown && psBy->sPlace.Is(sPlace))
	{
		return psBy;
	}
	psBy->sPlace = sPlace;
	psBy->uiWall = CS_Max;
	psBy->uiFar = 0;
	psBy->uiFloor = 0;
	psBy->bKnown = true;
	sFine = GetPlaceFine(sPlace);
	if ((GetPlaceStorey(sPlace) == CITY_PLACE_INSIDE) || (sFine.x < WALL_FAR + WALL_THICK) || (sFine.y < WALL_FAR + WALL_THICK))
	{
		return psBy;
	}
	for (uiSide = 0; uiSide < CS_Max; uiSide++)
	{
		LookToSide(sPlace, uiSide, psBy);
	}
	psBy->uiWall = ((psBy->uiFar == 0) || IsOutOfTheWay(GetBeforeWall(psBy), mpcWays->GetRoomAt(sPlace))) ? psBy->uiWall : (uint8)CS_Max;
	return psBy;
}


//////////////////////////////////////////////////////////////////////////
//
// The last of the floor before the wall that's near.
//
//////////////////////////////////////////////////////////////////////////
SPlace CStandingPlaces::GetBeforeWall(SStandingBy* psBy)
{
	SInt32Vec2	sFine;
	SInt32Vec2	sStep;

	sFine = GetPlaceFine(psBy->sPlace);
	sStep = GetSideStep((ECitySide)psBy->uiWall);
	return MakeCityPlace(SInt32Vec2(sFine.x + sStep.x * psBy->uiFar, sFine.y + sStep.y * psBy->uiFar), GetPlaceStorey(psBy->sPlace));
}


//////////////////////////////////////////////////////////////////////////
//
// The side of the nearest wall that they can get to in a step or two without being in anybody's way, and how many fine cells it
// is to the one before it.
//
//////////////////////////////////////////////////////////////////////////
bool CStandingPlaces::FindWall(uint16 uiWho, SPlace sPlace, uint8* puiSide, int32* piFar)
{
	SStandingBy*	psBy;

	psBy = GetBy(uiWho, sPlace);
	if (psBy->uiWall == CS_Max)
	{
		return false;
	}
	*puiSide = psBy->uiWall;
	*piFar = psBy->uiFar;
	return (psBy->uiFar == 0) || IsFreeOfOthers(uiWho, GetBeforeWall(psBy), STAND_APART);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether they could be a step to that side for a moment.
//
//////////////////////////////////////////////////////////////////////////
bool CStandingPlaces::CanStep(uint16 uiWho, SPlace sPlace, uint8 uiSide)
{
	SInt32Vec2	sFine;
	SInt32Vec2	sStep;

	if ((GetBy(uiWho, sPlace)->uiFloor & (1 << uiSide)) == 0)
	{
		return false;
	}
	sFine = GetPlaceFine(sPlace);
	sStep = GetSideStep((ECitySide)uiSide);
	return IsFreeOfOthers(uiWho, MakeCityPlace(SInt32Vec2(sFine.x + sStep.x, sFine.y + sStep.y), GetPlaceStorey(sPlace)));
}

