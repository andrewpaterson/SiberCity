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


#define LIKES_OWN_SEX		10		//Of 100.


//////////////////////////////////////////////////////////////////////////
//
// A man and a woman, or two alike who'd both have it so.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::MayPair(uint16 uiWho, uint16 uiOther)
{
	bool	bAlike;

	bAlike = (GetLook(uiWho)->uiBuild == PB_Woman) == (GetLook(uiOther)->uiBuild == PB_Woman);
	return HasHome(uiWho) && HasHome(uiOther) && (LikesOwnSex(uiWho) == bAlike) && (LikesOwnSex(uiOther) == bAlike);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::LikesOwnSex(uint16 uiWho) { return HashMix32(muiSeed * 149 + uiWho) % 100 < LIKES_OWN_SEX; }
bool CCityBehaviour::IsLetByBed(uint16 uiDwelling) { return msParts.pcHomes->GetArea(uiDwelling)->uiKind == HK_SharedFlat; }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::HasPartnerHere(uint16 uiWho)
{
	uint16	uiPartner;

	uiPartner = GetCouples()->GetPartner(uiWho);
	return (uiPartner != BEHAVIOUR_NONE) && (GetPerson(uiPartner)->uiHousehold == GetPerson(uiWho)->uiHousehold);
}


//////////////////////////////////////////////////////////////////////////
//
// On its floor, or if there's no room for that, at the first thing in it.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::FindDwellingPlace(uint16 uiDwelling, SPlace* psDest)
{
	uint32	uiSpot;

	uiSpot = msParts.pcHomes->FindFloorSpot(uiDwelling, 0);
	uiSpot = (uiSpot == HOME_SPOTS_NONE) ? msParts.pcHomes->GetArea(uiDwelling)->uiFirstSpot : uiSpot;
	*psDest = msParts.pcHomes->GetSpot(uiSpot)->sPlace;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// To work, to school and to a nursery, from a home that they've just moved to.  A baby has the cot that's nearest now.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::LearnWays(uint16 uiHousehold)
{
	uint16	uiWho;

	for (uiWho = mpHouseholds->Get(uiHousehold)->uiFirst; uiWho != BEHAVIOUR_NONE; uiWho = mpHouseholds->GetNext(uiWho))
	{
		if (GetPerson(uiWho)->uiPost == BEHAVIOUR_NONE)
		{
			continue;
		}
		if ((GetCreature(uiWho)->uiAge == CAG_Baby) && !GetWork()->IsAtPost(uiWho))
		{
			GetWork()->Give(uiWho, BEHAVIOUR_NONE);
		}
		else
		{
			mcWayTimes.MeasureToWork(uiWho);
		}
	}
	FitNursery(uiHousehold);
}
