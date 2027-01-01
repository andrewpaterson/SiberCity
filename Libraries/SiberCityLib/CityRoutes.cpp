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
#include <stdlib.h>
#include "BuildingCrossings.h"
#include "CityRoutes.h"
#include "CityUnits.h"


#define ROUTE_WORTH		40		//Fine cells shorter that a way has to be for a crossing to be gone over, or a fire escape down.
#define ROUTE_LOOKS		3		//Ways that are looked for at most, to find the shortest,
#define ROUTE_NEAR		800		//and none for a trip that's likely to be longer than this in fine cells: that takes long, and is hardly ever any shorter for it.
#define ROUTE_SEEN		24		//Game cells of the way from a wide door that are looked at, for where to go straight to.
#define ROUTE_LOST		0x20000000
#define ROUTE_LINE		1024	//How much of the line to the far end is looked along from a wide door, in fine cells: well past the lot.
#define ROUTE_RIDE_WORTH	200	//Ticks sooner that they have to be there for a bus to be waited for.


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCityRoutes::Init(void)
{
	mpcGrid = NULL;
	mpcPaths = NULL;
	mpcWays = NULL;
	mpcRides = NULL;
	masCrossings.Init();
	mauiSides.Init();
	masWay.Init();
	mcEscapes.Init();
	mcDetours.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCityRoutes::Kill(void)
{
	mcDetours.Kill();
	mcEscapes.Kill();
	masWay.Kill();
	mauiSides.Kill();
	masCrossings.Kill();
	mpcWays = NULL;
	mpcRides = NULL;
	mpcPaths = NULL;
	mpcGrid = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// All of them outlive it.  Without pcRides nobody goes by bus.
//
//////////////////////////////////////////////////////////////////////////
void CCityRoutes::Make(CCityGrid* pcGrid, CCityRooms* pcRooms, CFootPaths* pcPaths, CIndoorWays* pcWays, CCityRides* pcRides)
{
	SRouteCrossing	sCrossing;
	ECitySide		eSide;
	size			ui;
	int32			iEnd;
	bool			bOpen;

	Kill();
	Init();
	mpcGrid = pcGrid;
	mpcPaths = pcPaths;
	mpcWays = pcWays;
	mpcRides = pcRides;
	mcEscapes.Make(pcGrid, pcWays, pcPaths);
	mcDetours.Make(pcPaths, pcWays, pcRooms);
	for (ui = 0; ui < pcRooms->NumCrossings(); ui++)
	{
		sCrossing.sCrossing = *pcRooms->GetCrossing(ui);
		bOpen = true;
		for (iEnd = 0; iEnd < 2; iEnd++)
		{
			eSide = (iEnd == 0) ? (ECitySide)sCrossing.sCrossing.uiSide : GetOppositeSide((ECitySide)sCrossing.sCrossing.uiSide);
			sCrossing.asPlaces[iEnd] = MakeCityPlace(GetBesideWall(sCrossing.sCrossing.asEnds[iEnd], eSide, -2), sCrossing.sCrossing.uiStorey);
			sCrossing.auiLots[iEnd] = pcWays->GetLotOf(sCrossing.asPlaces[iEnd]);
			bOpen = bOpen && (sCrossing.auiLots[iEnd] != CITY_NONE) && (pcWays->GetDoors()->GetDoorOf(sCrossing.asPlaces[iEnd]) != CITY_NONE) && pcWays->GetFloors()->CanStand(sCrossing.asPlaces[iEnd]);
		}
		if (bOpen)
		{
			FindThrough(pcRooms, &sCrossing);
			masCrossings.Add(&sCrossing);
		}
	}
	mauiSides.AddNum(masCrossings.NumElements() * pcPaths->GetSize()->x * pcPaths->GetSize()->y);
	mauiSides.Zero();
	for (ui = 0; ui < masCrossings.NumElements(); ui++)
	{
		FindSides(ui);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CCityRides* CCityRoutes::GetRides(void) { return mpcRides; }
size CCityRoutes::NumCrossings(void) const { return masCrossings.NumElements(); }
SRouteCrossing* CCityRoutes::GetCrossing(size uiCrossing) { return masCrossings.Get(uiCrossing); }


//////////////////////////////////////////////////////////////////////////
//
// The middle of one of a crossing's game cells, counted from its first end which is 0, on its floor in WALK_UNITS.
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec3 CCityRoutes::GetSpotOver(size uiCrossing, int32 iAcross)
{
	SRoomCrossing*	psCrossing;
	SInt32Vec2		sStep;
	SInt32Vec3		sSpot;

	psCrossing = &masCrossings.Get(uiCrossing)->sCrossing;
	sStep = GetSideStep((ECitySide)psCrossing->uiSide);
	sSpot.x = ((psCrossing->asEnds[0].x + sStep.x * iAcross) * PATTERN_SIZE + PATTERN_SIZE / 2) * WALK_UNITS;
	sSpot.y = ((psCrossing->asEnds[0].y + sStep.y * iAcross) * PATTERN_SIZE + PATTERN_SIZE / 2) * WALK_UNITS;
	sSpot.z = GetCrossingFloor(mpcGrid, psCrossing, iAcross) * WALK_UNITS;
	return sSpot;
}


//////////////////////////////////////////////////////////////////////////
//
// The middle of a game cell of a street.
//
//////////////////////////////////////////////////////////////////////////
SPlace GetStreetPlace(SInt32Vec2 sCell)
{
	return MakeCellPlace(sCell);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCityRoutes::AddLeg(CArrayTemplate<SRouteLeg>* pasDest, ERouteLeg eKind, SPlace sFrom, SPlace sTo)
{
	SRouteLeg*	psLeg;

	psLeg = pasDest->Add();
	psLeg->uiKind = (uint8)eKind;
	psLeg->bBack = false;
	psLeg->uiCrossing = CITY_NONE;
	psLeg->uiLine = CITY_NONE;
	psLeg->uiCall = 0;
	psLeg->uiCallTo = 0;
	psLeg->sFrom = sFrom;
	psLeg->sTo = sTo;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCityRoutes::AddOver(CArrayTemplate<SRouteLeg>* pasDest, uint16 uiCrossing, bool bBack)
{
	SRouteCrossing*	psCrossing;

	psCrossing = masCrossings.Get(uiCrossing);
	AddLeg(pasDest, RL_Over, psCrossing->asPlaces[bBack ? 1 : 0], psCrossing->asPlaces[bBack ? 0 : 1]);
	pasDest->Tail()->bBack = bBack;
	pasDest->Tail()->uiCrossing = uiCrossing;
}
void CCityRoutes::AddClimb(CArrayTemplate<SRouteLeg>* pasDest, SPlace sFrom, SPlace sTo) { AddLeg(pasDest, RL_Climb, sFrom, sTo); }
CFireEscapes* CCityRoutes::GetEscapes(void) { return &mcEscapes; }


//////////////////////////////////////////////////////////////////////////
//
// Along their storey to its door, and down it.
//
//////////////////////////////////////////////////////////////////////////
void CCityRoutes::AddEscape(CArrayTemplate<SRouteLeg>* pasDest, SPlace sFrom, uint16 uiEscape)
{
	SPlace	sInside;

	sInside = mcEscapes.GetInside(uiEscape, GetPlaceStorey(sFrom));
	AddLeg(pasDest, RL_Indoors, sFrom, sInside);
	AddLeg(pasDest, RL_Escape, sInside, GetStreetPlace(mcEscapes.Get(uiEscape)->sStreet));
	pasDest->Tail()->uiCrossing = uiEscape;
}


//////////////////////////////////////////////////////////////////////////
//
// Somebody who's on their way out by the door, but can't get on, goes from there by a fire escape after all.  False if there's none for them, or they aren't
// on their way out.  They're to begin that leg again.
//
//////////////////////////////////////////////////////////////////////////
bool CCityRoutes::LeaveByEscape(CArrayTemplate<SRouteLeg>* pasLegs, size uiLeg, SPlace sFrom)
{
	CArrayTemplate<SRouteLeg>	asOut;
	uint16						uiEscape;

	if ((uiLeg + 1 >= pasLegs->NumElements()) || (pasLegs->Get(uiLeg)->uiKind != RL_Indoors) || (pasLegs->Get(uiLeg + 1)->uiKind != RL_Street))
	{
		return false;
	}
	uiEscape = mcEscapes.FindNearest(sFrom);
	if (uiEscape == CITY_NONE)
	{
		return false;
	}
	asOut.Init();
	AddEscape(&asOut, sFrom, uiEscape);
	pasLegs->Get(uiLeg + 1)->sFrom = GetStreetPlace(mcEscapes.Get(uiEscape)->sStreet);
	*pasLegs->Get(uiLeg) = *asOut.Get(0);
	pasLegs->InsertAt(asOut.Get(1), uiLeg + 1);
	asOut.Kill();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// On foot all the way, or to a stop, by bus or train and on from another where that's sooner for somebody who's so long over each game cell.
//
//////////////////////////////////////////////////////////////////////////
void CCityRoutes::AddStreet(CArrayTemplate<SRouteLeg>* pasDest, SInt32Vec2 sFrom, SInt32Vec2 sTo, bool bOnFoot, int32 iCellTicks)
{
	SRideWay*	psWay;
	SInt32Vec2	sAt;
	SInt32Vec2	sNext;
	uint16		uiStop;
	uint16		uiStopTo;
	int32		iTicks;

	iTicks = INT32_MAX;
	if ((mpcRides != NULL) && !bOnFoot && (GetCellsApart(sFrom, sTo) >= ROUTE_RIDE_FAR))
	{
		iTicks = mpcRides->GetTicksNow(mpcRides->GetWays()->FindStops(sFrom, sTo, &uiStop, &uiStopTo));
	}
	if ((iTicks == INT32_MAX) || (uiStop == uiStopTo) || (mpcPaths->FindWay(&masWay, sFrom, sTo) && (iTicks + ROUTE_RIDE_WORTH >= (int32)masWay.NumElements() * iCellTicks)))
	{
		AddLeg(pasDest, RL_Street, GetStreetPlace(sFrom), GetStreetPlace(sTo));
		return;
	}

	sAt = sFrom;
	while (uiStop != uiStopTo)
	{
		psWay = mpcRides->GetWays()->Get(uiStop, uiStopTo);
		if (psWay->uiLine != RIDE_ON_FOOT)
		{
			sNext = mpcRides->GetStops()->GetFoot(uiStop);
			AddLeg(pasDest, RL_Street, GetStreetPlace(sAt), GetStreetPlace(sNext));
			sAt = sNext;
			sNext = mpcRides->GetStops()->GetFoot(psWay->uiNext);
			AddLeg(pasDest, RL_Ride, GetStreetPlace(sAt), GetStreetPlace(sNext));
			pasDest->Tail()->uiLine = psWay->uiLine;
			pasDest->Tail()->uiCall = mpcRides->FindCall(psWay->uiLine, uiStop);
			pasDest->Tail()->uiCallTo = mpcRides->FindCall(psWay->uiLine, psWay->uiNext);
			sAt = sNext;
		}
		uiStop = psWay->uiNext;
	}
	AddLeg(pasDest, RL_Street, GetStreetPlace(sAt), GetStreetPlace(sTo));
}


//////////////////////////////////////////////////////////////////////////
//
// Along the streets on foot to where they get in, and on foot again from where they get out.  What they drive, and from where to where,
// is left to be filled in.
//
//////////////////////////////////////////////////////////////////////////
void CCityRoutes::InsertDrive(CArrayTemplate<SRouteLeg>* pasDest, size uiAt, SInt32Vec2 sFrom, SInt32Vec2 sTo, SInt32Vec2 sGetIn, SInt32Vec2 sGetOut)
{
	CArrayTemplate<SRouteLeg>	asLegs;
	size						ui;

	asLegs.Init();
	AddLeg(&asLegs, RL_Street, GetStreetPlace(sFrom), GetStreetPlace(sGetIn));
	AddLeg(&asLegs, RL_Drive, GetStreetPlace(sGetIn), GetStreetPlace(sGetOut));
	AddLeg(&asLegs, RL_Street, GetStreetPlace(sGetOut), GetStreetPlace(sTo));
	for (ui = 0; ui < asLegs.NumElements(); ui++)
	{
		pasDest->InsertAt(asLegs.Get(ui), uiAt + ui);
	}
	asLegs.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// From a place in the building it goes from to just inside the one it goes to.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityRoutes::GetFarOver(uint16 uiCrossing, bool bBack, SPlace sFrom)
{
	SRouteCrossing*	psCrossing;

	psCrossing = masCrossings.Get(uiCrossing);
	return mpcWays->GetFarByStair(sFrom, psCrossing->asPlaces[bBack ? 1 : 0]) + GetCrossingWidth(&psCrossing->sCrossing) * PATTERN_SIZE;
}


//////////////////////////////////////////////////////////////////////////
//
// Where someone is who has just come in by a door.
//
//////////////////////////////////////////////////////////////////////////
SPlace CCityRoutes::GetInside(uint16 uiDoor) { return MakeCityPlace(mpcWays->GetDoors()->Get(uiDoor)->sInside, 0); }


//////////////////////////////////////////////////////////////////////////
//
// How someone who's somewhere can be out on a street: the first is by the door that their room's got to by, or none if they're out already, then by the
// others of that part of their building, and then over its crossings.  Going in is the same the other way about.  Returns how many there are.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityRoutes::FindEnds(SRouteEnd* pasEnds, SPlace sPlace, SPlace sOther, bool bEscapes)
{
	SRouteCrossing*	psCrossing;
	SRouteEnd*		psEnd;
	size			ui;
	uint16			uiLot;
	uint16			uiEscape;
	uint16			uiPart;
	int32			iFrom;
	int32			iEnds;

	pasEnds[0].uiDoor = mpcWays->GetDoors()->GetDoorOf(sPlace);
	pasEnds[0].uiCrossing = CITY_NONE;
	pasEnds[0].bBack = false;
	pasEnds[0].uiEscape = CITY_NONE;
	pasEnds[0].sStreet = GetPlaceCell(sPlace);
	pasEnds[0].iFar = 0;
	pasEnds[0].iRound = 0;
	pasEnds[0].bMeasured = true;
	if (pasEnds[0].uiDoor == CITY_NONE)
	{
		return 1;
	}
	iEnds = 0;
	SetByDoor(&pasEnds[iEnds++], sPlace, sOther, pasEnds[0].uiDoor);
	uiPart = mpcWays->GetDoors()->Get(pasEnds[0].uiDoor)->uiPart;
	for (ui = uiPart; (ui < mpcWays->GetDoors()->NumDoors()) && (iEnds < ROUTE_DOORS) && mpcWays->IsSameLot(GetInside((uint16)ui), GetInside(uiPart)); ui++)
	{
		if ((mpcWays->GetDoors()->Get(ui)->uiPart == uiPart) && (ui != pasEnds[0].uiDoor))
		{
			SetByDoor(&pasEnds[iEnds++], sPlace, sOther, (uint16)ui);
		}
	}
	uiLot = mpcWays->GetLotOf(sPlace);
	for (ui = 0; (ui < masCrossings.NumElements()) && (iEnds < ROUTE_ENDS); ui++)
	{
		psCrossing = masCrossings.Get(ui);
		for (iFrom = 0; (iFrom < 2) && (iEnds < ROUTE_ENDS); iFrom++)
		{
			if (psCrossing->auiLots[iFrom] == uiLot)
			{
				psEnd = &pasEnds[iEnds];
				psEnd->uiDoor = mpcWays->GetDoors()->GetDoorOf(psCrossing->asPlaces[1 - iFrom]);
				psEnd->uiCrossing = (uint16)ui;
				psEnd->bBack = iFrom == 1;
				SetDoor(psEnd, psCrossing->asPlaces[1 - iFrom], sOther, psEnd->uiDoor);
				psEnd->iFar = GetFarOver((uint16)ui, psEnd->bBack, sPlace) + mpcWays->GetFarByStair(psCrossing->asPlaces[1 - iFrom], psEnd->sInside);
				iEnds++;
			}
		}
	}
	uiEscape = (bEscapes && (iEnds < ROUTE_ENDS)) ? mcEscapes.FindNearest(sPlace) : (uint16)CITY_NONE;
	if (uiEscape != CITY_NONE)
	{
		psEnd = &pasEnds[iEnds];
		psEnd->uiDoor = CITY_NONE;
		psEnd->uiCrossing = CITY_NONE;
		psEnd->bBack = false;
		psEnd->uiEscape = uiEscape;
		psEnd->sInside = mcEscapes.GetInside(uiEscape, GetPlaceStorey(sPlace));
		psEnd->sStreet = mcEscapes.Get(uiEscape)->sStreet;
		psEnd->iFar = mcEscapes.GetFar(uiEscape, sPlace);
		psEnd->iRound = 0;
		psEnd->bMeasured = true;
		iEnds++;
	}
	return iEnds;
}


//////////////////////////////////////////////////////////////////////////
//
// Out by one of the doors of the building that a place is in.
//
//////////////////////////////////////////////////////////////////////////
void CCityRoutes::SetByDoor(SRouteEnd* psEnd, SPlace sPlace, SPlace sOther, uint16 uiDoor)
{
	SInt32Vec2	sFine;

	psEnd->uiCrossing = CITY_NONE;
	psEnd->bBack = false;
	SetDoor(psEnd, sPlace, sOther, uiDoor);
	psEnd->iFar = mpcWays->GetFarByStair(sPlace, psEnd->sInside);
	if (mpcWays->GetRoomAt(psEnd->sInside) == CITY_NONE)
	{
		//Over open ground they go straight.
		sFine = mpcWays->GetGroundFine(sPlace);
		psEnd->iFar += GetLineFar(sFine, GetPlaceFine(psEnd->sInside)) / LINE_PARTS - GetCellsApart(sFine, GetPlaceFine(psEnd->sInside));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Through it where it's nearest to a place, or over open ground where the line to the trip's other end crosses it.
//
//////////////////////////////////////////////////////////////////////////
void CCityRoutes::SetDoor(SRouteEnd* psEnd, SPlace sPlace, SPlace sOther, uint16 uiDoor)
{
	SStreetDoor*	psDoor;
	SInt32Vec2		sFine;
	SInt32Vec2		sAcross;
	int32			iAlong;

	psDoor = mpcWays->GetDoors()->Get(uiDoor);
	sFine = mpcWays->GetGroundFine(sPlace);
	iAlong = psDoor->GetAlong(SInt32Vec2(sFine.x / PATTERN_SIZE, sFine.y / PATTERN_SIZE));
	if ((psDoor->uiBefore + psDoor->uiAfter > 0) && (mpcWays->GetRoomAt(MakeCityPlace(psDoor->sInside, 0)) == CITY_NONE))
	{
		sAcross = mpcWays->GetGroundFine(sOther);
		sAcross.Init(sAcross.x - sFine.x, sAcross.y - sFine.y);
		while (GetCellsApart(SInt32Vec2(0, 0), sAcross) > ROUTE_LINE)
		{
			sAcross.Init(sAcross.x / 2, sAcross.y / 2);
		}
		iAlong = FindOnLine(psDoor, sFine, SInt32Vec2(sFine.x + sAcross.x, sFine.y + sAcross.y));
	}
	psEnd->uiDoor = uiDoor;
	psEnd->uiEscape = CITY_NONE;
	psEnd->iRound = 0;
	psEnd->bMeasured = false;
	psEnd->sInside = MakeCityPlace(psDoor->GetInside(iAlong), 0);
	psEnd->sStreet = psDoor->GetOutside(iAlong);
}


//////////////////////////////////////////////////////////////////////////
//
// A crossing between the buildings that two places are in, that gets there by the least.  How far that is, or ROUTE_LOST if there's none.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityRoutes::FindOver(SPlace sFrom, SPlace sTo, uint16* puiCrossing, bool* pbBack)
{
	SRouteCrossing*	psCrossing;
	size			ui;
	uint16			uiFrom;
	uint16			uiTo;
	int32			iLeast;
	int32			iFar;
	int32			iEnd;

	uiFrom = mpcWays->GetLotOf(sFrom);
	uiTo = mpcWays->GetLotOf(sTo);
	iLeast = ROUTE_LOST;
	for (ui = 0; (ui < masCrossings.NumElements()) && (uiFrom != CITY_NONE) && (uiTo != CITY_NONE); ui++)
	{
		psCrossing = masCrossings.Get(ui);
		for (iEnd = 0; iEnd < 2; iEnd++)
		{
			if ((psCrossing->auiLots[iEnd] == uiFrom) && (psCrossing->auiLots[1 - iEnd] == uiTo))
			{
				iFar = GetFarOver((uint16)ui, iEnd == 1, sFrom) + mpcWays->GetFarByStair(psCrossing->asPlaces[1 - iEnd], sTo);
				if (iFar < iLeast)
				{
					iLeast = iFar;
					*puiCrossing = (uint16)ui;
					*pbBack = iEnd == 1;
				}
			}
		}
	}
	return iLeast;
}


//////////////////////////////////////////////////////////////////////////
//
// All of the way in fine cells, once it's been looked for.  ROUTE_LOST if there isn't one.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityRoutes::GetStreetFar(SRouteEnd* psOut, SRouteEnd* psIn)
{
	return mpcPaths->FindWay(&masWay, psOut->sStreet, psIn->sStreet) ? GetIndoorsFar(psOut, psIn) + mpcPaths->GetFoundFar() : ROUTE_LOST;
}


//////////////////////////////////////////////////////////////////////////
//
// What it can't be shorter than, without looking for the way.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityRoutes::GetLeastFar(SRouteEnd* psOut, SRouteEnd* psIn) { return GetIndoorsFar(psOut, psIn) + GetLineFar(psOut->sStreet, psIn->sStreet) * PATTERN_SIZE / LINE_PARTS; }


//////////////////////////////////////////////////////////////////////////
//
// What it's likely to be: a long way along the streets has turns.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityRoutes::GetLikelyFar(SRouteEnd* psOut, SRouteEnd* psIn) { return GetIndoorsFar(psOut, psIn) + psOut->iRound + psIn->iRound + GetCellsApart(psOut->sStreet, psIn->sStreet) * PATTERN_SIZE; }


//////////////////////////////////////////////////////////////////////////
//
// The parts at its two ends that aren't along the street.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityRoutes::GetIndoorsFar(SRouteEnd* psOut, SRouteEnd* psIn) { return psOut->iFar + psIn->iFar + ((IsByDoor(psOut) && IsByDoor(psIn)) ? 0 : ROUTE_WORTH); }


//////////////////////////////////////////////////////////////////////////
//
// Whether it's neither over a crossing nor down a fire escape.
//
//////////////////////////////////////////////////////////////////////////
bool CCityRoutes::IsByDoor(SRouteEnd* psEnd) { return (psEnd->uiCrossing == CITY_NONE) && (psEnd->uiEscape == CITY_NONE); }


//////////////////////////////////////////////////////////////////////////
//
// How long the way indoors really is to an end's door from the place that it's of.  It's reckoned as straight before that, and in a building with wings it isn't,
// but over open ground.  And how much longer the way along the streets is from there than it looks, to something over that way.
//
//////////////////////////////////////////////////////////////////////////
void CCityRoutes::Measure(SRouteEnd* psEnd, SPlace sPlace, SInt32Vec2 sFar)
{
	SRouteCrossing*	psCrossing;
	int32			iLonger;

	if (psEnd->bMeasured)
	{
		return;
	}
	if (psEnd->uiCrossing != CITY_NONE)
	{
		psCrossing = masCrossings.Get(psEnd->uiCrossing);
		psEnd->iFar = mcDetours.GetWalked(sPlace, psCrossing->asPlaces[psEnd->bBack ? 1 : 0]) + GetCrossingWidth(&psCrossing->sCrossing) * PATTERN_SIZE + mcDetours.GetWalked(psCrossing->asPlaces[psEnd->bBack ? 0 : 1], psEnd->sInside);
	}
	else if ((mpcWays->GetRoomAt(psEnd->sInside) != CITY_NONE) || (GetPlaceStorey(sPlace) != 0))
	{
		iLonger = mcDetours.GetLongerInside(sPlace, psEnd->uiDoor);
		psEnd->iFar = (iLonger != DETOUR_NO_WAY) ? mpcWays->GetFarByStair(sPlace, psEnd->sInside) + iLonger : ROUTE_LOST;
	}
	psEnd->iRound = mcDetours.GetLonger(psEnd->uiDoor, sFar);
	psEnd->bMeasured = true;
}


//////////////////////////////////////////////////////////////////////////
//
// The way out and the way in that are likely to be the shortest together, as one number, once those that seem to be have been compared with
// their own doors.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityRoutes::FindLikeliest(SRouteEnd* pasOut, int32 iOuts, SPlace sFrom, SRouteEnd* pasIn, int32 iIns, SPlace sTo)
{
	int32	iLikeliest;
	int32	iOut;
	int32	iIn;
	int32	iFar;
	int32	iLeast;
	int32	i;

	for (;;)
	{
		iLikeliest = 0;
		iLeast = INT32_MAX;
		for (i = 0; i < iOuts * iIns; i++)
		{
			iFar = GetLikelyFar(&pasOut[i / iIns], &pasIn[i % iIns]);
			if (iFar < iLeast)
			{
				iLeast = iFar;
				iLikeliest = i;
			}
		}
		iOut = iLikeliest / iIns;
		iIn = iLikeliest % iIns;
		if ((iLikeliest == 0) || (pasOut[iOut].bMeasured && pasIn[iIn].bMeasured))
		{
			return iLikeliest;
		}
		Measure(&pasOut[0], sFrom, pasIn[0].sStreet);
		Measure(&pasOut[iOut], sFrom, pasIn[0].sStreet);
		Measure(&pasIn[0], sTo, pasOut[0].sStreet);
		Measure(&pasIn[iIn], sTo, pasOut[0].sStreet);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Which way out and which way in are the shortest between them.  The one that could be the least far is looked for first, and then the next for as long as
// it might still be shorter than what's been found, or than iOver if there's a way without going out.  The last is by both their own doors, so that it's never
// longer than that.  With nothing to choose from it isn't looked for, nor is a long trip, that goes by what's likely to be the shortest
// unless that's over a crossing or down a fire escape and turns out to be longer.
// Returns how far it is, or ROUTE_LOST if it's none of them.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityRoutes::FindShortest(SRouteEnd* pasOut, int32 iOuts, SPlace sFrom, SRouteEnd* pasIn, int32 iIns, SPlace sTo, int32 iOver, SRouteEnd** ppsOut, SRouteEnd** ppsIn)
{
	bool	abLooked[ROUTE_ENDS * ROUTE_ENDS];
	int32	iBest;
	int32	iFar;
	int32	iNext;
	int32	iLeast;
	int32	iLooks;
	int32	i;

	*ppsOut = pasOut;
	*ppsIn = pasIn;
	if ((iOuts * iIns == 1) && (iOver == ROUTE_LOST))
	{
		return GetLeastFar(pasOut, pasIn);
	}
	for (i = 0; i < iOuts * iIns; i++)
	{
		abLooked[i] = false;
	}
	iNext = FindLikeliest(pasOut, iOuts, sFrom, pasIn, iIns, sTo);
	iLeast = GetLikelyFar(&pasOut[iNext / iIns], &pasIn[iNext % iIns]);
	if (iLeast > ROUTE_NEAR)
	{
		if (!(IsByDoor(&pasOut[iNext / iIns]) && IsByDoor(&pasIn[iNext % iIns])) && (GetStreetFar(&pasOut[iNext / iIns], &pasIn[iNext % iIns]) >= GetStreetFar(pasOut, pasIn)))
		{
			iNext = 0;
			iLeast = GetLikelyFar(pasOut, pasIn);
		}
		*ppsOut = &pasOut[iNext / iIns];
		*ppsIn = &pasIn[iNext % iIns];
		return (iLeast < iOver) ? iLeast : ROUTE_LOST;
	}
	iBest = iOver;
	for (iLooks = 0; iLooks < ROUTE_LOOKS; iLooks++)
	{
		iNext = -1;
		iLeast = iBest;
		for (i = 0; i < (((iLooks == ROUTE_LOOKS - 1) && !abLooked[0]) ? 1 : iOuts * iIns); i++)
		{
			iFar = abLooked[i] ? ROUTE_LOST : GetLeastFar(&pasOut[i / iIns], &pasIn[i % iIns]);
			if (iFar < iLeast)
			{
				iLeast = iFar;
				iNext = i;
			}
		}
		if (iNext == -1)
		{
			break;
		}
		abLooked[iNext] = true;
		iFar = GetStreetFar(&pasOut[iNext / iIns], &pasIn[iNext % iIns]);
		if (iFar < iBest)
		{
			iBest = iFar;
			*ppsOut = &pasOut[iNext / iIns];
			*ppsIn = &pasIn[iNext % iIns];
		}
	}
	return (iBest < iOver) ? iBest : ROUTE_LOST;
}


//////////////////////////////////////////////////////////////////////////
//
// Indoors to a crossing and then over it.  Returns where that ends.
//
//////////////////////////////////////////////////////////////////////////
SPlace CCityRoutes::AddWayOver(CArrayTemplate<SRouteLeg>* pasDest, SPlace sFrom, uint16 uiCrossing, bool bBack)
{
	AddLeg(pasDest, RL_Indoors, sFrom, masCrossings.Get(uiCrossing)->asPlaces[bBack ? 1 : 0]);
	AddOver(pasDest, uiCrossing, bBack);
	return pasDest->Tail()->sTo;
}


//////////////////////////////////////////////////////////////////////////
//
// Goes through a wide door where the line from inside to the way along the street crosses it, instead of straight out to the pavement and then along that.
//
//////////////////////////////////////////////////////////////////////////
void CCityRoutes::GoStraightOut(CArrayTemplate<SRouteLeg>* pasDest, size uiStreet, uint16 uiDoor)
{
	SRouteLeg*		psStreet;
	SRouteLeg*		psIndoors;
	SStreetDoor*	psDoor;
	int32			iAlong;

	if ((uiDoor == CITY_NONE) || (uiStreet == 0) || (uiStreet >= pasDest->NumElements()) || (pasDest->Get(uiStreet)->uiKind != RL_Street))
	{
		return;
	}
	psDoor = mpcWays->GetDoors()->Get(uiDoor);
	psStreet = pasDest->Get(uiStreet);
	psIndoors = pasDest->Get(uiStreet - 1);
	iAlong = FindAlong(uiDoor, mpcWays->GetGroundFine(psIndoors->sFrom), GetPlaceCell(psStreet->sFrom), GetPlaceCell(psStreet->sTo), true);
	psIndoors->sTo = MakeCityPlace(psDoor->GetInside(iAlong), 0);
	psStreet->sFrom = GetStreetPlace(psDoor->GetOutside(iAlong));
}


//////////////////////////////////////////////////////////////////////////
//
// The same coming in.
//
//////////////////////////////////////////////////////////////////////////
void CCityRoutes::GoStraightIn(CArrayTemplate<SRouteLeg>* pasDest, size uiIndoors, uint16 uiDoor)
{
	SRouteLeg*		psStreet;
	SRouteLeg*		psIndoors;
	SStreetDoor*	psDoor;
	int32			iAlong;

	if ((uiIndoors == 0) || (pasDest->Get(uiIndoors - 1)->uiKind != RL_Street))
	{
		return;
	}
	psDoor = mpcWays->GetDoors()->Get(uiDoor);
	psStreet = pasDest->Get(uiIndoors - 1);
	psIndoors = pasDest->Get(uiIndoors);
	iAlong = FindAlong(uiDoor, mpcWays->GetGroundFine(psIndoors->sTo), GetPlaceCell(psStreet->sTo), GetPlaceCell(psStreet->sFrom), false);
	psIndoors->sFrom = MakeCityPlace(psDoor->GetInside(iAlong), 0);
	psStreet->sTo = GetStreetPlace(psDoor->GetOutside(iAlong));
}


//////////////////////////////////////////////////////////////////////////
//
// How far along a door the shortest way is from a fine cell inside it to the street's way to sFar: by the farthest of that way that can be seen from sStreet, just
// outside, or for a long one by whichever way along the pavement sFar is.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityRoutes::FindAlong(uint16 uiDoor, SInt32Vec2 sFine, SInt32Vec2 sStreet, SInt32Vec2 sFar, bool bOut)
{
	SStreetDoor*	psDoor;
	SInt32Vec2		sMiddle;
	SInt32Vec2		sFrom;
	SInt32Vec2		sSeen;
	SInt32Vec2		sOut;
	size			ui;
	int32			iBest;
	int32			iFar;
	bool			bBeside;		//It's still along the edge that the door's in, where what's on the pavement is walked round.

	psDoor = mpcWays->GetDoors()->Get(uiDoor);
	iBest = psDoor->GetAlong(sStreet);
	if (psDoor->uiBefore + psDoor->uiAfter == 0)
	{
		return iBest;
	}
	if (GetCellsApart(sStreet, sFar) * PATTERN_SIZE > ROUTE_NEAR)
	{
		sSeen.Init(sStreet.x * PATTERN_SIZE + PATTERN_SIZE / 2, sStreet.y * PATTERN_SIZE + PATTERN_SIZE / 2);
		iFar = Lesser(Greater(IsAlongX(psDoor->uiSide) ? sFar.y - sStreet.y : sFar.x - sStreet.x, -ROUTE_SEEN), ROUTE_SEEN) * PATTERN_SIZE;
		sSeen += SInt32Vec2(GetSideAlong(psDoor->uiSide).x * iFar, GetSideAlong(psDoor->uiSide).y * iFar);
		return FindOnLine(psDoor, sFine, sSeen);
	}
	if (!mpcPaths->FindWay(&masWay, bOut ? sStreet : sFar, bOut ? sFar : sStreet))
	{
		return iBest;
	}
	sMiddle.Init(PATTERN_SIZE / 2, PATTERN_SIZE / 2);
	sFrom = GetWalkFine(mpcPaths->GetRoom()->GetSpot(sStreet, sMiddle));
	sSeen = sFrom;
	for (ui = 1; (ui < masWay.NumElements()) && (ui <= ROUTE_SEEN); ui++)
	{
		sOut = *masWay.Get(bOut ? ui : masWay.NumElements() - 1 - ui);
		if (mpcPaths->GetRoom()->IsRoad(sOut.x, sOut.y))
		{
			break;
		}
		bBeside = abs(IsAlongX(psDoor->uiSide) ? sOut.x - sStreet.x : sOut.y - sStreet.y) <= 1;
		sOut = GetWalkFine(mpcPaths->GetRoom()->GetSpot(sOut, sMiddle));
		if (!bBeside && !mpcPaths->GetRoom()->IsStraight(sFrom, sOut))
		{
			break;
		}
		sSeen = sOut;
	}
	return FindOnLine(psDoor, sFine, sSeen);
}


//////////////////////////////////////////////////////////////////////////
//
// Where the line crosses it between two fine cells, one on each side, or as near to that as it's wide.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityRoutes::FindOnLine(SStreetDoor* psDoor, SInt32Vec2 sFine, SInt32Vec2 sSeen)
{
	SInt32Vec2	sIn;
	int32		iAlong;
	int32		iBest;
	int32		iFar;
	int32		iLeast;

	iBest = 0;
	iLeast = INT32_MAX;
	for (iAlong = -(int32)psDoor->uiBefore; iAlong <= (int32)psDoor->uiAfter; iAlong++)
	{
		sIn = psDoor->GetInside(iAlong);
		iFar = GetLineFar(sFine, sIn) + GetLineFar(sIn, sSeen);
		if (iFar < iLeast)
		{
			iLeast = iFar;
			iBest = iAlong;
		}
	}
	return iBest;
}


//////////////////////////////////////////////////////////////////////////
//
// Which doors somebody who only wants to be over the road goes in and out by for a crossing, and what it spares them.
//
//////////////////////////////////////////////////////////////////////////
void CCityRoutes::FindThrough(CCityRooms* pcRooms, SRouteCrossing* psCrossing)
{
	int32	iFar;
	int32	iEnd;

	psCrossing->iThrough = GetCrossingWidth(&psCrossing->sCrossing) * PATTERN_SIZE;
	psCrossing->iSaved = 0;
	for (iEnd = 0; iEnd < 2; iEnd++)
	{
		iFar = FindPublicDoor(pcRooms, psCrossing->asPlaces[iEnd], &psCrossing->auiDoors[iEnd]);
		psCrossing->iThrough += iFar;
		if (iFar == ROUTE_LOST)
		{
			psCrossing->auiDoors[0] = CITY_NONE;
			psCrossing->auiDoors[1] = CITY_NONE;
			return;
		}
	}
	iFar = GetWayFar(mpcWays->GetDoors()->Get(psCrossing->auiDoors[0])->sOutside, mpcWays->GetDoors()->Get(psCrossing->auiDoors[1])->sOutside);
	psCrossing->iSaved = (iFar != ROUTE_LOST) ? iFar - psCrossing->iThrough : 0;
}


//////////////////////////////////////////////////////////////////////////
//
// The nearest door to the street that there's a way to from there which is everybody's, and how far that is.  ROUTE_LOST if there's none, as in a school or
// a police station.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityRoutes::FindPublicDoor(CCityRooms* pcRooms, SPlace sPlace, uint16* puiDoor)
{
	uint16	uiPart;
	size	ui;
	int32	iFar;
	int32	iLeast;

	*puiDoor = CITY_NONE;
	iLeast = ROUTE_LOST;
	if (!IsPassedThrough(mpcPaths->GetLayout()->GetLots()->Get(mpcWays->GetLotOf(sPlace))->eUse))
	{
		return ROUTE_LOST;
	}
	uiPart = mpcWays->GetDoors()->Get(mpcWays->GetDoors()->GetDoorOf(sPlace))->uiPart;
	for (ui = uiPart; (ui < mpcWays->GetDoors()->NumDoors()) && mpcWays->IsSameLot(GetInside((uint16)ui), sPlace); ui++)
	{
		iFar = (mpcWays->GetDoors()->Get(ui)->uiPart == uiPart) ? GetPublicFar(pcRooms, GetInside((uint16)ui), sPlace) : ROUTE_LOST;
		if (iFar < iLeast)
		{
			iLeast = iFar;
			*puiDoor = (uint16)ui;
		}
	}
	return iLeast;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static bool IsForPassing(uint8 uiRoomKind)
{
	switch (uiRoomKind)
	{
	case RK_None:
	case RK_Core:
	case RK_Corridor:
	case RK_Lobby:
	case RK_Reception:
	case RK_Passage:
	case RK_Market:
		return true;
	default:
		return false;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// How far it is from one place in a building to another by the way that's gone, in fine cells, with the stairs or the lift.  ROUTE_LOST if it's through any
// room that isn't there to be walked through.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityRoutes::GetPublicFar(CCityRooms* pcRooms, SPlace sFrom, SPlace sTo)
{
	CArrayTemplate<SIndoorStep>	asSteps;
	SIndoorStep*				psStep;
	SInt32Vec2					sAt;
	size						ui;
	int32						iFar;
	int32						iAway;
	int32						i;

	asSteps.Init();
	iFar = mpcWays->FindWay(&asSteps, sFrom, sTo) ? mpcWays->GetFarByStair(sFrom, sTo) - GetCellsApart(GetPlaceFine(sFrom), GetPlaceFine(sTo)) : ROUTE_LOST;
	sAt = GetPlaceFine(sFrom);
	for (ui = 0; (ui < asSteps.NumElements()) && (iFar != ROUTE_LOST); ui++)
	{
		psStep = asSteps.Get(ui);
		iAway = Greater(GetCellsApart(sAt, psStep->sPlace), 1);
		for (i = 1; (i <= iAway) && (iFar != ROUTE_LOST); i++)
		{
			if (!IsForPassing(pcRooms->GetKind((sAt.x + (psStep->sPlace.x - sAt.x) * i / iAway) >> PATTERN_SHIFT, (sAt.y + (psStep->sPlace.y - sAt.y) * i / iAway) >> PATTERN_SHIFT, psStep->iStorey)))
			{
				iFar = ROUTE_LOST;
			}
		}
		iFar += (iFar != ROUTE_LOST) ? GetCellsApart(sAt, psStep->sPlace) : 0;
		sAt = psStep->sPlace;
	}
	asSteps.Kill();
	return iFar;
}


//////////////////////////////////////////////////////////////////////////
//
// Along the streets, in fine cells.  ROUTE_LOST if there's no way.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityRoutes::GetWayFar(SInt32Vec2 sFrom, SInt32Vec2 sTo) { return mpcPaths->FindWay(&masWay, sFrom, sTo) ? mpcPaths->GetFoundFar() : ROUTE_LOST; }


//////////////////////////////////////////////////////////////////////////
//
// What going from one game cell of the streets to another over a crossing can't be shorter than, without looking for the way.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityRoutes::GetLeastThrough(SRouteCrossing* psCrossing, bool bBack, SInt32Vec2 sFrom, SInt32Vec2 sTo)
{
	return (GetLineFar(sFrom, mpcWays->GetDoors()->Get(psCrossing->auiDoors[bBack ? 1 : 0])->sOutside) + GetLineFar(mpcWays->GetDoors()->Get(psCrossing->auiDoors[bBack ? 0 : 1])->sOutside, sTo)) * PATTERN_SIZE / LINE_PARTS + psCrossing->iThrough + ROUTE_WORTH;
}


//////////////////////////////////////////////////////////////////////////
//
// Marks which of the streets' game cells are on which side of a crossing: on a side are those that are nearer to its door through there from the door on the
// other side than along the streets.  Nobody's spared anything by it but between one of the one side and one of the other.
//
//////////////////////////////////////////////////////////////////////////
void CCityRoutes::FindSides(size uiCrossing)
{
	CArrayTemplate<uint16>	auiFar;
	SRouteCrossing*			psCrossing;
	SInt32Vec2				sCell;
	size					uiCell;
	size					uiCells;
	int32					iThrough;
	int32					iOne;
	int32					iOther;
	int32					iSide;

	psCrossing = masCrossings.Get(uiCrossing);
	if (psCrossing->iSaved <= ROUTE_WORTH)
	{
		return;
	}
	uiCells = (size)mpcPaths->GetSize()->x * mpcPaths->GetSize()->y;
	iThrough = psCrossing->iThrough / PATTERN_SIZE;
	auiFar.Init();
	auiFar.AddNum(uiCells);
	for (iSide = 0; iSide < 2; iSide++)
	{
		mpcPaths->GetMeasures()->Measure(mpcWays->GetDoors()->Get(psCrossing->auiDoors[iSide])->sOutside);
		for (uiCell = 0; uiCell < uiCells; uiCell++)
		{
			sCell.Init((int32)(uiCell % mpcPaths->GetSize()->x), (int32)(uiCell / mpcPaths->GetSize()->x));
			iOne = *auiFar.Get(uiCell);
			iOther = mpcPaths->GetMeasures()->GetMeasured(sCell);
			if (iSide == 0)
			{
				*auiFar.Get(uiCell) = (uint16)iOther;
			}
			else if ((iOne != FOOT_FAR_NONE) && (iOther != FOOT_FAR_NONE) && (abs(iOne - iOther) > iThrough))
			{
				*mauiSides.Get(uiCrossing * uiCells + uiCell) = (uint8)((iOne < iOther) ? 1 : 2);
			}
		}
	}
	auiFar.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Which of a crossing's sides a game cell is on, 1 or 2, or 0 if it's on neither.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityRoutes::GetSideOf(size uiCrossing, SInt32Vec2 sCell) { return *mauiSides.Get(uiCrossing * mpcPaths->GetSize()->x * mpcPaths->GetSize()->y + mpcPaths->GetIndex(sCell.x, sCell.y)); }


//////////////////////////////////////////////////////////////////////////
//
// Goes through two buildings and over what's between them instead of along the street that's the last part of a trip, if that's shorter.  The ways are
// only looked for where it could be.
//
//////////////////////////////////////////////////////////////////////////
bool CCityRoutes::GoThrough(CArrayTemplate<SRouteLeg>* pasDest)
{
	SRouteCrossing*	psCrossing;
	SStreetDoor*	psIn;
	SStreetDoor*	psOut;
	SInt32Vec2		sFrom;
	SInt32Vec2		sTo;
	SPlace			sAt;
	size			uiBest;
	size			ui;
	bool			bBest;
	int32			iSide;
	int32			iFar;
	int32			iLeast;

	sFrom = GetPlaceCell(pasDest->Tail()->sFrom);
	sTo = GetPlaceCell(pasDest->Tail()->sTo);
	uiBest = 0;
	bBest = false;
	iLeast = ROUTE_LOST;
	for (ui = 0; ui < masCrossings.NumElements(); ui++)
	{
		iSide = GetSideOf(ui, sFrom);
		if ((iSide == 0) || (GetSideOf(ui, sTo) != 3 - iSide))
		{
			continue;
		}
		iFar = GetLeastThrough(masCrossings.Get(ui), iSide == 2, sFrom, sTo);
		if (iFar < iLeast)
		{
			iLeast = iFar;
			uiBest = ui;
			bBest = iSide == 2;
		}
	}
	iFar = (iLeast != ROUTE_LOST) ? GetWayFar(sFrom, sTo) : ROUTE_LOST;
	if ((iFar == ROUTE_LOST) || (iLeast >= iFar))
	{
		return false;
	}
	psCrossing = masCrossings.Get(uiBest);
	psIn = mpcWays->GetDoors()->Get(psCrossing->auiDoors[bBest ? 1 : 0]);
	psOut = mpcWays->GetDoors()->Get(psCrossing->auiDoors[bBest ? 0 : 1]);
	if (GetWayFar(sFrom, psIn->sOutside) + psCrossing->iThrough + ROUTE_WORTH + GetWayFar(psOut->sOutside, sTo) >= iFar)
	{
		return false;
	}
	pasDest->RemoveAt(pasDest->NumElements() - 1);
	AddLeg(pasDest, RL_Street, GetStreetPlace(sFrom), GetStreetPlace(psIn->sOutside));
	sAt = AddWayOver(pasDest, MakeCityPlace(psIn->sInside, 0), (uint16)uiBest, bBest);
	AddLeg(pasDest, RL_Indoors, sAt, MakeCityPlace(psOut->sInside, 0));
	AddLeg(pasDest, RL_Street, GetStreetPlace(psOut->sOutside), GetStreetPlace(sTo));
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The parts of a trip, in order.  Without any bus or train if it's to be on foot.
//
//////////////////////////////////////////////////////////////////////////
void CCityRoutes::Plan(CArrayTemplate<SRouteLeg>* pasDest, SPlace sFrom, SPlace sTo, bool bOnFoot, int32 iCellTicks, bool bEscapes)
{
	SRouteEnd	asOut[ROUTE_ENDS];
	SRouteEnd	asIn[ROUTE_ENDS];
	SRouteEnd*	psOut;
	SRouteEnd*	psIn;
	SPlace		sAt;
	SPlace		sDoor;
	uint16		uiCrossing;
	size		uiLegs;
	bool		bBack;
	int32		iOuts;
	int32		iIns;
	int32		iOver;

	pasDest->ReInit();
	iOuts = FindEnds(asOut, sFrom, sTo, bEscapes);
	iIns = FindEnds(asIn, sTo, sFrom, false);
	if (mpcWays->IsSamePart(sFrom, sTo))
	{
		AddLeg(pasDest, RL_Indoors, sFrom, sTo);
		return;
	}
	iOver = ((asOut[0].uiDoor != CITY_NONE) && (asIn[0].uiDoor != CITY_NONE)) ? FindOver(sFrom, sTo, &uiCrossing, &bBack) : ROUTE_LOST;
	if ((FindShortest(asOut, iOuts, sFrom, asIn, iIns, sTo, iOver, &psOut, &psIn) == ROUTE_LOST) && (iOver != ROUTE_LOST))
	{
		sAt = AddWayOver(pasDest, sFrom, uiCrossing, bBack);
		AddLeg(pasDest, RL_Indoors, sAt, sTo);
		return;
	}

	sAt = sFrom;
	if (psOut->uiCrossing != CITY_NONE)
	{
		sAt = AddWayOver(pasDest, sAt, psOut->uiCrossing, psOut->bBack);
	}
	if (psOut->uiDoor != CITY_NONE)
	{
		AddLeg(pasDest, RL_Indoors, sAt, psOut->sInside);
	}
	if (psOut->uiEscape != CITY_NONE)
	{
		AddEscape(pasDest, sAt, psOut->uiEscape);
	}
	uiLegs = pasDest->NumElements();
	AddStreet(pasDest, psOut->sStreet, psIn->sStreet, bOnFoot, iCellTicks);
	GoStraightOut(pasDest, uiLegs, psOut->uiDoor);
	if (pasDest->NumElements() == uiLegs + 1)
	{
		GoThrough(pasDest);
	}
	if (psIn->uiDoor != CITY_NONE)
	{
		uiLegs = pasDest->NumElements();
		//Its crossing was found from the place to the street, and is gone over the other way.
		sDoor = psIn->sInside;
		if (psIn->uiCrossing != CITY_NONE)
		{
			sDoor = AddWayOver(pasDest, sDoor, psIn->uiCrossing, !psIn->bBack);
		}
		AddLeg(pasDest, RL_Indoors, sDoor, sTo);
		GoStraightIn(pasDest, uiLegs, psIn->uiDoor);
	}
}

