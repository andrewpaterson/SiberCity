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
#include "CityBehaviour.h"
#include "CityRides.h"
#include "StationBuskers.h"
#include "SavedItems.h"


#define PITCH_NEAR			3		//Game cells from the foot of the stairs at least,
#define PITCH_FAR			7		//and at most.
#define BUSKERS_FAR			60		//As far as anybody comes for it, in game cells.
#define BUSKERS_IN_100		20		//Who can sing.
#define BUSKERS_POOR		100		//What their household has less than.
#define BUSK_FROM			(8 * 60)
#define BUSK_UNTIL			(20 * 60)
#define BUSK_ONE_IN			3		//Hours of the day.
#define BUSK_STRENGTH		40
#define HEARD_FAR			5		//Game cells.
#define TIP_ONE_IN			15		//Who go by.
#define TIP					1
#define TIP_LEAVES			40		//What whoever gives has at least.


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CStationBuskers::Init(void)
{
	mpcPeople = NULL;
	masPitches.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CStationBuskers::Kill(void) { masPitches.Kill(); }


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CStationBuskers::Write(CFileWriter* pcFile) { return WriteItems(pcFile, &masPitches); }
bool CStationBuskers::Read(CFileReader* pcFile) { return ReadAllItems(pcFile, &masPitches); }
size CStationBuskers::NumPitches(void) const { return masPitches.NumElements(); }
SBuskersPitch* CStationBuskers::GetPitch(size uiPitch) { return masPitches.Get(uiPitch); }


//////////////////////////////////////////////////////////////////////////
//
// One for each platform that can be got to, if there's room for it.
//
//////////////////////////////////////////////////////////////////////////
void CStationBuskers::Make(CCityBehaviour* pcPeople, CCityRides* pcRides)
{
	SBuskersPitch	sPitch;
	SRideStop*		psStop;
	size			ui;

	mpcPeople = pcPeople;
	masPitches.ReInit();
	for (ui = 0; (pcRides != NULL) && (ui < pcRides->GetStops()->NumStops()); ui++)
	{
		psStop = pcRides->GetStops()->Get(ui);
		if ((psStop->uiPlatform != 0) && (psStop->uiFeet > 0) && FindPlace(psStop->asFeet[0], &sPitch.sPlace))
		{
			sPitch.uiWho = BEHAVIOUR_NONE;
			masPitches.Add(&sPitch);
		}
	}
	FindWho();
}


//////////////////////////////////////////////////////////////////////////
//
// Out of everybody's way, as near as can be.  Not where another is.
//
//////////////////////////////////////////////////////////////////////////
bool CStationBuskers::FindPlace(SInt32Vec2 sFoot, SPlace* psDest)
{
	SInt32Vec2	sCell;
	int32		iFar;
	size		ui;
	bool		bTaken;

	for (iFar = PITCH_NEAR; iFar <= PITCH_FAR; iFar++)
	{
		for (sCell.y = sFoot.y - iFar; sCell.y <= sFoot.y + iFar; sCell.y++)
		{
			for (sCell.x = sFoot.x - iFar; sCell.x <= sFoot.x + iFar; sCell.x++)
			{
				if (GetCellsApart(sCell, sFoot) != iFar)
				{
					continue;
				}
				*psDest = GetStreetPlace(sCell);
				bTaken = false;
				for (ui = 0; ui < masPitches.NumElements(); ui++)
				{
					bTaken |= masPitches.Get(ui)->sPlace.Is(*psDest);
				}
				if (!bTaken && mpcPeople->mcStanding.CanStand(*psDest) && mpcPeople->mcStanding.IsOutOfTheWay(*psDest, CITY_NONE) && mpcPeople->GetParts()->pcPaths->GetMeasures()->IsWithin(sFoot, sCell, 2 * PITCH_FAR))
				{
					return true;
				}
			}
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Those who were at it already when the city was read.
//
//////////////////////////////////////////////////////////////////////////
void CStationBuskers::FindWho(void)
{
	SPlace	sPlace;
	uint16	uiWho;
	size	ui;

	for (uiWho = 0; uiWho < mpcPeople->NumWhos(); uiWho++)
	{
		if (mpcPeople->GetTaskOf(uiWho) != PTA_Busk)
		{
			continue;
		}
		sPlace = mpcPeople->IsGoing(uiWho) ? mpcPeople->GetSteps()->Get(uiWho)->sPlace : mpcPeople->GetPlace(uiWho);
		for (ui = 0; ui < masPitches.NumElements(); ui++)
		{
			if (masPitches.Get(ui)->sPlace.Is(sPlace))
			{
				masPitches.Get(ui)->uiWho = uiWho;
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The nearest that's theirs already or nobody's, or as many as there are if they're all too far.
//
//////////////////////////////////////////////////////////////////////////
size CStationBuskers::FindFree(uint16 uiWho, SInt32Vec2 sCell)
{
	SBuskersPitch*	psPitch;
	size			uiNearest;
	size			ui;
	int32			iFar;
	int32			iNearest;

	uiNearest = masPitches.NumElements();
	iNearest = BUSKERS_FAR + 1;
	for (ui = 0; ui < masPitches.NumElements(); ui++)
	{
		psPitch = masPitches.Get(ui);
		iFar = GetCellsApart(GetPlaceCell(psPitch->sPlace), sCell);
		if (((psPitch->uiWho == BEHAVIOUR_NONE) || (psPitch->uiWho == uiWho)) && (iFar < iNearest))
		{
			uiNearest = ui;
			iNearest = iFar;
		}
	}
	return uiNearest;
}


//////////////////////////////////////////////////////////////////////////
//
// False if somebody else has it, or there isn't one.
//
//////////////////////////////////////////////////////////////////////////
bool CStationBuskers::Take(uint16 uiWho, size uiPitch)
{
	if ((uiPitch >= masPitches.NumElements()) || ((GetPitch(uiPitch)->uiWho != BEHAVIOUR_NONE) && (GetPitch(uiPitch)->uiWho != uiWho)))
	{
		return false;
	}
	GetPitch(uiPitch)->uiWho = uiWho;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Once a minute.
//
//////////////////////////////////////////////////////////////////////////
void CStationBuskers::Tick(void)
{
	SBuskersPitch*	psPitch;
	size			ui;

	if (mpcPeople->GetTicks() % TICKS_IN_MINUTE != 0)
	{
		return;
	}
	for (ui = 0; ui < masPitches.NumElements(); ui++)
	{
		psPitch = masPitches.Get(ui);
		if ((psPitch->uiWho != BEHAVIOUR_NONE) && (mpcPeople->GetTaskOf(psPitch->uiWho) != PTA_Busk))
		{
			psPitch->uiWho = BEHAVIOUR_NONE;
		}
		if ((psPitch->uiWho != BEHAVIOUR_NONE) && IsSinging(psPitch))
		{
			Hear(psPitch);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CStationBuskers::IsSinging(SBuskersPitch* psPitch)
{
	return !mpcPeople->IsGoing(psPitch->uiWho) && !mpcPeople->GetWalkers()->IsWalking(psPitch->uiWho) && mpcPeople->GetPlace(psPitch->uiWho).Is(psPitch->sPlace);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether somebody's singing near there.
//
//////////////////////////////////////////////////////////////////////////
bool CStationBuskers::IsHeardAt(SInt32Vec2 sCell)
{
	SBuskersPitch*	psPitch;
	size			ui;

	for (ui = 0; ui < masPitches.NumElements(); ui++)
	{
		psPitch = masPitches.Get(ui);
		if ((psPitch->uiWho != BEHAVIOUR_NONE) && (GetCellsApart(sCell, GetPlaceCell(psPitch->sPlace)) <= HEARD_FAR) && IsSinging(psPitch))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Some of those who go by in this minute give something.
//
//////////////////////////////////////////////////////////////////////////
void CStationBuskers::Hear(SBuskersPitch* psPitch)
{
	CCityWalkers*	pcWalkers;
	SCityWalker*	psWalker;
	uint16			uiWho;
	size			ui;

	pcWalkers = mpcPeople->GetWalkers();
	for (ui = 0; ui < pcWalkers->NumWalking(); ui++)
	{
		uiWho = pcWalkers->GetWalking(ui);
		psWalker = pcWalkers->Get(uiWho);
		if ((psWalker->uiLeg != WK_Street) || (GetCellsApart(GetWalkCell(psWalker->sPlace), GetPlaceCell(psPitch->sPlace)) > HEARD_FAR) || (mpcPeople->Random(1, TIP_ONE_IN) != 1))
		{
			continue;
		}
		if (CanGive(uiWho) && mpcPeople->PayFor(uiWho, TIP, MW_Person))
		{
			mpcPeople->EarnCash(psPitch->uiWho, TIP, MW_Person);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Not whoever's leaving the city for good: they're of no household any more, and it's to a station that they go.
//
//////////////////////////////////////////////////////////////////////////
bool CStationBuskers::CanGive(uint16 uiWho) { return (mpcPeople->GetPerson(uiWho)->uiHousehold != BEHAVIOUR_NONE) && (mpcPeople->GetHouseholdOf(uiWho)->iMoney >= TIP_LEAVES); }


//////////////////////////////////////////////////////////////////////////
//
// Whoever has no work, hardly any money and a voice goes to sing at a station when they've nothing better to do, properly dressed.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::FindBusking(uint16 uiWho, SWant* psWant)
{
	SCreature*	psCreature;
	bool		bAtIt;

	psCreature = GetCreature(uiWho);
	if ((!IsTaskAtRest(psWant->uiTask) && (psWant->uiTask != PTA_DressForHome)) || (psCreature->uiAge < CAG_Grown) || (GetPerson(uiWho)->uiPost != BEHAVIOUR_NONE) || (muiMinute < BUSK_FROM) || (muiMinute >= BUSK_UNTIL) || !HasHome(uiWho) || (psCreature->uiUnwell != 0) || !CanSing(uiWho))
	{
		return;
	}
	bAtIt = GetTaskOf(uiWho) == PTA_Busk;
	if (!bAtIt && ((GetHouseholdOf(uiWho)->iMoney >= BUSKERS_POOR) || (HashMix32(HashMix32(muiSeed * 353 + uiWho) + muiNow / 60) % BUSK_ONE_IN != 0) || (mcBuskers.FindFree(uiWho, GetHomeCell(uiWho)) >= mcBuskers.NumPitches())))
	{
		return;
	}
	psWant->Init(PTA_Busk, BUSK_STRENGTH, ITEM_NONE, BL_Duty, PDU_Money, BEHAVIOUR_NONE);
	DressFirst(uiWho, psWant);
}
bool CCityBehaviour::CanSing(uint16 uiWho) { return HashMix32(muiSeed * 353 + uiWho) % 100 < BUSKERS_IN_100; }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::FindPitch(uint16 uiWho, SPlace* psDest)
{
	size	uiPitch;

	uiPitch = mcBuskers.FindFree(uiWho, GetHomeCell(uiWho));
	if (!mcBuskers.Take(uiWho, uiPitch))
	{
		return false;
	}
	*psDest = mcBuskers.GetPitch(uiPitch)->sPlace;
	return true;
}

