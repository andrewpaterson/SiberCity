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
// Where the police come to, who of them asks round after a killing, and which of them are paid to let somebody go.
//
//////////////////////////////////////////////////////////////////////////
#include "ProceduralLib/PersonTasks.h"
#include "CityBehaviour.h"
#include "City.h"
#include "CityPlaces.h"


#define FOUND_OUT_ONE_IN	6		//Of the times that an officer looks away.
#define OFFICER_INSTEAD		100000	//How much farther a detective may be than another officer and still be who goes.


//////////////////////////////////////////////////////////////////////////
//
// The nearest detective who's at their desk, or any other officer who isn't after somebody where there's none.  BEHAVIOUR_NONE if they're all busy.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityBehaviour::FindDetective(SPlace sTo)
{
	SPost*	psPost;
	uint16	uiPost;
	uint16	uiFound;
	int32	iFar;
	int32	iNearest;

	uiFound = BEHAVIOUR_NONE;
	iNearest = INT32_MAX;
	for (uiPost = 0; uiPost < GetWork()->Num(); uiPost++)
	{
		psPost = GetWork()->Get(uiPost);
		if ((psPost->uiWho == BEHAVIOUR_NONE) || !GetWork()->IsWorking(psPost->uiWho) || !(IsDetective(psPost) || (psPost->uiDress == PDR_Police)) || GetCrimes()->IsBusyWithLaw(psPost->uiWho) || (GetTaskOf(psPost->uiWho) == PTA_AskRound))
		{
			continue;
		}
		iFar = msParts.pcWays->GetFar(GetPlace(psPost->uiWho), sTo) + (IsDetective(psPost) ? 0 : OFFICER_INSTEAD);
		if (iFar < iNearest)
		{
			iNearest = iFar;
			uiFound = psPost->uiWho;
		}
	}
	return uiFound;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::IsDetective(SPost* psPost)
{
	return (psPost->uiTask == PTA_WorkAtDesk) && (psPost->uiWorkplace != POST_NO_WORKPLACE) && (GetArea(psPost->uiWorkplace)->uiKind == HK_Police);
}


//////////////////////////////////////////////////////////////////////////
//
// They come to a slum only for a killing.
//
//////////////////////////////////////////////////////////////////////////
bool CCityCases::IsLawKept(SPlace sPlace, uint8 uiKind)
{
	SInt32Vec2	sCell;
	SLayoutLot*	psLot;

	if ((uiKind == CK_Killing) || (uiKind == CK_Bribe))
	{
		return true;
	}
	sCell = GetPlaceCell(sPlace);
	psLot = mpcPeople->GetParts()->pcCity->GetLayout()->GetLotAt(sCell.x, sCell.y);
	return (psLot == NULL) || (mpcPeople->GetParts()->pcCity->GetLayout()->GetDistrictOf(psLot) != CD_Slum);
}


//////////////////////////////////////////////////////////////////////////
//
// An officer whom a family pays doesn't see any of its people, and is found out sooner or later.
//
//////////////////////////////////////////////////////////////////////////
bool CCityCases::LooksAway(uint16 uiOfficer, uint16 uiWho)
{
	if (!mpcPeople->GetFamilies()->IsBoughtOfficer(uiOfficer) || (mpcPeople->GetFamilies()->FindFamilyOf(uiWho) != mpcPeople->GetFamilies()->FindFamilyOf(uiOfficer)))
	{
		return false;
	}
	if (mpcPeople->Random(1, FOUND_OUT_ONE_IN) == 1)
	{
		AddTold(uiOfficer, BEHAVIOUR_NONE, CK_Bribe);
	}
	return true;
}
