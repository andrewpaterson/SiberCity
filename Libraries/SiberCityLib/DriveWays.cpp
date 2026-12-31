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
#include "City.h"
#include "CityPlaces.h"
#include "CitySides.h"
#include "CityTraffic.h"
#include "DriveWays.h"
#include "ParkingPlaces.h"
#include "StreetBuilder.h"
#include "CityUnits.h"


#define DRIVE_ENDS			(4 * TRAFFIC_CELL)	//Of a lane: nothing comes onto it or leaves it within that of a junction.
#define DRIVE_KERB_FAR		4					//Game cells from a lane's middle to its pavement, at most.
#define DRIVE_STANDS		(2 * TRAFFIC_CELL)	//From a junction to the middle of the longest that waits at it, at least.
#define DRIVE_PAVEMENT		4					//Game cells of pavement that are driven over, at most.
#define DRIVE_PASSES		(9 * TRAFFIC_CELL / 4)	//How far past a bay it goes to back into it.
#define DRIVE_ROUND			TRAFFIC_CELL		//How far from a corner it begins to turn,
#define DRIVE_ROUND_LESS	(TRAFFIC_CELL / 2)	//and where there's something this far inside it.
#define DRIVE_INSIDE		(TRAFFIC_CELL * 3 / 4)
#define DRIVE_BACK_MOST		10					//Game cells that something backs in from the road, at most.
#define DRIVE_TICKS_OFF		20					//Ticks for each game cell off the road,
#define DRIVE_TICKS_BAY		80					//and to come out or go in.
#define DRIVE_TICKS_JUNCTION	90				//At each junction, usually.
#define DRIVE_TICKS_ODD		1500				//More, to turn from the lane that's not for it, across those beside it: only if there's hardly another way.
#define DRIVE_TICKS_QUEUE	30					//For each vehicle in a lane.
#define DRIVE_TICKS_AWAY	300					//Out of the city and back.
#define DRIVE_ROAD_WIDE		(9 * TRAFFIC_CELL)	//Farther than from any lane of a road to another.
#define DRIVE_STEP			2					//Fine cells up or down from one game cell to the next, at most.
#define DRIVE_HIGH			4					//Fine cells over the ground that have to be clear.
#define DRIVE_OPEN_SHIFT	4
#define DRIVE_HALF			3					//And from the middle of a game cell to each side.
#define DRIVE_STAND_ASIDE	240					//How far to its lane's left something stands in the road at least, for others to have room to go round it.
#define DRIVE_STAND_FROM	(8 * TRAFFIC_CELL)	//And how far it is from where the lane starts, for others to have room to come into that,
#define DRIVE_STAND_BEFORE	(4 * TRAFFIC_CELL)	//from a place or a way out further on,
#define DRIVE_STAND_AFTER	(5 * TRAFFIC_CELL)	//and from one that's before it, where whatever comes out goes on a little.


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CDriveWays::Init(void)
{
	mpcCity = NULL;
	mpcTraffic = NULL;
	mpcPaths = NULL;
	masEnds.Init();
	masFeet.Init();
	mauiToRoad.Init();
	mauiFar.Init();
	mauiFree.Init();
	mauiOpen.Init();
	mauiLots.Init();
	masCells.Init();
	maiTicks.Init();
	mauiBefore.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CDriveWays::Kill(void)
{
	mauiBefore.Kill();
	maiTicks.Kill();
	masCells.Kill();
	mauiLots.Kill();
	mauiOpen.Kill();
	mauiFree.Kill();
	mauiFar.Kill();
	mauiToRoad.Kill();
	masFeet.Kill();
	masEnds.Kill();
	mpcPaths = NULL;
	mpcTraffic = NULL;
	mpcCity = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// All of them outlive it, and the traffic has its lanes.
//
//////////////////////////////////////////////////////////////////////////
void CDriveWays::Make(CCity* pcCity, CCityTraffic* pcTraffic, CFootPaths* pcPaths)
{
	CArrayTemplate<SParkingPlace>*	pasPlaces;
	SParkingPlace*					psPlace;
	SDriveEnd						sEnd;
	size							uiCells;
	uint16							ui;
	bool							bFound;

	Kill();
	Init();
	mpcCity = pcCity;
	mpcTraffic = pcTraffic;
	mpcPaths = pcPaths;
	uiCells = (size)pcCity->GetLayout()->GetWidth() * pcCity->GetLayout()->GetDepth();
	mauiToRoad.AddNum(uiCells);
	mauiToRoad.Zero();
	mauiFar.AddNum(uiCells);
	mauiFar.Zero();
	mauiFree.AddNum(uiCells);
	mauiFree.Zero();
	mauiOpen.AddNum(uiCells);
	mauiOpen.Zero();
	mauiLots.AddNum(pcCity->GetLayout()->GetLots()->NumElements() + 1);
	mauiLots.Zero();
	pasPlaces = pcCity->GetGrid()->GetParking();
	for (ui = 0; ui < pasPlaces->NumElements(); ui++)
	{
		psPlace = pasPlaces->Get(ui);
		if (pcCity->GetLayout()->GetCell(psPlace->uiX, psPlace->uiY)->uiLot != CITY_NONE)
		{
			*mauiLots.Get(pcCity->GetLayout()->GetCell(psPlace->uiX, psPlace->uiY)->uiLot) = 1;
		}
	}
	TakePlaces();
	FindFromRoads();
	for (ui = 0; ui < pasPlaces->NumElements(); ui++)
	{
		memset(&sEnd, 0, sizeof(SDriveEnd));
		psPlace = pasPlaces->Get(ui);
		bFound = (psPlace->uiKeptFor == PARKING_IN_ROAD) ? FindInRoad(psPlace, &sEnd) : (FindKerbLane(psPlace, &sEnd) || FindWays(ui, &sEnd));
		if (!bFound)
		{
			sEnd.uiLane = CITY_NONE;
		}
		masEnds.Add(&sEnd);
	}
	FindFeet();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
SDriveEnd* CDriveWays::GetEnd(size uiPlace) { return masEnds.Get(uiPlace); }


//////////////////////////////////////////////////////////////////////////
//
// Whether there's no place to park between two places along a lane, nor a way out to it.  Those in the road don't count.
//
//////////////////////////////////////////////////////////////////////////
bool CDriveWays::IsKerbFree(uint16 uiLane, int32 iFrom, int32 iTo)
{
	SDriveEnd*	psEnd;
	size		ui;

	for (ui = 0; ui < masEnds.NumElements(); ui++)
	{
		psEnd = masEnds.Get(ui);
		if ((psEnd->uiLane == uiLane) && !psEnd->bInRoad && (psEnd->iAlong > iFrom) && (psEnd->iAlong < iTo))
		{
			return false;
		}
	}
	return true;
}
bool CDriveWays::IsReached(uint16 uiPlace) { return masEnds.Get(uiPlace)->uiLane != CITY_NONE; }
CCity* CDriveWays::GetCity(void) { return mpcCity; }
uint8* CDriveWays::GetToRoad(SInt32Vec2 sCell) { return mauiToRoad.Get(mpcCity->GetLayout()->GetCellIndex(sCell.x, sCell.y)); }
bool CDriveWays::IsDriven(SInt32Vec2 sCell) { return mpcCity->GetLayout()->IsInside(sCell.x, sCell.y) && (*GetToRoad(sCell) != 0) && IsRoom(sCell.x, sCell.y); }
bool CDriveWays::IsPavement(SInt32Vec2 sCell) { return mpcCity->GetLayout()->GetGround(sCell.x, sCell.y) == CG_Pavement; }


//////////////////////////////////////////////////////////////////////////
//
// Whether there's something over the ground there that a vehicle would drive into.  A kerb's no higher than it can go over.
//
//////////////////////////////////////////////////////////////////////////
bool CDriveWays::HasThing(int32 iFineX, int32 iFineY)
{
	return mpcCity->GetGrid()->HasSolid(iFineX, iFineY, (mpcPaths->GetSurface(iFineX, iFineY) + WALK_UNITS / 2) / WALK_UNITS + 1, DRIVE_HIGH);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a vehicle has room in a game cell.  There's none where others park.
//
//////////////////////////////////////////////////////////////////////////
bool CDriveWays::IsRoom(int32 x, int32 y)
{
	SRoomCell*	psRoom;
	uint8*		puiFree;
	int32		i;
	int32		j;

	if (!mpcCity->GetLayout()->IsInside(x, y))
	{
		return false;
	}
	puiFree = mauiFree.Get(mpcCity->GetLayout()->GetCellIndex(x, y));
	if (*puiFree == 0)
	{
		psRoom = mpcCity->GetRooms()->GetCell(x, y, 0);
		*puiFree = ((psRoom == NULL) || (psRoom->uiRoom == CITY_NONE)) ? 1 : 2;
		for (j = PATTERN_SIZE / 2 - DRIVE_HALF; (j < PATTERN_SIZE / 2 + DRIVE_HALF) && (*puiFree == 1); j++)
		{
			for (i = PATTERN_SIZE / 2 - DRIVE_HALF; (i < PATTERN_SIZE / 2 + DRIVE_HALF) && (*puiFree == 1); i++)
			{
				*puiFree = HasThing(x * PATTERN_SIZE + i, y * PATTERN_SIZE + j) ? 2 : 1;
			}
		}
	}
	return *puiFree == 1;
}


//////////////////////////////////////////////////////////////////////////
//
// Nobody drives through the places themselves, but for those in the road.  One that's half a game cell along takes up some of the next too.
//
//////////////////////////////////////////////////////////////////////////
void CDriveWays::TakePlaces(void)
{
	SParkingPlace*	psPlace;
	SInt32Vec2		asCells[4];
	size			ui;
	int32			i;

	for (ui = 0; ui < mpcCity->GetGrid()->GetParking()->NumElements(); ui++)
	{
		psPlace = mpcCity->GetGrid()->GetParking()->Get(ui);
		if (psPlace->uiKeptFor == PARKING_IN_ROAD)
		{
			continue;
		}
		asCells[0].Init(psPlace->uiX, psPlace->uiY);
		asCells[1] = GetTailCell(psPlace);
		for (i = 0; i < 2; i++)
		{
			asCells[i + 2] = ((psPlace->iAside == 0) || IsForScooters(psPlace->uiKeptFor)) ? asCells[i] : GetBeside(asCells[i].x, asCells[i].y, IsAlongX(psPlace->uiFacing) ? CS_South : CS_East);
		}
		for (i = 0; i < 4; i++)
		{
			if (mpcCity->GetLayout()->IsInside(asCells[i].x, asCells[i].y))
			{
				*mauiFree.Get(mpcCity->GetLayout()->GetCellIndex(asCells[i].x, asCells[i].y)) = 2;
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether something can be driven from one game cell into the one beside it: there's no step, and no fence between them.
//
//////////////////////////////////////////////////////////////////////////
bool CDriveWays::IsOpen(SInt32Vec2 sFrom, ECitySide eSide)
{
	uint8*	puiOpen;

	puiOpen = mauiOpen.Get(mpcCity->GetLayout()->GetCellIndex(sFrom.x, sFrom.y));
	if ((*puiOpen & (1 << eSide)) == 0)
	{
		*puiOpen = (uint8)(*puiOpen | (1 << eSide) | (FindOpen(sFrom, eSide) ? (1 << (eSide + DRIVE_OPEN_SHIFT)) : 0));
	}
	return (*puiOpen & (1 << (eSide + DRIVE_OPEN_SHIFT))) != 0;
}


//////////////////////////////////////////////////////////////////////////
//
// The first time that it's asked.
//
//////////////////////////////////////////////////////////////////////////
bool CDriveWays::FindOpen(SInt32Vec2 sFrom, ECitySide eSide)
{
	SInt32Vec2	sStep;
	SInt32Vec2	sTo;
	SInt32Vec2	sFine;
	int32		iAcross;
	int32		iAlong;

	sStep = GetSideStep(eSide);
	sTo.Init(sFrom.x + sStep.x, sFrom.y + sStep.y);
	if (!IsRoom(sTo.x, sTo.y) || (abs(mpcCity->GetGrid()->GetGroundHeight(sFrom.x, sFrom.y) - mpcCity->GetGrid()->GetGroundHeight(sTo.x, sTo.y)) > DRIVE_STEP))
	{
		return false;
	}
	for (iAlong = 0; iAlong < PATTERN_SIZE; iAlong++)
	{
		for (iAcross = -DRIVE_HALF; iAcross < DRIVE_HALF; iAcross++)
		{
			sFine.x = sFrom.x * PATTERN_SIZE + PATTERN_SIZE / 2 + sStep.x * iAlong + ((sStep.x == 0) ? iAcross : 0);
			sFine.y = sFrom.y * PATTERN_SIZE + PATTERN_SIZE / 2 + sStep.y * iAlong + ((sStep.y == 0) ? iAcross : 0);
			if (HasThing(sFine.x, sFine.y))
			{
				return false;
			}
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The game cells of the pavement along a lane that can be driven over to it: where the kerb's dropped for that, and nobody parks in the
// road between nor right beside that.
//
//////////////////////////////////////////////////////////////////////////
void CDriveWays::AddKerbs(uint16 uiLane)
{
	STrafficLane*	psLane;
	SInt32Vec2		sStep;
	SInt32Vec2		sPlace;
	SInt32Vec2		sCell;
	int32			iAlong;
	int32			i;
	bool			bRoom;

	psLane = mpcTraffic->GetNetwork()->GetLane(uiLane);
	sStep = GetSideStep((ECitySide)psLane->uiSide);
	for (iAlong = DRIVE_ENDS; iAlong + DRIVE_ENDS <= psLane->iLength; iAlong += TRAFFIC_CELL)
	{
		sPlace.Init(psLane->sStart.x + sStep.x * iAlong, psLane->sStart.y + sStep.y * iAlong);
		sCell.Init(sPlace.x / TRAFFIC_CELL, sPlace.y / TRAFFIC_CELL);
		bRoom = true;
		for (i = 0; bRoom && (i < DRIVE_KERB_FAR) && (mpcCity->GetLayout()->GetGround(sCell.x, sCell.y) <= CG_Street); i++)
		{
			bRoom = IsRoom(sCell.x, sCell.y) && IsRoom(sCell.x - sStep.x, sCell.y - sStep.y) && IsRoom(sCell.x + sStep.x, sCell.y + sStep.y);
			sCell.x += sStep.y;		//What's left of east is north.
			sCell.y -= sStep.x;
		}
		if (bRoom && (i < DRIVE_KERB_FAR) && mpcCity->GetLayout()->IsInside(sCell.x, sCell.y) && IsRoom(sCell.x, sCell.y) && (*GetToRoad(sCell) == 0) && IsWayIn(mpcCity->GetGrid(), sCell, (ECitySide)GetSideAfter(psLane->uiSide)))
		{
			*GetToRoad(sCell) = (uint8)(1 << GetSideAfter(psLane->uiSide));
			masCells.Add(&sCell);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// From the kerbs straight over the pavement, and from there every way in the lots that have places to park.
//
//////////////////////////////////////////////////////////////////////////
void CDriveWays::FindFromRoads(void)
{
	SLayoutCell*	psCell;
	SInt32Vec2		sCell;
	SInt32Vec2		sTo;
	uint8*			puiToRoad;
	uint16*			puiFar;
	uint16			uiFar;
	uint16			ui;
	size			uiAt;
	int32			iSide;
	bool			bOurs;

	masCells.ReInit();
	for (ui = 0; ui < mpcTraffic->GetNetwork()->NumLanes(); ui++)
	{
		if ((mpcTraffic->GetNetwork()->GetLane(ui)->uiRoad == TR_Street) && (mpcTraffic->GetNetwork()->GetLane(ui)->uiLane == 0))
		{
			AddKerbs(ui);
		}
	}
	for (uiAt = 0; uiAt < masCells.NumElements(); uiAt++)
	{
		sCell = *masCells.Get(uiAt);
		uiFar = *mauiFar.Get(mpcCity->GetLayout()->GetCellIndex(sCell.x, sCell.y));
		for (iSide = 0; iSide < CS_Max; iSide++)
		{
			sTo = GetBeside(sCell.x, sCell.y, (ECitySide)iSide);
			psCell = mpcCity->GetLayout()->GetCell(sTo.x, sTo.y);
			if ((psCell == NULL) || (psCell->uiGround <= CG_Street) || (IsPavement(sCell) && ((*GetToRoad(sCell) & (1 << GetOppositeSide(iSide))) == 0)) || (IsPavement(sTo) && !IsPavement(sCell)))
			{
				continue;
			}
			bOurs = (psCell->uiGround == CG_Pavement) || ((psCell->uiLot != CITY_NONE) && (*mauiLots.Get(psCell->uiLot) != 0));
			puiToRoad = GetToRoad(sTo);
			puiFar = mauiFar.Get(mpcCity->GetLayout()->GetCellIndex(sTo.x, sTo.y));
			if (!bOurs || ((*puiToRoad != 0) && ((*puiFar != uiFar + 1) || IsPavement(sTo))) || !IsOpen(sCell, (ECitySide)iSide))
			{
				continue;
			}
			if (*puiToRoad == 0)
			{
				*puiFar = (uint16)(uiFar + 1);
				masCells.Add(&sTo);
			}
			*puiToRoad = (uint8)(*puiToRoad | (1 << GetOppositeSide(iSide)));
		}
	}
	masCells.ReInit();
}


//////////////////////////////////////////////////////////////////////////
//
// The lane that goes by somewhere off the road, that way from it.
//
//////////////////////////////////////////////////////////////////////////
bool CDriveWays::FindLaneBeside(SInt32Vec2 sPlace, ECitySide eToRoad, SDriveEnd* psEnd)
{
	STrafficLane*	psLane;
	SInt32Vec2		sStep;
	SInt32Vec2		sFrom;
	uint16			ui;
	int32			iAlong;
	int32			iAside;

	for (ui = 0; ui < mpcTraffic->GetNetwork()->NumLanes(); ui++)
	{
		psLane = mpcTraffic->GetNetwork()->GetLane(ui);
		if ((psLane->uiRoad != TR_Street) || (psLane->uiLane != 0) || (psLane->uiSide != GetSideBefore(eToRoad)))
		{
			continue;
		}
		sStep = GetSideStep((ECitySide)psLane->uiSide);
		sFrom.Init(sPlace.x - psLane->sStart.x, sPlace.y - psLane->sStart.y);
		iAlong = sFrom.x * sStep.x + sFrom.y * sStep.y;
		iAside = sFrom.x * sStep.y - sFrom.y * sStep.x;
		if ((iAlong >= DRIVE_ENDS - TRAFFIC_CELL) && (iAlong <= psLane->iLength - DRIVE_ENDS + TRAFFIC_CELL) && (iAside > 0) && (iAside < DRIVE_KERB_FAR * TRAFFIC_CELL))
		{
			psEnd->uiLane = ui;
			psEnd->iAlong = iAlong;
			psEnd->iAside = iAside;
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a place is at the kerb of a lane that goes the way it points, in the road or on the pavement.
//
//////////////////////////////////////////////////////////////////////////
bool CDriveWays::FindKerbLane(SParkingPlace* psPlace, SDriveEnd* psEnd)
{
	SInt32Vec3	sMiddle;

	sMiddle = GetParkedMiddle(mpcCity->GetGrid(), psPlace);
	if (((mpcCity->GetLayout()->GetGround(psPlace->uiX, psPlace->uiY) > CG_Street) && !IsInScooterBay(mpcCity->GetLayout(), psPlace)) || !FindLaneBeside(SInt32Vec2(sMiddle.x, sMiddle.y), GetSideAfter(psPlace->uiFacing), psEnd))
	{
		return false;
	}
	psEnd->bKerb = true;
	psEnd->iTicks = DRIVE_TICKS_BAY / 2;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether something can stand in the road in a place that's for that, with nothing else there and room to go round it.  Every other place has
// been looked at before.
//
//////////////////////////////////////////////////////////////////////////
bool CDriveWays::FindInRoad(SParkingPlace* psPlace, SDriveEnd* psEnd)
{
	SInt32Vec2	sTail;

	sTail = GetTailCell(psPlace);
	if (!IsRoom(psPlace->uiX, psPlace->uiY) || !IsRoom(sTail.x, sTail.y) || !FindKerbLane(psPlace, psEnd))
	{
		return false;
	}
	psEnd->bInRoad = true;
	return (psEnd->iAside >= DRIVE_STAND_ASIDE) && (psEnd->iAlong >= DRIVE_STAND_FROM) && IsKerbFree(psEnd->uiLane, psEnd->iAlong - DRIVE_STAND_AFTER, psEnd->iAlong + DRIVE_STAND_BEFORE);
}


//////////////////////////////////////////////////////////////////////////
//
// The game cell before its nose.
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec2 CDriveWays::GetFront(SParkingPlace* psPlace) { return GetBeside(psPlace->uiX, psPlace->uiY, (ECitySide)psPlace->uiFacing); }


//////////////////////////////////////////////////////////////////////////
//
// Whether something gets as far past its way in as it has to, to back into it, before it's held by the junction ahead.
//
//////////////////////////////////////////////////////////////////////////
bool CDriveWays::HasRoomToBack(SDriveEnd* psEnd)
{
	STrafficLane*	psLane;

	psLane = mpcTraffic->GetNetwork()->GetLane(psEnd->uiLane);
	return (psLane->uiTo == CITY_NONE) || (psEnd->iAlong + DRIVE_LEAVES + DRIVE_STANDS <= psLane->iLength);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether there's a way out of a place that isn't at a kerb and one into it, and where they meet the road.  It's backed into from the
// road if there's no room to go past it.
//
//////////////////////////////////////////////////////////////////////////
bool CDriveWays::FindWays(uint16 uiPlace, SDriveEnd* psEnd)
{
	SParkingPlace*	psPlace;
	SDriveWay		sWay;
	SDriveWalk		sWalk;
	bool			bFound;

	psPlace = mpcCity->GetGrid()->GetParking()->Get(uiPlace);
	if ((mpcCity->GetLayout()->GetGround(psPlace->uiX, psPlace->uiY) <= CG_Street) || !WalkToRoad(uiPlace, &sWay, &sWalk) || !FindLaneBeside(sWay.asPoints[sWay.iPoints - 1], (ECitySide)sWalk.uiSide, psEnd))
	{
		return false;
	}
	psEnd->bBacked = sWalk.bStraight;
	psEnd->iTicks = DRIVE_TICKS_BAY + sWalk.iCells * DRIVE_TICKS_OFF;

	//It's put there for them to be found from.
	masEnds.Add(psEnd);
	bFound = (!psEnd->bBacked || HasRoomToBack(psEnd)) && FindWayOut(uiPlace, &sWay) && FindWayIn(uiPlace, &sWay);
	if (!bFound && !psEnd->bBacked && (sWalk.iCells <= DRIVE_BACK_MOST) && HasRoomToBack(psEnd))
	{
		psEnd->bBacked = true;
		*masEnds.Tail() = *psEnd;
		bFound = FindWayOut(uiPlace, &sWay) && FindWayIn(uiPlace, &sWay);
	}
	masEnds.RemoveTail();
	return bFound;
}


//////////////////////////////////////////////////////////////////////////
//
// Which way it goes on to the road: the way that it's going already or, if it's to turn as soon as it can, another.
//
//////////////////////////////////////////////////////////////////////////
uint8 CDriveWays::PickSide(SInt32Vec2 sCell, uint8 uiAlong, bool bTurns)
{
	uint8	uiToRoad;
	uint8	uiSide;

	uiToRoad = *GetToRoad(sCell);
	if (((uiToRoad & (1 << uiAlong)) != 0) && (!bTurns || (uiToRoad == (1 << uiAlong))))
	{
		return uiAlong;
	}
	for (uiSide = 0; ((uiToRoad & (1 << uiSide)) == 0) || (uiSide == uiAlong); uiSide++)
	{
	}
	return uiSide;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether there's room on that side of it too, with nothing between.
//
//////////////////////////////////////////////////////////////////////////
bool CDriveWays::IsBeside(SInt32Vec2 sCell, uint8 uiSide)
{
	SInt32Vec2	sBeside;

	sBeside = GetBeside(sCell.x, sCell.y, (ECitySide)uiSide);
	return mpcCity->GetLayout()->IsInside(sBeside.x, sBeside.y) && (IsPavement(sCell) ? IsPavement(sBeside) : (IsDriven(sBeside) && !IsPavement(sBeside))) && IsOpen(sCell, (ECitySide)uiSide);
}


//////////////////////////////////////////////////////////////////////////
//
// How far to its right it keeps, from there on as far as it goes straight: half a game cell to one side or the other where that's in
// the middle of a lane that's two wide, or 0.
//
//////////////////////////////////////////////////////////////////////////
int32 CDriveWays::FindMiddle(SInt32Vec2 sCell, uint8 uiAlong)
{
	int32	iLeft;		//How many game cells only have room there.
	int32	iRight;
	bool	bLeft;
	bool	bRight;
	bool	bNoLeft;	//There's no room there somewhere on the way.
	bool	bNoRight;

	bNoLeft = false;
	bNoRight = false;
	iLeft = 0;
	iRight = 0;
	for (;;)
	{
		if (!mpcCity->GetLayout()->IsInside(sCell.x, sCell.y) || (mpcCity->GetLayout()->GetGround(sCell.x, sCell.y) <= CG_Street))
		{
			break;
		}
		bLeft = IsBeside(sCell, (uint8)GetSideBefore(uiAlong));
		bRight = IsBeside(sCell, (uint8)GetSideAfter(uiAlong));
		if (!bLeft && !bRight)
		{
			return 0;
		}
		bNoLeft = bNoLeft || !bLeft;
		bNoRight = bNoRight || !bRight;
		iLeft += (bRight || IsPavement(sCell)) ? 0 : 1;
		iRight += (bLeft || IsPavement(sCell)) ? 0 : 1;
		if (PickSide(sCell, uiAlong, false) != uiAlong)
		{
			break;
		}
		sCell = GetBeside(sCell.x, sCell.y, (ECitySide)uiAlong);
	}
	if ((iRight > 0) && !bNoRight)
	{
		return TRAFFIC_CELL / 2;
	}
	return ((iLeft > 0) && !bNoLeft) ? -TRAFFIC_CELL / 2 : 0;
}


//////////////////////////////////////////////////////////////////////////
//
// The corners of the way from a place as far as the last game cell before the road.  False if there's none.
//
//////////////////////////////////////////////////////////////////////////
bool CDriveWays::WalkToRoad(uint16 uiPlace, SDriveWay* psDest, SDriveWalk* psWalk)
{
	SParkingPlace*	psPlace;
	SInt32Vec3		sMiddle;
	SInt32Vec2		sCell;
	SInt32Vec2		sStep;
	SInt32Vec2		sLine;		//Somewhere on the line that it drives along.
	uint8			uiSide;
	uint8			uiAlong;
	int32			iMiddle;

	memset(psDest, 0, sizeof(SDriveWay));
	memset(psWalk, 0, sizeof(SDriveWalk));
	psPlace = mpcCity->GetGrid()->GetParking()->Get(uiPlace);
	sCell = GetFront(psPlace);
	if (!IsDriven(sCell))
	{
		return false;
	}
	sMiddle = GetParkedMiddle(mpcCity->GetGrid(), psPlace);
	sLine.Init(sMiddle.x, sMiddle.y);
	AddPoint(psDest, sLine);
	psWalk->bStraight = true;
	uiAlong = psPlace->uiFacing;
	do
	{
		uiSide = PickSide(sCell, uiAlong, psWalk->iCells == 0);
		if (uiSide != uiAlong)
		{
			//The corner's where the two lines cross.
			psWalk->bStraight = false;
			iMiddle = FindMiddle(sCell, uiSide);
			sStep = GetSideStep(GetSideAfter(uiSide));
			sLine.x = IsAlongX(uiSide) ? sLine.x : sCell.x * TRAFFIC_CELL + TRAFFIC_CELL / 2 + sStep.x * iMiddle;
			sLine.y = IsAlongX(uiSide) ? sCell.y * TRAFFIC_CELL + TRAFFIC_CELL / 2 + sStep.y * iMiddle : sLine.y;
			AddPoint(psDest, sLine);
			uiAlong = uiSide;
		}
		psWalk->iCells++;
		psWalk->iPavement += IsPavement(sCell) ? 1 : 0;
		sCell = GetBeside(sCell.x, sCell.y, (ECitySide)uiSide);
	}
	while (mpcCity->GetLayout()->GetGround(sCell.x, sCell.y) > CG_Street);

	sStep = GetSideStep((ECitySide)uiAlong);
	sLine.x = IsAlongX(uiAlong) ? (sCell.x - sStep.x) * TRAFFIC_CELL + TRAFFIC_CELL / 2 : sLine.x;
	sLine.y = IsAlongX(uiAlong) ? sLine.y : (sCell.y - sStep.y) * TRAFFIC_CELL + TRAFFIC_CELL / 2;
	AddPoint(psDest, sLine);
	psWalk->uiSide = uiAlong;
	return psDest->iPoints + 2 <= DRIVE_WAY_POINTS;
}


//////////////////////////////////////////////////////////////////////////
//
// One that's further on the same way takes the place of the last.
//
//////////////////////////////////////////////////////////////////////////
void CDriveWays::AddPoint(SDriveWay* psWay, SInt32Vec2 sPoint)
{
	SInt32Vec2*	psLast;
	SInt32Vec2*	psBefore;

	if (psWay->iPoints > DRIVE_WAY_POINTS)
	{
		return;			//It's too long already, so there's no last to look at.
	}
	if (psWay->iPoints >= 1)
	{
		psLast = &psWay->asPoints[psWay->iPoints - 1];
		if ((psLast->x == sPoint.x) && (psLast->y == sPoint.y))
		{
			return;
		}
	}
	if (psWay->iPoints >= 2)
	{
		psLast = &psWay->asPoints[psWay->iPoints - 1];
		psBefore = &psWay->asPoints[psWay->iPoints - 2];
		if (((psLast->x == psBefore->x) && (sPoint.x == psLast->x) && ((sPoint.y > psLast->y) == (psLast->y > psBefore->y))) ||
			((psLast->y == psBefore->y) && (sPoint.y == psLast->y) && ((sPoint.x > psLast->x) == (psLast->x > psBefore->x))))
		{
			*psLast = sPoint;
			return;
		}
	}
	if (psWay->iPoints < DRIVE_WAY_POINTS)
	{
		psWay->asPoints[psWay->iPoints] = sPoint;
	}
	psWay->iPoints++;		//One too many is found by whoever asked.
}


//////////////////////////////////////////////////////////////////////////
//
// How long it is, and how far its corners are cut: less where something's on the inside.
//
//////////////////////////////////////////////////////////////////////////
void CDriveWays::Finish(SDriveWay* psWay)
{
	SInt32Vec2	sBefore;
	SInt32Vec2	sAt;
	SInt32Vec2	sAfter;
	SInt32Vec2	sInside;
	int32		i;

	psWay->iLength = 0;
	for (i = 1; i < psWay->iPoints; i++)
	{
		psWay->iLength += GetCellsApart(psWay->asPoints[i - 1], psWay->asPoints[i]);
	}
	for (i = 1; i < psWay->iPoints - 1; i++)
	{
		sBefore = psWay->asPoints[i - 1];
		sAt = psWay->asPoints[i];
		sAfter = psWay->asPoints[i + 1];
		sInside.Init((sBefore.x + sAfter.x > 2 * sAt.x) ? 1 : ((sBefore.x + sAfter.x < 2 * sAt.x) ? -1 : 0), (sBefore.y + sAfter.y > 2 * sAt.y) ? 1 : ((sBefore.y + sAfter.y < 2 * sAt.y) ? -1 : 0));
		psWay->aiRound[i] = IsRoom((sAt.x + sInside.x * DRIVE_INSIDE) / TRAFFIC_CELL, (sAt.y + sInside.y * DRIVE_INSIDE) / TRAFFIC_CELL) ? DRIVE_ROUND : DRIVE_ROUND_LESS;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Out of a place that isn't at a kerb, by its nose: to the road, over the pavement and round into the lane.
//
//////////////////////////////////////////////////////////////////////////
bool CDriveWays::FindWayOut(uint16 uiPlace, SDriveWay* psDest)
{
	STrafficLane*	psLane;
	SDriveEnd*		psEnd;
	SDriveWalk		sWalk;
	SInt32Vec2		sStep;
	int32			iRoad;

	if (!WalkToRoad(uiPlace, psDest, &sWalk))
	{
		return false;
	}

	//The road's edge is half a game cell on from the last.
	Finish(psDest);
	iRoad = psDest->iLength + TRAFFIC_CELL / 2;
	psDest->iKerb = Greater(iRoad - sWalk.iPavement * TRAFFIC_CELL - TRAFFIC_CELL, 0);
	psDest->iOver = iRoad + TRAFFIC_CELL;
	psEnd = masEnds.Get(uiPlace);
	psLane = mpcTraffic->GetNetwork()->GetLane(psEnd->uiLane);
	sStep = GetSideStep((ECitySide)psLane->uiSide);
	AddPoint(psDest, SInt32Vec2(psLane->sStart.x + sStep.x * psEnd->iAlong, psLane->sStart.y + sStep.y * psEnd->iAlong));
	AddPoint(psDest, SInt32Vec2(psLane->sStart.x + sStep.x * (psEnd->iAlong + DRIVE_JOINS), psLane->sStart.y + sStep.y * (psEnd->iAlong + DRIVE_JOINS)));
	Finish(psDest);
	psDest->iBack = psDest->iLength;
	psDest->iBackEnd = psDest->iLength;
	return sWalk.iPavement <= DRIVE_PAVEMENT;
}


//////////////////////////////////////////////////////////////////////////
//
// The same way back into it: past the bay and backwards into that, or backwards all of the way from the road if it's straight in.
// False if there's no room to go past it.
//
//////////////////////////////////////////////////////////////////////////
bool CDriveWays::FindWayIn(uint16 uiPlace, SDriveWay* psDest)
{
	STrafficLane*	psLane;
	SDriveEnd*		psEnd;
	SDriveWay		sOut;
	SInt32Vec2		sStep;
	SInt32Vec2		sPast;
	SInt32Vec2		sAt;
	int32			iLast;
	int32			iPast;
	int32			iLane;
	int32			i;

	psEnd = masEnds.Get(uiPlace);
	if (!FindWayOut(uiPlace, &sOut))
	{
		return false;
	}
	memset(psDest, 0, sizeof(SDriveWay));
	psLane = mpcTraffic->GetNetwork()->GetLane(psEnd->uiLane);
	sStep = GetSideStep((ECitySide)psLane->uiSide);
	iLane = psEnd->iAlong + (psEnd->bBacked ? DRIVE_LEAVES : -DRIVE_LEAVES);
	AddPoint(psDest, SInt32Vec2(psLane->sStart.x + sStep.x * iLane, psLane->sStart.y + sStep.y * iLane));
	for (i = sOut.iPoints - 2; i >= (psEnd->bBacked ? 0 : 1); i--)
	{
		AddPoint(psDest, sOut.asPoints[i]);
	}
	if (psEnd->bBacked)
	{
		Finish(psDest);
		psDest->iBack = 0;
		psDest->iBackEnd = psDest->iLength;
	}
	else
	{
		//The last corner of the way in is before the bay.
		iLast = psDest->iPoints - 1;
		if ((iLast < 1) || (iLast + 2 >= DRIVE_WAY_POINTS))
		{
			return false;
		}
		sAt = psDest->asPoints[iLast];
		sPast.Init(sAt.x - psDest->asPoints[iLast - 1].x, sAt.y - psDest->asPoints[iLast - 1].y);
		sStep.Init((sPast.x > 0) ? 1 : ((sPast.x < 0) ? -1 : 0), (sPast.y > 0) ? 1 : ((sPast.y < 0) ? -1 : 0));
		if (IsAlongX(mpcCity->GetGrid()->GetParking()->Get(uiPlace)->uiFacing) == (sStep.x != 0))
		{
			return false;		//It comes to the bay from straight in front.
		}
		for (iPast = TRAFFIC_CELL; iPast <= DRIVE_PASSES + TRAFFIC_CELL; iPast += TRAFFIC_CELL)
		{
			sPast.Init((sAt.x + sStep.x * iPast) / TRAFFIC_CELL, (sAt.y + sStep.y * iPast) / TRAFFIC_CELL);
			if (!IsDriven(sPast) || IsPavement(sPast))
			{
				return false;
			}
		}
		psDest->asPoints[iLast].Init(sAt.x + sStep.x * DRIVE_PASSES, sAt.y + sStep.y * DRIVE_PASSES);
		Finish(psDest);
		psDest->iBack = psDest->iLength;
		AddPoint(psDest, sAt);
		AddPoint(psDest, sOut.asPoints[0]);
		Finish(psDest);
		psDest->iBackEnd = psDest->iLength;
	}

	//Off the lane when its other end's off the road, and over the pavement as soon after that as it was the other way.
	psDest->iKerb = DRIVE_LEAVES + psEnd->iAside + TRAFFIC_CELL / 2;
	psDest->iOver = psDest->iKerb + sOut.iOver - sOut.iKerb - TRAFFIC_CELL;
	return psDest->iPoints <= DRIVE_WAY_POINTS;
}


//////////////////////////////////////////////////////////////////////////
//
// Where something that has gone so far along a way is, and the way it points.  Corners are cut by a curve that leaves the one side and
// comes to the other along them.
//
//////////////////////////////////////////////////////////////////////////
void CDriveWays::GetSpot(SDriveWay* psWay, int32 iAlong, SInt32Vec2* psPlace, SInt32Vec2* psHeading)
{
	SInt32Vec2	sFrom;
	SInt32Vec2	sCorner;
	SInt32Vec2	sTo;
	int32		iAt;
	int32		iFar;
	int32		iRound;
	int32		iIn;
	int32		iLeft;
	int32		iWhole;
	int32		i;

	iAlong = Greater(0, Lesser(iAlong, psWay->iLength));
	iAt = 0;
	for (i = 1; (i < psWay->iPoints - 1) && (iAt + GetCellsApart(psWay->asPoints[i - 1], psWay->asPoints[i]) <= iAlong); i++)
	{
		iAt += GetCellsApart(psWay->asPoints[i - 1], psWay->asPoints[i]);
	}
	iFar = Greater(GetCellsApart(psWay->asPoints[i - 1], psWay->asPoints[i]), 1);
	sFrom = psWay->asPoints[i - 1];
	sTo = psWay->asPoints[i];
	psHeading->Init((sTo.x - sFrom.x) * TRAFFIC_CELL / iFar, (sTo.y - sFrom.y) * TRAFFIC_CELL / iFar);
	psPlace->Init(sFrom.x + (int32)((int64)(sTo.x - sFrom.x) * (iAlong - iAt) / iFar), sFrom.y + (int32)((int64)(sTo.y - sFrom.y) * (iAlong - iAt) / iFar));

	//The nearer of the corners at its two ends, if it's a corner that's turned at.
	i -= (iAlong - iAt < iFar / 2) ? 1 : 0;
	iAt += (iAlong - iAt < iFar / 2) ? 0 : iFar;
	if ((i > 0) && (i < psWay->iPoints - 1) && ((iAt != psWay->iBack) || (psWay->iBack == 0)))
	{
		sFrom = psWay->asPoints[i - 1];
		sCorner = psWay->asPoints[i];
		sTo = psWay->asPoints[i + 1];
		iRound = Lesser(psWay->aiRound[i], Lesser(GetCellsApart(sFrom, sCorner), GetCellsApart(sCorner, sTo)) / 2);
		iIn = iAlong - iAt + iRound;
		if ((iIn > 0) && (iIn < 2 * iRound))
		{
			iWhole = 2 * iRound;
			iLeft = iWhole - iIn;
			sFrom.Init(sCorner.x + (sFrom.x - sCorner.x) * iRound / GetCellsApart(sFrom, sCorner), sCorner.y + (sFrom.y - sCorner.y) * iRound / GetCellsApart(sFrom, sCorner));
			sTo.Init(sCorner.x + (sTo.x - sCorner.x) * iRound / GetCellsApart(sCorner, sTo), sCorner.y + (sTo.y - sCorner.y) * iRound / GetCellsApart(sCorner, sTo));
			psPlace->x = (int32)(((int64)iLeft * iLeft * sFrom.x + (int64)2 * iLeft * iIn * sCorner.x + (int64)iIn * iIn * sTo.x) / ((int64)iWhole * iWhole));
			psPlace->y = (int32)(((int64)iLeft * iLeft * sFrom.y + (int64)2 * iLeft * iIn * sCorner.y + (int64)iIn * iIn * sTo.y) / ((int64)iWhole * iWhole));
			psHeading->Init((iLeft * (sCorner.x - sFrom.x) + iIn * (sTo.x - sCorner.x)) / iWhole, (iLeft * (sCorner.y - sFrom.y) + iIn * (sTo.y - sCorner.y)) / iWhole);
		}
	}
	if ((iAlong >= psWay->iBack) && (psWay->iBack < psWay->iBackEnd))
	{
		psHeading->Init(-psHeading->x, -psHeading->y);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// About how long it takes along so much of a lane.
//
//////////////////////////////////////////////////////////////////////////
int32 CDriveWays::GetLaneTicks(uint16 uiLane, int32 iFar) { return Greater(iFar, 0) / mpcTraffic->GetNetwork()->GetLaneSpeed(mpcTraffic->GetNetwork()->GetLane(uiLane)); }


//////////////////////////////////////////////////////////////////////////
//
// To the end of a lane from the one before it, if that's the quickest there yet.  Whoever's in it already has to get out of it first.
//
//////////////////////////////////////////////////////////////////////////
void CDriveWays::TryLane(uint16 uiBefore, uint16 uiLane, int32 iTicks)
{
	iTicks += GetLaneTicks(uiLane, mpcTraffic->GetNetwork()->GetLane(uiLane)->iLength) + mpcTraffic->NumInLane(uiLane) * DRIVE_TICKS_QUEUE;
	if (iTicks < *maiTicks.Get(uiLane))
	{
		*maiTicks.Get(uiLane) = iTicks;
		*mauiBefore.Get(uiLane) = uiBefore;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Over the junction that it goes to, any way but back.  Whoever goes straight on over it stays in the lane that it's in.
//
//////////////////////////////////////////////////////////////////////////
void CDriveWays::TryLanesAfter(uint16 uiLane, int32 iTicks)
{
	STrafficJunction*	psJunction;
	STrafficLane*		psLane;
	uint16				uiNext;
	int32				iTurn;		//1 is right, 3 left.
	int32				iSide;
	int32				i;
	bool				bOdd;

	psLane = mpcTraffic->GetNetwork()->GetLane(uiLane);
	psJunction = mpcTraffic->GetNetwork()->GetJunction(psLane->uiTo);
	for (iSide = 0; iSide < CS_Max; iSide++)
	{
		iTurn = (iSide - psLane->uiSide + CS_Max) & (CS_Max - 1);
		bOdd = (iTurn != 0) && (psJunction->aauiIn[GetOppositeSide(psLane->uiSide)][1] != CITY_NONE) && (psLane->uiLane != ((iTurn == 1) ? 1 : 0));
		for (i = 0; (i < TRAFFIC_LANES) && (iTurn != 2); i++)
		{
			uiNext = psJunction->aauiOut[iSide][i];
			if ((uiNext != CITY_NONE) && (mpcTraffic->GetNetwork()->GetLane(uiNext)->uiRoad == TR_Street) && ((iTurn != 0) || (i == psLane->uiLane) || (psJunction->aauiOut[iSide][1] == CITY_NONE)))
			{
				TryLane(uiLane, uiNext, iTicks + DRIVE_TICKS_JUNCTION + (bOdd ? DRIVE_TICKS_ODD : 0));
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Out of the city by its end, and back in by the other side of the same road.
//
//////////////////////////////////////////////////////////////////////////
void CDriveWays::TryLanesBack(uint16 uiLane, int32 iTicks)
{
	STrafficLane*	psLane;
	STrafficLane*	psBack;
	SInt32Vec2		sStep;
	uint16			ui;

	psLane = mpcTraffic->GetNetwork()->GetLane(uiLane);
	sStep = GetSideStep((ECitySide)psLane->uiSide);
	for (ui = 0; ui < mpcTraffic->GetNetwork()->NumLanes(); ui++)
	{
		psBack = mpcTraffic->GetNetwork()->GetLane(ui);
		if ((psBack->uiRoad == TR_Street) && (psBack->uiFrom == CITY_NONE) && (psBack->uiSide == GetOppositeSide(psLane->uiSide)) &&
			(abs(psBack->sStart.x - psLane->sStart.x - sStep.x * psLane->iLength) + abs(psBack->sStart.y - psLane->sStart.y - sStep.y * psLane->iLength) < DRIVE_ROAD_WIDE))
		{
			TryLane(uiLane, ui, iTicks + DRIVE_TICKS_AWAY);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Along the lanes from somewhere on one to a place's, by the way that takes the least.  pauiLanes has room for DRIVE_LANES_MOST, and is
// the lanes in order, with CITY_NONE after the last.  Returns about how many ticks that is, or INT32_MAX if there's no way.
//
//////////////////////////////////////////////////////////////////////////
int32 CDriveWays::FindRoute(uint16 uiLane, int32 iAlong, uint16 uiTo, uint16* pauiLanes)
{
	SDriveEnd*			psEnd;
	uint16				ui;
	uint16				uiBest;
	int32				iTicks;
	int32				iLanes;
	int32				i;

	psEnd = masEnds.Get(uiTo);
	pauiLanes[0] = uiLane;
	pauiLanes[1] = CITY_NONE;
	if ((uiLane == psEnd->uiLane) && (iAlong <= psEnd->iAlong - DRIVE_LEAVES))
	{
		return GetLaneTicks(uiLane, psEnd->iAlong - iAlong);
	}

	//How long it is to the end of each lane.  It may have to come round again to the one that it's on.
	maiTicks.ReInit();
	maiTicks.AddNum(mpcTraffic->GetNetwork()->NumLanes());
	mauiBefore.ReInit();
	mauiBefore.AddNum(mpcTraffic->GetNetwork()->NumLanes());
	masCells.ReInit();
	for (ui = 0; ui < maiTicks.NumElements(); ui++)
	{
		*maiTicks.Get(ui) = INT32_MAX;
		*mauiBefore.Get(ui) = CITY_NONE;
	}
	masCells.AddNum(maiTicks.NumElements());
	masCells.Zero();		//Whether each is done, in x.
	uiBest = uiLane;
	iTicks = GetLaneTicks(uiLane, mpcTraffic->GetNetwork()->GetLane(uiLane)->iLength - iAlong);
	while (uiBest != CITY_NONE)
	{
		if (mpcTraffic->GetNetwork()->GetLane(uiBest)->uiTo != CITY_NONE)
		{
			TryLanesAfter(uiBest, iTicks);
		}
		else
		{
			TryLanesBack(uiBest, iTicks);
		}

		uiBest = CITY_NONE;
		iTicks = INT32_MAX;
		for (ui = 0; ui < maiTicks.NumElements(); ui++)
		{
			if ((masCells.Get(ui)->x == 0) && (*maiTicks.Get(ui) < iTicks))
			{
				uiBest = ui;
				iTicks = *maiTicks.Get(ui);
			}
		}
		if (uiBest == psEnd->uiLane)
		{
			break;
		}
		if (uiBest != CITY_NONE)
		{
			masCells.Get(uiBest)->x = 1;
		}
	}
	if (uiBest == CITY_NONE)
	{
		return INT32_MAX;
	}

	//Back from there, and then the other way round.
	iLanes = 1;
	for (ui = *mauiBefore.Get(uiBest); (ui != uiLane) && (iLanes < DRIVE_LANES_MOST); ui = *mauiBefore.Get(ui))
	{
		iLanes++;
	}
	if (iLanes + 2 > DRIVE_LANES_MOST)
	{
		return INT32_MAX;
	}
	pauiLanes[iLanes + 1] = CITY_NONE;
	ui = uiBest;
	for (i = iLanes; i > 0; i--)
	{
		pauiLanes[i] = ui;
		ui = *mauiBefore.Get(ui);
	}
	return iTicks - GetLaneTicks(psEnd->uiLane, mpcTraffic->GetNetwork()->GetLane(psEnd->uiLane)->iLength - psEnd->iAlong);
}


//////////////////////////////////////////////////////////////////////////
//
// From one place to another, with what it takes to come out and go in.  INT32_MAX if there's no way.
//
//////////////////////////////////////////////////////////////////////////
int32 CDriveWays::GetTicks(uint16 uiFrom, uint16 uiTo)
{
	uint16	auiLanes[DRIVE_LANES_MOST];
	int32	iTicks;

	if (!IsReached(uiFrom) || !IsReached(uiTo))
	{
		return INT32_MAX;
	}
	iTicks = FindRoute(GetEnd(uiFrom)->uiLane, GetEnd(uiFrom)->iAlong, uiTo, auiLanes);
	return (iTicks == INT32_MAX) ? INT32_MAX : iTicks + GetEnd(uiFrom)->iTicks + GetEnd(uiTo)->iTicks;
}

