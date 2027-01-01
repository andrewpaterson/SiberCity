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
#include "BaseLib/IntegerHelper.h"
#include "FineKind.h"
#include "PropBoxes.h"
#include "RoomFurnisher.h"


#define BAY_LONG		2		//Game cells of a lift, along what's on it.
#define BAY_APART		2		//From one to the next: there's room beside each for whoever works at it.
#define BAY_LANE		2		//Kept clear before them, to turn in.
#define BAY_EMPTY		30		//Of 100 but for the first.
#define QUEUE_FAR		14		//Fine cells from a counter that a queue's rail is at most.
#define SCREEN_FAR		4		//The same, from a bed to its screen.
#define ARM_GAPS		3		//Between a conveyor and an arm that's over it.
#define WAY_IN_LONGEST	8		//Game cells of a way in that count towards how good it is.
#define KITCHEN_LONG	16		//Fine cells from a sink's middle to a cooker's or a fridge's that's of the same kitchen, at most.


//////////////////////////////////////////////////////////////////////////
//
// Whether vehicles would come in through a wall of the kind: the more the better, and not at all if it's 0.
//
//////////////////////////////////////////////////////////////////////////
static int32 GetWayInWorth(uint16 uiKind)
{
	if (IsRisingDoorKind(uiKind))
	{
		return 3;
	}
	return (uiKind == FK_SteelDoor) ? 2 : (IsStreetDoorKind(uiKind) ? 1 : 0);
}


//////////////////////////////////////////////////////////////////////////
//
// Either half of a lift, whatever's on it.
//
//////////////////////////////////////////////////////////////////////////
static bool IsVehicleLift(uint16 uiProp) { return (uiProp >= PR_VehicleLift) && (uiProp < PR_VehicleLiftEmpty + BAY_LONG); }


