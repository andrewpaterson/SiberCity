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
#include "CityBehaviour.h"


#define CALL_OFFICER_FAR	12		//Game cells that whoever needs the police sees one of them from,
#define CALL_PHONE_FAR		70		//and that they'd run to a telephone.


//////////////////////////////////////////////////////////////////////////
//
// Whether somebody can use a telephone of one of the city's areas, and where it is.  Those of a home that isn't their own they can't.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::HasPhone(uint16 uiWho, uint16 uiArea, SStepAt* psAt)
{
	uint32	uiSpot;

	if ((uiArea == BEHAVIOUR_NONE) || ((uiArea < msParts.pcHomes->NumDwellings()) && (!HasHome(uiWho) || (uiArea != GetHouseholdOf(uiWho)->uiDwelling))))
	{
		return false;
	}
	uiSpot = msParts.pcHomes->FindSpot(uiArea, PAT_Phone);
	if (uiSpot == HOME_SPOTS_NONE)
	{
		return false;
	}
	psAt->sPlace = GetSpot(uiSpot)->sPlace;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The nearest of the police who's at work and in sight, or BEHAVIOUR_NONE.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityBehaviour::FindOfficerNear(uint16 uiWho)
{
	uint16	uiPost;
	uint16	uiOfficer;
	uint16	uiFound;
	int32	iNearest;
	int32	iFar;

	uiFound = BEHAVIOUR_NONE;
	iNearest = INT32_MAX;
	for (uiPost = 0; uiPost < GetWork()->Num(); uiPost++)
	{
		uiOfficer = GetWork()->Get(uiPost)->uiWho;
		if ((GetWork()->Get(uiPost)->uiDress != PDR_Police) || (uiOfficer == BEHAVIOUR_NONE) || (uiOfficer == uiWho) || !GetWork()->IsWorking(uiOfficer) || !IsWithin(uiWho, uiOfficer, CALL_OFFICER_FAR))
		{
			continue;
		}
		iFar = msParts.pcWays->GetFar(GetPlace(uiWho), GetPlace(uiOfficer));
		if (iFar < iNearest)
		{
			iNearest = iFar;
			uiFound = uiOfficer;
		}
	}
	return uiFound;
}


//////////////////////////////////////////////////////////////////////////
//
// The nearest telephone in the streets, or HOME_SPOTS_NONE if there's none that they'd run to.
//
//////////////////////////////////////////////////////////////////////////
uint32 CCityBehaviour::FindCallBox(SInt32Vec2 sFrom)
{
	uint32	uiSpot;
	uint32	uiFound;
	uint16	uiOutdoors;
	int32	iNearest;
	int32	iFar;

	uiOutdoors = msParts.pcHomes->GetOutdoors();
	uiFound = HOME_SPOTS_NONE;
	iNearest = CALL_PHONE_FAR + 1;
	for (uiSpot = msParts.pcHomes->FindSpot(uiOutdoors, PAT_Phone); uiSpot != HOME_SPOTS_NONE; uiSpot = msParts.pcHomes->FindSpot(uiOutdoors, PAT_Phone, uiSpot))
	{
		iFar = GetCellsApart(GetPlaceCell(GetSpot(uiSpot)->sPlace), sFrom);
		if (iFar < iNearest)
		{
			iNearest = iFar;
			uiFound = uiSpot;
		}
	}
	return uiFound;
}


//////////////////////////////////////////////////////////////////////////
//
// Beside an officer who's in sight, or at a telephone: where they are, elsewhere in that building, or in the street.  With none of those
// they stay where they are, and shout.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::FindPhone(uint16 uiWho, SStepAt* psAt)
{
	SPlace	sPlace;
	uint32	uiSpot;
	uint16	uiOfficer;
	uint16	uiArea;

	psAt->sPlace = GetPlace(uiWho);
	uiOfficer = FindOfficerNear(uiWho);
	uiArea = msParts.pcHomes->GetAreaAt(psAt->sPlace);
	if (uiOfficer != BEHAVIOUR_NONE)
	{
		psAt->sPlace = GetPlace(uiOfficer);
	}
	else if (!HasPhone(uiWho, uiArea, psAt) && !HasPhone(uiWho, (uint16)((uiArea != BEHAVIOUR_NONE) ? GetArea(uiArea)->uiShared : BEHAVIOUR_NONE), psAt))
	{
		uiSpot = FindCallBox(msParts.pcWays->GetStreetCell(psAt->sPlace));
		psAt->sPlace = (uiSpot != HOME_SPOTS_NONE) ? GetSpot(uiSpot)->sPlace : psAt->sPlace;
	}
	if (!psAt->sPlace.Is(GetPlace(uiWho)) && mcStanding.FindFree(uiWho, psAt->sPlace, &sPlace) && mcStanding.Take(uiWho, sPlace))
	{
		psAt->sPlace = sPlace;
	}
}

