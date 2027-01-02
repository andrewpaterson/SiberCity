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
#include "IndoorWays.h"
#include "CityUnits.h"
#include "SavedItems.h"


#define AVOIDED_FAR		4		//Fine cells, each way, that a way round something keeps clear of it.
#define STAIR_STOREYS	2	//More than this and the lift's taken, if there is one.
#define STOREY_FAR		20	//Fine cells: how far a flight is to walk,
#define ROUND_FAR		32	//and it is round to the next.
#define LIFT_FAR		24	//How far going in the lift counts as, with the wait for it,
#define LIFT_FAR_STOREY	3	//and each storey that it goes by.


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIndoorWays::Init(void)
{
	mpcGrid = NULL;
	mpcRooms = NULL;
	mpcPaths = NULL;
	mauiOnStairs.Init();
	mauiAtLifts.Init();
	masLine.Init();
	mcDoors.Init(this);
	mcFloors.Init(this);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIndoorWays::Kill(void)
{
	mcFloors.Kill();
	mcDoors.Kill();
	masLine.Kill();
	mauiAtLifts.Kill();
	mauiOnStairs.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// How many are on the stairs and by the lifts.
//
//////////////////////////////////////////////////////////////////////////
bool CIndoorWays::Write(CFileWriter* pcFile)
{
	ReturnOnFalse(WriteFew(pcFile, &mauiOnStairs));
	return WriteFew(pcFile, &mauiAtLifts);
}
bool CIndoorWays::Read(CFileReader* pcFile)
{
	ReturnOnFalse(ReadFew(pcFile, &mauiOnStairs));
	return ReadFew(pcFile, &mauiAtLifts);
}


//////////////////////////////////////////////////////////////////////////
//
// The grid, the rooms and the paths outlive it.  pcThreads, if there are any, are only for making it.
//
//////////////////////////////////////////////////////////////////////////
void CIndoorWays::Make(CCityGrid* pcGrid, CCityRooms* pcRooms, CFootPaths* pcPaths, CCityThreads* pcThreads)
{
	uint16	uiNobody;
	size	ui;

	Kill();
	Init();
	mpcGrid = pcGrid;
	mpcRooms = pcRooms;
	mpcPaths = pcPaths;
	mcFloors.Make();
	mcDoors.Make(pcThreads);
	uiNobody = 0;
	for (ui = 0; ui < mcDoors.NumCores(); ui++)
	{
		mauiOnStairs.Add(&uiNobody);
		mauiAtLifts.Add(&uiNobody);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
uint16 CIndoorWays::GetHomeOf(uint16 uiRoom) { return mpcRooms->GetRoom(uiRoom)->uiHome; }
SRoomCore* CIndoorWays::GetCore(size uiCore) { return mpcRooms->GetCore(uiCore); }


//////////////////////////////////////////////////////////////////////////
//
// CITY_NONE if it's in none, or outdoors.
//
//////////////////////////////////////////////////////////////////////////
uint16 CIndoorWays::GetRoomAt(SPlace sPlace)
{
	SInt32Vec2	sCell;

	sCell = GetPlaceCell(sPlace);
	return mpcRooms->GetRoomAt(sCell.x, sCell.y, GetPlaceStorey(sPlace));
}


//////////////////////////////////////////////////////////////////////////
//
// CITY_NONE on a street, or for whoever's inside somewhere that can't be gone into.
//
//////////////////////////////////////////////////////////////////////////
uint16 CIndoorWays::GetLotOf(SPlace sPlace)
{
	SInt32Vec2	sCell;

	sCell = GetPlaceCell(sPlace);
	return (GetPlaceStorey(sPlace) != CITY_PLACE_INSIDE) ? mpcRooms->GetLotAt(sCell.x, sCell.y) : (uint16)CITY_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndoorWays::IsSameLot(SPlace sOne, SPlace sOther)
{
	uint16	uiLot;

	uiLot = GetLotOf(sOne);
	return (uiLot != CITY_NONE) && (uiLot == GetLotOf(sOther));
}


//////////////////////////////////////////////////////////////////////////
//
// Whether one can be got to from the other, on the ground at least, without going out into the street: a building's shops may
// each have a door of their own and none between them.
//
//////////////////////////////////////////////////////////////////////////
bool CIndoorWays::IsSamePart(SPlace sOne, SPlace sOther)
{
	uint16	uiOne;
	uint16	uiOther;

	uiOne = mcDoors.GetDoorOf(sOne);
	uiOther = mcDoors.GetDoorOf(sOther);
	return IsSameLot(sOne, sOther) && (uiOne != CITY_NONE) && (uiOther != CITY_NONE) && (mcDoors.Get(uiOne)->uiPart == mcDoors.Get(uiOther)->uiPart);
}


//////////////////////////////////////////////////////////////////////////
//
// Where somebody stands to go up it.
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec2 GetStairFoot(const SRoomCore* psCore) { return GetBesideWall(psCore->sStair, psCore->eStairSide, 2); }


//////////////////////////////////////////////////////////////////////////
//
// The middle of a side of a game cell, that many fine cells out from it.
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec2 GetBesideWall(SInt32Vec2 sCell, ECitySide eSide, int32 iOut)
{
	SInt32Vec2	sStep;
	int32		iX;
	int32		iY;

	GetSidePlace(eSide, PATTERN_SIZE / 2, 0, &iX, &iY);
	sStep = GetSideStep(eSide);
	return SInt32Vec2(sCell.x * PATTERN_SIZE + iX + sStep.x * iOut, sCell.y * PATTERN_SIZE + iY + sStep.y * iOut);
}


//////////////////////////////////////////////////////////////////////////
//
// The height of a floor's top, or of the ground, in WALK_UNITS over the city's
// lowest.
//
//////////////////////////////////////////////////////////////////////////
int32 CIndoorWays::GetFloorHeight(SInt32Vec2 sFine, int32 iStorey)
{
	SInt32Vec2	sCell;

	sCell.Init(sFine.x >> PATTERN_SHIFT, sFine.y >> PATTERN_SHIFT);
	if ((iStorey == 0) && (mpcRooms->GetKind(sCell.x, sCell.y, 0) == RK_None))
	{
		return mpcPaths->GetRoom()->GetSurface(sFine.x, sFine.y);
	}
	return (mpcGrid->GetStoreyHeight(sCell.x, sCell.y, iStorey) + PROP_FOOT) * WALK_UNITS;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIndoorWays::AddStep(CArrayTemplate<SIndoorStep>* pasDest, SInt32Vec2 sPlace, int32 iStorey, bool bLift, uint16 uiCore)
{
	SIndoorStep*	psStep;

	psStep = pasDest->Add();
	psStep->sPlace = sPlace;
	psStep->iStorey = (int16)iStorey;
	psStep->bLift = bLift;
	psStep->bHead = false;
	psStep->uiCore = uiCore;
	psStep->uiSpare = 0;
}


//////////////////////////////////////////////////////////////////////////
//
// Over one storey.
//
//////////////////////////////////////////////////////////////////////////
bool CIndoorWays::AddLine(CArrayTemplate<SIndoorStep>* pasDest, size uiLot, int32 iStorey, SInt32Vec2 sFrom, SInt32Vec2 sTo, const SIndoorShun* psShun)
{
	size	ui;
	int32	iAvoided;

	iAvoided = (GetPlaceStorey(psShun->sPlace) == iStorey) ? psShun->iFar : 0;
	if (!mcFloors.Get(uiLot, iStorey)->FindWay(&masLine, sFrom, sTo, GetPlaceFine(psShun->sPlace), iAvoided))
	{
		return false;
	}
	for (ui = 0; ui < masLine.NumElements(); ui++)
	{
		AddStep(pasDest, *masLine.Get(ui), iStorey, false, CITY_NONE);
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// How many people are on each stair, for those who'd take the lift instead.
//
//////////////////////////////////////////////////////////////////////////
void CIndoorWays::ClearStairs(void)
{
	size	ui;

	for (ui = 0; ui < mauiOnStairs.NumElements(); ui++)
	{
		*mauiOnStairs.Get(ui) = 0;
		*mauiAtLifts.Get(ui) = 0;
	}
}
void CIndoorWays::AddOnStair(uint16 uiCore) { (*mauiOnStairs.Get(uiCore))++; }
void CIndoorWays::AddAtLift(uint16 uiCore) { (*mauiAtLifts.Get(uiCore))++; }


//////////////////////////////////////////////////////////////////////////
//
// Between two places in one building, not counting the first of them.  False if
// there's no way.
//
//////////////////////////////////////////////////////////////////////////
bool CIndoorWays::FindWay(CArrayTemplate<SIndoorStep>* pasDest, SPlace sFrom, SPlace sTo, bool bGoods)
{
	SIndoorShun	sShun;

	sShun.sPlace = sFrom;
	sShun.iFar = 0;
	sShun.bStair = false;
	sShun.bLift = false;
	sShun.bGoods = bGoods;
	return FindWayBy(pasDest, sFrom, sTo, &sShun);
}


//////////////////////////////////////////////////////////////////////////
//
// Whichever stair or lift there is between their storeys, and failing that down one to the ground and up another, as between the
// bedrooms of two houses side by side.
//
//////////////////////////////////////////////////////////////////////////
bool CIndoorWays::FindWayBy(CArrayTemplate<SIndoorStep>* pasDest, SPlace sFrom, SPlace sTo, const SIndoorShun* psShun)
{
	SInt32Vec2	sAt;
	uint16		uiLot;
	uint16		uiCore;
	int32		iStorey;
	int32		iTo;

	uiLot = GetLotOf(sFrom);
	pasDest->ReInit();
	if ((uiLot == CITY_NONE) || (uiLot != GetLotOf(sTo)))
	{
		return false;
	}
	iStorey = GetPlaceStorey(sFrom);
	iTo = GetPlaceStorey(sTo);
	sTo = mcFloors.GetStandNear(uiLot, sTo);
	uiCore = GetCoreOf((iStorey > iTo) ? sFrom : sTo);
	sAt = AddStart(pasDest, uiLot, sFrom);
	if (((iStorey == iTo) || AddCoreWay(pasDest, uiCore, iStorey, &sAt, iTo, psShun)) && AddLine(pasDest, uiLot, iTo, sAt, GetPlaceFine(sTo), psShun))
	{
		return true;
	}
	if ((iStorey <= 0) || (iTo <= 0) || (GetCoreOf(sFrom) == GetCoreOf(sTo)))
	{
		return false;
	}
	pasDest->ReInit();
	sAt = AddStart(pasDest, uiLot, sFrom);
	return AddCoreWay(pasDest, GetCoreOf(sFrom), iStorey, &sAt, 0, psShun) && AddCoreWay(pasDest, GetCoreOf(sTo), 0, &sAt, iTo, psShun) &&
		AddLine(pasDest, uiLot, iTo, sAt, GetPlaceFine(sTo), psShun);
}


//////////////////////////////////////////////////////////////////////////
//
// Somebody who's somewhere that nobody can stand goes to the nearest that they can first.  Where they are then.
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec2 CIndoorWays::AddStart(CArrayTemplate<SIndoorStep>* pasDest, uint16 uiLot, SPlace sFrom)
{
	SInt32Vec2	sAt;

	sAt = GetPlaceFine(mcFloors.GetStandNear(uiLot, sFrom));
	if ((sAt.x != GetPlaceFine(sFrom).x) || (sAt.y != GetPlaceFine(sFrom).y))
	{
		AddStep(pasDest, sAt, GetPlaceStorey(sFrom), false, CITY_NONE);
	}
	return sAt;
}


//////////////////////////////////////////////////////////////////////////
//
// The stair, and the lift if there is one, that whoever's there goes by, or CITY_NONE.  Whoever's on a roof goes by the one that they came out from.
//
//////////////////////////////////////////////////////////////////////////
uint16 CIndoorWays::GetCoreOf(SPlace sPlace)
{
	uint16	uiRoom;

	uiRoom = GetRoomAt(sPlace);
	return (uiRoom != CITY_NONE) ? mcDoors.GetRoomWay(uiRoom)->uiCore : mcDoors.GetRoofCore(sPlace);
}


//////////////////////////////////////////////////////////////////////////
//
// From one storey to another by the lift, if there's one that's worth it, or by the stair.
//
//////////////////////////////////////////////////////////////////////////
bool CIndoorWays::AddCoreWay(CArrayTemplate<SIndoorStep>* pasDest, uint16 uiCore, int32 iStorey, SInt32Vec2* psAt, int32 iTo, const SIndoorShun* psShun)
{
	uint16	uiLift;
	uint16	uiStair;

	if (uiCore == CITY_NONE)
	{
		return false;
	}
	uiLift = !psShun->bLift ? FindLiftFrom(uiCore, *psAt, Greater(iStorey, iTo)) : (uint16)CITY_NONE;
	uiStair = FindStairFrom(uiCore);
	if ((uiLift != CITY_NONE) && (psShun->bStair || (psShun->bGoods && mpcRooms->GetCore(uiLift)->bGoods) || (abs(iTo - iStorey) > STAIR_STOREYS) || ((*mauiOnStairs.Get(uiStair) >= STAIR_BUSY) && (*mauiAtLifts.Get(uiLift) < LIFT_BUSY))))
	{
		return AddLiftWay(pasDest, uiLift, iStorey, psAt, iTo, psShun) || ((uiLift != uiCore) && mpcRooms->GetCore(uiCore)->bLift && AddLiftWay(pasDest, uiCore, iStorey, psAt, iTo, psShun));
	}
	return !psShun->bStair && AddStairWay(pasDest, uiStair, iStorey, psAt, iTo, psShun);
}


//////////////////////////////////////////////////////////////////////////
//
// Which of a building's lifts they'd take from there, by its core, or CITY_NONE: the nearest, but each who waits for one makes it as good as
// further.  They'd go a little further for a glass one, as there's something to see from it, but not if others wait there.  One that
// doesn't go as high as they start or end is no use.
//
//////////////////////////////////////////////////////////////////////////
uint16 CIndoorWays::FindLiftFrom(uint16 uiCore, SInt32Vec2 sAt, int32 iHighest)
{
	SRoomCore*	psCore;
	SInt32Vec2	sLift;
	uint16		uiNext;
	uint16		uiBest;
	int32		iBest;
	int32		iFar;

	uiBest = CITY_NONE;
	iBest = INT32_MAX;
	uiNext = uiCore;
	do
	{
		psCore = mpcRooms->GetCore(uiNext);
		if (psCore->bLift && (iHighest < psCore->iStoreys) && (!psCore->bGlass || (*mauiAtLifts.Get(uiNext) < LIFT_BUSY)))
		{
			sLift = GetBesideWall(psCore->sLift, psCore->eLiftSide, 2);
			iFar = abs(sLift.x - sAt.x) + abs(sLift.y - sAt.y) + *mauiAtLifts.Get(uiNext) * LIFT_WAIT_FURTHER - (psCore->bGlass ? LIFT_GLASS_FURTHER : 0);
			if (iFar < iBest)
			{
				iBest = iFar;
				uiBest = uiNext;
			}
		}
		uiNext = psCore->uiNext;
	}
	while (uiNext != uiCore);
	return uiBest;
}


//////////////////////////////////////////////////////////////////////////
//
// The stair of the same building that they'd take: the one they're nearest to, unless it's busy and another isn't.
//
//////////////////////////////////////////////////////////////////////////
uint16 CIndoorWays::FindStairFrom(uint16 uiCore)
{
	uint16	uiNext;

	if (*mauiOnStairs.Get(uiCore) < STAIR_BUSY)
	{
		return uiCore;
	}
	for (uiNext = mpcRooms->GetCore(uiCore)->uiNext; uiNext != uiCore; uiNext = mpcRooms->GetCore(uiNext)->uiNext)
	{
		if (!mpcRooms->GetCore(uiNext)->bShared && (*mauiOnStairs.Get(uiNext) < STAIR_BUSY))
		{
			return uiNext;
		}
	}
	return uiCore;
}


//////////////////////////////////////////////////////////////////////////
//
// To the lift from psAt, and out of it on another storey, which is where they are then.
//
//////////////////////////////////////////////////////////////////////////
bool CIndoorWays::AddLiftWay(CArrayTemplate<SIndoorStep>* pasDest, uint16 uiCore, int32 iStorey, SInt32Vec2* psAt, int32 iTo, const SIndoorShun* psShun)
{
	SRoomCore*	psCore;
	SInt32Vec2	sLift;

	psCore = mpcRooms->GetCore(uiCore);
	sLift = GetBesideWall(psCore->sLift, psCore->eLiftSide, 2);
	if (!AddLine(pasDest, mpcRooms->GetLotAt(psCore->sStair.x, psCore->sStair.y), iStorey, *psAt, sLift, psShun))
	{
		return false;
	}
	AddStep(pasDest, sLift, iTo, true, uiCore);
	*psAt = sLift;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The same by the stair, a flight at a time.
//
//////////////////////////////////////////////////////////////////////////
bool CIndoorWays::AddStairWay(CArrayTemplate<SIndoorStep>* pasDest, uint16 uiCore, int32 iStorey, SInt32Vec2* psAt, int32 iTo, const SIndoorShun* psShun)
{
	SRoomCore*	psCore;
	ECitySide	eHeadSide;
	SInt32Vec2	sHeadCell;
	SInt32Vec2	sBefore;	//On the floor by its foot,
	SInt32Vec2	sFoot;		//its ends,
	SInt32Vec2	sHead;
	SInt32Vec2	sAfter;		//and on the floor by its head.
	uint16		uiLot;
	int32		iUp;

	psCore = mpcRooms->GetCore(uiCore);
	uiLot = mpcRooms->GetLotAt(psCore->sStair.x, psCore->sStair.y);
	eHeadSide = GetOppositeSide(psCore->eStairSide);
	sHeadCell = GetSideStep(eHeadSide);
	sHeadCell.Init(psCore->sStair.x + sHeadCell.x, psCore->sStair.y + sHeadCell.y);
	sBefore = GetStairFoot(psCore);
	sFoot = GetBesideWall(psCore->sStair, psCore->eStairSide, 0);
	sHead = GetBesideWall(sHeadCell, eHeadSide, 0);
	sAfter = GetBesideWall(sHeadCell, eHeadSide, 2);
	iUp = (iTo > iStorey) ? 1 : -1;
	while (iStorey != iTo)
	{
		if (!AddLine(pasDest, uiLot, iStorey, *psAt, (iUp > 0) ? sBefore : sAfter, psShun))
		{
			return false;
		}
		AddStep(pasDest, (iUp > 0) ? sFoot : sHead, iStorey, false, CITY_NONE);
		AddStep(pasDest, (iUp > 0) ? sHead : sFoot, iStorey + iUp, false, uiCore);
		pasDest->Get(pasDest->NumElements() - ((iUp > 0) ? 1 : 2))->bHead = true;
		*psAt = (iUp > 0) ? sAfter : sBefore;
		AddStep(pasDest, *psAt, iStorey + iUp, false, CITY_NONE);
		iStorey += iUp;
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The same, but not past what's within AVOIDED_FAR of a place, or not by the stair if that's what's to be avoided.  False if
// there's no other way.
//
//////////////////////////////////////////////////////////////////////////
bool CIndoorWays::FindWayRound(CArrayTemplate<SIndoorStep>* pasDest, SPlace sFrom, SPlace sTo, SPlace sAvoided, bool bStair, bool bGoods)
{
	SIndoorShun	sShun;
	SInt32Vec2	sAt;
	SInt32Vec2	sBy;

	sAt = GetPlaceFine(sFrom);
	sBy = GetPlaceFine(sAvoided);
	sShun.sPlace = sAvoided;
	sShun.iFar = bStair ? 0 : Lesser(Greater(Greater(abs(sAt.x - sBy.x), abs(sAt.y - sBy.y)), 1), AVOIDED_FAR);	//They may be nearer already.
	sShun.bStair = bStair;
	sShun.bLift = false;
	sShun.bGoods = bGoods;
	return FindWayBy(pasDest, sFrom, sTo, &sShun);
}


//////////////////////////////////////////////////////////////////////////
//
// The same, but up and down the stairs only.
//
//////////////////////////////////////////////////////////////////////////
bool CIndoorWays::FindWayByStair(CArrayTemplate<SIndoorStep>* pasDest, SPlace sFrom, SPlace sTo)
{
	SIndoorShun	sShun;

	sShun.sPlace = sFrom;
	sShun.iFar = 0;
	sShun.bStair = false;
	sShun.bLift = true;
	sShun.bGoods = false;
	return FindWayBy(pasDest, sFrom, sTo, &sShun);
}


//////////////////////////////////////////////////////////////////////////
//
// About how far it is, in fine cells, without looking for the way.
//
//////////////////////////////////////////////////////////////////////////
int32 CIndoorWays::GetFar(SPlace sFrom, SPlace sTo)
{
	SInt32Vec2	sOne;
	SInt32Vec2	sOther;
	int32		iFar;
	int32		iStoreys;

	sOne = GetPlaceFine(sFrom);
	sOther = GetPlaceFine(sTo);
	iFar = GetCellsApart(sOne, sOther);
	iStoreys = abs(GetPlaceStorey(sFrom) - GetPlaceStorey(sTo));
	return iFar + ((iStoreys > STAIR_STOREYS) ? LIFT_FAR + iStoreys * LIFT_FAR_STOREY : iStoreys * (STOREY_FAR + ROUND_FAR));
}


//////////////////////////////////////////////////////////////////////////
//
// The same, by way of the stair or the lift that they'd go by, which may be off to one side.
//
//////////////////////////////////////////////////////////////////////////
int32 CIndoorWays::GetFarByStair(SPlace sFrom, SPlace sTo)
{
	SInt32Vec2	sFoot;
	uint16		uiCore;
	int32		iFar;

	iFar = GetFar(sFrom, sTo);
	uiCore = (GetPlaceStorey(sFrom) != GetPlaceStorey(sTo)) ? GetCoreOf((GetPlaceStorey(sFrom) > GetPlaceStorey(sTo)) ? sFrom : sTo) : (uint16)CITY_NONE;
	if (uiCore == CITY_NONE)
	{
		return iFar;
	}
	sFoot = GetStairFoot(GetCore(uiCore));
	return iFar - GetCellsApart(GetPlaceFine(sFrom), GetPlaceFine(sTo)) + GetCellsApart(GetPlaceFine(sFrom), sFoot) + GetCellsApart(sFoot, GetPlaceFine(sTo));
}


//////////////////////////////////////////////////////////////////////////
//
// Where whoever's somewhere sets off from on the ground storey: the foot of their stair, if they're upstairs.
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec2 CIndoorWays::GetGroundFine(SPlace sPlace)
{
	uint16	uiCore;

	uiCore = (GetPlaceStorey(sPlace) != 0) ? GetCoreOf(sPlace) : (uint16)CITY_NONE;
	return (uiCore != CITY_NONE) ? GetStairFoot(GetCore(uiCore)) : GetPlaceFine(sPlace);
}


//////////////////////////////////////////////////////////////////////////
//
// On foot to a place, as a step of a way indoors.
//
//////////////////////////////////////////////////////////////////////////
SIndoorStep MakeFootStep(SPlace sPlace)
{
	SIndoorStep	sStep;

	sStep.sPlace = GetPlaceFine(sPlace);
	sStep.iStorey = (int16)GetPlaceStorey(sPlace);
	sStep.bLift = false;
	sStep.bHead = false;
	sStep.uiCore = CITY_NONE;
	sStep.uiSpare = 0;
	return sStep;
}


//////////////////////////////////////////////////////////////////////////
//
// What its parts work with.
//
//////////////////////////////////////////////////////////////////////////
CCityGrid* CIndoorWays::GetGrid(void) { return mpcGrid; }
CCityRooms* CIndoorWays::GetRooms(void) { return mpcRooms; }
CFootPaths* CIndoorWays::GetPaths(void) { return mpcPaths; }


//////////////////////////////////////////////////////////////////////////
//
// Its parts.
//
//////////////////////////////////////////////////////////////////////////
CIndoorDoors* CIndoorWays::GetDoors(void) { return &mcDoors; }
CIndoorFloors* CIndoorWays::GetFloors(void) { return &mcFloors; }


