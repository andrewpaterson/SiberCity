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
// Who sees what's done in a city, and the cell or the bunk that whoever did it is put in.  How the police come for them and fetch them by car
// is in CityPoliceCars.cpp, and what they look away from in CityLaw.cpp.
//
//////////////////////////////////////////////////////////////////////////
#include "CityBehaviour.h"
#include "CityLayers.h"
#include "CityPlaces.h"


#define SEE_FAR			10		//Game cells.
#define CRIME_THEFT		60		//Of 255, what a square's known for after one.
#define CRIME_FIGHT		85


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityCases::Init(CPersonWorld* pcWorld)
{
	CPersonCases::Init(pcWorld);
	mpcPeople = (CCityBehaviour*)pcWorld;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityCases::TroubleAt(SPlace sPlace, uint8 uiKind)
{
	mpcPeople->GetLayers()->AddCrime(GetPlaceCell(sPlace), ((uiKind == CK_Theft) || (uiKind == CK_ShopTheft) || (uiKind == CK_Burglary) || (uiKind == CK_CarTheft)) ? CRIME_THEFT : CRIME_FIGHT);
	mpcPeople->GetOnlookers()->TellPaths();
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever's nearest of those who aren't young and are awake, or one of those who are up on a platform or aboard with them.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityCases::FindWitness(uint16 uiWho, uint16 uiAgainst)
{
	uint16	uiFound;
	uint16	uiOther;
	int32	iNearest;
	int32	iFar;

	if (mpcPeople->GetWalkers()->GetRiding()->IsRiding(uiWho) || mpcPeople->GetWalkers()->GetRiding()->IsAtPlatform(uiWho))
	{
		return mpcPeople->GetCrimes()->FindWitnessBeside(uiWho, uiAgainst);
	}
	uiFound = BEHAVIOUR_NONE;
	iNearest = INT32_MAX;
	for (uiOther = 0; uiOther < mpcPeople->NumWhos(); uiOther++)
	{
		if ((uiOther == uiWho) || (uiOther == uiAgainst) || (mpcPeople->GetCreature(uiOther)->uiAge < CAG_Teen) || !mpcPeople->IsWell(uiOther) || !mpcPeople->IsWithin(uiWho, uiOther, SEE_FAR) || mpcPeople->IsAsleep(uiOther))
		{
			continue;
		}
		iFar = mpcPeople->GetParts()->pcWays->GetFar(mpcPeople->GetPlace(uiWho), mpcPeople->GetPlace(uiOther));
		if (iFar < iNearest)
		{
			iNearest = iFar;
			uiFound = uiOther;
		}
	}
	return uiFound;
}


//////////////////////////////////////////////////////////////////////////
//
// The nearest bunk on foot of the police's cells that nobody's held at, or any that's free in the prison.  What can't be walked to is the
// farthest.
//
//////////////////////////////////////////////////////////////////////////
bool CCityCases::FindCell(uint16 uiWho, SPlace* psDest, bool bPrison)
{
	SPlace		sPlace;
	uint32		uiSpot;
	size		ui;
	int32		iFar;
	int32		iNearest;
	uint8		uiCase;
	bool		bTaken;

	if (bPrison)
	{
		return mpcPeople->GetPrison()->FindBunk(uiWho, psDest);
	}
	mpcPeople->GetParts()->pcPaths->GetMeasures()->Measure(mpcPeople->GetParts()->pcWays->GetDoors()->GetStreetCell(mpcPeople->GetPlace(uiWho)));
	iNearest = INT32_MAX;
	for (ui = mpcPeople->GetParts()->pcHomes->NumDwellings(); ui < mpcPeople->GetParts()->pcHomes->NumAreas(); ui++)
	{
		uiSpot = mpcPeople->GetParts()->pcHomes->FindSpot((uint16)ui, PAT_Cell);
		for (; uiSpot != HOME_SPOTS_NONE; uiSpot = mpcPeople->GetParts()->pcHomes->FindSpot((uint16)ui, PAT_Cell, uiSpot))
		{
			sPlace = mpcPeople->GetSpot(uiSpot)->sPlace;
			bTaken = false;
			for (uiCase = 0; uiCase < Num(); uiCase++)
			{
				bTaken = bTaken || ((Get(uiCase)->uiState == CS_Caught) && Get(uiCase)->sPlace.Is(sPlace));
			}
			iFar = mpcPeople->GetParts()->pcPaths->GetMeasures()->GetMeasured(mpcPeople->GetParts()->pcWays->GetDoors()->GetStreetCell(sPlace));
			if (!bTaken && (iFar < iNearest))
			{
				iNearest = iFar;
				*psDest = sPlace;
			}
		}
	}
	return iNearest != INT32_MAX;
}
