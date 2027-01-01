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
#include "BelongingsCard.h"
#include "HomeTables.h"
#include "PersonCard.h"


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CBelongingsCard::Init(void)
{
	uiWho = BEHAVIOUR_NONE;
	asPeople.Init();
	szEveryDoor = NULL;
	asDoors.Init();
	cTold.Init();
	cPlaces.Init();
	cShared.Init();
	auiOwn.Init();
	auiThings.Init();
	auiPledged.Init();
	cLost.Init();
	auiVehicles.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CBelongingsCard::Kill(void)
{
	auiVehicles.Kill();
	cLost.Kill();
	auiPledged.Kill();
	auiThings.Kill();
	auiOwn.Kill();
	cShared.Kill();
	cPlaces.Kill();
	cTold.Kill();
	asDoors.Kill();
	asPeople.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The card's of them from now on, whomever it was of.
//
//////////////////////////////////////////////////////////////////////////
void CBelongingsCard::Make(CCityBehaviour* pcPeople, uint16 uiWhose)
{
	Kill();
	Init();
	uiWho = uiWhose;
	FindPeople(pcPeople);
	FindVehicles(pcPeople);
	if (!pcPeople->HasHome(uiWho))
	{
		return;		//A visitor has nothing else here, and whatever anybody else had is somebody's.
	}
	FindDoors(pcPeople);
	FindTold(pcPeople);
	FindPlaces(pcPeople);
	FindThings(pcPeople);
	FindLost(pcPeople);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static const char* GetFeelingPhrase(int8 iFeeling)
{
	if (iFeeling >= CARD_CLOSE)
	{
		return "Very fond of them";
	}
	if (iFeeling >= TIE_LIKED)
	{
		return "Likes them";
	}
	if (iFeeling > CARD_DISLIKED)
	{
		return "Gets on with them";
	}
	return (iFeeling > TIE_AVOIDED) ? "Dislikes them" : "Can't stand them";
}


//////////////////////////////////////////////////////////////////////////
//
// Why they feel it.  Whoever's asked out and turned down has CTR_Parting for it too.
//
//////////////////////////////////////////////////////////////////////////
static const char* GetWhyPhrase(const SCreatureTie* psTie)
{
	switch (psTie->uiReason)
	{
	case CTR_TimeTogether:	return (psTie->iFeeling > CARD_DISLIKED) ? "Spent time together" : "They don't get on";
	case CTR_Quarrel:		return "They quarrelled";
	case CTR_Fight:			return "There was a fight";
	case CTR_Parting:		return (psTie->uiKind == PTI_Parted) ? "They broke up" : "They were turned down";
	case PTR_Favour:		return "There was a favour";
	case PTR_Unpaid:		return "Money wasn't paid back";
	case PTR_Stole:			return "Something was stolen";
	case PTR_Gift:			return "There was a present";
	case PTR_Kept:			return "Something lent never came back";
	case PTR_SameWay:		return "They ride the same way";
	case PTR_Threatened:	return "They were threatened";
	default:				return "";
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CBelongingsCard::FindPeople(CCityBehaviour* pcPeople)
{
	SCreatureTie*	psTie;
	SKnownPerson	sKnown;
	size			ui;

	for (psTie = pcPeople->GetTies()->GetFirst(uiWho); psTie != NULL; psTie = pcPeople->GetTies()->GetNext(uiWho, psTie))
	{
		sKnown.uiWho = psTie->uiWho;
		sKnown.iFeeling = psTie->iFeeling;
		sKnown.szTie = ((psTie->uiKind == PTI_Friend) && (psTie->iFeeling >= CARD_CLOSE)) ? "Close friend" : GetTiePhrase(psTie->uiKind);
		sKnown.szFeeling = GetFeelingPhrase(psTie->iFeeling);
		sKnown.szWhy = GetWhyPhrase(psTie);
		sKnown.iDays = (uint8)(pcPeople->GetDay() - psTie->uiMet);
		if (pcPeople->HasHome(uiWho) && (pcPeople->GetPerson(psTie->uiWho)->uiHousehold == pcPeople->GetPerson(uiWho)->uiHousehold))
		{
			sKnown.iDays = CARD_AT_HOME;
		}
		for (ui = 0; (ui < asPeople.NumElements()) && (asPeople.Get(ui)->iFeeling >= sKnown.iFeeling); ui++)
		{
		}
		asPeople.InsertAt(&sKnown, ui);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever they feel most for of those who live there, as nobody's kept who told them.  If they've no tie to any it's one of them.
//
//////////////////////////////////////////////////////////////////////////
uint16 CBelongingsCard::FindWhose(CCityBehaviour* pcPeople, uint16 uiUnit, EKnownDoor eKnown)
{
	uint16			uiOther;
	size			ui;

	if ((eKnown != KD_Told) && (eKnown != KD_Partner) && (eKnown != KD_MovesIn))
	{
		return BEHAVIOUR_NONE;
	}
	for (ui = 0; ui < asPeople.NumElements(); ui++)
	{
		if (pcPeople->GetHomeArea(asPeople.Get(ui)->uiWho)->uiHome == uiUnit)
		{
			return asPeople.Get(ui)->uiWho;
		}
	}
	for (uiOther = 0; uiOther < pcPeople->NumWhos(); uiOther++)
	{
		if ((uiOther != uiWho) && pcPeople->HasHome(uiOther) && (pcPeople->GetHomeArea(uiOther)->uiHome == uiUnit))
		{
			return uiOther;
		}
	}
	return BEHAVIOUR_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static const char* GetHowPhrase(EKnownDoor eKnown, bool bSchool)
{
	switch (eKnown)
	{
	case KD_Lives:			return "Lives here";
	case KD_Works:			return bSchool ? "Goes to school here" : "Works here";
	case KD_GoesThrough:	return "On the way in";
	case KD_Told:			return "Was told";
	case KD_Toilet:			return "Uses the toilet here";
	case KD_Partner:		return "Their partner's";
	case KD_MovesIn:		return "Moving in";
	case KD_Sleeps:			return "Sleeps in the building";
	case KD_Caretaker:		return "Looks after the building";
	case KD_LetIn:			return "Is let in";
	case KD_BrokeIn:		return "Has broken in";
	default:				return "";
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What a door's of, in one word or two.
//
//////////////////////////////////////////////////////////////////////////
const char* GetUnitPhrase(uint8 uiHomeKind)
{
	switch (uiHomeKind)
	{
	case HK_Firm:		return "Firm";
	case HK_Bureau:		return "Computer bureau";
	case HK_Exchange:	return "Telephone exchange";
	case HK_Agency:		return "Agency";
	case HK_Shop:		return "Shop";
	case HK_Factory:	return "Factory";
	case HK_Workshop:	return "Workshop";
	case HK_Warehouse:	return "Warehouse";
	case HK_Depot:		return "Depot";
	case HK_Police:		return "Police station";
	case HK_Hospital:	return "Hospital";
	case HK_School:		return "School";
	case HK_Station:	return "Power or water station";
	case HK_Shrine:		return "Shrine";
	case HK_Prison:		return "Prison";
	default:			return GetHomePhrase(uiHomeKind);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CBelongingsCard::FindDoors(CCityBehaviour* pcPeople)
{
	CArrayTemplate<uint16>	auiUnits;
	SKnownDoor				sDoor;
	uint16					uiPost;
	size					ui;
	bool					bSchool;

	uiPost = pcPeople->GetPerson(uiWho)->uiPost;
	bSchool = (uiPost != BEHAVIOUR_NONE) && (pcPeople->GetWork()->Get(uiPost)->uiWage == 0);
	if (pcPeople->GetDoors()->IsLetInAnywhere(uiWho))
	{
		szEveryDoor = "Can open every door in the city";
	}
	else if (pcPeople->GetHomeArea(uiWho)->uiKind == HK_Caretaker)
	{
		szEveryDoor = "Can open every door in their building";
	}
	auiUnits.Init();
	pcPeople->GetDoors()->FindKnownDoors(uiWho, &auiUnits);
	for (ui = 0; ui < auiUnits.NumElements(); ui++)
	{
		sDoor.uiUnit = *auiUnits.Get(ui);
		sDoor.eKnown = pcPeople->GetDoors()->GetKnownDoor(uiWho, sDoor.uiUnit);
		sDoor.uiCode = pcPeople->GetCodes()->GetCode(sDoor.uiUnit);
		sDoor.szPlace = GetUnitPhrase(pcPeople->GetParts()->pcCity->GetRooms()->GetHome(sDoor.uiUnit)->uiKind);
		sDoor.szHow = GetHowPhrase(sDoor.eKnown, bSchool);
		sDoor.uiWhose = FindWhose(pcPeople, sDoor.uiUnit, sDoor.eKnown);
		asDoors.Add(&sDoor);
	}
	auiUnits.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CBelongingsCard::FindTold(CCityBehaviour* pcPeople)
{
	CDoorCodes*	pcCodes;
	uint16		uiUnit;
	size		ui;
	int32		iTold;

	pcCodes = pcPeople->GetCodes();
	uiUnit = pcPeople->GetHomeArea(uiWho)->uiHome;
	if (uiUnit == CITY_NONE)
	{
		return;
	}
	if (!pcCodes->HasLock(uiUnit))
	{
		cTold.Add("Their own door has no lock");
		return;
	}
	iTold = 0;
	for (ui = 0; ui < pcCodes->NumTold(); ui++)
	{
		if (pcCodes->GetTold(ui)->uiUnit == uiUnit)
		{
			cTold.Add((iTold == 0) ? "Their own code's been told to " : ", ");
			cTold.AddName(pcPeople, pcCodes->GetTold(ui)->uiWho);
			iTold++;
		}
	}
	if (!pcPeople->GetDoors()->IsLocked(uiUnit) && !pcPeople->GetDoors()->IsAnyoneUp(uiUnit))
	{
		cTold.AddSentence("Their own door's been left unlocked");
	}
	if (pcCodes->IsStrong(uiUnit))
	{
		cTold.AddSentence("Their own door's a strong one");
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Those whose bits are set, dearest first.
//
//////////////////////////////////////////////////////////////////////////
void CBelongingsCard::AddThings(CArrayTemplate<uint8>* pauiDest, uint64 uiThings)
{
	uint8	uiThing;
	size	ui;

	for (uiThing = 0; uiThing < VA_Num; uiThing++)
	{
		if ((uiThings & ((uint64)1 << uiThing)) != 0)
		{
			for (ui = 0; (ui < pauiDest->NumElements()) && (GetValuable(*pauiDest->Get(ui))->uiWorth >= GetValuable(uiThing)->uiWorth); ui++)
			{
			}
			pauiDest->InsertAt(&uiThing, ui);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A corporation and what it has, or the place where they work if it's their own, and their home if nobody lets it to them.
//
//////////////////////////////////////////////////////////////////////////
void CBelongingsCard::FindPlaces(CCityBehaviour* pcPeople)
{
	CChars		szText;
	SOwner		sHome;
	uint16		uiCorporation;
	uint16		uiPost;
	uint16		uiPlace;
	uint16		uiDwelling;
	uint16		ui;
	int32		iPlaces;

	uiCorporation = pcPeople->GetOwners()->FindCorporationOf(uiWho);
	if (uiCorporation != CORPORATION_NONE)
	{
		iPlaces = 0;
		for (ui = (uint16)pcPeople->GetHouseholds()->NumDwellings(); ui < pcPeople->GetParts()->pcHomes->GetOutdoors(); ui++)
		{
			iPlaces += (pcPeople->GetParts()->pcHomes->GetArea(ui)->uiArea >= HA_Firm) && IsSameOwner(pcPeople->GetOwning()->GetOfArea(ui), MakeOwner(OW_Corporation, uiCorporation)) ? 1 : 0;
		}
		szText.Init();
		pcPeople->GetOwners()->AppendName(&szText, pcPeople, uiCorporation);
		szText.Append(", with ")->Append(iPlaces)->Append((iPlaces == 1) ? " place of work" : " places of work");
		cPlaces.AddSentence(szText.Text());
		szText.Kill();
		if (pcPeople->GetMoney()->HasWeekPassed())
		{
			szText.Init("It ");
			AppendMade(&szText, pcPeople->GetMoney()->GetCorporation(uiCorporation)->iLast);
			cPlaces.AddSentence(szText.Text());
			szText.Kill();
		}
	}
	uiPost = pcPeople->GetPerson(uiWho)->uiPost;
	uiPlace = (uiPost != BEHAVIOUR_NONE) ? pcPeople->GetWork()->Get(uiPost)->uiWorkplace : (uint16)BEHAVIOUR_NONE;
	if ((uiPlace != BEHAVIOUR_NONE) && IsSameOwner(pcPeople->GetOwning()->GetOfArea(uiPlace), MakeOwner(OW_Person, uiWho)))
	{
		cPlaces.Add(cPlaces.Empty() ? "" : "\n");
		cPlaces.AddLink((pcPeople->GetParts()->pcHomes->GetArea(uiPlace)->uiHome == CITY_NONE) ? "The stall where they work" : "The place where they work", RL_Post, uiWho);
		if (pcPeople->GetMoney()->HasWeekPassed())
		{
			szText.Init(", which ");
			AppendMade(&szText, pcPeople->GetMoney()->GetPlace(uiPlace)->iLast);
			cPlaces.Add(szText.Text());
			szText.Kill();
		}
	}
	uiDwelling = pcPeople->GetHouseholdOf(uiWho)->uiDwelling;
	if (uiDwelling != BEHAVIOUR_NONE)
	{
		sHome = pcPeople->GetOwning()->GetOfArea(uiDwelling);
		if ((sHome.uiKind == OW_Household) && (sHome.uiWhich == pcPeople->GetPerson(uiWho)->uiHousehold))
		{
			cPlaces.Add(cPlaces.Empty() ? "" : "\n");
			cPlaces.AddLink("Their home", RL_Home, uiWho);
			AddPrice(pcPeople, uiDwelling);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// ", worth R23000, of which R4000 is still the bank's".  Nothing for a shack, that nobody would buy.
//
//////////////////////////////////////////////////////////////////////////
void CBelongingsCard::AddPrice(CCityBehaviour* pcPeople, uint16 uiDwelling)
{
	CChars		szText;
	SHousehold*	psHousehold;
	SDwelling*	psDwelling;

	psDwelling = pcPeople->GetHouseholds()->GetDwelling(uiDwelling);
	if (psDwelling->iPrice == 0)
	{
		return;
	}
	psHousehold = pcPeople->GetHouseholds()->Get(psDwelling->uiHousehold);
	szText.Init(", worth ");
	AppendRands(&szText, psDwelling->iPrice);
	if (psHousehold->iLoan > 0)
	{
		szText.Append(", with ");
		AppendRands(&szText, psHousehold->iLoan);
		szText.Append(" still to pay the bank");
	}
	cPlaces.Add(szText.Text());
	szText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// What somebody has bought for them, which they don't know of yet.  A bit for each EValuable.
//
//////////////////////////////////////////////////////////////////////////
static uint64 GetPresentsFor(CCityBehaviour* pcPeople, uint16 uiWho)
{
	SLentThing*	psLent;
	uint64		uiPresents;
	size		ui;

	uiPresents = 0;
	for (ui = 0; ui < pcPeople->GetLending()->Num(); ui++)
	{
		psLent = pcPeople->GetLending()->Get(ui);
		if ((psLent->uiKind == LEN_Gift) && pcPeople->GetItems()->IsItem(psLent->uiItem) && (pcPeople->GetItems()->GetOwner(psLent->uiItem) == uiWho))
		{
			uiPresents |= (uint64)1 << pcPeople->GetItems()->GetState(psLent->uiItem);
		}
	}
	return uiPresents;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CBelongingsCard::FindThings(CCityBehaviour* pcPeople)
{
	uint64	uiPledged;
	uint32	uiItem;
	uint16	uiHousehold;

	uiHousehold = pcPeople->GetPerson(uiWho)->uiHousehold;
	AddSharedWith(&cShared, pcPeople, uiWho);
	AddThings(&auiOwn, pcPeople->GetBelongings()->GetOf(uiHousehold, uiWho) & ~GetPresentsFor(pcPeople, uiWho));
	AddThings(&auiThings, pcPeople->GetBelongings()->GetOf(uiHousehold, ITEM_NO_OWNER));
	uiPledged = 0;
	for (uiItem = pcPeople->GetItems()->GetFirstHeld(pcPeople->GetHouseholds()->Get(uiHousehold)->uiPledged); uiItem != ITEM_NONE; uiItem = pcPeople->GetItems()->GetNext(uiItem))
	{
		uiPledged |= (uint64)1 << pcPeople->GetItems()->GetState(uiItem);
	}
	AddThings(&auiPledged, uiPledged);
}


//////////////////////////////////////////////////////////////////////////
//
// Their household's, or what a visitor came in.
//
//////////////////////////////////////////////////////////////////////////
void CBelongingsCard::FindVehicles(CCityBehaviour* pcPeople)
{
	uint16	uiHousehold;
	uint16	uiVehicle;
	int32	i;

	uiHousehold = pcPeople->GetPerson(uiWho)->uiHousehold;
	for (i = 0; i < HOUSEHOLD_VEHICLES; i++)
	{
		uiVehicle = pcPeople->GetVehicles()->GetOneOf(uiHousehold, i);
		if (uiVehicle != BEHAVIOUR_NONE)
		{
			auiVehicles.Add(&uiVehicle);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Such as "A watch is lost", "A camera is at the police station", "Has a watch that's Mira Okafor's", "Has a television that's broken" and
// "Lent a camera to Mira Okafor".
//
//////////////////////////////////////////////////////////////////////////
void CBelongingsCard::FindLost(CCityBehaviour* pcPeople)
{
	CItemStore*	pcItems;
	SLentThing*	psLent;
	SStolenThing*	psStolen;
	bool		bToSay;
	CChars		szText;
	uint32		uiItem;
	size		ui;

	pcItems = pcPeople->GetItems();
	for (ui = 0; ui < pcPeople->GetLosing()->Num(); ui++)
	{
		uiItem = pcPeople->GetLosing()->Get(ui)->uiItem;
		if (!pcItems->IsItem(uiItem) || (pcItems->GetOwner(uiItem) != uiWho))
		{
			continue;
		}
		szText.Init(GetValuable(pcItems->GetState(uiItem))->szName);
		szText.Append((pcPeople->GetBelongings()->GetHeldHow(uiItem) == THD_HandedIn) ? " is at the police station" : " is lost");
		cLost.AddSentence(szText.Text());
		szText.Kill();
	}
	for (uiItem = pcItems->GetFirstHeld(pcPeople->GetHouseholdOf(uiWho)->uiThings); uiItem != ITEM_NONE; uiItem = pcItems->GetNext(uiItem))
	{
		if (pcPeople->GetBelongings()->GetHeldHow(uiItem) == THD_Anothers)
		{
			szText.Init("Has ");
			szText.Append(GetValuable(pcItems->GetState(uiItem))->szName)->Append(" that's ~'s");
			cLost.StartSentence();
			cLost.AddPhrase(szText.Text(), pcPeople, pcItems->GetOwner(uiItem));
			szText.Kill();
		}
		psStolen = pcPeople->GetStealing()->Find(uiItem);
		if (psStolen != NULL)
		{
			szText.Init("Has ");
			szText.Append(GetValuable(pcItems->GetState(uiItem))->szName);
			szText.Append((psStolen->uiFrom != BEHAVIOUR_NONE) ? " that was stolen from ~" : ((psStolen->uiShop != BEHAVIOUR_NONE) ? " that was stolen from a shop" : " that was stolen"));
			cLost.StartSentence();
			cLost.AddPhrase(szText.Text(), pcPeople, psStolen->uiFrom);
			szText.Kill();
		}
		if (pcPeople->GetBelongings()->IsBroken(uiItem))
		{
			szText.Init("Has ");
			szText.Append(GetValuable(pcItems->GetState(uiItem))->szName)->Append(" that's broken");
			cLost.AddSentence(szText.Text());
			szText.Kill();
		}
	}
	for (ui = 0; ui < pcPeople->GetLending()->Num(); ui++)
	{
		psLent = pcPeople->GetLending()->Get(ui);
		bToSay = (psLent->uiKind == LEN_Gift) ? (psLent->uiFrom == uiWho) : ((psLent->uiKind == LEN_Lent) && ((psLent->uiFrom == uiWho) || (pcItems->GetOwner(psLent->uiItem) == uiWho)));
		if (!bToSay || !pcItems->IsItem(psLent->uiItem) || ((psLent->uiKind == LEN_Lent) && (pcPeople->GetBelongings()->GetHeldHow(psLent->uiItem) != THD_Lent)))
		{
			continue;
		}
		szText.Init((psLent->uiFrom == uiWho) ? "Has " : "Lent ");
		szText.Append(GetValuable(pcItems->GetState(psLent->uiItem))->szName);
		szText.Append((psLent->uiFrom != uiWho) ? " to ~" : ((psLent->uiKind == LEN_Lent) ? " that ~ lent them" : " to give to ~"));
		cLost.StartSentence();
		cLost.AddPhrase(szText.Text(), pcPeople, (psLent->uiFrom == uiWho) ? pcItems->GetOwner(psLent->uiItem) : psLent->uiFrom);
		szText.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// As it's tapped in, in four figures.
//
//////////////////////////////////////////////////////////////////////////
void AppendCode(CChars* pszDest, uint16 uiCode)
{
	uint16	uiPlace;

	for (uiPlace = 1000; uiPlace > 0; uiPlace = (uint16)(uiPlace / 10))
	{
		pszDest->Append((char)('0' + (uiCode / uiPlace) % 10));
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void AppendDaysAgo(CChars* pszDest, int32 iDays)
{
	if (iDays <= 1)
	{
		pszDest->Append((iDays == 0) ? "today" : "yesterday");
		return;
	}
	pszDest->Append(iDays)->Append(" days ago");
}
