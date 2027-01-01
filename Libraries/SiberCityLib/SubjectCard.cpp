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
#include <ctype.h>
#include <string.h>
#include "BelongingsCard.h"
#include "BuildingNames.h"
#include "Carriers.h"
#include "City.h"
#include "CityHomes.h"
#include "CityPlaces.h"
#include "CityRoomAir.h"
#include "CityRooms.h"
#include "CityWeather.h"
#include "OutdoorSpots.h"
#include "Props.h"
#include "SubjectCard.h"
#include "TableRows.h"


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CSubjectCard::Init(void)
{
	szName.Init();
	cDoing.Init();
	cOwner.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CSubjectCard::Kill(void)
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
void CSubjectCard::MakeVehicle(CCityBehaviour* pcPeople, uint16 uiVehicle)
{
	SOwnedVehicle*	psVehicle;
	uint16			uiDriver;
	uint8			uiHome;

	Kill();
	Init();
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
	if (psVehicle->uiCargo > 0)
	{
		cDoing.Add(", with ");
		cDoing.Add(IntToString((int32)psVehicle->uiCargo));
		cDoing.Add((psVehicle->uiKind == VK_RubbishTruck) ? ((psVehicle->uiCargo > 1) ? " sacks in it" : " sack in it") : ((psVehicle->uiCargo > 1) ? " crates in it" : " crate in it"));
	}
	switch (psVehicle->uiOwnerKind)
	{
	case VO_Household:
		cOwner.Add("Belongs to ");
		cOwner.AddOwner(pcPeople, pcPeople->GetOwning()->GetOfVehicle(uiVehicle));
		if (pcPeople->GetVehicles()->IsLent(psVehicle))
		{
			cOwner.Add(", and is lent to ");
			cOwner.AddOwner(pcPeople, MakeOwner(OW_Household, psVehicle->uiLentTo));
		}
		break;
	case VO_Work:
		cOwner.Add("Belongs to ");
		cOwner.AddOwner(pcPeople, pcPeople->GetOwning()->GetOfVehicle(uiVehicle));
		uiHome = pcPeople->GetParts()->pcHomes->GetArea(psVehicle->uiOwner)->uiKind;
		cOwner.Add((uiHome == HK_None) ? ", for a stall" : ", for one of the ");
		cOwner.Add((uiHome == HK_None) ? "" : gaszHomeNames[uiHome]);
		cOwner.Add(" near by");
		break;
	case VO_Dealer:
		cOwner.Add((psVehicle->uiKind == VK_Scooter) ? "Belongs to a scooter shop, which asks " : "Belongs to a car dealer, who asks ");
		cOwner.Add(IntToString((int32)pcPeople->GetVehicles()->GetSales()->GetAsked(psVehicle->uiKind, psVehicle->uiPlace)));
		cOwner.Add(" for it");
		break;
	default:
		cOwner.Add(((psVehicle->uiKind == VK_Police) || (psVehicle->uiKind == VK_ArmouredVan)) ? "Belongs to the police" : ((psVehicle->uiKind == VK_Ambulance) ? "Belongs to a hospital" : "Belongs to the city"));
		break;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The outsider at the wheel of a bus, a train or what only passes through, that nobody in the city drives.  Which is as the CCityRides
// number them: a train comes after all of the traffic's.  As they're nobody's, where they live is there in place of whose they are.
//
//////////////////////////////////////////////////////////////////////////
void CSubjectCard::MakeOutsider(CCityBehaviour* pcPeople, uint16 uiVehicle)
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
	cOwner.Add("Lives outside the city");
}


//////////////////////////////////////////////////////////////////////////
//
// The card's of it from now on, whatever it was of.
//
//////////////////////////////////////////////////////////////////////////
void CSubjectCard::MakeThing(CCityBehaviour* pcPeople, const SChosenThing* psThing)
{
	Kill();
	Init();
	if (psThing->bRoom)
	{
		MakeRoom(pcPeople, psThing->sPlace);
	}
	else
	{
		MakeProp(pcPeople, psThing->sCell, &psThing->sProp);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CSubjectCard::MakeRoom(CCityBehaviour* pcPeople, SPlace sPlace)
{
	CCityRooms*	pcRooms;
	CChars		szAir;
	uint16		uiRoom;
	uint16		uiArea;

	pcRooms = pcPeople->GetParts()->pcCity->GetRooms();
	uiRoom = pcPeople->GetRoomAt(sPlace);
	AppendCapital(&szName, gasRoomKinds[pcRooms->GetRoom(uiRoom)->uiKind].szName);
	szAir.Init();
	AppendDegrees(&szAir, pcPeople->GetAir()->GetRoomDegrees(uiRoom));
	szAir.Append((pcPeople->GetAir()->GetRoomSmoke(uiRoom) > AIR_TOO_SMOKY) ? ", smoky" : "");
	cDoing.Add(szAir.Text());
	szAir.Kill();
	AddWhere(pcPeople, sPlace);
	cOwner.Add("Belongs to ");
	cOwner.AddOwner(pcPeople, pcPeople->GetOwning()->GetAt(sPlace));
	uiArea = pcPeople->GetParts()->pcHomes->GetAreaAt(sPlace);
	AddMade(pcPeople, uiArea);
	AddProtection(pcPeople, uiArea);
	AddUse(pcPeople, uiArea, false);
}


//////////////////////////////////////////////////////////////////////////
//
// A line of its own, before whose it is.
//
//////////////////////////////////////////////////////////////////////////
void CSubjectCard::AddWhere(CCityBehaviour* pcPeople, SPlace sPlace)
{
	AppendBuilding(&cOwner.szText, pcPeople, sPlace);
	cOwner.Add(cOwner.Empty() ? "" : "\n");
}


//////////////////////////////////////////////////////////////////////////
//
// Which building somewhere indoors is in and how high up in it, such as "On the 3rd floor of Marula Court, a block of flats with 5 storeys", or
// "In a warehouse".
//
//////////////////////////////////////////////////////////////////////////
void AppendBuilding(CChars* pszDest, CCityBehaviour* pcPeople, SPlace sPlace)
{
	SCityLot*	psLot;
	uint16		uiLot;

	uiLot = pcPeople->GetParts()->pcWays->GetLotOf(sPlace);
	if (uiLot == CITY_NONE)
	{
		return;
	}
	psLot = pcPeople->GetParts()->pcCity->GetRecords()->GetLot(uiLot);
	pszDest->Append((psLot->uiStoreys > 1) ? "On " : "In ");
	if (psLot->uiStoreys > 1)
	{
		AppendStorey(pszDest, GetPlaceStorey(sPlace), psLot->uiStoreys);
		pszDest->Append(" of ");
	}
	if (HasBuildingName(psLot->uiUse, psLot->uiStoreys))
	{
		AppendBuildingName(pszDest, pcPeople->GetParts()->pcCity->GetSeed(), uiLot, psLot->uiUse, psLot->uiStoreys);
		pszDest->Append(", ");
	}
	AppendBuildingKind(pszDest, psLot->uiUse, psLot->uiStoreys);
	if (psLot->uiStoreys > 1)
	{
		pszDest->Append(" with ")->Append((int32)psLot->uiStoreys)->Append(" storeys");
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Who may use it is only said of what's used, not of a pipe or a picture.
//
//////////////////////////////////////////////////////////////////////////
void CSubjectCard::MakeProp(CCityBehaviour* pcPeople, SInt32Vec2 sCell, const SCityProp* psProp)
{
	SBrokenThing*	psBroken;
	SPlace			sPlace;
	uint16			uiProp;
	uint16			uiRoom;
	uint16			uiShown;

	uiProp = GetPlainProp(psProp->uiProp);
	psBroken = pcPeople->GetBrokenThings()->FindBrokenAt(sCell, psProp);
	sPlace = pcPeople->GetOwning()->GetPlaceOfProp(sCell, psProp);
	uiRoom = pcPeople->GetRoomAt(sPlace);
	AppendPropName(&szName, pcPeople->GetParts()->pcCity->GetGrid()->GetPropTable()->Get((psBroken != NULL) ? GetBrokenProp(uiProp) : uiProp)->szName);
	if (uiRoom != CITY_NONE)
	{
		cDoing.Add("In the ");
		cDoing.Add(gasRoomKinds[pcPeople->GetParts()->pcCity->GetRooms()->GetRoom(uiRoom)->uiKind].szName);
		AddWhere(pcPeople, sPlace);
	}
	else if (GetPlaceStorey(sPlace) > 0)
	{
		cDoing.Add("On the roof");
	}
	else
	{
		cDoing.Add((pcPeople->GetParts()->pcCity->GetRooms()->GetLotAt(sCell.x, sCell.y) == CITY_NONE) ? "In the street" : "Out of doors");
	}
	if (psBroken != NULL)
	{
		AddBroken(pcPeople, psBroken);
	}
	if (uiProp == PR_VendingMachine)
	{
		AddStock(pcPeople, sCell, psProp);
	}
	cOwner.Add("Belongs to ");
	cOwner.AddOwner(pcPeople, pcPeople->GetOwning()->GetOfProp(sCell, psProp));
	uiShown = (pcPeople->GetBusinesses()->GetBoardPrice(uiProp) != 0) ? pcPeople->GetBusinesses()->GetAdvertiser(sCell) : (uint16)CORPORATION_NONE;
	if (uiShown != CORPORATION_NONE)
	{
		cOwner.Add("\nPaid for by ");
		cOwner.AddOwner(pcPeople, MakeOwner(OW_Corporation, uiShown));
	}
	if (IsUsed(uiProp) || IsUsedOutdoors(uiProp))
	{
		AddUse(pcPeople, pcPeople->GetParts()->pcHomes->GetAreaAt(sPlace), IsWorkedAt(uiProp) || IsWorkedFromBehind(uiProp));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// How a shop or a firm is doing, and in what's the city's how the city is.
//
//////////////////////////////////////////////////////////////////////////
void CSubjectCard::AddMade(CCityBehaviour* pcPeople, uint16 uiArea)
{
	CCityMoney*	pcMoney;
	CChars		szText;

	pcMoney = pcPeople->GetMoney();
	if ((uiArea == BEHAVIOUR_NONE) || !pcMoney->HasWeekPassed() || (pcMoney->GetPlace(uiArea) == NULL) || (pcPeople->GetParts()->pcHomes->GetArea(uiArea)->uiArea < HA_Firm))
	{
		return;
	}
	szText.Init();
	if (pcPeople->GetOwning()->GetOfArea(uiArea).uiKind == OW_City)
	{
		szText.Append("\nThe city took in ");
		AppendRands(&szText, pcMoney->GetCity()->iLastTakings);
		szText.Append(" last week, ");
		AppendRands(&szText, pcMoney->GetCity()->iLastFares);
		szText.Append(" of it in fares, and paid out ");
		AppendRands(&szText, pcMoney->GetCity()->iLastCosts);
		szText.Append(".\nThe tax is ")->Append((int32)pcMoney->GetCity()->uiTax)->Append(" in 100");
	}
	else if (pcMoney->GetPlace(uiArea)->uiShut != 0)
	{
		szText.Append("\nIt's shut, until somebody takes it over for ");
		AppendRands(&szText, pcPeople->GetBusinesses()->GetPrice(uiArea));
	}
	else
	{
		szText.Append("\nIt ");
		AppendMade(&szText, pcMoney->GetPlace(uiArea)->iLast);
	}
	cOwner.Add(szText.Text());
	szText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a shop pays a gang to be left alone.
//
//////////////////////////////////////////////////////////////////////////
void CSubjectCard::AddProtection(CCityBehaviour* pcPeople, uint16 uiArea)
{
	SProtected*	psShop;
	CChars		szText;
	uint8		uiGang;

	psShop = (uiArea != BEHAVIOUR_NONE) ? pcPeople->GetProtection()->FindProtected(uiArea) : NULL;
	uiGang = (psShop != NULL) ? pcPeople->GetGangs()->GetAt(pcPeople->GetParts()->pcHomes->GetShopDoor(uiArea)) : (uint8)GANG_NONE;
	if (uiGang == GANG_NONE)
	{
		return;
	}
	szText.Init(pcPeople->GetProtection()->WontPayGang(uiArea) ? "\nWon't pay the " : "\nPays the ");
	pcPeople->GetGangs()->AppendName(&szText, uiGang);
	szText.Append(" to be left alone");
	szText.Append(pcPeople->GetProtection()->IsSmashedLately(psShop) ? ", and had things broken this week" : "");
	cOwner.Add(szText.Text());
	szText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// How long it's been, and what it's waiting for.
//
//////////////////////////////////////////////////////////////////////////
void CSubjectCard::AddBroken(CCityBehaviour* pcPeople, SBrokenThing* psBroken)
{
	CChars	szText;
	int32	iDays;

	iDays = (int32)pcPeople->GetDaysSince(psBroken->uiSince);
	szText.Init("\nIt broke ");
	AppendDaysAgo(&szText, iDays);
	switch (pcPeople->GetBrokenThings()->GetBrokenWait(psBroken))
	{
	case BW_Mender:
		szText.Append(pcPeople->IsGoing(psBroken->uiMender) ? ", and ~ is on the way to mend it" : ", and ~ is mending it");
		break;
	case BW_Landlord:
		szText.Append(", and the landlord hasn't sent for anybody yet");
		break;
	case BW_Money:
		szText.Append(", and there's no money to have it mended");
		break;
	default:
		szText.Append(", and it's waiting for somebody to mend it");
		break;
	}
	cDoing.AddPhrase(szText.Text(), pcPeople, psBroken->uiMender);
	szText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CSubjectCard::AddUse(CCityBehaviour* pcPeople, uint16 uiArea, bool bWorkedAt)
{
	cOwner.Add("\n");
	cOwner.Add(GetUsePhrase(pcPeople->GetOwning()->GetWhoMayUse(uiArea, bWorkedAt)));
}


//////////////////////////////////////////////////////////////////////////
//
// What a vending machine has left, and for how much, such as "Noodles R9, 12 left".
//
//////////////////////////////////////////////////////////////////////////
void CSubjectCard::AddStock(CCityBehaviour* pcPeople, SInt32Vec2 sCell, const SCityProp* psProp)
{
	SVendingMachine*	psMachine;
	const SVendedKind*	psKind;
	CChars				szLine;
	int32				iLeft;
	uint8				uiVended;

	psMachine = pcPeople->GetMachines()->FindOfProp(sCell, psProp);
	if (psMachine == NULL)
	{
		return;
	}
	for (uiVended = 0; uiVended < VE_Max; uiVended++)
	{
		psKind = GetVendedKind(uiVended);
		if (psKind->uiMenu != psMachine->uiMenu)
		{
			continue;
		}
		iLeft = pcPeople->GetMachines()->CountLeft(psMachine, uiVended);
		szLine.Init("\n");
		AppendCapital(&szLine, psKind->szName);
		szLine.Append(" ");
		AppendRands(&szLine, psKind->uiPrice);
		if (iLeft > 0)
		{
			szLine.Append(", ")->Append(iLeft)->Append(" left");
		}
		else
		{
			szLine.Append(", sold out");
		}
		cDoing.Add(szLine.Text());
		szLine.Kill();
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
//
//////////////////////////////////////////////////////////////////////////
const char* GetUsePhrase(EWhoMayUse eWho)
{
	switch (eWho)
	{
	case WU_Home:		return "For whoever lives there and their guests";
	case WU_Building:	return "For those who live or work in the building";
	case WU_Staff:		return "For those who work there";
	default:			return "For anybody";
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Without what tells pictures of the same thing apart: which part of a big one it is, which way it's painted, and how a tree does.
//
//////////////////////////////////////////////////////////////////////////
void AppendPropName(CChars* pszDest, const char* szName)
{
	static const char* const	aszLeftOut[] = {" one", " two", " three", " four", " five", " six", " eight", " 2", " 3", " 4", " 5", " 6", " 7", " 8", " lush", " well", " thin", " dying", " dead"};
	static const char* const	aszTrees[] = {"plane", "poplar", "willow", "pine", "birch", "oak", "ginkgo", "cherry", "jacaranda", "stinkwood", "hook thorn", "lilly pilly", "laurel", "hackberry", "karee"};
	size						uiLength;
	size						uiEnd;
	size						ui;
	bool						bLeftOut;

	uiLength = strlen(szName);
	do
	{
		bLeftOut = false;
		for (ui = 0; ui < NUM_ROWS(aszLeftOut); ui++)
		{
			uiEnd = strlen(aszLeftOut[ui]);
			if ((uiLength > uiEnd) && (strncmp(szName + uiLength - uiEnd, aszLeftOut[ui], uiEnd) == 0))
			{
				uiLength -= uiEnd;
				bLeftOut = true;
			}
		}
	}
	while (bLeftOut);
	pszDest->Append((char)toupper(szName[0]));
	pszDest->AppendSubString(szName + 1, szName + uiLength);
	for (ui = 0; ui < NUM_ROWS(aszTrees); ui++)
	{
		uiEnd = strlen(aszTrees[ui]);
		if ((uiLength >= uiEnd) && (strncmp(szName + uiLength - uiEnd, aszTrees[ui], uiEnd) == 0))
		{
			pszDest->Append(" tree");
		}
	}
}
