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
#include "BuildingPlan.h"
#include "CityGrid.h"
#include "FineKind.h"
#include "FireEscapes.h"
#include "FootPaths.h"
#include "IndoorWays.h"
#include "TableRows.h"


#define ESCAPE_ACROSS	224		//Fine cells each way that a way out from its foot is looked for in.
#define PLATFORM_LOWER	WALK_UNITS	//How far under the floor inside a platform's top is.
#define ESCAPE_STOREY	24		//Fine cells that a storey of one is as good as.

//Fine cells along the wall from the left of it, as it's seen from the street,
#define FLIGHT_FOOT		0.6f	//where a flight starts,
#define FLIGHT_HEAD		7.6f	//where it ends,
#define LADDER_ALONG	5.0f	//and where the ladder is;
//and out from the wall,
#define BY_WALL_OUT		1.0f	//along the platform, past the doors,
#define FLIGHT_OUT		3.0f	//on a flight,
#define LADDER_OUT		3.4f	//and up the ladder.


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CFireEscapes::Init(void)
{
	mpcGrid = NULL;
	mpcWays = NULL;
	mpcPaths = NULL;
	masEscapes.Init();
	masOut.Init();
	msCorner.Init(0, 0);
	maiFrom.Init();
	masQueue.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CFireEscapes::Kill(void)
{
	masQueue.Kill();
	maiFrom.Kill();
	masOut.Kill();
	masEscapes.Kill();
	mpcPaths = NULL;
	mpcWays = NULL;
	mpcGrid = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// All of a city's, by their lowest flights.  What it's given outlives it.
//
//////////////////////////////////////////////////////////////////////////
void CFireEscapes::Make(CCityGrid* pcGrid, CIndoorWays* pcWays, CFootPaths* pcPaths)
{
	SCityProp*	psProp;
	size		uiProps;
	int32		x;
	int32		y;

	Kill();
	Init();
	mpcGrid = pcGrid;
	mpcWays = pcWays;
	mpcPaths = pcPaths;
	for (y = 0; y < pcGrid->GetDepth(); y++)
	{
		for (x = 0; x < pcGrid->GetWidth(); x++)
		{
			for (uiProps = pcGrid->GetProps(x, y, &psProp); uiProps > 0; uiProps--, psProp++)
			{
				if (psProp->uiProp == PR_FireEscapeFoot)
				{
					Add(x, y, (ECitySide)GetPropTurn(psProp));
				}
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Only if its foot can be walked away from.
//
//////////////////////////////////////////////////////////////////////////
void CFireEscapes::Add(int32 x, int32 y, ECitySide eWall)
{
	SFireEscape	sEscape;
	SPlace		sInside;
	SInt32Vec2	sWall;
	int32		iStorey;

	sEscape.sCell = GetBeside(x, y, eWall);
	sEscape.eSide = GetOppositeSide(eWall);
	sEscape.uiDoors = 0;
	sEscape.uiLot = CITY_NONE;
	if (!mpcGrid->IsInside(sEscape.sCell.x, sEscape.sCell.y))
	{
		return;
	}
	sEscape.uiLot = mpcWays->GetLotOf(MakeCellPlace(sEscape.sCell));
	sWall = GetBesideWall(sEscape.sCell, sEscape.eSide, 0);
	for (iStorey = 1; (mpcGrid->GetStoreyLevel(sEscape.sCell.x, sEscape.sCell.y, iStorey) < mpcGrid->GetLevels(sEscape.sCell.x, sEscape.sCell.y)) && (iStorey < 32); iStorey++)
	{
		sInside = MakeCityPlace(GetBesideWall(sEscape.sCell, sEscape.eSide, -2), iStorey);
		if ((mpcGrid->GetPatternKind(sWall.x, sWall.y, mpcGrid->GetStoreyHeight(sEscape.sCell.x, sEscape.sCell.y, iStorey) + PROP_FOOT) == FK_Door) && (mpcWays->GetRoomAt(sInside) != CITY_NONE) && mpcWays->GetFloors()->CanStand(sInside))
		{
			sEscape.uiDoors |= 1u << iStorey;
		}
	}
	if (FindWayOut(&sEscape, GetFlightFoot(sEscape.sCell, sEscape.eSide)))
	{
		masEscapes.Add(&sEscape);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// From a flight's foot over whatever ground there is to the nearest place that people walk on.  False if it's shut in.
//
//////////////////////////////////////////////////////////////////////////
bool CFireEscapes::FindWayOut(SFireEscape* psEscape, SInt32Vec2 sFoot)
{
	SInt32Vec2	sAt;
	SInt32Vec2	sStep;
	SInt32Vec2	sNext;
	size		ui;
	int32		iSide;
	int32		iNext;

	msCorner.Init(sFoot.x - ESCAPE_ACROSS / 2, sFoot.y - ESCAPE_ACROSS / 2);
	maiFrom.ReInit();
	maiFrom.AddNum(ESCAPE_ACROSS * ESCAPE_ACROSS);
	for (ui = 0; ui < maiFrom.NumElements(); ui++)
	{
		*maiFrom.Get(ui) = -1;
	}
	masQueue.ReInit();
	masQueue.Add(&sFoot);
	*maiFrom.Get(FindIndex(sFoot)) = FindIndex(sFoot);
	for (ui = 0; ui < masQueue.NumElements(); ui++)
	{
		sAt = *masQueue.Get(ui);
		if (mpcPaths->GetRoom()->CanStand(sAt) && !mpcPaths->GetRoom()->IsRoad(sAt.x >> PATTERN_SHIFT, sAt.y >> PATTERN_SHIFT))
		{
			AddWayOut(psEscape, sAt);
			return true;
		}
		for (iSide = 0; iSide < CS_Max; iSide++)
		{
			sStep = GetSideStep((ECitySide)iSide);
			sNext.Init(sAt.x + sStep.x, sAt.y + sStep.y);
			iNext = FindIndex(sNext);
			if ((iNext >= 0) && (*maiFrom.Get(iNext) < 0) && CanStepTo(sAt, sNext))
			{
				*maiFrom.Get(iNext) = FindIndex(sAt);
				masQueue.Add(&sNext);
			}
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Back from where it ends, and then by as few of the places as it goes straight between.
//
//////////////////////////////////////////////////////////////////////////
void CFireEscapes::AddWayOut(SFireEscape* psEscape, SInt32Vec2 sEnd)
{
	CArrayTemplate<SInt32Vec2>	asBack;
	SInt32Vec2					sAt;
	size						ui;
	size						uiNext;
	int32						iAt;

	psEscape->sStreet = GetPlaceCell(MakeCityPlace(sEnd, 0));
	psEscape->uiFirst = (uint32)masOut.NumElements();
	asBack.Init();
	asBack.Add(&sEnd);
	for (iAt = FindIndex(sEnd); *maiFrom.Get(iAt) != iAt;)
	{
		iAt = *maiFrom.Get(iAt);
		sAt.Init(msCorner.x + iAt % ESCAPE_ACROSS, msCorner.y + iAt / ESCAPE_ACROSS);
		asBack.Add(&sAt);
	}
	for (ui = asBack.NumElements() - 1; ui > 0; ui = uiNext)
	{
		for (uiNext = 0; (uiNext + 1 < ui) && !IsStraight(*asBack.Get(ui), *asBack.Get(uiNext)); uiNext++)
		{
		}
		masOut.Add(asBack.Get(uiNext));
	}
	psEscape->uiPlaces = (uint32)masOut.NumElements() - psEscape->uiFirst;
	asBack.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Where a fine cell is in maiFrom, or -1 if it's too far off.
//
//////////////////////////////////////////////////////////////////////////
int32 CFireEscapes::FindIndex(SInt32Vec2 sFine)
{
	int32	x;
	int32	y;

	x = sFine.x - msCorner.x;
	y = sFine.y - msCorner.y;
	return ((x < 0) || (y < 0) || (x >= ESCAPE_ACROSS) || (y >= ESCAPE_ACROSS)) ? -1 : (y * ESCAPE_ACROSS + x);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether there's room for somebody in the second of two fine cells that are side by side, out of doors, and it's no more than a step up or down.
//
//////////////////////////////////////////////////////////////////////////
bool CFireEscapes::CanStepTo(SInt32Vec2 sFrom, SInt32Vec2 sTo)
{
	if (!mpcGrid->IsInside(sTo.x >> PATTERN_SHIFT, sTo.y >> PATTERN_SHIFT) || (mpcWays->GetRoomAt(MakeCityPlace(sTo, 0)) != CITY_NONE) || !(IsOnSteps(sTo) ? IsClearOnSteps(sTo) : mpcPaths->GetRoom()->IsClear(sTo.x, sTo.y)))
	{
		return false;
	}
	return abs(GetHigh(sFrom) - GetHigh(sTo)) <= WALK_STEP_HEIGHT * WALK_UNITS;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a fine cell is in a game cell that steps or a bank go up: whoever has come down gets up or down a bank with no steps too, as they must
// where it's to a yard's gate and its steps would be seen from behind.
//
//////////////////////////////////////////////////////////////////////////
bool CFireEscapes::IsOnSteps(SInt32Vec2 sFine)
{
	SCityProp*	psProp;
	size		uiProps;

	for (uiProps = mpcGrid->GetProps(sFine.x >> PATTERN_SHIFT, sFine.y >> PATTERN_SHIFT, &psProp); uiProps > 0; uiProps--, psProp++)
	{
		if (IsSteps(psProp->uiProp) || IsBank(psProp->uiProp))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// How high somebody's feet are at a fine cell, in WALK_UNITS: on the ground, or on the step that's there.
//
//////////////////////////////////////////////////////////////////////////
int32 CFireEscapes::GetHigh(SInt32Vec2 sFine)
{
	int32	iSurface;
	int32	iHigh;
	int32	iTop;

	iSurface = mpcPaths->GetRoom()->GetSurface(sFine.x, sFine.y);
	if (!IsOnSteps(sFine))
	{
		return iSurface;
	}
	iHigh = (iSurface + WALK_UNITS / 2) / WALK_UNITS;
	for (iTop = iHigh + DOOR_HIGHEST; (iHigh < iTop) && IsFineKindSolid(mpcGrid->GetKind(sFine.x, sFine.y, iHigh)); iHigh++)
	{
	}
	return iHigh * WALK_UNITS;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether there's room for somebody on a step, as CFootRoom::IsClear finds it on the ground: the next step up is no more in the way than a kerb.
//
//////////////////////////////////////////////////////////////////////////
bool CFireEscapes::IsClearOnSteps(SInt32Vec2 sFine)
{
	static const int32	aaiPlaces[][2] = {{0, 0}, {1, 0}, {-1, 0}, {0, 1}, {0, -1}};
	size				ui;
	int32				iFeet;

	iFeet = GetHigh(sFine) / WALK_UNITS;
	for (ui = 0; ui < NUM_ROWS(aaiPlaces); ui++)
	{
		if (mpcGrid->HasSolid(sFine.x + aaiPlaces[ui][0], sFine.y + aaiPlaces[ui][1], iFeet + 1, PERSON_HEIGHT - 1))
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// So many of iSteps of the way from the middle of a fine cell to that of another that's iFar on: the nearest, whichever way that is.
//
//////////////////////////////////////////////////////////////////////////
static int32 GetPart(int32 iFar, int32 i, int32 iSteps) { return (iFar * i * 2 + iSteps + iSteps * 2 * ESCAPE_ACROSS) / (iSteps * 2) - ESCAPE_ACROSS; }


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CFireEscapes::IsStraight(SInt32Vec2 sFrom, SInt32Vec2 sTo)
{
	SInt32Vec2	sAt;
	SInt32Vec2	sNext;
	int32		iSteps;
	int32		i;

	iSteps = Greater(abs(sTo.x - sFrom.x), abs(sTo.y - sFrom.y)) * 4;
	sAt = sFrom;
	for (i = 1; i <= iSteps; i++)
	{
		sNext.Init(sFrom.x + GetPart(sTo.x - sFrom.x, i, iSteps), sFrom.y + GetPart(sTo.y - sFrom.y, i, iSteps));
		if (((sNext.x != sAt.x) || (sNext.y != sAt.y)) && (!CanStepTo(sAt, sNext) || IsOnSteps(sNext) || IsOnSteps(sAt)))
		{
			return false;		//Steps are gone down one at a time, so that feet are on each.
		}
		sAt = sNext;
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
size CFireEscapes::NumEscapes(void) const { return masEscapes.NumElements(); }
SFireEscape* CFireEscapes::Get(size uiEscape) { return masEscapes.Get(uiEscape); }
SPlace CFireEscapes::GetInside(size uiEscape, int32 iStorey) { return MakeCityPlace(GetBesideWall(Get(uiEscape)->sCell, Get(uiEscape)->eSide, -2), iStorey); }


//////////////////////////////////////////////////////////////////////////
//
// Which one's on that side of a game cell, or CITY_NONE.
//
//////////////////////////////////////////////////////////////////////////
uint16 CFireEscapes::Find(SInt32Vec2 sCell, ECitySide eSide)
{
	size	ui;

	for (ui = 0; ui < masEscapes.NumElements(); ui++)
	{
		if ((masEscapes.Get(ui)->sCell.x == sCell.x) && (masEscapes.Get(ui)->sCell.y == sCell.y) && (masEscapes.Get(ui)->eSide == eSide))
		{
			return (uint16)ui;
		}
	}
	return CITY_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether somebody who's there gets to its door on their storey without going through what's somebody else's.
//
//////////////////////////////////////////////////////////////////////////
bool CFireEscapes::CanUse(size uiEscape, SPlace sFrom)
{
	SFireEscape*	psEscape;
	uint16			uiOwn;
	uint16			uiRoom;
	uint16			uiDoors;
	int32			iStorey;

	psEscape = Get(uiEscape);
	iStorey = GetPlaceStorey(sFrom);
	if ((iStorey <= 0) || (iStorey >= 32) || ((psEscape->uiDoors & (1u << iStorey)) == 0) || (mpcWays->GetLotOf(sFrom) != psEscape->uiLot))
	{
		return false;
	}
	uiRoom = mpcWays->GetRoomAt(sFrom);
	uiOwn = (uiRoom != CITY_NONE) ? mpcWays->GetHomeOf(uiRoom) : (uint16)CITY_NONE;
	uiDoors = mpcWays->GetHomeOf(mpcWays->GetRoomAt(GetInside(uiEscape, iStorey)));
	return (uiDoors == CITY_NONE) || (uiDoors == uiOwn);
}


//////////////////////////////////////////////////////////////////////////
//
// From there to the ground, in fine cells, as CIndoorWays::GetFar reckons it for the stairs inside.
//
//////////////////////////////////////////////////////////////////////////
int32 CFireEscapes::GetFar(size uiEscape, SPlace sFrom)
{
	return GetCellsApart(GetPlaceFine(sFrom), GetPlaceFine(GetInside(uiEscape, GetPlaceStorey(sFrom)))) + GetPlaceStorey(sFrom) * ESCAPE_STOREY;
}


//////////////////////////////////////////////////////////////////////////
//
// CITY_NONE if there isn't one that they can use.
//
//////////////////////////////////////////////////////////////////////////
uint16 CFireEscapes::FindNearest(SPlace sFrom)
{
	size	ui;
	uint16	uiBest;
	int32	iBest;

	uiBest = CITY_NONE;
	iBest = INT32_MAX;
	for (ui = 0; ui < masEscapes.NumElements(); ui++)
	{
		if ((masEscapes.Get(ui)->uiLot == mpcWays->GetLotOf(sFrom)) && CanUse(ui, sFrom) && (GetFar(ui, sFrom) < iBest))
		{
			iBest = GetFar(ui, sFrom);
			uiBest = (uint16)ui;
		}
	}
	return uiBest;
}


//////////////////////////////////////////////////////////////////////////
//
// From the street to its foot, for whoever has no business there.
//
//////////////////////////////////////////////////////////////////////////
void CFireEscapes::AddWayIn(CArrayTemplate<SInt32Vec3>* pasDest, size uiEscape)
{
	SFireEscape*	psEscape;
	SInt32Vec3		sPlace;
	SInt32Vec2		sFine;
	uint32			ui;

	psEscape = Get(uiEscape);
	for (ui = psEscape->uiPlaces; ui > 0; ui--)
	{
		sFine = *masOut.Get((size)psEscape->uiFirst + ui - 1);
		sPlace = GetFineMiddle(sFine, GetHigh(sFine));
		pasDest->Add(&sPlace);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Where the feet go of whoever leaves by its door on a storey, from the floor inside to the ground and out to the street.
//
//////////////////////////////////////////////////////////////////////////
void CFireEscapes::GetWayDown(CArrayTemplate<SInt32Vec3>* pasDest, size uiEscape, int32 iStorey)
{
	CArrayTemplate<SInt32Vec3>	asUp;
	SFireEscape*				psEscape;
	SInt32Vec2					sFine;
	SInt32Vec3					sDoor;
	SInt32Vec2					sFoot;
	size						ui;
	int32						iFloor;

	psEscape = Get(uiEscape);
	sFoot = GetFlightFoot(psEscape->sCell, psEscape->eSide);
	sFine = GetPlaceFine(GetInside(uiEscape, iStorey));
	iFloor = mpcWays->GetFloorHeight(sFine, iStorey);
	asUp.Init();
	AddWayUpEscape(&asUp, psEscape->sCell, psEscape->eSide, mpcPaths->GetRoom()->GetSurface(sFoot.x, sFoot.y), iFloor - (iStorey - 1) * STOREY_HEIGHT * WALK_UNITS, iStorey, false);
	pasDest->ReInit();
	sDoor = GetFineMiddle(sFine, iFloor);
	pasDest->Add(&sDoor);
	sDoor = GetPlaceByWall(psEscape->sCell, psEscape->eSide, (float32)PATTERN_SIZE / 2, BY_WALL_OUT, iFloor - PLATFORM_LOWER);
	pasDest->Add(&sDoor);
	for (ui = asUp.NumElements(); ui > 0; ui--)
	{
		pasDest->Add(asUp.Get(ui - 1));
	}
	for (ui = 0; ui < psEscape->uiPlaces; ui++)
	{
		sFine = *masOut.Get(psEscape->uiFirst + ui);
		sDoor = GetFineMiddle(sFine, GetHigh(sFine));
		pasDest->Add(&sDoor);
	}
	asUp.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A place before a wall: so many fine cells along it from the left as it's seen from the street, and so many out from it, which are less than 0 inside.
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec3 GetPlaceByWall(SInt32Vec2 sCell, ECitySide eSide, float32 fAlong, float32 fOut, int32 iHigh)
{
	float32	x;
	float32	y;

	switch (eSide)
	{
	case CS_North:	x = PATTERN_SIZE - fAlong;	y = -fOut;						break;
	case CS_South:	x = fAlong;					y = PATTERN_SIZE + fOut;		break;
	case CS_West:	x = -fOut;					y = fAlong;						break;
	default:		x = PATTERN_SIZE + fOut;	y = PATTERN_SIZE - fAlong;		break;
	}
	return SInt32Vec3((int32)(((float32)(sCell.x * PATTERN_SIZE) + x) * WALK_UNITS), (int32)(((float32)(sCell.y * PATTERN_SIZE) + y) * WALK_UNITS), iHigh);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec2 GetFlightFoot(SInt32Vec2 sCell, ECitySide eSide) { return GetWalkFine(GetPlaceByWall(sCell, eSide, FLIGHT_FOOT, FLIGHT_OUT, 0)); }


//////////////////////////////////////////////////////////////////////////
//
// From the ground at iFoot to the platform of the last of iStoreys, iFirst being how high the lowest is: up the flight or the ladder to that, and then
// along by the wall to the foot of each flight and up it to the head.
//
//////////////////////////////////////////////////////////////////////////
void AddWayUpEscape(CArrayTemplate<SInt32Vec3>* pasDest, SInt32Vec2 sCell, ECitySide eSide, int32 iFoot, int32 iFirst, int32 iStoreys, bool bLadder)
{
	SInt32Vec3	sPlace;
	int32		iStorey;
	int32		iFrom;
	int32		iTo;

	for (iStorey = 1; iStorey <= iStoreys; iStorey++)
	{
		iTo = iFirst + (iStorey - 1) * STOREY_HEIGHT * WALK_UNITS - PLATFORM_LOWER;
		iFrom = (iStorey == 1) ? iFoot : iTo - STOREY_HEIGHT * WALK_UNITS;
		if (iStorey > 1)
		{
			sPlace = GetPlaceByWall(sCell, eSide, FLIGHT_FOOT, BY_WALL_OUT, iFrom);
			pasDest->Add(&sPlace);
		}
		if ((iStorey == 1) && bLadder)
		{
			sPlace = GetPlaceByWall(sCell, eSide, LADDER_ALONG, LADDER_OUT, iFrom);
			pasDest->Add(&sPlace);
			sPlace.z = iTo;
			pasDest->Add(&sPlace);
		}
		else
		{
			sPlace = GetPlaceByWall(sCell, eSide, FLIGHT_FOOT, FLIGHT_OUT, iFrom);
			pasDest->Add(&sPlace);
		}
		sPlace = GetPlaceByWall(sCell, eSide, FLIGHT_HEAD, FLIGHT_OUT, iTo);
		pasDest->Add(&sPlace);
		sPlace = GetPlaceByWall(sCell, eSide, FLIGHT_HEAD, BY_WALL_OUT, iTo);
		pasDest->Add(&sPlace);
	}
}

