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
#include "CityPlaces.h"
#include "HomeTables.h"
#include "PersonDescription.h"
#include "PersonReport.h"
#include "ShopTables.h"


#define REPORT_HABITS	4		//Those that aren't of a day.


//////////////////////////////////////////////////////////////////////////
//
// With "a, b and c" between them.
//
//////////////////////////////////////////////////////////////////////////
static void AppendListed(CChars* pszDest, const char* szWhat, int32 iWhich, int32 iOf)
{
	pszDest->Append((iWhich == 0) ? "" : ((iWhich == iOf - 1) ? " and " : ", "))->Append(szWhat);
}


//////////////////////////////////////////////////////////////////////////
//
// The two or three things someone is more than most are, and their habits.  Nothing for someone who's neither way on
// anything.
//
//////////////////////////////////////////////////////////////////////////
void AppendPersonMarks(CChars* pszDest, SCreature* psCreature, SPerson* psPerson)
{
	static const char*	aszHabits[] = { "smokes", "drinks", "gambles", "prays" };
	const char*			aszMarks[CSC_Num + PSC_Num + 1 + REPORT_HABITS];
	EScaleSide			eSide;
	int32				iMarks;
	int32				i;

	iMarks = 0;
	for (i = 0; i < CSC_Num; i++)
	{
		eSide = GetScaleSide(psCreature->uiScales, (uint8)i);
		if (eSide != SS_Neither)
		{
			aszMarks[iMarks++] = gaaszCreatureScales[i][(eSide == SS_First) ? 0 : 1];
		}
	}
	for (i = 0; i < PSC_Num; i++)
	{
		eSide = GetScaleSide(psPerson->uiScales, (uint8)i);
		if (eSide != SS_Neither)
		{
			aszMarks[iMarks++] = gaaszPersonScales[i][(eSide == SS_First) ? 0 : 1];
		}
	}
	if ((psCreature->iHours >= NIGHT_OWL / 2) || (psCreature->iHours <= -NIGHT_OWL / 2 + 1))
	{
		aszMarks[iMarks++] = (psCreature->iHours > 0) ? "a night owl" : "up early";
	}
	for (i = 0; i < REPORT_HABITS; i++)
	{
		if ((psPerson->uiHabits & (HABIT_SMOKES << i)) != 0)
		{
			aszMarks[iMarks++] = aszHabits[i];
		}
	}
	for (i = 0; i < iMarks; i++)
	{
		AppendListed(pszDest, aszMarks[i], i, iMarks);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whom they're going out with if they don't live together, and that they're to move.
//
//////////////////////////////////////////////////////////////////////////
static void AppendCouple(CChars* pszDest, CCityBehaviour* pcPeople, uint16 uiWho, CArrayTemplate<SReportLink>* pasLinks)
{
	SCouple*	psCouple;
	SMove*		psMove;
	uint16		uiPartner;

	psMove = pcPeople->FindMove(uiWho);
	uiPartner = pcPeople->GetPartner(uiWho);
	if (psMove != NULL)
	{
		pszDest->Append((psMove->uiWith != BEHAVIOUR_NONE) ? "; moving in with " : "; moving out");
		if (psMove->uiWith != BEHAVIOUR_NONE)
		{
			AppendPersonName(pszDest, pcPeople, psMove->uiWith, pasLinks);
		}
	}
	else if ((uiPartner != BEHAVIOUR_NONE) && (pcPeople->GetPerson(uiPartner)->uiHousehold != pcPeople->GetPerson(uiWho)->uiHousehold))
	{
		psCouple = pcPeople->FindCouple(uiWho);
		if (pcPeople->FindMove(uiPartner) != NULL)
		{
			pszDest->Append("; ");
			AppendPersonName(pszDest, pcPeople, uiPartner, pasLinks);
			pszDest->Append(" is moving in with them");
			return;
		}
		pszDest->Append(((psCouple != NULL) && pcPeople->IsLookingForHome(psCouple)) ? "; looking for a place with " : "; going out with ");
		AppendPersonName(pszDest, pcPeople, uiPartner, pasLinks);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The code of their door, and who else has been told it.
//
//////////////////////////////////////////////////////////////////////////
static void AppendDoorCode(CChars* pszDest, CCityBehaviour* pcPeople, uint16 uiWho, CArrayTemplate<SReportLink>* pasLinks)
{
	CDoorCodes*	pcCodes;
	char		szCode[5];
	uint16		uiUnit;
	uint16		uiCode;
	size		ui;
	int32		iOf;
	int32		i;

	pcCodes = pcPeople->GetCodes();
	uiUnit = pcPeople->GetHomeArea(uiWho)->uiHome;
	if (!pcCodes->HasLock(uiUnit))
	{
		pszDest->Append("; their door has no lock");
		return;
	}
	uiCode = pcCodes->GetCode(uiUnit);
	for (i = 3; i >= 0; i--)
	{
		szCode[i] = (char)('0' + uiCode % 10);
		uiCode = (uint16)(uiCode / 10);
	}
	szCode[4] = 0;
	pszDest->Append("; the code of their door is ")->Append(szCode);
	iOf = 0;
	for (ui = 0; ui < pcCodes->NumTold(); ui++)
	{
		iOf += (pcCodes->GetTold(ui)->uiUnit == uiUnit) ? 1 : 0;
	}
	i = 0;
	for (ui = 0; (ui < pcCodes->NumTold()) && (i < REPORT_NAMED); ui++)
	{
		if (pcCodes->GetTold(ui)->uiUnit == uiUnit)
		{
			pszDest->Append((i == 0) ? ", which they've told " : "");
			AppendListed(pszDest, "", i, Lesser(iOf, REPORT_NAMED));
			AppendPersonName(pszDest, pcPeople, pcCodes->GetTold(ui)->uiWho, pasLinks);
			i++;
		}
	}
	if (!pcPeople->IsLocked(uiUnit) && !pcPeople->IsAnyoneUp(uiUnit))
	{
		pszDest->Append("; it's been left unlocked");
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What kind of home they have, whom they share it with and what they've got between them.
//
//////////////////////////////////////////////////////////////////////////
void AppendPersonHome(CChars* pszDest, CCityBehaviour* pcPeople, uint16 uiWho, CArrayTemplate<SReportLink>* pasLinks)
{
	SHousehold*		psHousehold;
	SCreatureTie*	psTie;
	uint16			uiOther;
	int32			iOthers;
	int32			iNamed;
	int32			i;
	size			uiStart;

	psHousehold = pcPeople->GetHouseholdOf(uiWho);
	if (psHousehold->uiDwelling == BEHAVIOUR_NONE)
	{
		pszDest->Append("lives outside the city; ")->Append(psHousehold->iMoney)->Append(" in money");
		return;
	}
	pszDest->Append("lives in the ");
	uiStart = pszDest->Length();
	pszDest->Append(gaszHomeNames[pcPeople->GetParts()->pcHomes->GetArea(psHousehold->uiDwelling)->uiKind]);
	AddReportLink(pasLinks, pszDest, uiStart, RL_Home, uiWho);
	iOthers = psHousehold->uiPeople - 1;
	iNamed = Lesser(iOthers, REPORT_NAMED);
	if (iOthers == 0)
	{
		pszDest->Append(", alone");
	}
	else
	{
		pszDest->Append(", with ");
		i = 0;
		for (uiOther = psHousehold->uiFirst; i < iNamed; uiOther = pcPeople->GetHouseholds()->GetNext(uiOther))
		{
			if (uiOther == uiWho)
			{
				continue;
			}
			AppendListed(pszDest, "", i, (iNamed < iOthers) ? iNamed + 1 : iNamed);
			AppendPersonName(pszDest, pcPeople, uiOther, pasLinks);
			psTie = pcPeople->GetTies()->Find(uiWho, uiOther);
			if (psTie != NULL)
			{
				pszDest->Append(" (")->Append(gaszPersonTies[psTie->uiKind])->Append(")");
			}
			i++;
		}
		if (iNamed < iOthers)
		{
			pszDest->Append(" and ")->Append(iOthers - iNamed)->Append(" more");
		}
	}
	AppendCouple(pszDest, pcPeople, uiWho, pasLinks);
	AppendDoorCode(pszDest, pcPeople, uiWho, pasLinks);
	pszDest->Append((psHousehold->uiPeople > 1) ? "; between them " : "; ")->Append(psHousehold->iMoney)->Append(" in money, ");
	pszDest->Append((int)pcPeople->GetHouseholds()->GetPocket(uiWho))->Append(" of it on them, ")->Append((int)psHousehold->uiAtHome)->Append(" at home and ")->Append(pcPeople->GetHouseholds()->GetInBank(pcPeople->GetPerson(uiWho)->uiHousehold))->Append(" in the bank");
	if (psHousehold->uiWeeksOwed != 0)
	{
		pszDest->Append(", ")->Append((int)psHousehold->uiWeeksOwed)->Append((psHousehold->uiWeeksOwed == 1) ? " week's rent owed" : " weeks' rent owed");
	}
}


//////////////////////////////////////////////////////////////////////////
//
// An hour of the day, as 08:30.
//
//////////////////////////////////////////////////////////////////////////
void AppendMinuteOfDay(CChars* pszDest, int32 iMinute)
{
	pszDest->Append((iMinute < 10 * 60) ? "0" : "")->Append(iMinute / 60)->Append((iMinute % 60 < 10) ? ":0" : ":")->Append(iMinute % 60);
}


//////////////////////////////////////////////////////////////////////////
//
// Where they work or go to school, and when.
//
//////////////////////////////////////////////////////////////////////////
void AppendPersonPost(CChars* pszDest, CCityBehaviour* pcPeople, uint16 uiWho, CArrayTemplate<SReportLink>* pasLinks)
{
	const SWorkKind*	psKind;
	SPost*				psPost;
	SInt32Vec2			sCell;
	uint16				uiPost;
	uint16				uiLot;
	size				uiStart;

	uiPost = pcPeople->GetPerson(uiWho)->uiPost;
	if (uiPost == BEHAVIOUR_NONE)
	{
		pszDest->Append((pcPeople->GetCreature(uiWho)->uiAge == CAG_Grown) ? "no work" : "");
		return;
	}
	psPost = pcPeople->GetPost(uiPost);
	sCell = GetPlaceCell(psPost->sPlace);
	uiLot = pcPeople->GetLotOfPost(uiPost);
	psKind = pcPeople->GetWorkOf(uiPost);
	if (psKind != NULL)
	{
		pszDest->Append(psKind->szName)->Append(" at the ");
	}
	else
	{
		pszDest->Append((psPost->uiWage != 0) ? "works at the " : "goes to the ");
	}
	uiStart = pszDest->Length();
	pszDest->Append(((uiLot != CITY_NONE) && ((psKind == NULL) || (psKind->uiOpens != SV_Stall))) ? gaszLotUseNames[pcPeople->GetParts()->pcCity->mcLayout.GetLots()->Get(uiLot)->eUse] : "street");
	pszDest->Append(" at ")->Append(sCell.x)->Append(", ")->Append(sCell.y);
	AddReportLink(pasLinks, pszDest, uiStart, RL_Post, uiWho);
	pszDest->Append(", ");
	AppendMinuteOfDay(pszDest, psPost->sHours.uiFrom);
	pszDest->Append(" to ");
	AppendMinuteOfDay(pszDest, psPost->sHours.uiTo);
	if (psPost->uiWage != 0)
	{
		pszDest->Append(", for ")->Append((int)psPost->uiWage)->Append(" a day");
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What a household has of any worth, dearest first, and what's at a pawn shop.
//
//////////////////////////////////////////////////////////////////////////
static void AppendThings(CChars* pszDest, uint64 uiThings, int32 iMost)
{
	const SValuable*	psBest;
	uint64				uiLeft;
	uint8				uiThing;
	uint8				uiBest;
	int32				iThings;
	int32				iNamed;
	int32				i;

	iThings = 0;
	for (uiThing = 0; uiThing < VA_Num; uiThing++)
	{
		iThings += ((uiThings & ((uint64)1 << uiThing)) != 0) ? 1 : 0;
	}
	iNamed = Lesser(iThings, iMost);
	uiLeft = uiThings;
	for (i = 0; i < iNamed; i++)
	{
		psBest = NULL;
		uiBest = 0;
		for (uiThing = 0; uiThing < VA_Num; uiThing++)
		{
			if (((uiLeft & ((uint64)1 << uiThing)) != 0) && ((psBest == NULL) || (GetValuable(uiThing)->uiWorth > psBest->uiWorth)))
			{
				psBest = GetValuable(uiThing);
				uiBest = uiThing;
			}
		}
		uiLeft &= ~((uint64)1 << uiBest);
		AppendListed(pszDest, psBest->szName, i, (iNamed < iThings) ? iNamed + 1 : iNamed);
	}
	if (iNamed < iThings)
	{
		pszDest->Append(" and ")->Append(iThings - iNamed)->Append(" more things");
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void AppendPersonThings(CChars* pszDest, CCityBehaviour* pcPeople, uint16 uiWho)
{
	SHousehold*		psHousehold;
	uint64			uiThings;
	uint64			uiPledged;
	uint32			uiItem;
	uint16			uiVehicle;
	int32			i;

	psHousehold = pcPeople->GetHouseholdOf(uiWho);
	uiThings = pcPeople->GetThingsOf(pcPeople->GetPerson(uiWho)->uiHousehold, uiWho);
	if ((uiThings != 0) && (psHousehold->uiPeople > 1))
	{
		pszDest->Append("owns ");
		AppendThings(pszDest, uiThings, REPORT_THINGS);
		pszDest->Append("; ");
		uiThings = 0;
	}
	uiThings |= pcPeople->GetThingsOf(pcPeople->GetPerson(uiWho)->uiHousehold, ITEM_NO_OWNER);
	pszDest->Append((psHousehold->uiPeople > 1) ? "between them they own " : "owns ");
	if (uiThings == 0)
	{
		pszDest->Append("nothing of any worth");
	}
	AppendThings(pszDest, uiThings, REPORT_THINGS);
	uiPledged = 0;
	for (uiItem = pcPeople->GetItems()->GetFirstHeld(psHousehold->uiPledged); uiItem != ITEM_NONE; uiItem = pcPeople->GetItems()->GetNext(uiItem))
	{
		uiPledged |= (uint64)1 << pcPeople->GetItems()->GetState(uiItem);
	}
	if (uiPledged != 0)
	{
		pszDest->Append("; at the pawn shop: ");
		AppendThings(pszDest, uiPledged, REPORT_THINGS);
	}
	for (i = 0; i < HOUSEHOLD_VEHICLES; i++)
	{
		uiVehicle = pcPeople->GetVehicles()->GetOneOf(pcPeople->GetPerson(uiWho)->uiHousehold, i);
		if (uiVehicle != BEHAVIOUR_NONE)
		{
			pszDest->Append("; ");
			pcPeople->GetVehicles()->Describe(pszDest, pcPeople->GetVehicles()->Get(uiVehicle));
			pszDest->Append(" is theirs");
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whose a vehicle is.  A household's is said to be that of the first of them.
//
//////////////////////////////////////////////////////////////////////////
void AppendVehicleReport(CChars* pszDest, CCityBehaviour* pcPeople, const SOwnedVehicle* psVehicle, CArrayTemplate<SReportLink>* pasLinks)
{
	uint16	uiVehicle;
	uint16	uiDriver;
	uint8	uiHome;

	uiVehicle = (uint16)(psVehicle - pcPeople->GetVehicles()->Get(0));
	uiDriver = pcPeople->GetDrives()->GetDriver(uiVehicle);
	if (!pcPeople->GetVehicles()->IsDriven(uiVehicle))
	{
		pszDest->Append("parked");
	}
	else if (uiDriver != BEHAVIOUR_NONE)
	{
		pszDest->Append("driven by ");
		AppendPersonName(pszDest, pcPeople, uiDriver, pasLinks);
	}
	else
	{
		pszDest->Append("on its way to be parked");
	}
	pszDest->Append("; belongs to ");
	switch (psVehicle->uiOwnerKind)
	{
	case VO_Household:
		AppendPersonName(pszDest, pcPeople, pcPeople->GetHouseholds()->Get(psVehicle->uiOwner)->uiFirst, pasLinks);
		pszDest->Append((pcPeople->GetHouseholds()->Get(psVehicle->uiOwner)->uiPeople > 1) ? " and those they live with" : "");
		break;
	case VO_Work:
		uiHome = pcPeople->GetParts()->pcHomes->GetArea(psVehicle->uiOwner)->uiKind;
		pszDest->Append((uiHome == HK_None) ? "a stall" : "one of the ")->Append((uiHome == HK_None) ? "" : gaszHomeNames[uiHome])->Append(" near by");
		break;
	case VO_Dealer:
		pszDest->Append((psVehicle->uiKind == VK_Scooter) ? "a scooter shop, which asks " : "a car dealer, who asks ")->Append((int32)pcPeople->GetVehicles()->GetAsked(psVehicle->uiKind, psVehicle->uiPlace))->Append(" for it");
		break;
	default:
		pszDest->Append(((psVehicle->uiKind == VK_Police) || (psVehicle->uiKind == VK_ArmouredVan)) ? "the police" : ((psVehicle->uiKind == VK_Ambulance) ? "a hospital" : "the city"));
		break;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// All of it on two lines: themselves, and their home.
//
//////////////////////////////////////////////////////////////////////////
void AppendPersonReport(CChars* pszDest, CCityBehaviour* pcPeople, uint16 uiWho, CArrayTemplate<SReportLink>* pasLinks)
{
	size	uiLength;

	uiLength = pszDest->Length();
	AppendPersonMarks(pszDest, pcPeople->GetCreature(uiWho), pcPeople->GetPerson(uiWho));
	if (!pcPeople->HasHome(uiWho))
	{
		return;
	}
	pszDest->Append((pszDest->Length() > uiLength) ? ".   " : "");
	AppendPersonPost(pszDest, pcPeople, uiWho, pasLinks);
	pszDest->Append("\n");
	AppendPersonHome(pszDest, pcPeople, uiWho, pasLinks);
	pszDest->Append("\n");
	AppendPersonThings(pszDest, pcPeople, uiWho);
}


//////////////////////////////////////////////////////////////////////////
//
// Where a link's to.  They may have lost their home or their work since it was written: then it's where they are, as it is
// for a person.  A vehicle's is where it's kept, though it may be out.
//
//////////////////////////////////////////////////////////////////////////
SPlace GetReportLinkPlace(CCityBehaviour* pcPeople, const SReportLink* psLink)
{
	COwnedVehicles*	pcVehicles;
	SInt32Vec3		sMiddle;
	uint16			uiPost;

	if (psLink->uiLink == RL_Vehicle)
	{
		pcVehicles = pcPeople->GetVehicles();
		sMiddle = pcVehicles->GetMiddle(pcVehicles->Get(psLink->uiWho));
		return MakeCityPlace(SInt32Vec2(sMiddle.x / WALK_UNITS, sMiddle.y / WALK_UNITS), 0);
	}
	if (psLink->uiLink == RL_Dead)
	{
		return pcPeople->GetDead(psLink->uiWho)->sPlace;
	}
	uiPost = pcPeople->GetPerson(psLink->uiWho)->uiPost;
	if (psLink->uiLink == RL_Home)
	{
		return pcPeople->GetCreature(psLink->uiWho)->sHome;
	}
	if ((psLink->uiLink == RL_Post) && (uiPost != BEHAVIOUR_NONE))
	{
		return pcPeople->GetPost(uiPost)->sPlace;
	}
	return pcPeople->GetPlace(psLink->uiWho);
}
