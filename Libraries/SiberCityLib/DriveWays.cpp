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
#include "CityUnits.h"


#define DRIVE_STANDS		(2 * TRAFFIC_CELL)	//From a junction to the middle of the longest that waits at it, at least.
#define DRIVE_PAVEMENT		4					//Game cells of pavement that are driven over, at most.
#define DRIVE_PASSES		(9 * TRAFFIC_CELL / 4)	//How far past a bay it goes to back into it.
#define DRIVE_ROUND			TRAFFIC_CELL		//How far from a corner it begins to turn,
#define DRIVE_ROUND_LESS	(TRAFFIC_CELL / 2)	//and where there's something this far inside it.
#define DRIVE_INSIDE		(TRAFFIC_CELL * 3 / 4)
#define DRIVE_OUT_BY		(9 * TRAFFIC_CELL)	//Farther than where any lane of a road goes out of the city is from a place that's outside it there.
#define DRIVE_BACK_MOST		10					//Game cells that something backs in from the road, at most.
#define DRIVE_TICKS_OFF		20					//Ticks for each game cell off the road,
#define DRIVE_TICKS_BAY		80					//and to come out or go in.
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
	mauiFirstOf.Init();
	mauiNextOf.Init();
	mcGround.Init(this);
	mcRoutes.Init(this);
	mcFeet.Init(this);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CDriveWays::Kill(void)
{
	mcFeet.Kill();
	mcRoutes.Kill();
	mcGround.Kill();
	mauiNextOf.Kill();
	mauiFirstOf.Kill();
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
	uint16							uiNone;
	uint16							ui;
	bool							bFound;

	Kill();
	Init();
	mpcCity = pcCity;
	mpcTraffic = pcTraffic;
	mpcPaths = pcPaths;
	mcGround.Make();
	uiNone = CITY_NONE;
	for (ui = 0; ui < pcTraffic->GetNetwork()->NumLanes(); ui++)
	{
		mauiFirstOf.Add(&uiNone);
	}
	pasPlaces = pcCity->GetGrid()->GetParking();
	for (ui = 0; ui < pasPlaces->NumElements(); ui++)
	{
		memset(&sEnd, 0, sizeof(SDriveEnd));
		psPlace = pasPlaces->Get(ui);
		if (psPlace->uiKeptFor == PARKING_OUTSIDE)
		{
			bFound = FindOutside(psPlace, &sEnd);
		}
		else
		{
			bFound = (psPlace->uiKeptFor == PARKING_IN_ROAD) ? FindInRoad(psPlace, &sEnd) : (FindKerbLane(psPlace, &sEnd) || FindWays(ui, &sEnd));
			sEnd.uiFromLane = sEnd.uiLane;
			sEnd.iFromAlong = sEnd.iAlong;
		}
		if (!bFound)
		{
			sEnd.uiLane = CITY_NONE;
		}
		AddEnd(&sEnd);
	}
	mcFeet.Make();
}


//////////////////////////////////////////////////////////////////////////
//
// The next place's.
//
//////////////////////////////////////////////////////////////////////////
void CDriveWays::AddEnd(SDriveEnd* psEnd)
{
	uint16	uiPlace;
	uint16	uiNext;

	uiPlace = (uint16)masEnds.NumElements();
	masEnds.Add(psEnd);
	uiNext = CITY_NONE;
	if ((psEnd->uiLane != CITY_NONE) && !psEnd->bInRoad && !psEnd->bOutside)
	{
		uiNext = *mauiFirstOf.Get(psEnd->uiLane);
		*mauiFirstOf.Get(psEnd->uiLane) = uiPlace;
	}
	mauiNextOf.Add(&uiNext);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
size CDriveWays::NumEnds(void) const { return masEnds.NumElements(); }
SDriveEnd* CDriveWays::GetEnd(size uiPlace) { return masEnds.Get(uiPlace); }


//////////////////////////////////////////////////////////////////////////
//
// Whether there's no place to park between two places along a lane, nor a way out to it.  Those in the road don't count.
//
//////////////////////////////////////////////////////////////////////////
bool CDriveWays::IsKerbFree(uint16 uiLane, int32 iFrom, int32 iTo)
{
	SDriveEnd*	psEnd;
	uint16		ui;

	for (ui = *mauiFirstOf.Get(uiLane); ui != CITY_NONE; ui = *mauiNextOf.Get(ui))
	{
		psEnd = masEnds.Get(ui);
		if ((psEnd->iAlong > iFrom) && (psEnd->iAlong < iTo))
		{
			return false;
		}
	}
	return true;
}
bool CDriveWays::IsReached(uint16 uiPlace) { return masEnds.Get(uiPlace)->uiLane != CITY_NONE; }
CCity* CDriveWays::GetCity(void) { return mpcCity; }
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
	if (!mcGround.IsRoom(psPlace->uiX, psPlace->uiY) || !mcGround.IsRoom(sTail.x, sTail.y) || !FindKerbLane(psPlace, psEnd))
	{
		return false;
	}
	psEnd->bInRoad = true;
	return (psEnd->iAside >= DRIVE_STAND_ASIDE) && (psEnd->iAlong >= DRIVE_STAND_FROM) && IsKerbFree(psEnd->uiLane, psEnd->iAlong - DRIVE_STAND_AFTER, psEnd->iAlong + DRIVE_STAND_BEFORE);
}