//////////////////////////////////////////////////////////////////////////
//
// The middle of the widest way in from outside that there is, a shutter before a door, and the side of its game cell that it's in.  Where
// there's none it's the first door.  False if the room hasn't one.
//
//////////////////////////////////////////////////////////////////////////
bool CRoomFurnisher::FindWayIn(SInt32Vec2* psCell, ECitySide* peSide)
{
	SCityRoom*	psRoom;
	SInt32Vec2	sAlong;
	SInt32Vec2	sBeside;
	SInt32Vec2	sDoor;
	uint16		uiKind;
	int32		iSide;
	int32		iBest;
	int32		iWorth;
	int32		iLong;
	int32		x;
	int32		y;

	psRoom = mcFloor.GetRoom();
	iBest = 0;
	for (y = psRoom->uiY; y < psRoom->uiY + psRoom->uiDepth; y++)
	{
		for (x = psRoom->uiX; x < psRoom->uiX + psRoom->uiWidth; x++)
		{
			for (iSide = 0; mcFloor.IsInRoom(x, y) && (iSide < CS_Max); iSide++)
			{
				sBeside = GetBeside(x, y, (ECitySide)iSide);
				uiKind = mcFloor.IsInRoom(sBeside.x, sBeside.y) ? (uint16)FK_Air : mcFloor.GetSideKind(x, y, (ECitySide)iSide);
				iWorth = GetWayInWorth(uiKind);
				if (iWorth == 0)
				{
					continue;
				}
				sAlong = GetSideAlong(iSide);
				for (iLong = 1; (iLong < WAY_IN_LONGEST) && mcFloor.IsInRoom(x + sAlong.x * iLong, y + sAlong.y * iLong) && (mcFloor.GetSideKind(x + sAlong.x * iLong, y + sAlong.y * iLong, (ECitySide)iSide) == uiKind); iLong++)
				{
				}
				iWorth = iWorth * WAY_IN_LONGEST * 2 + iLong;
				if (iWorth > iBest)
				{
					iBest = iWorth;
					psCell->Init(x + sAlong.x * (iLong / 2), y + sAlong.y * (iLong / 2));
					*peSide = (ECitySide)iSide;
				}
			}
		}
	}
	if ((iBest > 0) || (mcFloor.NumDoors() == 0))
	{
		return iBest > 0;
	}
	sDoor = mcFloor.GetDoor(0);
	psCell->Init(sDoor.x >> PATTERN_SHIFT, sDoor.y >> PATTERN_SHIFT);
	for (iSide = 0; iSide < CS_Max; iSide++)
	{
		sBeside = GetBeside(psCell->x, psCell->y, (ECitySide)iSide);
		if (!mcFloor.IsInRoom(sBeside.x, sBeside.y) && mpcRooms->CanPass(psCell->x, psCell->y, psRoom->uiStorey, (ECitySide)iSide))
		{
			*peSide = (ECitySide)iSide;
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// The game cell so far from the wall over the room from the way in, and so far along that wall.
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec2 CRoomFurnisher::GetBayCell(ECitySide eWayIn, int32 iFar, int32 iAcross)
{
	SCityRoom*	psRoom;

	psRoom = mcFloor.GetRoom();
	switch (eWayIn)
	{
	case CS_North:	return SInt32Vec2(psRoom->uiX + iAcross, psRoom->uiY + psRoom->uiDepth - 1 - iFar);
	case CS_East:	return SInt32Vec2(psRoom->uiX + iFar, psRoom->uiY + iAcross);
	case CS_South:	return SInt32Vec2(psRoom->uiX + iAcross, psRoom->uiY + iFar);
	default:		return SInt32Vec2(psRoom->uiX + psRoom->uiWidth - 1 - iFar, psRoom->uiY + iAcross);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Lifts side by side in one row, as far over the room from the way in as leaves room to walk round them, so that whatever's driven in goes
// straight on to one or has room to turn on to it.  Nothing stands in the lane before them, or between that and the way in.
//
//////////////////////////////////////////////////////////////////////////
void CRoomFurnisher::PutBays(uint16 uiProp, int32 iMost)
{
	SCityRoom*	psRoom;
	SInt32Vec2	sWayIn;
	ECitySide	eWayIn;
	int32		iDeep;
	int32		iWayIn;		//Along the wall.
	int32		iFar;
	int32		iBays;
	int32		iBest;
	int32		iBestFar;
	int32		i;

	if (!FindWayIn(&sWayIn, &eWayIn))
	{
		return;
	}
	psRoom = mcFloor.GetRoom();
	iDeep = IsAlongX(eWayIn) ? psRoom->uiWidth : psRoom->uiDepth;
	iWayIn = IsAlongX(eWayIn) ? (sWayIn.y - psRoom->uiY) : (sWayIn.x - psRoom->uiX);
	iBest = 0;
	iBestFar = 0;
	for (i = 0; (i <= iDeep - BAY_LONG) && (iBest < iMost); i++)
	{
		iFar = (i + 1) % (iDeep - BAY_LONG + 1);		//Up against the wall is the last that's tried.
		iBays = PutBayRow(uiProp, eWayIn, iWayIn, iFar, iMost, false);
		if (iBays > iBest)
		{
			iBest = iBays;
			iBestFar = iFar;
		}
	}
	if (iBest > 0)
	{
		PutBayRow(uiProp, eWayIn, iWayIn, iBestFar, iMost, true);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The first is opposite the way in and the rest are on each side of it in turn.  Something's always on the first.  Returns how many there
// are, or how many there might be if they aren't put.
//
//////////////////////////////////////////////////////////////////////////
int32 CRoomFurnisher::PutBayRow(uint16 uiProp, ECitySide eWayIn, int32 iWayIn, int32 iFar, int32 iMost, bool bPut)
{
	SFurnished		asParts[THING_CELLS];
	SFurnishPlace	sPlace;
	SCityRoom*		psRoom;
	SInt32Vec2		sCell;
	SInt32Vec2		sOther;
	uint16			uiPut;
	int32			iDeep;
	int32			iWide;
	int32			iLane;
	int32			iAcross;
	int32			iFirst;		//Of the bays, and
	int32			iLast;		//the last.
	int32			iBays;
	int32			i;
	int32			j;
	bool			bClear;

	psRoom = mcFloor.GetRoom();
	iDeep = IsAlongX(eWayIn) ? psRoom->uiWidth : psRoom->uiDepth;
	iWide = IsAlongX(eWayIn) ? psRoom->uiDepth : psRoom->uiWidth;
	iLane = Lesser(BAY_LANE, iDeep - iFar - BAY_LONG);
	iFirst = iWide;
	iLast = -1;
	iBays = 0;
	for (i = 0; (i <= 2 * iWide / BAY_APART + 1) && (iBays < iMost); i++)
	{
		iAcross = iWayIn + (((i & 1) != 0) ? ((i + 1) / 2) : (-i / 2)) * BAY_APART;
		if ((iAcross < 0) || (iAcross >= iWide))
		{
			continue;
		}
		bClear = true;
		for (j = 0; j < iLane; j++)
		{
			sCell = GetBayCell(eWayIn, iFar + BAY_LONG + j, iAcross);
			bClear = bClear && mcFloor.IsInRoom(sCell.x, sCell.y) && mcFloor.IsFree(SInt32Vec2(sCell.x * PATTERN_SIZE + PATTERN_SIZE / 2, sCell.y * PATTERN_SIZE + PATTERN_SIZE / 2));
		}
		if (!bClear)
		{
			continue;
		}
		sCell = GetBayCell(eWayIn, iFar, iAcross);
		sOther = GetBayCell(eWayIn, iFar + BAY_LONG - 1, iAcross);
		sPlace.sCorner.Init(Lesser(sCell.x, sOther.x) * PATTERN_SIZE, Lesser(sCell.y, sOther.y) * PATTERN_SIZE);
		sPlace.uiTurn = (uint8)((GetOppositeSide(eWayIn) + 3) & 3);		//Its bonnet is away from the way in.
		sPlace.iWorth = 0;
		sPlace.sShift.Init(0, 0);
		if (bPut)
		{
			uiPut = (uint16)(((iBays > 0) && IsLikely(&mcRandom, BAY_EMPTY)) ? (uint16)PR_VehicleLiftEmpty : (((iBays & 1) != 0) ? (uint16)PR_VehicleLiftVan : uiProp));
			if (!TryPlace(uiPut, true, &sPlace))
			{
				continue;
			}
		}
		else if (MakeParts(asParts, uiProp, true, &sPlace) == 0)
		{
			continue;
		}
		iFirst = Lesser(iFirst, iAcross);
		iLast = Greater(iLast, iAcross);
		iBays++;
	}
	if (bPut && (iBays > 0))
	{
		KeepClear(GetBayCell(eWayIn, iFar + BAY_LONG, Lesser(iFirst, iWayIn)), GetBayCell(eWayIn, iFar + BAY_LONG + iLane - 1, Greater(iLast, iWayIn)));
		KeepClear(GetBayCell(eWayIn, iFar + BAY_LONG, iWayIn), GetBayCell(eWayIn, iDeep - 1, iWayIn));
		KeepClear(GetBayCell(eWayIn, iFar, iFirst), GetBayCell(eWayIn, iFar + BAY_LONG - 1, iLast));		//Between them, for whoever works there.
	}
	return iBays;
}


//////////////////////////////////////////////////////////////////////////
//
// Nothing that's put in the room after this stands on the game cells from one to the other.
//
//////////////////////////////////////////////////////////////////////////
void CRoomFurnisher::KeepClear(SInt32Vec2 sOne, SInt32Vec2 sOther)
{
	CInt32Rect	cRect;

	cRect.Init(Lesser(sOne.x, sOther.x), Lesser(sOne.y, sOther.y), Greater(sOne.x, sOther.x) + 1, Greater(sOne.y, sOther.y) + 1);
	macClear.Add(&cRect);
}


//////////////////////////////////////////////////////////////////////////
//
// Before the vault's door nothing stands, so that it's seen and the guard can get to it.
//
//////////////////////////////////////////////////////////////////////////
void CRoomFurnisher::KeepVaultClear(void)
{
	SCityRoom*	psRoom;
	SInt32Vec2	sCell;
	SInt32Vec2	sNext;
	uint16		uiNext;
	int32		iSide;
	int32		i;

	psRoom = mcFloor.GetRoom();
	for (i = 0; i < (int32)psRoom->uiWidth * psRoom->uiDepth; i++)
	{
		sCell.Init(psRoom->uiX + i % psRoom->uiWidth, psRoom->uiY + i / psRoom->uiWidth);
		for (iSide = 0; (iSide < CS_Max) && mcFloor.IsInRoom(sCell.x, sCell.y); iSide++)
		{
			sNext = GetSideStep((ECitySide)iSide);
			uiNext = (mpcRooms->GetWall(sCell.x, sCell.y, psRoom->uiStorey, (ECitySide)iSide) == ROOM_WALL_DOOR) ? mpcRooms->GetRoomAt(sCell.x + sNext.x, sCell.y + sNext.y, psRoom->uiStorey) : (uint16)CITY_NONE;
			if ((uiNext != CITY_NONE) && (mpcRooms->GetRoom(uiNext)->uiKind == RK_Vault))
			{
				KeepClear(sCell, sCell);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CRoomFurnisher::IsKeptClear(int32 x, int32 y)
{
	CInt32Rect*	pcRect;
	size		ui;

	for (ui = 0; ui < macClear.NumElements(); ui++)
	{
		pcRect = macClear.Get(ui);
		if ((x >= pcRect->GetLeft()) && (x < pcRect->GetRight()) && (y >= pcRect->GetTop()) && (y < pcRect->GetBottom()))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// How good a place is for what's used at a bay: near one, and one that hasn't got another like it yet.
//
//////////////////////////////////////////////////////////////////////////
int32 CRoomFurnisher::GetBayWorth(uint16 uiProp, SInt32Vec2 sCorner)
{
	SFurnished*	psBay;
	SFurnished*	psOther;
	size		ui;
	size		uiOther;
	int32		iBest;
	int32		iOther;		//From the bay to the nearest like it.
	int32		iFar;

	iBest = -PATTERN_SIZE * CITY_CELLS_IN_KILOMETRE;
	for (ui = 0; ui < masThings.NumElements(); ui++)
	{
		psBay = masThings.Get(ui);
		if (!IsVehicleLift(psBay->uiProp))
		{
			continue;
		}
		iOther = 4 * PATTERN_SIZE;
		for (uiOther = 0; uiOther < masThings.NumElements(); uiOther++)
		{
			psOther = masThings.Get(uiOther);
			iOther = (psOther->uiProp == uiProp) ? Lesser(iOther, abs(psOther->sCorner.x - psBay->sCorner.x) + abs(psOther->sCorner.y - psBay->sCorner.y)) : iOther;
		}
		iFar = abs(sCorner.x - psBay->sCorner.x) + abs(sCorner.y - psBay->sCorner.y);
		iBest = Greater(iBest, iOther * 2 - iFar * 3);
	}
	return iBest + mcRandom.Next(0, 3);
}


//////////////////////////////////////////////////////////////////////////
//
// Before the counter that people wait at, on the other side of it from whoever's behind it: each in turn, if there are more of them.
//
//////////////////////////////////////////////////////////////////////////
void CRoomFurnisher::FindQueuePlaces(uint16 uiProp)
{
	SFurnished*	psCounter;
	SInt32Vec2	sSize;
	SInt32Vec2	sCorner;
	size		ui;
	int32		iQueued;	//Counters before this one, less the queues that there are.
	int32		iGap;

	iQueued = 0;
	for (ui = 0; ui < masThings.NumElements(); ui++)
	{
		iQueued -= (masThings.Get(ui)->uiProp == uiProp) ? 1 : 0;
	}
	for (ui = 0; ui < masThings.NumElements(); ui++)
	{
		psCounter = masThings.Get(ui);
		if (psCounter->uiProp != muiCounter)
		{
			continue;
		}
		sSize = mpcGrid->GetPropTable()->Get(uiProp)->asSizes[psCounter->uiTurn];
		for (iGap = WALK_BY; iGap <= QUEUE_FAR; iGap++)
		{
			sCorner = GetInFront(psCounter, sSize, iGap);
			sCorner.x = (sSize.x == PATTERN_SIZE) ? (psCounter->sCorner.x & ~(PATTERN_SIZE - 1)) : sCorner.x;		//It's as long as a game cell, and is the counter's, whichever end of it that's at.
			sCorner.y = (sSize.y == PATTERN_SIZE) ? (psCounter->sCorner.y & ~(PATTERN_SIZE - 1)) : sCorner.y;
			AddPlace(sCorner, psCounter->uiTurn, -iGap - abs(iQueued) * QUEUE_FAR * 2);
		}
		iQueued++;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Along either side of a bed, one to each.
//
//////////////////////////////////////////////////////////////////////////
void CRoomFurnisher::FindScreenPlaces(uint16 uiProp)
{
	SFurnished*	psBed;
	SFurnished*	psOther;
	SFurnished	sSide;
	SInt32Vec2	sSize;
	size		ui;
	size		uiOther;
	int32		iSide;
	int32		iGap;
	int32		iNear;		//Whether the bed has one.

	for (ui = 0; ui < masThings.NumElements(); ui++)
	{
		psBed = masThings.Get(ui);
		if (psBed->uiProp != PR_HospitalBed)
		{
			continue;
		}
		iNear = 0;
		for (uiOther = 0; uiOther < masThings.NumElements(); uiOther++)
		{
			psOther = masThings.Get(uiOther);
			iNear += ((psOther->uiProp == uiProp) && (abs(psOther->sCorner.x - psBed->sCorner.x) + abs(psOther->sCorner.y - psBed->sCorner.y) < PATTERN_SIZE + PATTERN_SIZE / 2)) ? 1 : 0;
		}
		for (iSide = 1; iSide <= 3; iSide += 2)
		{
			sSide = *psBed;
			sSide.uiTurn = (uint8)((psBed->uiTurn + iSide) & 3);
			sSize = mpcGrid->GetPropTable()->Get(uiProp)->asSizes[sSide.uiTurn];
			for (iGap = 1; (iGap <= SCREEN_FAR) && (iNear == 0); iGap++)
			{
				AddPlace(GetInFront(&sSide, sSize, iGap), sSide.uiTurn, mcRandom.Next(0, 9) - iGap * 10);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Over a conveyor, from the side of it that people don't walk along, and as far from other arms as there is.
//
//////////////////////////////////////////////////////////////////////////
void CRoomFurnisher::FindArmPlaces(uint16 uiProp)
{
	SFurnished*	psConveyor;
	SFurnished*	psOther;
	SFurnished	sBehind;	//The same, turned to where the arm is.
	SInt32Vec2	sSize;
	size		ui;
	size		uiOther;
	int32		iOther;
	int32		iFar;
	int32		iGap;

	for (ui = 0; ui < masThings.NumElements(); ui++)
	{
		psConveyor = masThings.Get(ui);
		if (psConveyor->uiProp != PR_Conveyor)
		{
			continue;
		}
		iOther = 6 * PATTERN_SIZE;
		for (uiOther = 0; uiOther < masThings.NumElements(); uiOther++)
		{
			psOther = masThings.Get(uiOther);
			iFar = abs(psOther->sCorner.x - psConveyor->sCorner.x) + abs(psOther->sCorner.y - psConveyor->sCorner.y);
			iOther = ((psOther->uiProp == uiProp) && (iFar < iOther)) ? iFar : iOther;
		}
		if (iOther < 2 * PATTERN_SIZE)
		{
			continue;
		}
		sBehind = *psConveyor;
		sBehind.uiTurn = (uint8)GetOppositeSide((ECitySide)psConveyor->uiTurn);
		sSize = mpcGrid->GetPropTable()->Get(uiProp)->asSizes[psConveyor->uiTurn];
		for (iGap = 0; iGap < ARM_GAPS; iGap++)
		{
			AddPlace(GetInFront(&sBehind, sSize, iGap), psConveyor->uiTurn, iOther + mcRandom.Next(0, WORTH_BY_CHANCE - 1) - iGap * 4);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Out in the room along a kitchen's sink and the cooker and fridge that are in a line with it, turned as they are: before the middle of
// them if there's room, with a walkway between that's no wider than it has to be for the thing to be all in a game cell.  Nowhere if
// there's no sink.
//
//////////////////////////////////////////////////////////////////////////
void CRoomFurnisher::FindKitchenPlaces(uint16 uiProp)
{
	SFurnished*	psSink;
	SFurnished*	psThing;
	SInt32Vec2	sAlong;
	SInt32Vec2	sSize;
	size		ui;
	int32		iFrom;		//The ends of the three along the wall from the sink's middle, in half fine cells.
	int32		iTo;
	int32		iAt;
	int32		iBack;		//How far it's from the sink's wall.
	int32		iMiddle;
	int32		iGap;
	int32		i;

	psSink = FindLast(PR_KitchenSink);
	if (psSink == NULL)
	{
		return;
	}
	sAlong = GetSideAlong(psSink->uiTurn);
	iFrom = 0;
	iTo = 0;
	for (ui = 0; ui < masThings.NumElements(); ui++)
	{
		psThing = masThings.Get(ui);
		if (((psThing->uiProp != PR_Cooker) && (psThing->uiProp != PR_Fridge)) || (psThing->uiTurn != psSink->uiTurn))
		{
			continue;
		}
		iAt = (psThing->sCorner.x * 2 + psThing->sSize.x - psSink->sCorner.x * 2 - psSink->sSize.x) * sAlong.x + (psThing->sCorner.y * 2 + psThing->sSize.y - psSink->sCorner.y * 2 - psSink->sSize.y) * sAlong.y;
		iBack = abs((psThing->sCorner.x - psSink->sCorner.x) * sAlong.y) + abs((psThing->sCorner.y - psSink->sCorner.y) * sAlong.x);
		if ((abs(iAt) <= KITCHEN_LONG * 2) && (iBack < WALK_BY))
		{
			iFrom = Lesser(iFrom, iAt);
			iTo = Greater(iTo, iAt);
		}
	}
	iMiddle = (iFrom + iTo + KITCHEN_LONG * 4) / 4 - KITCHEN_LONG;
	sSize = mpcGrid->GetPropTable()->Get(uiProp)->asSizes[psSink->uiTurn];
	for (iGap = WALK_BY; iGap <= PATTERN_SIZE; iGap++)
	{
		for (i = -PATTERN_SIZE / 2; i <= PATTERN_SIZE / 2; i++)
		{
			AddPlace(GetInFront(psSink, sSize, iGap, iMiddle + i), psSink->uiTurn, -abs(i) * 2 - (iGap - WALK_BY) * 3);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A table that's sat or stood round is no nearer another than with a whole game cell between them, or their chairs would be in each other's way.
//
//////////////////////////////////////////////////////////////////////////
bool CRoomFurnisher::IsTooNearTable(uint16 uiProp, int32 x, int32 y)
{
	SFurnished*	psOther;
	size		ui;

	if ((uiProp != PR_CardTable) && (uiProp != PR_RouletteTable))
	{
		return false;
	}
	for (ui = 0; ui < masThings.NumElements(); ui++)
	{
		psOther = masThings.Get(ui);
		if (((psOther->uiProp == PR_CardTable) || (psOther->uiProp == PR_RouletteTable)) && (Greater(abs((psOther->sCorner.x >> PATTERN_SHIFT) - x), abs((psOther->sCorner.y >> PATTERN_SHIFT) - y)) < 2))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// How good a place in the room's middle is for one of several that share it out: as far as it can be from the walls and twice as far from
// the others.
//
//////////////////////////////////////////////////////////////////////////
int32 CRoomFurnisher::GetSpreadWorth(uint16 uiProp, int32 x, int32 y)
{
	SFurnished*	psOther;
	SInt32Vec2	sStep;
	size		ui;
	int32		iLeast;
	int32		iSide;
	int32		i;

	iLeast = PATTERN_SIZE * CITY_CELLS_IN_KILOMETRE;
	for (iSide = 0; iSide < CS_Max; iSide++)
	{
		sStep = GetSideStep((ECitySide)iSide);
		for (i = 1; mcFloor.IsInRoom(x + sStep.x * i, y + sStep.y * i); i++)
		{
		}
		iLeast = Lesser(iLeast, i * 2);
	}
	for (ui = 0; ui < masThings.NumElements(); ui++)
	{
		psOther = masThings.Get(ui);
		if (psOther->uiProp == uiProp)
		{
			iLeast = Lesser(iLeast, abs((psOther->sCorner.x >> PATTERN_SHIFT) - x) + abs((psOther->sCorner.y >> PATTERN_SHIFT) - y));
		}
	}
	return iLeast * 20 + mcRandom.Next(0, 9);
}
