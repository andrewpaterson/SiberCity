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
#include "BaseLib/IntegerHelper.h"
#include "LotWays.h"
#include "IndoorWays.h"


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
	masDoors.Init();
	masRooms.Init();
	mauiCoreDoors.Init();
	mauiGroundDoors.Init();
	mauiYardDoors.Init();
	mauiOnStairs.Init();
	mauiAtLifts.Init();
	masLine.Init();
	mcPatterns.Init(NULL);
	masFloors.Init();
	muiUses = 0;
	muiNoWay = 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIndoorWays::Kill(void)
{
	ForgetFloors();
	masLine.Kill();
	mauiAtLifts.Kill();
	mauiOnStairs.Kill();
	mauiYardDoors.Kill();
	mauiGroundDoors.Kill();
	mauiCoreDoors.Kill();
	masRooms.Kill();
	masDoors.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIndoorWays::ForgetFloors(void)
{
	size	ui;

	for (ui = 0; ui < masFloors.NumElements(); ui++)
	{
		masFloors.Get(ui)->cFloor.Kill();
	}
	masFloors.Kill();
	mcPatterns.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The grid, the rooms and the paths outlive it.  pcThreads, if there are any, are only for making it.
//
//////////////////////////////////////////////////////////////////////////
void CIndoorWays::Make(CCityGrid* pcGrid, CCityRooms* pcRooms, CFootPaths* pcPaths, CCityThreads* pcThreads)
{
	SRoomWay	sNone;
	uint16		uiNobody;
	size		ui;

	Kill();
	Init();
	mpcGrid = pcGrid;
	mpcRooms = pcRooms;
	mpcPaths = pcPaths;
	mcPatterns.Init(pcGrid->GetPatterns());
	masFloors.AddNum(INDOOR_ROWS * INDOOR_BESIDE);
	for (ui = 0; ui < masFloors.NumElements(); ui++)
	{
		masFloors.Get(ui)->cFloor.Init(pcGrid, pcRooms, &mcPatterns);
		masFloors.Get(ui)->uiUsed = 0;
	}
	sNone.uiCore = CITY_NONE;
	sNone.uiDoor = CITY_NONE;
	for (ui = 0; ui < pcRooms->NumRooms(); ui++)
	{
		masRooms.Add(&sNone);
	}
	MakeLots(pcThreads);
	for (ui = 0; ui < pcRooms->NumLots(); ui++)
	{
		mauiYardDoors.Add(&sNone.uiDoor);
	}
	for (ui = 0; ui < pcRooms->NumRooms(); ui++)
	{
		if ((pcRooms->GetRoom(ui)->uiKind == RK_PrisonCell) && (masRooms.Get(ui)->uiDoor != CITY_NONE))
		{
			*mauiYardDoors.Get(pcRooms->GetRoom(ui)->uiLot) = masRooms.Get(ui)->uiDoor;
		}
	}
	uiNobody = 0;
	for (ui = 0; ui < mauiCoreDoors.NumElements(); ui++)
	{
		mauiOnStairs.Add(&uiNobody);
		mauiAtLifts.Add(&uiNobody);
	}
	for (ui = 0; ui < masRooms.NumElements(); ui++)
	{
		muiNoWay += ((masRooms.Get(ui)->uiDoor == CITY_NONE) && (pcRooms->GetRoom(ui)->uiKind != RK_Core) && (pcRooms->GetRoom(ui)->uiKind != RK_Store)) ? 1 : 0;	//A store may be shut up.
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The doors to the street of every lot that's divided, in the lots' order, and by which each of their rooms and stairs is got to.  Each
// thread finds those of its lots as if it had no others, so the doors are only numbered here.
//
//////////////////////////////////////////////////////////////////////////
void CIndoorWays::MakeLots(CCityThreads* pcThreads)
{
	SLotWaysShare	sShare;
	SLotRooms*		psLot;
	SLotDoors*		psDoors;
	size			ui;
	uint16			uiNone;
	int32			i;

	uiNone = CITY_NONE;
	for (ui = 0; ui < (size)mpcGrid->GetWidth() * mpcGrid->GetDepth(); ui++)
	{
		mauiGroundDoors.Add(&uiNone);
	}
	sShare.asLots.Init();
	for (ui = 0; ui < mpcRooms->NumLots(); ui++)
	{
		if (mpcRooms->IsDivided(ui))
		{
			psLot = mpcRooms->GetLot(ui);
			while (mauiCoreDoors.NumElements() < (size)psLot->uiFirstCore + psLot->uiCores)
			{
				mauiCoreDoors.Add(&uiNone);
			}
			sShare.asLots.Add()->uiLot = ui;
		}
	}
	for (i = 0; i < CITY_THREADS_MOST; i++)
	{
		sShare.acWays[i].Init(mpcGrid, mpcRooms, mpcPaths, &masRooms, &mauiCoreDoors, &mauiGroundDoors);
	}
	ShareAmong(pcThreads, CLotWays::ShareLots, &sShare, sShare.asLots.NumElements(), LOTS_EACH);
	for (ui = 0; ui < sShare.asLots.NumElements(); ui++)
	{
		psDoors = sShare.asLots.Get(ui);
		sShare.acWays[psDoors->iThread].AddTo(psDoors, &masDoors);
	}
	for (i = 0; i < CITY_THREADS_MOST; i++)
	{
		sShare.acWays[i].Kill();
	}
	sShare.asLots.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CIndoorWays::NumDoors(void) const { return masDoors.NumElements(); }
SStreetDoor* CIndoorWays::GetDoor(size uiDoor) { return masDoors.Get(uiDoor); }
SRoomWay* CIndoorWays::GetRoomWay(size uiRoom) { return masRooms.Get(uiRoom); }
uint16 CIndoorWays::GetHomeOf(uint16 uiRoom) { return mpcRooms->GetRoom(uiRoom)->uiHome; }
size CIndoorWays::NumCores(void) const { return mauiCoreDoors.NumElements(); }
SRoomCore* CIndoorWays::GetCore(size uiCore) { return mpcRooms->GetCore(uiCore); }
size CIndoorWays::NumNoWay(void) const { return muiNoWay; }


//////////////////////////////////////////////////////////////////////////
//
// CITY_NONE if it's in none, or outdoors.
//
//////////////////////////////////////////////////////////////////////////
uint16 CIndoorWays::GetRoomAt(SPlace sPlace)
{
	SRoomCell*	psCell;
	SInt32Vec2	sCell;

	sCell = GetPlaceCell(sPlace);
	psCell = mpcRooms->GetCell(sCell.x, sCell.y, GetPlaceStorey(sPlace));
	return (psCell != NULL) ? psCell->uiRoom : (uint16)CITY_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// The door to the street of whoever's somewhere, or CITY_NONE: on a stair too, as nobody stops there.  Somebody in a prison's yard goes out by
// the prison's.
//
//////////////////////////////////////////////////////////////////////////
uint16 CIndoorWays::GetDoorOf(SPlace sPlace)
{
	SInt32Vec2	sCell;
	uint16		uiRoom;
	uint16		uiLot;

	uiRoom = GetRoomAt(sPlace);
	if (uiRoom != CITY_NONE)
	{
		return masRooms.Get(uiRoom)->uiDoor;
	}
	uiLot = GetLotOf(sPlace);
	if ((uiLot != CITY_NONE) && (*mauiYardDoors.Get(uiLot) == CITY_NONE) && (GetPlaceStorey(sPlace) == 0))
	{
		sCell = GetPlaceCell(sPlace);
		return *mauiGroundDoors.Get((size)sCell.y * mpcGrid->GetWidth() + sCell.x);
	}
	return (uiLot != CITY_NONE) ? *mauiYardDoors.Get(uiLot) : (uint16)CITY_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// The game cell of the street by a place's door, or the place's own if it's out there already.
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec2 CIndoorWays::GetStreetCell(SPlace sPlace)
{
	uint16	uiDoor;

	uiDoor = GetDoorOf(sPlace);
	return (uiDoor != CITY_NONE) ? GetDoor(uiDoor)->sOutside : GetPlaceCell(sPlace);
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

	uiOne = GetDoorOf(sOne);
	uiOther = GetDoorOf(sOther);
	return IsSameLot(sOne, sOther) && (uiOne != CITY_NONE) && (uiOther != CITY_NONE) && (GetDoor(uiOne)->uiPart == GetDoor(uiOther)->uiPart);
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
// One that's loaded, or in place of whichever hasn't been used for longest.
//
//////////////////////////////////////////////////////////////////////////
CRoomFloor* CIndoorWays::GetFloor(size uiLot, int32 iStorey)
{
	SIndoorFloor*	psRow;
	SIndoorFloor*	psOldest;
	int32			i;

	muiUses++;
	psRow = masFloors.Get((size)(HashMix32((uint32)uiLot * CITY_LEVELS_MAX + (uint32)iStorey) % INDOOR_ROWS) * INDOOR_BESIDE);
	psOldest = psRow;
	for (i = 0; i < INDOOR_BESIDE; i++)
	{
		if ((psRow[i].uiUsed != 0) && (psRow[i].cFloor.GetLot() == uiLot) && (psRow[i].cFloor.GetStorey() == iStorey))
		{
			psRow[i].uiUsed = muiUses;
			return &psRow[i].cFloor;
		}
		psOldest = (psRow[i].uiUsed < psOldest->uiUsed) ? &psRow[i] : psOldest;
	}
	psOldest->uiUsed = muiUses;
	psOldest->cFloor.LoadStorey(uiLot, iStorey);
	return &psOldest->cFloor;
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
		return mpcPaths->GetSurface(sFine.x, sFine.y);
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
	if (!GetFloor(uiLot, iStorey)->FindWay(&masLine, sFrom, sTo, GetPlaceFine(psShun->sPlace), iAvoided))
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
// Where somebody who's on a stair, or against something, first gets to or last leaves: the place itself for anybody else.
//
//////////////////////////////////////////////////////////////////////////
SPlace CIndoorWays::GetStandNear(size uiLot, SPlace sPlace)
{
	CRoomFloor*	pcFloor;
	SInt32Vec2	sStand;

	pcFloor = GetFloor(uiLot, GetPlaceStorey(sPlace));
	return (pcFloor->CanStand(GetPlaceFine(sPlace)) || !pcFloor->FindStand(GetPlaceFine(sPlace), &sStand)) ? sPlace : MakeCityPlace(sStand, GetPlaceStorey(sPlace));
}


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
	sTo = GetStandNear(uiLot, sTo);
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

	sAt = GetPlaceFine(GetStandNear(uiLot, sFrom));
	if ((sAt.x != GetPlaceFine(sFrom).x) || (sAt.y != GetPlaceFine(sFrom).y))
	{
		AddStep(pasDest, sAt, GetPlaceStorey(sFrom), false, CITY_NONE);
	}
	return sAt;
}


//////////////////////////////////////////////////////////////////////////
//
// The stair, and the lift if there is one, that whoever's there goes by, or CITY_NONE.
//
//////////////////////////////////////////////////////////////////////////
uint16 CIndoorWays::GetCoreOf(SPlace sPlace)
{
	uint16	uiRoom;

	uiRoom = GetRoomAt(sPlace);
	return (uiRoom != CITY_NONE) ? masRooms.Get(uiRoom)->uiCore : (uint16)CITY_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// From one storey to another by the lift, if there's one that's worth it, or by the stair.
//
//////////////////////////////////////////////////////////////////////////
bool CIndoorWays::AddCoreWay(CArrayTemplate<SIndoorStep>* pasDest, uint16 uiCore, int32 iStorey, SInt32Vec2* psAt, int32 iTo, const SIndoorShun* psShun)
{
	if (uiCore == CITY_NONE)
	{
		return false;
	}
	if (mpcRooms->GetCore(uiCore)->bLift && !psShun->bLift && (psShun->bStair || (psShun->bGoods && mpcRooms->GetCore(uiCore)->bGoods) || (abs(iTo - iStorey) > STAIR_STOREYS) || ((*mauiOnStairs.Get(uiCore) >= STAIR_BUSY) && (*mauiAtLifts.Get(uiCore) < LIFT_BUSY))))
	{
		return AddLiftWay(pasDest, FindLiftFrom(uiCore, *psAt, Greater(iStorey, iTo)), iStorey, psAt, iTo, psShun) || AddLiftWay(pasDest, uiCore, iStorey, psAt, iTo, psShun);
	}
	return !psShun->bStair && AddStairWay(pasDest, uiCore, iStorey, psAt, iTo, psShun);
}


//////////////////////////////////////////////////////////////////////////
//
// Which of a building's lifts they'd take from there, by its core or its glass lift's.  They'd go a little further for that, as there's something to see from
// it, but not if others wait there, or if it doesn't go as high as they start or end.
//
//////////////////////////////////////////////////////////////////////////
uint16 CIndoorWays::FindLiftFrom(uint16 uiCore, SInt32Vec2 sAt, int32 iHighest)
{
	SRoomCore*	psCore;
	SRoomCore*	psGlass;
	SInt32Vec2	sLift;
	SInt32Vec2	sGlass;

	psCore = mpcRooms->GetCore(uiCore);
	if ((psCore->uiGlass == CITY_NONE) || (iHighest >= mpcRooms->GetCore(psCore->uiGlass)->iStoreys) || (*mauiAtLifts.Get(psCore->uiGlass) >= LIFT_BUSY))
	{
		return uiCore;
	}
	psGlass = mpcRooms->GetCore(psCore->uiGlass);
	sLift = GetBesideWall(psCore->sLift, psCore->eLiftSide, 2);
	sGlass = GetBesideWall(psGlass->sLift, psGlass->eLiftSide, 2);
	return (abs(sGlass.x - sAt.x) + abs(sGlass.y - sAt.y) <= abs(sLift.x - sAt.x) + abs(sLift.y - sAt.y) + LIFT_GLASS_FURTHER) ? psCore->uiGlass : uiCore;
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
// Whether there's room for somebody there, in a room or out on a lot.
//
//////////////////////////////////////////////////////////////////////////
bool CIndoorWays::CanStand(SPlace sPlace)
{
	uint16	uiLot;

	uiLot = GetLotOf(sPlace);
	return (uiLot != CITY_NONE) && GetFloor(uiLot, GetPlaceStorey(sPlace))->CanStand(GetPlaceFine(sPlace));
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
	return sStep;
}
