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
#include "CityHomes.h"
#include "CityMaker.h"
#include "CityPlaces.h"
#include "OutdoorSpots.h"
#include "Props.h"
#include "TableRows.h"
#include "ThingCard.h"


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void SChosenThing::Init(void)
{
	bAny = false;
	bRoom = false;
	sCell.Init(0, 0);
	memset(&sProp, 0, sizeof(sProp));
	sPlace.Init(0, 0);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CThingCard::Init(void)
{
	szName.Init();
	cWhere.Init();
	cOwner.Init();
	szUse = "";
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CThingCard::Kill(void)
{
	cOwner.Kill();
	cWhere.Kill();
	szName.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The card's of it from now on, whatever it was of.
//
//////////////////////////////////////////////////////////////////////////
void CThingCard::Make(CCityBehaviour* pcPeople, const SChosenThing* psThing)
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
void CThingCard::MakeRoom(CCityBehaviour* pcPeople, SPlace sPlace)
{
	CCityRooms*	pcRooms;

	pcRooms = &pcPeople->GetParts()->pcCity->mcRooms;
	AppendCapital(&szName, gasRoomKinds[pcRooms->GetRoom(pcPeople->GetRoomAt(sPlace))->uiKind].szName);
	cOwner.Add("Belongs to ");
	cOwner.AddOwner(pcPeople, pcPeople->GetOwnerAt(sPlace));
	szUse = GetUsePhrase(pcPeople->GetWhoMayUse(pcPeople->GetParts()->pcHomes->GetAreaAt(sPlace), false));
	AddMade(pcPeople, pcPeople->GetParts()->pcHomes->GetAreaAt(sPlace));
	AddProtection(pcPeople, pcPeople->GetParts()->pcHomes->GetAreaAt(sPlace));
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a shop pays a gang to be left alone.
//
//////////////////////////////////////////////////////////////////////////
void CThingCard::AddProtection(CCityBehaviour* pcPeople, uint16 uiArea)
{
	SProtected*	psShop;
	CChars		szText;
	uint8		uiGang;

	psShop = (uiArea != BEHAVIOUR_NONE) ? pcPeople->GetProtection()->FindProtected(uiArea) : NULL;
	uiGang = (psShop != NULL) ? pcPeople->GetGangAt(pcPeople->GetParts()->pcHomes->GetShopDoor(uiArea)) : (uint8)GANG_NONE;
	if (uiGang == GANG_NONE)
	{
		return;
	}
	szText.Init(pcPeople->GetProtection()->WontPayGang(uiArea) ? "\nWon't pay the " : "\nPays the ");
	pcPeople->AppendGangName(&szText, uiGang);
	szText.Append(" to be left alone");
	szText.Append(pcPeople->GetProtection()->IsSmashedLately(psShop) ? ", and had things broken this week" : "");
	cOwner.Add(szText.Text());
	szText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// How a shop or a firm is doing, and in what's the city's how the city is.
//
//////////////////////////////////////////////////////////////////////////
void CThingCard::AddMade(CCityBehaviour* pcPeople, uint16 uiArea)
{
	CCityMoney*	pcMoney;
	CChars		szText;

	pcMoney = pcPeople->GetMoney();
	if ((uiArea == BEHAVIOUR_NONE) || !pcMoney->HasWeekPassed() || (pcMoney->GetPlace(uiArea) == NULL) || (pcPeople->GetParts()->pcHomes->GetArea(uiArea)->uiArea < HA_Firm))
	{
		return;
	}
	szText.Init();
	if (pcPeople->GetOwnerOfArea(uiArea).uiKind == OW_City)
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
		AppendRands(&szText, pcPeople->GetPlacePrice(uiArea));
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
// How long it's been, and what it's waiting for.
//
//////////////////////////////////////////////////////////////////////////
void CThingCard::AddBroken(CCityBehaviour* pcPeople, SBrokenThing* psBroken)
{
	CChars	szText;
	int32	iDays;

	iDays = (int32)(uint16)(pcPeople->GetDay() - psBroken->uiSince);
	szText.Init("\nIt broke ");
	if (iDays < 2)
	{
		szText.Append((iDays == 0) ? "today" : "yesterday");
	}
	else
	{
		szText.Append(iDays)->Append(" days ago");
	}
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
	cWhere.AddPhrase(szText.Text(), pcPeople, psBroken->uiMender);
	szText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Who may use it is only said of what's used, not of a pipe or a picture.
//
//////////////////////////////////////////////////////////////////////////
void CThingCard::MakeProp(CCityBehaviour* pcPeople, SInt32Vec2 sCell, const SCityProp* psProp)
{
	SBrokenThing*	psBroken;
	SPlace			sPlace;
	uint16			uiProp;
	uint16			uiRoom;
	uint16			uiShown;

	uiProp = GetPlainProp(psProp->uiProp);
	psBroken = pcPeople->GetBrokenThings()->FindBrokenAt(sCell, psProp);
	sPlace = pcPeople->GetPlaceOfProp(sCell, psProp);
	uiRoom = pcPeople->GetRoomAt(sPlace);
	AppendPropName(&szName, pcPeople->GetParts()->pcCity->mcGrid.GetPropTable()->Get((psBroken != NULL) ? GetBrokenProp(uiProp) : uiProp)->szName);
	if (uiRoom != CITY_NONE)
	{
		cWhere.Add("In the ");
		cWhere.Add(gasRoomKinds[pcPeople->GetParts()->pcCity->mcRooms.GetRoom(uiRoom)->uiKind].szName);
	}
	else if (GetPlaceStorey(sPlace) > 0)
	{
		cWhere.Add("On the roof");
	}
	else
	{
		cWhere.Add((pcPeople->GetParts()->pcCity->mcRooms.GetLotAt(sCell.x, sCell.y) == CITY_NONE) ? "In the street" : "Out of doors");
	}
	if (psBroken != NULL)
	{
		AddBroken(pcPeople, psBroken);
	}
	cOwner.Add("Belongs to ");
	cOwner.AddOwner(pcPeople, pcPeople->GetOwnerOfProp(sCell, psProp));
	uiShown = (pcPeople->GetBoardPrice(uiProp) != 0) ? pcPeople->GetAdvertiser(sCell) : (uint16)CORPORATION_NONE;
	if (uiShown != CORPORATION_NONE)
	{
		cOwner.Add("\nPaid for by ");
		cOwner.AddOwner(pcPeople, MakeOwner(OW_Corporation, uiShown));
	}
	if (IsUsed(uiProp) || IsUsedOutdoors(uiProp))
	{
		szUse = GetUsePhrase(pcPeople->GetWhoMayUse(pcPeople->GetParts()->pcHomes->GetAreaAt(sPlace), IsWorkedAt(uiProp) || IsWorkedFromBehind(uiProp)));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What was drawn at a pixel of the area, or the room whose wall or floor it is.  Out of doors the ground's nothing.  False for that.
//
//////////////////////////////////////////////////////////////////////////
bool FindThingAt(CCityArea* pcArea, CCityBehaviour* pcPeople, SInt32Vec2 sPoint, SChosenThing* psDest)
{
	CCityGrid*		pcGrid;
	SAreaPicture*	psShown;
	SCityProp*		psProp;
	int32			iStorey;
	int32			iLevel;

	psDest->Init();
	psShown = pcArea->FindShownAt(sPoint);
	if (psShown == NULL)
	{
		return false;
	}
	psDest->sCell.Init(psShown->uiX, psShown->uiY);
	psProp = pcArea->FindPropOf(psShown);
	if (psProp != NULL)
	{
		psDest->bAny = true;
		psDest->sProp = *psProp;
		return true;
	}
	pcGrid = &pcPeople->GetParts()->pcCity->mcGrid;
	iLevel = pcGrid->GetGroundLevel(psShown->uiX, psShown->uiY) + psShown->uiLevel;
	iStorey = 0;
	while (pcGrid->GetStoreyLevel(psShown->uiX, psShown->uiY, iStorey + 1) <= iLevel)
	{
		iStorey++;
	}
	if (iStorey >= CITY_PLACE_INSIDE)
	{
		return false;
	}
	psDest->sPlace = MakeCellPlace(psDest->sCell, iStorey);
	psDest->bRoom = pcPeople->GetRoomAt(psDest->sPlace) != CITY_NONE;
	psDest->bAny = psDest->bRoom;
	return psDest->bAny;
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
	static const char* const	aszTrees[] = {"plane", "poplar", "willow", "pine", "birch", "oak", "ginkgo", "cherry", "jacaranda", "stinkwood", "hook thorn", "lilly pilly", "laurel"};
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