//////////////////////////////////////////////////////////////////////////
//
// Which lane is the nearer to somewhere, of the one there is already and another.
//
//////////////////////////////////////////////////////////////////////////
static void KeepNearer(SInt32Vec2 sEnd, SInt32Vec2 sMiddle, uint16 uiLane, uint16* puiBest, int32* piBest)
{
	int32	iFar;

	iFar = abs(sEnd.x - sMiddle.x) + abs(sEnd.y - sMiddle.y);
	if (iFar < *piBest)
	{
		*piBest = iFar;
		*puiBest = uiLane;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The lanes by the pavement that go out of the city and come into it where a place outside is.  False if there aren't both.
//
//////////////////////////////////////////////////////////////////////////
bool CDriveWays::FindOutside(SParkingPlace* psPlace, SDriveEnd* psEnd)
{
	STrafficLane*	psLane;
	SInt32Vec2		sStep;
	SInt32Vec2		sMiddle;
	uint16			ui;
	int32			iOut;
	int32			iIn;

	psEnd->bOutside = true;
	psEnd->uiLane = CITY_NONE;
	psEnd->uiFromLane = CITY_NONE;
	sMiddle.Init(psPlace->uiX * TRAFFIC_CELL + TRAFFIC_CELL / 2, psPlace->uiY * TRAFFIC_CELL + TRAFFIC_CELL / 2);
	sStep = GetSideStep((ECitySide)psPlace->uiFacing);
	iOut = DRIVE_OUT_BY;
	iIn = DRIVE_OUT_BY;
	for (ui = 0; ui < mpcTraffic->GetNetwork()->NumLanes(); ui++)
	{
		psLane = mpcTraffic->GetNetwork()->GetLane(ui);
		if ((psLane->uiRoad != TR_Street) || (psLane->uiLane != 0))
		{
			continue;
		}
		if ((psLane->uiTo == CITY_NONE) && (psLane->uiSide == psPlace->uiFacing))
		{
			KeepNearer(SInt32Vec2(psLane->sStart.x + sStep.x * psLane->iLength, psLane->sStart.y + sStep.y * psLane->iLength), sMiddle, ui, &psEnd->uiLane, &iOut);
		}
		if ((psLane->uiFrom == CITY_NONE) && (psLane->uiSide == GetOppositeSide(psPlace->uiFacing)))
		{
			KeepNearer(SInt32Vec2(psLane->sStart.x, psLane->sStart.y), sMiddle, ui, &psEnd->uiFromLane, &iIn);
		}
	}
	if ((psEnd->uiLane == CITY_NONE) || (psEnd->uiFromLane == CITY_NONE))
	{
		return false;
	}
	psEnd->iAlong = mpcTraffic->GetNetwork()->GetLane(psEnd->uiLane)->iLength;
	return true;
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
	if (!mcGround.IsDriven(sCell))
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
		uiSide = mcGround.PickSide(sCell, uiAlong, psWalk->iCells == 0);
		if (uiSide != uiAlong)
		{
			//The corner's where the two lines cross.
			psWalk->bStraight = false;
			iMiddle = mcGround.FindMiddle(sCell, uiSide);
			sStep = GetSideStep(GetSideAfter(uiSide));
			sLine.x = IsAlongX(uiSide) ? sLine.x : sCell.x * TRAFFIC_CELL + TRAFFIC_CELL / 2 + sStep.x * iMiddle;
			sLine.y = IsAlongX(uiSide) ? sCell.y * TRAFFIC_CELL + TRAFFIC_CELL / 2 + sStep.y * iMiddle : sLine.y;
			AddPoint(psDest, sLine);
			uiAlong = uiSide;
		}
		psWalk->iCells++;
		psWalk->iPavement += mcGround.IsPavement(sCell) ? 1 : 0;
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
		psWay->aiRound[i] = mcGround.IsRoom((sAt.x + sInside.x * DRIVE_INSIDE) / TRAFFIC_CELL, (sAt.y + sInside.y * DRIVE_INSIDE) / TRAFFIC_CELL) ? DRIVE_ROUND : DRIVE_ROUND_LESS;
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
			if (!mcGround.IsDriven(sPast) || mcGround.IsPavement(sPast))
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
// What its parts work with.
//
//////////////////////////////////////////////////////////////////////////
CCityTraffic* CDriveWays::GetTraffic(void) { return mpcTraffic; }
CFootPaths* CDriveWays::GetPaths(void) { return mpcPaths; }


//////////////////////////////////////////////////////////////////////////
//
// Its parts.
//
//////////////////////////////////////////////////////////////////////////
CDriveGround* CDriveWays::GetGround(void) { return &mcGround; }
CDriveRoutes* CDriveWays::GetRoutes(void) { return &mcRoutes; }
CDriveFeet* CDriveWays::GetFeet(void) { return &mcFeet; }


