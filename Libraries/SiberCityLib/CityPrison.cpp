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
//////////////////////////////////////////////////////////////////////////
//
// Where those in the prison sleep, eat, are out in the yard and talk with whoever comes to see them.  A city has one prison, or none.
//
//////////////////////////////////////////////////////////////////////////
#include "BaseLib/HashOf.h"
#include "CityBehaviour.h"


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityPrison::Init(CPersonWorld* pcWorld)
{
	CPersonPrison::Init(pcWorld);
	mpcPeople = (CCityBehaviour*)pcWorld;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CCityPrison::IsArea(uint16 uiArea) { return (uiArea != BEHAVIOUR_NONE) && (mpcPeople->GetArea(uiArea)->uiArea == HA_Firm) && (mpcPeople->GetArea(uiArea)->uiKind == HK_Prison); }


//////////////////////////////////////////////////////////////////////////
//
// Every one of the prison's of a kind, on all of its storeys and in the yard.
//
//////////////////////////////////////////////////////////////////////////
void CCityPrison::FindSpots(uint8 uiAt, CArrayTemplate<uint32>* pauiDest)
{
	CCityHomes*	pcHomes;
	uint32		uiSpot;
	uint16		ui;

	pcHomes = mpcPeople->GetParts()->pcHomes;
	for (ui = (uint16)pcHomes->NumDwellings(); ui < pcHomes->NumAreas(); ui++)
	{
		if (!IsArea(ui) && ((uiAt != PAT_PrisonYard) || (ui != pcHomes->GetOutdoors())))
		{
			continue;
		}
		for (uiSpot = pcHomes->FindSpot(ui, uiAt); uiSpot != HOME_SPOTS_NONE; uiSpot = pcHomes->FindSpot(ui, uiAt, uiSpot))
		{
			pauiDest->Add(&uiSpot);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether it's somebody's who's in there, or who's on the way.
//
//////////////////////////////////////////////////////////////////////////
bool CCityPrison::IsBunkTaken(SPlace sPlace)
{
	size	ui;
	uint8	uiCase;

	for (ui = 0; ui < Num(); ui++)
	{
		if (Get(ui)->sBunk.Is(sPlace))
		{
			return true;
		}
	}
	for (uiCase = 0; uiCase < mpcPeople->GetCases()->Num(); uiCase++)
	{
		if ((mpcPeople->GetCases()->Get(uiCase)->uiState == CS_Caught) && mpcPeople->GetCases()->Get(uiCase)->sPlace.Is(sPlace))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Any of the prison's bunks that nobody has.  False if there's none, or no prison.
//
//////////////////////////////////////////////////////////////////////////
bool CCityPrison::FindBunk(uint16 uiWho, SPlace* psDest)
{
	CArrayTemplate<uint32>	auiSpots;
	SPlace					sPlace;
	size					uiFirst;
	size					ui;
	bool					bFound;

	auiSpots.Init();
	FindSpots(CPA_PrisonBunk, &auiSpots);
	uiFirst = HashMix32(mpcPeople->GetSeed() + uiWho * 167u + ((uint32)mpcPeople->GetNow() << 16));
	bFound = false;
	for (ui = 0; (ui < auiSpots.NumElements()) && !bFound; ui++)
	{
		sPlace = mpcPeople->GetSpot(*auiSpots.Get((uiFirst + ui) % auiSpots.NumElements()))->sPlace;
		if (!IsBunkTaken(sPlace))
		{
			*psDest = sPlace;
			bFound = true;
		}
	}
	auiSpots.Kill();
	return bFound;
}


//////////////////////////////////////////////////////////////////////////
//
// Those that a visitor can sit at.
//
//////////////////////////////////////////////////////////////////////////
uint8 CCityPrison::NumBooths(void)
{
	CArrayTemplate<uint32>	auiSpots;
	uint8					uiBooths;

	auiSpots.Init();
	FindSpots(PAT_Booth, &auiSpots);
	uiBooths = (uint8)auiSpots.NumElements();
	auiSpots.Kill();
	return uiBooths;
}


//////////////////////////////////////////////////////////////////////////
//
// The one of some spots that's nearest to where somebody is.
//
//////////////////////////////////////////////////////////////////////////
size CCityPrison::FindNearestSpot(CArrayTemplate<uint32>* pauiSpots, SPlace sPlace)
{
	size	uiNearest;
	size	ui;
	int32	iFar;
	int32	iLeast;

	uiNearest = 0;
	iLeast = INT32_MAX;
	for (ui = 0; ui < pauiSpots->NumElements(); ui++)
	{
		iFar = mpcPeople->GetParts()->pcWays->GetFar(sPlace, mpcPeople->GetSpot(*pauiSpots->Get(ui))->sPlace);
		if (iFar < iLeast)
		{
			iLeast = iFar;
			uiNearest = ui;
		}
	}
	return uiNearest;
}


//////////////////////////////////////////////////////////////////////////
//
// Where in the prison somebody's to be, whether they're held there or have come to see somebody.  A visitor has the booth that they were
// given and whoever they came to see is across the glass from them.  In the canteen and the yard it's one that nobody has, another each
// time, and if they're all taken it's beside one.
//
//////////////////////////////////////////////////////////////////////////
bool CCityPrison::FindPlace(uint16 uiWho, uint8 uiAt, SStepAt* psAt)
{
	CArrayTemplate<uint32>	auiSpots;
	SPrisoner*				psPrisoner;
	SPlace					sPlace;
	size					uiFirst;
	size					ui;
	size					uiSpots;

	psPrisoner = (uiAt == PAT_Booth) ? FindVisited(uiWho) : Find(uiWho);
	if (psPrisoner == NULL)
	{
		return false;
	}
	auiSpots.Init();
	FindSpots(uiAt, &auiSpots);
	uiSpots = auiSpots.NumElements();
	if (uiSpots == 0)
	{
		auiSpots.Kill();
		return false;
	}
	uiFirst = HashMix32(mpcPeople->GetSeed() + uiWho * 173u + ((uint32)mpcPeople->GetNow() << 16)) % uiSpots;
	if (uiAt == PAT_Booth)
	{
		uiFirst = psPrisoner->uiBooth % uiSpots;
	}
	else if ((uiAt == PAT_BoothInside) && (psPrisoner->uiVisitor != BEHAVIOUR_NONE))
	{
		uiFirst = FindNearestSpot(&auiSpots, mpcPeople->GetPlace(psPrisoner->uiVisitor));
	}
	for (ui = 0; (ui < uiSpots) && mpcPeople->GetSpots()->IsAnothers(uiWho, mpcPeople->GetSpot(*auiSpots.Get((uiFirst + ui) % uiSpots))->sPlace); ui++)
	{
	}
	psAt->sPlace = mpcPeople->GetSpot(*auiSpots.Get((uiFirst + ui) % uiSpots))->sPlace;
	auiSpots.Kill();
	if (!mpcPeople->GetStanding()->Take(uiWho, psAt->sPlace) && mpcPeople->GetStanding()->FindFree(uiWho, psAt->sPlace, &sPlace) && mpcPeople->GetStanding()->Take(uiWho, sPlace))
	{
		psAt->sPlace = sPlace;
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The one that whoever's in the prison, or has come to see somebody there, is at.  HOME_SPOTS_NONE if they're at none.
//
//////////////////////////////////////////////////////////////////////////
uint32 CCityPrison::FindSpotAt(uint16 uiWho, SPlace sPlace)
{
	uint16	uiArea;

	if (!IsIn(uiWho) && (mpcPeople->GetTaskOf(uiWho) != PTA_VisitPrison))
	{
		return HOME_SPOTS_NONE;
	}
	uiArea = mpcPeople->GetParts()->pcHomes->GetAreaAt(sPlace);
	if (IsArea(uiArea))
	{
		return mpcPeople->GetParts()->pcHomes->FindSpotAt(uiArea, sPlace);
	}
	return (mpcPeople->GetTaskOf(uiWho) == PTA_PrisonYard) ? mpcPeople->GetParts()->pcHomes->FindSpotAt(mpcPeople->GetParts()->pcHomes->GetOutdoors(), sPlace) : HOME_SPOTS_NONE;
}
