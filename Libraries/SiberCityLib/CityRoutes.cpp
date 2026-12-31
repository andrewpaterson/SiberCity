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


#define ROUTE_WORTH		40		//Fine cells shorter that a way has to be reckoned for it to be looked at.
#define ROUTE_LOST		0x40000000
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
	masWay.Init();
	mcEscapes.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCityRoutes::Kill(void)
{
	mcEscapes.Kill();
	masWay.Kill();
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
			masCrossings.Add(&sCrossing);
		}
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
	return mpcWays->GetFar(sFrom, psCrossing->asPlaces[bBack ? 1 : 0]) + GetCrossingWidth(&psCrossing->sCrossing) * PATTERN_SIZE;
}


//////////////////////////////////////////////////////////////////////////
//
// Where someone is who has just come in by a door.
//
//////////////////////////////////////////////////////////////////////////
SPlace CCityRoutes::GetInside(uint16 uiDoor) { return MakeCityPlace(mpcWays->GetDoors()->Get(uiDoor)->sInside, 0); }


//////////////////////////////////////////////////////////////////////////
//
// How someone who's somewhere can be out on a street: the first is by their own building's door, or none if they're out
// already.  Going in is the same the other way about.  Returns how many there are.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityRoutes::FindEnds(SRouteEnd* pasEnds, SPlace sPlace, bool bEscapes)
{
	SRouteCrossing*	psCrossing;
	SRouteEnd*		psEnd;
	size			ui;
	uint16			uiLot;
	uint16			uiEscape;
	int32			iFrom;
	int32			iEnds;

	pasEnds[0].uiDoor = mpcWays->GetDoors()->GetDoorOf(sPlace);
	pasEnds[0].uiCrossing = CITY_NONE;
	pasEnds[0].bBack = false;
	pasEnds[0].uiEscape = CITY_NONE;
	pasEnds[0].sStreet = GetPlaceCell(sPlace);
	pasEnds[0].iFar = 0;
	if (pasEnds[0].uiDoor == CITY_NONE)
	{
		return 1;
	}
	pasEnds[0].sStreet = mpcWays->GetDoors()->Get(pasEnds[0].uiDoor)->sOutside;
	pasEnds[0].iFar = mpcWays->GetFar(sPlace, GetInside(pasEnds[0].uiDoor));
	iEnds = 1;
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
				psEnd->uiEscape = CITY_NONE;
				psEnd->sStreet = mpcWays->GetDoors()->Get(psEnd->uiDoor)->sOutside;
				psEnd->iFar = GetFarOver((uint16)ui, psEnd->bBack, sPlace) + mpcWays->GetFar(psCrossing->asPlaces[1 - iFrom], GetInside(psEnd->uiDoor));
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
		psEnd->sStreet = mcEscapes.Get(uiEscape)->sStreet;
		psEnd->iFar = mcEscapes.GetFar(uiEscape, sPlace);
		iEnds++;
	}
	return iEnds;
}


//////////////////////////////////////////////////////////////////////////
//
// A crossing between the buildings that two places are in, that gets there by the least.
//
//////////////////////////////////////////////////////////////////////////
bool CCityRoutes::FindOver(SPlace sFrom, SPlace sTo, uint16* puiCrossing, bool* pbBack)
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
				iFar = GetFarOver((uint16)ui, iEnd == 1, sFrom) + mpcWays->GetFar(psCrossing->asPlaces[1 - iEnd], sTo);
				if (iFar < iLeast)
				{
					iLeast = iFar;
					*puiCrossing = (uint16)ui;
					*pbBack = iEnd == 1;
				}
			}
		}
	}
	return iLeast != ROUTE_LOST;
}


//////////////////////////////////////////////////////////////////////////
//
// All of the way in fine cells, once it's been looked for.  ROUTE_LOST if there isn't one.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityRoutes::GetStreetFar(SRouteEnd* psOut, SRouteEnd* psIn)
{
	return mpcPaths->FindWay(&masWay, psOut->sStreet, psIn->sStreet) ? psOut->iFar + psIn->iFar + (int32)masWay.NumElements() * PATTERN_SIZE : ROUTE_LOST;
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
	bool		bBack;
	int32		iOuts;
	int32		iIns;
	int32		iFar;
	int32		iPlain;
	int32		iLeast;
	int32		i;
	int32		j;

	pasDest->ReInit();
	iOuts = FindEnds(asOut, sFrom, bEscapes);
	iIns = FindEnds(asIn, sTo, false);
	if (mpcWays->IsSamePart(sFrom, sTo))
	{
		AddLeg(pasDest, RL_Indoors, sFrom, sTo);
		return;
	}
	if ((asOut[0].uiDoor != CITY_NONE) && (asIn[0].uiDoor != CITY_NONE) && FindOver(sFrom, sTo, &uiCrossing, &bBack))
	{
		sAt = AddWayOver(pasDest, sFrom, uiCrossing, bBack);
		AddLeg(pasDest, RL_Indoors, sAt, sTo);
		return;
	}

	//By the nearest doors, unless another building's are nearer the other end.
	psOut = &asOut[0];
	psIn = &asIn[0];
	iPlain = 0;
	iLeast = ROUTE_LOST;
	for (i = 0; i < iOuts; i++)
	{
		for (j = 0; j < iIns; j++)
		{
			iFar = asOut[i].iFar + asIn[j].iFar + GetCellsApart(asOut[i].sStreet, asIn[j].sStreet) * PATTERN_SIZE;
			iPlain = ((i == 0) && (j == 0)) ? iFar : iPlain;
			if ((iFar < iLeast) && ((iFar + ROUTE_WORTH < iPlain) || ((i == 0) && (j == 0))))
			{
				iLeast = iFar;
				psOut = &asOut[i];
				psIn = &asIn[j];
			}
		}
	}
	if (((psOut != &asOut[0]) || (psIn != &asIn[0])) && (GetStreetFar(psOut, psIn) >= GetStreetFar(&asOut[0], &asIn[0])))
	{
		psOut = &asOut[0];
		psIn = &asIn[0];
	}

	sAt = sFrom;
	if (psOut->uiCrossing != CITY_NONE)
	{
		sAt = AddWayOver(pasDest, sAt, psOut->uiCrossing, psOut->bBack);
	}
	if (psOut->uiDoor != CITY_NONE)
	{
		AddLeg(pasDest, RL_Indoors, sAt, GetInside(psOut->uiDoor));
	}
	if (psOut->uiEscape != CITY_NONE)
	{
		AddEscape(pasDest, sAt, psOut->uiEscape);
	}
	AddStreet(pasDest, psOut->sStreet, psIn->sStreet, bOnFoot, iCellTicks);
	if (psIn->uiDoor != CITY_NONE)
	{
		//Its crossing was found from the place to the street, and is gone over the other way.
		sDoor = GetInside(psIn->uiDoor);
		if (psIn->uiCrossing != CITY_NONE)
		{
			sDoor = AddWayOver(pasDest, sDoor, psIn->uiCrossing, !psIn->bBack);
		}
		AddLeg(pasDest, RL_Indoors, sDoor, sTo);
	}
}

