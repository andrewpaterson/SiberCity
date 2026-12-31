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
#include <string.h>
#include "BelongingsCard.h"
#include "CityPlaces.h"
#include "DeathsCard.h"


//////////////////////////////////////////////////////////////////////////
//
//
//
//
//////////////////////////////////////////////////////////////////////////
void CDeathsCard::Init(void)
{
	asDeaths.Init();
	iDied = 0;
	memset(aiBy, 0, sizeof(aiBy));
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//
//////////////////////////////////////////////////////////////////////////
void CDeathsCard::Kill(void) { asDeaths.Kill(); }


//////////////////////////////////////////////////////////////////////////
//
// As it is now, whatever was on it.
//
//////////////////////////////////////////////////////////////////////////
void CDeathsCard::Make(CCityBehaviour* pcPeople)
{
	SDeathOnCard	sDeath;
	SDead*			psDead;
	size			ui;

	Kill();
	Init();
	iDied = (int32)pcPeople->GetEstate()->NumDead();
	for (ui = pcPeople->GetEstate()->NumDead(); ui > 0; ui--)
	{
		psDead = pcPeople->GetEstate()->GetDead(ui - 1);
		aiBy[psDead->uiBy]++;
		if (asDeaths.NumElements() < DEATHS_LISTED)
		{
			sDeath.uiDead = (uint16)(ui - 1);
			sDeath.uiYears = psDead->uiYears;
			sDeath.iDays = pcPeople->GetDaysSince(psDead->uiDay);
			sDeath.szBy = GetHurtBy(psDead->uiBy);
			sDeath.szPlace = FindPlace(pcPeople, psDead->sPlace);
			asDeaths.Add(&sDeath);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Such as "12 so far: 7 from an illness, 5 from being shot".
//
//////////////////////////////////////////////////////////////////////////
void CDeathsCard::AppendCauses(CChars* pszDest)
{
	bool	bAny;
	int32	i;

	pszDest->Append(iDied)->Append(" so far");
	bAny = false;
	for (i = 0; i < HB_Num; i++)
	{
		if (aiBy[i] > 0)
		{
			pszDest->Append(bAny ? ", " : ": ")->Append(aiBy[i])->Append(" from ")->Append(GetHurtBy((uint8)i));
			bAny = true;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What the home or the work place is that it's in, or what's built there if it's in none, as in a hall or a park.
//
//////////////////////////////////////////////////////////////////////////
const char* CDeathsCard::FindPlace(CCityBehaviour* pcPeople, SPlace sPlace)
{
	const char*	szPhrase;
	uint16		uiUnit;
	uint16		uiLot;

	uiUnit = pcPeople->GetDoors()->GetUnitAt(sPlace);
	if (uiUnit != CITY_NONE)
	{
		szPhrase = GetUnitPhrase(pcPeople->GetParts()->pcCity->GetRooms()->GetHome(uiUnit)->uiKind);
		if (szPhrase[0] != 0)
		{
			return szPhrase;
		}
	}
	uiLot = (GetPlaceStorey(sPlace) != CITY_PLACE_INSIDE) ? pcPeople->GetParts()->pcWays->GetLotOf(sPlace) : FindLotInside(pcPeople->GetParts()->pcCity->GetRecords()->GetLots(), sPlace);
	return (uiLot != CITY_NONE) ? gaszLotUseNames[pcPeople->GetParts()->pcCity->GetRecords()->GetLot(uiLot)->uiUse] : "street";
}

