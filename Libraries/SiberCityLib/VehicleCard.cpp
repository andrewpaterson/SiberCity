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
#include "Carriers.h"
#include "CityRooms.h"
#include "VehicleCard.h"


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CVehicleCard::Init(void)
{
	uiVehicle = BEHAVIOUR_NONE;
	szName.Init();
	cDoing.Init();
	cOwner.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CVehicleCard::Kill(void)
{
	cOwner.Kill();
	cDoing.Kill();
	szName.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The card's of it from now on, whichever it was of.  A household's is said to be that of the first of them.
//
//////////////////////////////////////////////////////////////////////////
void CVehicleCard::Make(CCityBehaviour* pcPeople, uint16 uiWhich)
{
	SOwnedVehicle*	psVehicle;
	uint16			uiDriver;
	uint8			uiHome;

	Kill();
	Init();
	uiVehicle = uiWhich;
	psVehicle = pcPeople->GetVehicles()->Get(uiVehicle);
	AppendVehicleName(&szName, pcPeople, uiVehicle);
	uiDriver = pcPeople->GetDrives()->GetDriver(uiVehicle);
	if (!pcPeople->GetVehicles()->IsDriven(uiVehicle))
	{
		cDoing.Add("Parked");
	}
	else if (uiDriver != BEHAVIOUR_NONE)
	{
		cDoing.AddPhrase("Driven by ~", pcPeople, uiDriver);
	}
	else
	{
		cDoing.Add("On its way to be parked");
	}
	switch (psVehicle->uiOwnerKind)
	{
	case VO_Household:
		cOwner.Add("Belongs to ");
		cOwner.AddOwner(pcPeople, pcPeople->GetOwnerOfVehicle(uiVehicle));
		if (pcPeople->GetVehicles()->IsLent(psVehicle))
		{
			cOwner.Add(", and is lent to ");
			cOwner.AddOwner(pcPeople, MakeOwner(OW_Household, psVehicle->uiLentTo));
		}
		break;
	case VO_Work:
		cOwner.Add("Belongs to ");
		cOwner.AddOwner(pcPeople, pcPeople->GetOwnerOfVehicle(uiVehicle));
		uiHome = pcPeople->GetParts()->pcHomes->GetArea(psVehicle->uiOwner)->uiKind;
		cOwner.Add((uiHome == HK_None) ? ", for a stall" : ", for one of the ");
		cOwner.Add((uiHome == HK_None) ? "" : gaszHomeNames[uiHome]);
		cOwner.Add(" near by");
		break;
	case VO_Dealer:
		cOwner.Add((psVehicle->uiKind == VK_Scooter) ? "Belongs to a scooter shop, which asks " : "Belongs to a car dealer, who asks ");
		cOwner.Add(IntToString((int32)pcPeople->GetVehicles()->GetAsked(psVehicle->uiKind, psVehicle->uiPlace)));
		cOwner.Add(" for it");
		break;
	default:
		cOwner.Add(((psVehicle->uiKind == VK_Police) || (psVehicle->uiKind == VK_ArmouredVan)) ? "Belongs to the police" : ((psVehicle->uiKind == VK_Ambulance) ? "Belongs to a hospital" : "Belongs to the city"));
		break;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Such as "Police car".
//
//////////////////////////////////////////////////////////////////////////
void AppendVehicleName(CChars* pszDest, CCityBehaviour* pcPeople, uint16 uiVehicle)
{
	CChars	szKind;

	szKind.Init();
	pcPeople->GetVehicles()->Describe(&szKind, pcPeople->GetVehicles()->Get(uiVehicle));
	AppendWithoutArticle(pszDest, szKind.Text());
	pszDest->Append((pcPeople->GetStolenCars()->FindCar(uiVehicle) != NULL) ? ", stolen" : "");
	szKind.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void COutsiderCard::Init(void)
{
	szName.Init();
	cDoing.Init();
	cHome.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void COutsiderCard::Kill(void)
{
	cHome.Kill();
	cDoing.Kill();
	szName.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The card's of them from now on, whomever it was of.
//
//////////////////////////////////////////////////////////////////////////
void COutsiderCard::Make(CCityBehaviour* pcPeople, uint16 uiVehicle)
{
	CCityTraffic*	pcTraffic;
	size			uiWork;

	Kill();
	Init();
	pcTraffic = pcPeople->GetParts()->pcTraffic;
	AppendOutsiderName(&szName, pcPeople->GetSeed(), uiVehicle);
	if (uiVehicle >= OUTSIDER_WORK_FIRST)
	{
		uiWork = uiVehicle - OUTSIDER_WORK_FIRST;
		cDoing.Add(pcPeople->GetOutsiders()->IsAtWork(uiWork, pcPeople->GetDay(), pcPeople->GetMinuteOfDay()) ? GetOutsiderWorkName(pcPeople->GetOutsiders()->Get(uiWork)->uiKind) : "Has gone home");
	}
	else
	{
		cDoing.Add("Drives this ");
		cDoing.Add((uiVehicle < pcTraffic->NumVehicles()) ? gasVehicleKinds[pcTraffic->GetVehicle(uiVehicle)->uiKind].szName : "train");
	}
	cHome.Add("Lives outside the city");
}
