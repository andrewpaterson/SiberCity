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
#include "BuildingCrossings.h"
#include "WayRooms.h"
#include "CityUnits.h"


#define STRAIGHT_FAR	24	//Game cells: the longest line that a way along the streets is straightened to.
#define LANE_ON_STAIR	64	//How far to each side there's room on a flight,
#define LANE_ON_WALKWAY	96	//and on a walkway.


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CWayRooms::Init(void)
{
	mpcPaths = NULL;
	mpcWays = NULL;
	mpcRoutes = NULL;
	mpcTraffic = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CWayRooms::Make(CFootPaths* pcPaths, CIndoorWays* pcWays, CCityRoutes* pcRoutes, CCityTraffic* pcTraffic)
{
	mpcPaths = pcPaths;
	mpcWays = pcWays;
	mpcRoutes = pcRoutes;
	mpcTraffic = pcTraffic;
}


//////////////////////////////////////////////////////////////////////////
//
// How many steps the leg that they're on has, and where one of them is.  Of a walkway it's each game cell that they come to in turn.
//
//////////////////////////////////////////////////////////////////////////
size CWayRooms::NumSteps(SCityWalker* psWalker)
{
	switch (psWalker->uiLeg)
	{
	case WK_Indoors:
		return psWalker->asIndoors.NumElements();
	case WK_Over:
		return (size)GetCrossingWidth(&mpcRoutes->GetCrossing(psWalker->GetLeg()->uiCrossing)->sCrossing) - 1;
	default:
		return psWalker->asWay.NumElements();
	}
}
SInt32Vec3 CWayRooms::GetStepSpot(SCityWalker* psWalker, size uiStep)
{
	SIndoorStep*	psStep;

	switch (psWalker->uiLeg)
	{
	case WK_Indoors:
		psStep = psWalker->asIndoors.Get(uiStep);
		return GetFineMiddle(psStep->sPlace, mpcWays->GetFloorHeight(psStep->sPlace, psStep->iStorey) - (psStep->bHead ? WALK_UNITS : 0));	//Its last step is under the floor.
	case WK_Over:
		return mpcRoutes->GetSpotOver(psWalker->GetLeg()->uiCrossing, psWalker->GetLeg()->bBack ? (int32)(NumSteps(psWalker) - uiStep) : (int32)uiStep + 1);
	default:
		return GetStreetSpot(psWalker, uiStep);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The fine cell of a game cell that their line goes by.  It's near the middle, as they keep to one side of it.
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec2 CWayRooms::GetMiddle(SCityWalker* psWalker)
{
	return SInt32Vec2(PATTERN_SIZE / 2 - (psWalker->sKeep.x & 1), PATTERN_SIZE / 2 - (psWalker->sKeep.y & 1));
}
SInt32Vec3 CWayRooms::GetStreetSpot(SCityWalker* psWalker, size uiStep) { return mpcPaths->GetRoom()->GetSpot(*psWalker->asWay.Get(uiStep), GetMiddle(psWalker)); }


//////////////////////////////////////////////////////////////////////////
//
// Takes out the game cells of a way that it can go straight by.  Those of a crossing, and the ones before and after it, are
// stopped at and told to the traffic, so they stay.
//
//////////////////////////////////////////////////////////////////////////
void CWayRooms::Straighten(SCityWalker* psWalker)
{
	CArrayTemplate<SInt32Vec2>*	pasWay;
	SInt32Vec3					sSpot;
	SInt32Vec2					sKeep;
	SInt32Vec2					sFrom;
	SInt32Vec2					sTo;
	size						uiAt;
	size						uiFar;
	size						uiKept;
	size						uiNum;

	pasWay = &psWalker->asWay;
	sKeep = GetMiddle(psWalker);
	uiNum = pasWay->NumElements();
	uiKept = 0;
	for (uiAt = 0; uiAt < uiNum; uiAt = uiFar)
	{
		*pasWay->Get(uiKept) = *pasWay->Get(uiAt);
		uiKept++;
		uiFar = uiAt + 1;
		if (IsInTraffic(*pasWay->Get(uiAt)))
		{
			continue;
		}
		sSpot = mpcPaths->GetRoom()->GetSpot(*pasWay->Get(uiAt), sKeep);
		sFrom = GetWalkFine(sSpot);
		while ((uiFar + 1 < uiNum) && (uiFar - uiAt < STRAIGHT_FAR))
		{
			sSpot = mpcPaths->GetRoom()->GetSpot(*pasWay->Get(uiFar + 1), sKeep);
			sTo = GetWalkFine(sSpot);
			if (IsInTraffic(*pasWay->Get(uiFar + 1)) || !mpcPaths->GetRoom()->IsStraight(sFrom, sTo))
			{
				break;
			}
			uiFar++;
		}
	}
	pasWay->RemoveRange(uiKept, uiNum);
}


//////////////////////////////////////////////////////////////////////////
//
// How much room there is all along the leg that they're on, from where they are.
//
//////////////////////////////////////////////////////////////////////////
void CWayRooms::Find(SCityWalker* psWalker)
{
	SInt32Vec3	sFrom;
	SInt32Vec3	sTo;
	size		uiSteps;
	size		ui;
	bool		bIndoors;

	psWalker->asRoom.ReInit();
	bIndoors = psWalker->uiLeg == WK_Indoors;
	uiSteps = NumSteps(psWalker);
	sFrom = psWalker->GetLine();
	for (ui = psWalker->uiStep; ui < uiSteps; ui++)
	{
		sTo = GetStepSpot(psWalker, ui);
		sFrom = (bIndoors && psWalker->asIndoors.Get(ui)->bLift) ? sTo : sFrom;
		Add(psWalker, sFrom, sTo, (uint16)ui, bIndoors ? psWalker->asIndoors.Get(ui)->iStorey : 0, GetKnown(psWalker, ui));
		sFrom = sTo;
	}
	psWalker->uiRoom = GetLastOf(psWalker, psWalker->uiStep);
}


//////////////////////////////////////////////////////////////////////////
//
// How much there is to each side on the way to a step, or -1 if it's to be looked for.
//
//////////////////////////////////////////////////////////////////////////
int32 CWayRooms::GetKnown(SCityWalker* psWalker, size uiStep)
{
	SIndoorStep*	psStep;
	int32			iFrom;

	if (psWalker->uiLeg == WK_Over)
	{
		return LANE_ON_WALKWAY;
	}
	if (psWalker->uiLeg == WK_Street)
	{
		return mpcPaths->GetRoom()->IsRoad(psWalker->asWay.Get(uiStep)->x, psWalker->asWay.Get(uiStep)->y) ? LANE_ON_WALKWAY : -1;
	}
	psStep = psWalker->asIndoors.Get(uiStep);
	if (psStep->bLift)
	{
		return 0;
	}
	iFrom = (uiStep > 0) ? psWalker->asIndoors.Get(uiStep - 1)->iStorey : psWalker->iStorey;
	return (psStep->iStorey != iFrom) ? LANE_ON_STAIR : -1;
}


//////////////////////////////////////////////////////////////////////////
//
// Along one line, its end the last.  iKnown is how much there is to each side, if it isn't to be looked for.  It's looked for in every
// fine cell since the place before, as a doorway's no thicker than one.
//
//////////////////////////////////////////////////////////////////////////
void CWayRooms::Add(SCityWalker* psWalker, SInt32Vec3 sFrom, SInt32Vec3 sTo, uint16 uiStep, int32 iStorey, int32 iKnown)
{
	SWayRoom*	psRoom;
	SInt32Vec3	sAt;
	SInt32Vec2	sLeft;
	int32		iFar;
	int32		iBack;
	int32		iMore;

	iFar = GetWalkFar(sTo, sFrom);
	sLeft = GetLeftTo(psWalker, sFrom, sTo, uiStep);
	iBack = (iFar > 0) ? (iFar - 1) / PASS_ROOM_FAR * PASS_ROOM_FAR : 0;
	for (; iBack >= 0; iBack -= PASS_ROOM_FAR)
	{
		psRoom = psWalker->asRoom.Add();
		psRoom->sPlace = sTo;
		if (iBack > 0)
		{
			psRoom->sPlace.Init(sTo.x + (sFrom.x - sTo.x) * iBack / iFar, sTo.y + (sFrom.y - sTo.y) * iBack / iFar, sTo.z + (sFrom.z - sTo.z) * iBack / iFar);
		}
		psRoom->uiStep = uiStep;
		psRoom->iRoad = PASS_ROAD_UNKNOWN;
		psRoom->iLeft = (int16)iKnown;
		psRoom->iRight = (int16)iKnown;
		if (iKnown < 0)
		{
			psRoom->iLeft = PASS_ROOM_MOST;
			psRoom->iRight = PASS_ROOM_MOST;
			for (iMore = iBack; iMore <= Lesser(iBack + PASS_ROOM_FAR - WALK_UNITS, iFar); iMore += WALK_UNITS)
			{
				sAt = sTo;
				if (iMore > 0)
				{
					sAt.Init(sTo.x + (sFrom.x - sTo.x) * iMore / iFar, sTo.y + (sFrom.y - sTo.y) * iMore / iFar, sTo.z + (sFrom.z - sTo.z) * iMore / iFar);
				}
				Narrow(psWalker, psRoom, sAt, sLeft, iStorey);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// No more room is left than there is at a place on the line.  If something stands on the line itself there's only room to one side of it, the
// nearer, and as much less than none to the other: whoever comes by goes round it.  Indoors nothing does, as their way was found among the furniture.
//
//////////////////////////////////////////////////////////////////////////
void CWayRooms::Narrow(SCityWalker* psWalker, SWayRoom* psRoom, SInt32Vec3 sPlace, SInt32Vec2 sLeft, int32 iStorey)
{
	int32	iOff;
	int32	iFar;
	int32	iLeft;
	int32	iRight;

	iOff = 0;
	for (iFar = PASS_LANE_STEP; (psWalker->uiLeg == WK_Street) && (iOff == 0) && (iFar < PASS_ROOM_MOST) && !IsRoomAt(psWalker, sPlace, iStorey); iFar += PASS_LANE_STEP)
	{
		iOff = IsRoomAt(psWalker, GetPassBeside(sPlace, sLeft, iFar), iStorey) ? iFar : iOff;
		iOff = ((iOff == 0) && IsRoomAt(psWalker, GetPassBeside(sPlace, sLeft, -iFar), iStorey)) ? -iFar : iOff;
	}
	iLeft = (iOff < 0) ? iOff : iOff + GetBeside(psWalker, GetPassBeside(sPlace, sLeft, iOff), sLeft, iStorey, 1);
	iRight = (iOff > 0) ? -iOff : GetBeside(psWalker, GetPassBeside(sPlace, sLeft, iOff), sLeft, iStorey, -1) - iOff;
	iLeft = Lesser(iLeft, (int32)psRoom->iLeft);
	iRight = Lesser(iRight, (int32)psRoom->iRight);
	if (iLeft + iRight >= 0)
	{
		psRoom->iLeft = (int16)iLeft;
		psRoom->iRight = (int16)iRight;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// To the left if iSide is 1, or the right if it's -1.
//
//////////////////////////////////////////////////////////////////////////
int32 CWayRooms::GetBeside(SCityWalker* psWalker, SInt32Vec3 sPlace, SInt32Vec2 sLeft, int32 iStorey, int32 iSide)
{
	int32	iFar;

	iFar = PASS_LANE_STEP;
	while ((iFar <= PASS_ROOM_MOST) && IsRoomAt(psWalker, GetPassBeside(sPlace, sLeft, iFar * iSide), iStorey))
	{
		iFar += PASS_LANE_STEP;
	}
	return iFar - PASS_LANE_STEP;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether they could stand there, on the pavement or on the floor.
//
//////////////////////////////////////////////////////////////////////////
bool CWayRooms::IsRoomAt(SCityWalker* psWalker, SInt32Vec3 sPlace, int32 iStorey)
{
	SInt32Vec2	sFine;

	sFine = GetWalkFine(sPlace);
	return ((iStorey == 0) && mpcPaths->GetRoom()->CanStand(sFine)) || ((psWalker->uiLeg == WK_Indoors) && mpcWays->GetFloors()->CanStand(MakeCityPlace(sFine, iStorey)));
}


//////////////////////////////////////////////////////////////////////////
//
// Whether they'd be in a wall as far to the side of a place on their line as sAside is, and not on the line: that's not looked for where how much
// room there is is known.  How far they are to the side doesn't turn a corner with them, so there it may be the way that the wall is.
//
//////////////////////////////////////////////////////////////////////////
bool CWayRooms::IsInWall(SCityWalker* psWalker, SInt32Vec3 sLine, SInt32Vec2 sAside)
{
	int32	iStorey;

	if (((sAside.x == 0) && (sAside.y == 0)) || ((psWalker->uiLeg != WK_Street) && (psWalker->uiLeg != WK_Indoors)) || ((size)psWalker->uiStep >= NumSteps(psWalker)) || (GetKnown(psWalker, psWalker->uiStep) >= 0))
	{
		return false;
	}
	iStorey = (psWalker->uiLeg == WK_Indoors) ? psWalker->iStorey : 0;
	return !IsRoomAt(psWalker, SInt32Vec3(sLine.x + sAside.x, sLine.y + sAside.y, sLine.z), iStorey) && IsRoomAt(psWalker, sLine, iStorey);
}


//////////////////////////////////////////////////////////////////////////
//
// The last of the places that are on a step.
//
//////////////////////////////////////////////////////////////////////////
uint16 CWayRooms::GetLastOf(SCityWalker* psWalker, uint16 uiStep)
{
	size	ui;

	ui = (psWalker->uiRoom < psWalker->asRoom.NumElements()) ? psWalker->uiRoom : psWalker->asRoom.NumElements();
	while ((ui > 0) && (psWalker->asRoom.Get(ui - 1)->uiStep > uiStep))
	{
		ui--;
	}
	while ((ui < psWalker->asRoom.NumElements()) && (psWalker->asRoom.Get(ui)->uiStep <= uiStep))
	{
		ui++;
	}
	return (uint16)((ui > 0) ? ui - 1 : 0);
}


//////////////////////////////////////////////////////////////////////////
//
// The first of the places that's ahead of them.
//
//////////////////////////////////////////////////////////////////////////
size CWayRooms::GetNow(SCityWalker* psWalker)
{
	SInt32Vec3	sLine;
	int32		iFar;

	sLine = psWalker->GetLine();
	iFar = GetWalkFar(psWalker->sNext, sLine);
	return (size)Greater((int32)psWalker->uiRoom - ((iFar > 0) ? (iFar - 1) / PASS_ROOM_FAR : 0), 0);
}


//////////////////////////////////////////////////////////////////////////
//
// To the left of the way at a place along it, 256 long.
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec2 CWayRooms::GetLeftAt(SCityWalker* psWalker, size uiRoom)
{
	SInt32Vec3	sFrom;

	sFrom = (uiRoom > 0) ? psWalker->asRoom.Get(uiRoom - 1)->sPlace : psWalker->GetLine();
	return GetLeftTo(psWalker, sFrom, psWalker->asRoom.Get(uiRoom)->sPlace, psWalker->asRoom.Get(uiRoom)->uiStep);
}


//////////////////////////////////////////////////////////////////////////
//
// The same from one place to another.  Whoever's there already, as they are who come into sight at a kerb, has the next step before them.
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec2 CWayRooms::GetLeftTo(SCityWalker* psWalker, SInt32Vec3 sFrom, SInt32Vec3 sTo, size uiStep)
{
	if ((GetWalkFar(sFrom, sTo) == 0) && (psWalker->uiLeg == WK_Street) && (uiStep + 1 < psWalker->asWay.NumElements()))
	{
		sTo = GetStreetSpot(psWalker, uiStep + 1);
	}
	return GetPassLeft(sFrom, sTo);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether vehicles drive there, be it a crossing or not.
//
//////////////////////////////////////////////////////////////////////////
bool CWayRooms::IsInTraffic(SInt32Vec2 sCell) { return (mpcTraffic != NULL) && (mpcTraffic->GetNetwork()->IsOnCrossing(sCell) || mpcPaths->GetRoom()->IsRoad(sCell.x, sCell.y)); }
