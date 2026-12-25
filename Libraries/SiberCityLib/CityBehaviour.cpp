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
#include <stdlib.h>
#include "BaseLib/HashOf.h"
#include "BaseLib/IntegerHelper.h"
#include "StandardLib/ClassDefines.h"
#include "StandardLib/Objects.h"
#include "CityBehaviour.h"
#include "HomeTables.h"
#include "PeopleNames.h"
#include "PersonClothes.h"


#define PEOPLE_CARRY			3
#define PLACE_LISTS				4096	//That what's left lying is shared out among.
#define RUN_UP_MINUTES			75		//Of everyone's day before it's first seen.
#define FIRST_DAY				7		//A Monday.  The week's rent is paid on it.
#define WAY_LONGER				5 / 4	//Than straight there: the ways round, and waiting to cross.
#define FAR_MOST				60000


//////////////////////////////////////////////////////////////////////////
//
// The people that pcPlan has, on a Monday at uiMinute, each where they'd be.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::Init(const SCityParts* psParts, CPeoplePlan* pcPlan, uint16 uiMinute)
{
	Ptr<CItemStore>			pItems;
	Ptr<COfferTable>		pOffers;
	Ptr<CBehaviourStepper>	pStepper;
	uint16					uiPeople;

	uiPeople = (uint16)pcPlan->NumPeople();
	pItems = OPMalloc<CItemStore>(uiPeople, PEOPLE_CARRY, PLACE_LISTS);
	pOffers = OPMalloc<COfferTable>(uiPeople, (uint16)psParts->pcHomes->NumAreas());
	pStepper = OPMalloc<CBehaviourStepper>();

	PreInit();
	CPersonWorld::Init(uiPeople, psParts->pcCity->muiSeed, (uint16)psParts->pcHomes->NumDwellings(), pItems, pOffers);
	mpStepper = pStepper;
	mcWalkers.Init();
	masLooks.Init();
	mauiBeds.Init();
	masHolders.Init();
	mauiArrived.Init();
	masLying.Init();
	mbRunningUp = false;
	SetParts(psParts);
	msParts.pcHomes->AddOffers(&mpOffers);
	AddDwellings();
	AddPeople(pcPlan);
	AddPosts(pcPlan);
	AddTies(pcPlan);
	AddBelongings(pcPlan);
	Begin(uiMinute);
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::Class(void)
{
	CPersonWorld::Class();

	U_Unknown(SCityParts, msParts);
	U_Unknown(CCityWalkers, mcWalkers);
	U_Unknown(CArrayTemplate<SPersonWear>, masLooks);
	U_Unknown(CArrayTemplate<uint32>, mauiBeds);
	U_Unknown(CArrayTemplate<SHomeHolders>, masHolders);
	U_Unknown(CArrayTemplate<uint16>, mauiArrived);
	U_Unknown(CArrayTemplate<SItemShown>, masLying);
	M_Pointer(mpStepper);
	U_Bool(mbRunningUp);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::Free(void)
{
	masLying.Kill();
	mauiArrived.Kill();
	masHolders.Kill();
	mauiBeds.Kill();
	masLooks.Kill();
	mcWalkers.Kill();
	CPersonWorld::Free();
}


//////////////////////////////////////////////////////////////////////////
//
// Not whoever's on their way: they set off again from where they were a moment before.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::Save(CObjectWriter* pcFile)
{
	ReturnOnFalse(CPersonWorld::Save(pcFile));
	ReturnOnFalse(masLooks.Write(pcFile));
	ReturnOnFalse(mauiBeds.Write(pcFile));
	return masHolders.Write(pcFile);
}


//////////////////////////////////////////////////////////////////////////
//
// It wants its city before anything else (GoOn).
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::Load(CObjectReader* pcFile)
{
	mcWalkers.Init();
	mauiArrived.Init();
	masLying.Init();
	ReturnOnFalse(CPersonWorld::Load(pcFile));
	ReturnOnFalse(masLooks.Read(pcFile));
	ReturnOnFalse(mauiBeds.Read(pcFile));
	return masHolders.Read(pcFile);
}


//////////////////////////////////////////////////////////////////////////
//
// From where it was when it was saved, in the same city.  Those who were on their way start again from where they'd got to.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::GoOn(const SCityParts* psParts)
{
	Ptr<COfferTable>	pOffers;

	//The homes may have been made anew, and don't know the offers' numbers until they've added them.
	pOffers = OPMalloc<COfferTable>(NumWhos(), (uint16)psParts->pcHomes->NumAreas());
	psParts->pcHomes->AddOffers(&pOffers);
	SetParts(psParts);
	StartWalks();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::SetParts(const SCityParts* psParts)
{
	msParts = *psParts;
	mcWalkers.Make(msParts.pcPaths, msParts.pcWays, msParts.pcTraffic, NumWhos(), muiSeed);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
const SCityParts* CCityBehaviour::GetParts(void) { return &msParts; }
CCityWalkers* CCityBehaviour::GetWalkers(void) { return &mcWalkers; }
SPersonWear* CCityBehaviour::GetLook(uint16 uiWho) { return masLooks.Get(uiWho); }
uint32 CCityBehaviour::GetBed(uint16 uiWho) { return *mauiBeds.Get(uiWho); }
SHomeHolders* CCityBehaviour::GetHolders(uint16 uiDwelling) { return masHolders.Get(uiDwelling); }


//////////////////////////////////////////////////////////////////////////
//
// Those who aren't in a home.
//
//////////////////////////////////////////////////////////////////////////
SHomeArea* CCityBehaviour::GetHomeArea(uint16 uiWho)
{
	return msParts.pcHomes->GetArea(GetCreature(uiWho)->uiHome);
}


//////////////////////////////////////////////////////////////////////////
//
// The kind, the rent and the holders of each home, whose number is that of its area.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::AddDwellings(void)
{
	const SHomeTerms*	psTerms;
	SHomeHolders		sHolders;
	SDwelling*			psDwelling;
	SHomeArea*			psArea;
	SOffer*				psOffer;
	uint32				uiSpot;
	uint32				uiOffer;
	uint16				ui;

	for (uiOffer = 0; uiOffer < mpOffers->NumOffers(); uiOffer++)
	{
		psOffer = mpOffers->Get(uiOffer);
		if (psOffer->uiTask == PTA_GoToBed)
		{
			psOffer->uiRole = HOME_NOBODYS;
		}
		else if (psOffer->uiTask == PTA_PlayOnFloor)
		{
			psOffer->uiRole = HOME_NOBODYS;		//Until there's a child.
		}
	}
	for (ui = 0; ui < msParts.pcHomes->NumDwellings(); ui++)
	{
		psArea = msParts.pcHomes->GetArea(ui);
		psTerms = &gasHomeTerms[psArea->uiKind];
		psDwelling = mpHouseholds->GetDwelling(ui);
		psDwelling->uiRung = psTerms->uiRung;
		psDwelling->uiRent = (uint16)(psTerms->uiRent * (psTerms->bEachBed ? psArea->uiBeds : 1));
		psDwelling->uiBeds = (uint8)(psArea->uiBeds + psArea->uiCots);
		sHolders.uiLarder = ITEM_NONE;
		sHolders.uiBin = ITEM_NONE;
		uiSpot = msParts.pcHomes->FindTaskSpot(ui, PTA_EatAtHome);
		if (uiSpot != HOME_SPOTS_NONE)
		{
			sHolders.uiLarder = mpItems->AddHolder(msParts.pcHomes->GetSpot(uiSpot)->sPlace, HOLDER_LARDER, LARDER_ROOM);
			sHolders.uiBin = mpItems->AddHolder(msParts.pcHomes->GetSpot(uiSpot)->sPlace, HOLDER_BIN, BIN_FULL + 3);
			psOffer = mpOffers->Get(msParts.pcHomes->GetSpot(uiSpot)->uiOffer);
			psOffer->uiHolder = sHolders.uiLarder;
			psOffer->uiItemKind = PIT_Food;
		}
		masHolders.Add(&sHolders);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::AddPeople(CPeoplePlan* pcPlan)
{
	SPlannedHousehold*	psHousehold;
	SPlannedPerson*		psPlanned;
	SCreature*			psCreature;
	SPersonWear			sWear;
	uint32				uiNone;
	uint16				uiWho;
	size				ui;
	uint8				uiMember;

	uiNone = HOME_SPOTS_NONE;
	for (ui = 0; ui < pcPlan->NumHouseholds(); ui++)
	{
		psHousehold = pcPlan->GetHousehold(ui);
		for (uiMember = 0; uiMember < psHousehold->uiPeople; uiMember++)
		{
			uiWho = (uint16)(psHousehold->uiFirst + uiMember);
			psPlanned = pcPlan->GetPerson(uiWho);
			psCreature = GetCreature(uiWho);
			psCreature->uiAge = psPlanned->uiAge;
			psCreature->uiBorn = (uint16)(psPlanned->uiYears * 365 + Random(0, 364));
			MakePersonality(uiWho, ((uiMember > 0) && !psHousehold->bFlatmates) ? psHousehold->uiFirst : (uint16)BEHAVIOUR_NONE);
			MakeNature(uiWho);
			GetPerson(uiWho)->uiColour = (uint8)Random(0, PERSON_LIGHTS - 1);
			MakePersonWear(&sWear, HashMix32(muiSeed * 7919 + uiWho), GetAgeOfWear(psPlanned->uiAge), psPlanned->bWoman);
			sWear.uiLight = GetPerson(uiWho)->uiColour;
			masLooks.Add(&sWear);
			mauiBeds.Add(&uiNone);
		}
		AddHousehold(psHousehold->uiDwelling, psHousehold->uiFirst, psHousehold->uiPeople, psHousehold->iMoney);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What they own, and where each household's things are.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::AddBelongings(CPeoplePlan* pcPlan)
{
	SHousehold*	psHousehold;
	SPerson*	psPerson;
	SPlace		sNowhere;
	uint8		uiDress;
	uint16		uiWho;
	uint16		ui;
	int16		iItems;

	sNowhere.Init(0, 0);
	for (uiWho = 0; uiWho < NumWhos(); uiWho++)
	{
		psPerson = GetPerson(uiWho);
		if (GetCreature(uiWho)->uiAge != CAG_Baby)
		{
			psPerson->uiWardrobe = mpItems->AddHolder(sNowhere, HOLDER_WARDROBE, CLOTHES_ROOM);
			psPerson->uiWorn = mpItems->AddHolder(sNowhere, HOLDER_WORN, PS_Max);
			uiDress = (psPerson->uiPost != BEHAVIOUR_NONE) ? GetPost(psPerson->uiPost)->uiDress : (uint8)PDR_Street;
			FillWardrobe(&mpItems, psPerson->uiWardrobe, GetLook(uiWho), uiWho, GetAgeOfWear(GetCreature(uiWho)->uiAge), uiDress);
		}
	}
	for (ui = 0; ui < mpHouseholds->NumHouseholds(); ui++)
	{
		Settle(ui);
		psHousehold = mpHouseholds->Get(ui);
		if (psHousehold->uiLarder != ITEM_NONE)
		{
			for (iItems = (int16)Lesser(Random(psHousehold->uiPeople, (int16)(psHousehold->uiPeople * 6)), LARDER_ROOM); iItems > 0; iItems--)
			{
				mpItems->AddHeld(PIT_Food, FOOD_RAW, psHousehold->uiLarder);
			}
			for (iItems = Random(0, BIN_FULL - 1); iItems > 0; iItems--)
			{
				mpItems->AddHeld(PIT_Rubbish, 0, psHousehold->uiBin);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whose each bed is.  Two who are together have one that's for two, if there is one.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::ShareBeds(uint16 uiHousehold)
{
	SHousehold*	psHousehold;
	SHomeArea*	psArea;
	SRoomSpot*	psSpot;
	uint32		ui;
	uint16		uiWho;
	uint8		uiMember;
	uint8		uiPass;
	bool		bPair;
	bool		bBig;

	psHousehold = mpHouseholds->Get(uiHousehold);
	psArea = msParts.pcHomes->GetArea(psHousehold->uiDwelling);
	for (uiMember = 0; uiMember < psHousehold->uiPeople; uiMember++)
	{
		*mauiBeds.Get((size)psHousehold->uiFirst + uiMember) = HOME_SPOTS_NONE;
	}
	for (ui = psArea->uiFirstSpot; ui < psArea->uiFirstSpot + psArea->uiSpots; ui++)
	{
		psSpot = msParts.pcHomes->GetSpot(ui);
		if ((psSpot->uiTask == PTA_GoToBed) || (psSpot->uiTask == PTA_PlayOnFloor))
		{
			mpOffers->Get(psSpot->uiOffer)->uiRole = HOME_NOBODYS;
		}
	}
	bPair = (psHousehold->uiPeople > 1) && (mpTies->Find(psHousehold->uiFirst, (uint16)(psHousehold->uiFirst + 1)) != NULL) && (mpTies->Find(psHousehold->uiFirst, (uint16)(psHousehold->uiFirst + 1))->uiKind == CTI_Partner);
	for (uiPass = bPair ? 0 : 1; uiPass < 3; uiPass++)
	{
		//Those two, then each in a bed of their own, and then whoever's left where there's a place.
		uiMember = 0;
		for (ui = psArea->uiFirstSpot; ui < psArea->uiFirstSpot + psArea->uiSpots; ui++)
		{
			psSpot = msParts.pcHomes->GetSpot(ui);
			bBig = (psSpot->uiProp == PR_DoubleBed) || (psSpot->uiProp == PR_BigBed);
			if ((psSpot->uiTask != PTA_GoToBed) || (mpOffers->Get(psSpot->uiOffer)->uiRole != HOME_NOBODYS) || ((uiPass == 0) && !bBig) || ((uiPass == 1) && bBig && (psSpot->uiPlace > 0)))
			{
				continue;
			}
			while ((uiMember < psHousehold->uiPeople) && ((*mauiBeds.Get((size)psHousehold->uiFirst + uiMember) != HOME_SPOTS_NONE) || (GetCreature((uint16)(psHousehold->uiFirst + uiMember))->uiAge == CAG_Baby)))
			{
				uiMember++;
			}
			if ((uiMember >= psHousehold->uiPeople) || ((uiPass == 0) && (uiMember > 1)))
			{
				break;
			}
			*mauiBeds.Get((size)psHousehold->uiFirst + uiMember) = ui;
			mpOffers->Get(psSpot->uiOffer)->uiRole = (uint8)(uiMember + 1);
		}
	}
	for (uiMember = 0; uiMember < psHousehold->uiPeople; uiMember++)
	{
		uiWho = (uint16)(psHousehold->uiFirst + uiMember);
		for (ui = psArea->uiFirstSpot; ui < psArea->uiFirstSpot + psArea->uiSpots; ui++)
		{
			psSpot = msParts.pcHomes->GetSpot(ui);
			if ((GetCreature(uiWho)->uiAge == CAG_Baby) && (psSpot->uiProp == PR_Cot))
			{
				*mauiBeds.Get(uiWho) = ui;
			}
			else if ((GetCreature(uiWho)->uiAge == CAG_Child) && (psSpot->uiTask == PTA_PlayOnFloor))
			{
				mpOffers->Get(psSpot->uiOffer)->uiRole = (uint8)(uiMember + 1);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A household has come to live in a home, or is made there: its beds are shared out, and what's theirs is kept there.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::Settle(uint16 uiHousehold)
{
	SHousehold*	psHousehold;
	SCreature*	psCreature;
	SPlace		sPlace;
	uint32		uiBed;
	uint32		uiSpot;
	uint32		uiWardrobe;
	uint16		uiWho;
	uint8		uiMember;

	psHousehold = mpHouseholds->Get(uiHousehold);
	psHousehold->uiLarder = masHolders.Get(psHousehold->uiDwelling)->uiLarder;
	psHousehold->uiBin = masHolders.Get(psHousehold->uiDwelling)->uiBin;
	ShareBeds(uiHousehold);
	for (uiMember = 0; uiMember < psHousehold->uiPeople; uiMember++)
	{
		uiWho = (uint16)(psHousehold->uiFirst + uiMember);
		psCreature = GetCreature(uiWho);
		uiBed = *mauiBeds.Get(uiWho);
		uiSpot = msParts.pcHomes->FindFloorSpot(psHousehold->uiDwelling, uiMember);
		uiSpot = ((uiSpot == HOME_SPOTS_NONE) || (psCreature->uiAge == CAG_Baby)) ? uiBed : uiSpot;
		uiSpot = (uiSpot == HOME_SPOTS_NONE) ? msParts.pcHomes->GetArea(psHousehold->uiDwelling)->uiFirstSpot : uiSpot;
		psCreature->sHome = msParts.pcHomes->GetSpot(uiSpot)->sPlace;
		if (GetPerson(uiWho)->uiWardrobe != ITEM_NONE)
		{
			//In the room they sleep in, if there's a wardrobe there.
			sPlace = msParts.pcHomes->GetSpot((uiBed != HOME_SPOTS_NONE) ? uiBed : uiSpot)->sPlace;
			uiWardrobe = msParts.pcHomes->FindSpot(psHousehold->uiDwelling, PAT_Wardrobe);
			uiSpot = uiWardrobe;
			while ((uiWardrobe != HOME_SPOTS_NONE) && (uiBed != HOME_SPOTS_NONE) && (msParts.pcHomes->GetSpot(uiWardrobe)->uiRoom != msParts.pcHomes->GetSpot(uiBed)->uiRoom))
			{
				uiWardrobe = msParts.pcHomes->FindSpot(psHousehold->uiDwelling, PAT_Wardrobe, uiWardrobe);
			}
			uiWardrobe = (uiWardrobe == HOME_SPOTS_NONE) ? uiSpot : uiWardrobe;
			mpItems->GetHolder(GetPerson(uiWho)->uiWardrobe)->sPlace = (uiWardrobe != HOME_SPOTS_NONE) ? msParts.pcHomes->GetSpot(uiWardrobe)->sPlace : sPlace;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// From one to another, if there's room for it.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::AddTie(uint16 uiWho, uint16 uiOther, uint8 uiKind, int16 iLeast, int16 iMost, uint8 uiReason)
{
	if ((uiWho != uiOther) && (uiOther < NumWhos()) && (GetCreature(uiOther)->uiAge != CAG_Baby || (uiKind == CTI_Family)) && (mpTies->Find(uiWho, uiOther) == NULL))
	{
		mpTies->Add(uiWho, uiOther, uiKind, (int8)Random(iLeast, iMost), uiReason, muiDay);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Those they live with, some who live near and some who don't, and now and then somebody they can't abide.  Neither need
// feel what the other does.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::AddTies(CPeoplePlan* pcPlan)
{
	SPlannedHousehold*	psHousehold;
	SPlannedHousehold*	psNext;
	uint16				uiWho;
	uint16				uiOther;
	size				ui;
	int16				iFriends;
	uint8				uiOne;
	uint8				uiTwo;

	for (ui = 0; ui < pcPlan->NumHouseholds(); ui++)
	{
		psHousehold = pcPlan->GetHousehold(ui);
		for (uiOne = 0; uiOne < psHousehold->uiPeople; uiOne++)
		{
			uiWho = (uint16)(psHousehold->uiFirst + uiOne);
			for (uiTwo = 0; uiTwo < psHousehold->uiPeople; uiTwo++)
			{
				uiOther = (uint16)(psHousehold->uiFirst + uiTwo);
				if (psHousehold->bFlatmates)
				{
					AddTie(uiWho, uiOther, PTI_Flatmate, -10, 45, CTR_TimeTogether);
				}
				else
				{
					AddTie(uiWho, uiOther, (uint8)((psHousehold->bPartners && (uiOne + uiTwo == 1)) ? CTI_Partner : CTI_Family), 35, 85, CTR_TimeTogether);
				}
			}
		}
	}
	for (ui = 0; ui < pcPlan->NumHouseholds(); ui++)
	{
		psHousehold = pcPlan->GetHousehold(ui);
		uiWho = psHousehold->uiFirst;
		if (ui + 1 < pcPlan->NumHouseholds())
		{
			psNext = pcPlan->GetHousehold(ui + 1);
			if (msParts.pcHomes->GetArea(psNext->uiDwelling)->uiLot == msParts.pcHomes->GetArea(psHousehold->uiDwelling)->uiLot)
			{
				AddTie(uiWho, psNext->uiFirst, PTI_Neighbour, -25, 35, CTR_TimeTogether);
				AddTie(psNext->uiFirst, uiWho, PTI_Neighbour, -25, 35, CTR_TimeTogether);
			}
		}
		for (uiOne = 0; uiOne < psHousehold->uiPeople; uiOne++)
		{
			uiWho = (uint16)(psHousehold->uiFirst + uiOne);
			for (iFriends = (GetCreature(uiWho)->uiAge == CAG_Baby) ? (int16)0 : Random(0, 2); iFriends > 0; iFriends--)
			{
				uiOther = (uint16)(((int32)uiWho + Random(-300, 300) + NumWhos()) % NumWhos());
				if (GetCreature(uiOther)->uiAge == GetCreature(uiWho)->uiAge)
				{
					AddTie(uiWho, uiOther, PTI_Friend, 25, 65, CTR_TimeTogether);
					AddTie(uiOther, uiWho, PTI_Friend, 15, 65, CTR_TimeTogether);
				}
			}
			if ((GetCreature(uiWho)->uiAge >= CAG_Teen) && (Random(0, 99) < 6))
			{
				uiOther = (uint16)(((int32)uiWho + Random(-60, 60) + NumWhos()) % NumWhos());
				AddTie(uiWho, uiOther, PTI_Neighbour, -80, -45, CTR_Quarrel);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The street by the door of someone's home.
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec2 CCityBehaviour::GetHomeCell(uint16 uiWho)
{
	SCityHome*	psHome;
	uint16		uiDoor;

	psHome = msParts.pcCity->mcRooms.GetHome(GetHomeArea(uiWho)->uiHome);
	uiDoor = msParts.pcWays->GetRoomWay(psHome->uiFirstRoom)->uiDoor;
	return (uiDoor != CITY_NONE) ? msParts.pcWays->GetDoor(uiDoor)->sOutside : SInt32Vec2(psHome->uiFirstRoom, 0);
}


//////////////////////////////////////////////////////////////////////////
//
// CITY_NONE if there are none.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityBehaviour::FindNearestLot(CArrayTemplate<uint16>* pauiLots, SInt32Vec2 sCell)
{
	SCityLot*	psLot;
	uint16		uiBest;
	size		ui;
	int32		iFar;
	int32		iBest;

	uiBest = CITY_NONE;
	iBest = INT32_MAX;
	for (ui = 0; ui < pauiLots->NumElements(); ui++)
	{
		psLot = msParts.pcCity->mcRecords.GetLot(*pauiLots->Get(ui));
		iFar = abs((int32)psLot->uiDoorX - sCell.x) + abs((int32)psLot->uiDoorY - sCell.y);
		if (iFar < iBest)
		{
			iBest = iFar;
			uiBest = *pauiLots->Get(ui);
		}
	}
	return uiBest;
}


//////////////////////////////////////////////////////////////////////////
//
// Somewhere to work for most who are grown, and a school for those who aren't, if there's one they could walk to.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::AddPosts(CPeoplePlan* pcPlan)
{
	CArrayTemplate<SCityWork>	asWork;
	CArrayTemplate<uint16>		auiSchools;
	SPlannedHousehold*			psHousehold;
	SCityLot*					psLot;
	SCityWork					sWork;
	uint16						uiWho;
	uint16						uiSchool;
	uint8						uiAge;
	uint8						uiKind;
	uint8						uiMember;
	size						ui;
	bool						bYoung;

	asWork.Init();
	auiSchools.Init();
	for (ui = 0; ui < msParts.pcCity->mcRecords.NumLots(); ui++)
	{
		psLot = msParts.pcCity->mcRecords.GetLot(ui);
		if (!msParts.pcPaths->IsWalkable(psLot->uiDoorX, psLot->uiDoorY))
		{
			continue;
		}
		sWork.uiLot = (uint16)ui;
		sWork.uiPlaces = psLot->uiJobs;
		sWork.uiLast = BEHAVIOUR_NONE;
		if (sWork.uiPlaces > 0)
		{
			asWork.Add(&sWork);
		}
		if (psLot->uiUse == LU_School)
		{
			auiSchools.Add(&sWork.uiLot);
		}
	}

	for (ui = 0; ui < pcPlan->NumHouseholds(); ui++)
	{
		psHousehold = pcPlan->GetHousehold(ui);
		uiKind = msParts.pcHomes->GetArea(psHousehold->uiDwelling)->uiKind;
		uiAge = GetCreature((uint16)(psHousehold->uiFirst + psHousehold->uiPeople - 1))->uiAge;
		bYoung = uiAge <= CAG_Child;
		for (uiMember = 0; uiMember < psHousehold->uiPeople; uiMember++)
		{
			uiWho = (uint16)(psHousehold->uiFirst + uiMember);
			uiAge = GetCreature(uiWho)->uiAge;
			if (uiAge == CAG_Grown)
			{
				if (bYoung && (uiMember == 1) && (Random(0, 99) < 55))
				{
					continue;	//They look after whoever's small.
				}
				if (Random(0, 99) >= gasHomeTerms[uiKind].uiJobless)
				{
					AddWork(uiWho, &asWork, uiKind);
				}
			}
			else if ((uiAge == CAG_Child) || (uiAge == CAG_Teen))
			{
				uiSchool = FindNearestLot(&auiSchools, GetHomeCell(uiWho));
				psLot = (uiSchool != CITY_NONE) ? msParts.pcCity->mcRecords.GetLot(uiSchool) : NULL;
				if ((psLot != NULL) && (abs((int32)psLot->uiDoorX - GetHomeCell(uiWho).x) + abs((int32)psLot->uiDoorY - GetHomeCell(uiWho).y) <= WALK_TO_POST_MOST))
				{
					GivePost(uiWho, AddPost(GetInsideOf(psLot), (uiAge == CAG_Child) ? &gsChildSchool : &gsTeenSchool, 0, PDR_Office, 0));
				}
			}
		}
	}
	auiSchools.Kill();
	asWork.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// At about the nearest place of work with room for one more, where they get to know someone.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::AddWork(uint16 uiWho, CArrayTemplate<SCityWork>* pasWork, uint8 uiHomeKind)
{
	STimetableEntry	sHours;
	SCityWork*		psWork;
	SCityLot*		psLot;
	SInt32Vec2		sHome;
	uint8			uiDress;
	uint16			uiWage;
	size			uiBest;
	size			ui;
	int32			iFar;
	int32			iBest;
	int16			iSooner;

	sHome = GetHomeCell(uiWho);
	uiBest = 0;
	iBest = INT32_MAX;
	for (ui = 0; ui < pasWork->NumElements(); ui++)
	{
		psLot = msParts.pcCity->mcRecords.GetLot(pasWork->Get(ui)->uiLot);
		iFar = (abs((int32)psLot->uiDoorX - sHome.x) + abs((int32)psLot->uiDoorY - sHome.y)) * (WORK_NEARER + (int32)(HashMix32(uiWho * 1000u + (uint32)ui) & 7));
		if ((iFar < iBest) && (pasWork->Get(ui)->uiPlaces > 0))
		{
			iBest = iFar;
			uiBest = ui;
		}
	}
	if (iBest > WALK_TO_POST_MOST * WORK_NEARER)
	{
		return;
	}
	psWork = pasWork->Get(uiBest);
	psWork->uiPlaces--;
	psLot = msParts.pcCity->mcRecords.GetLot(psWork->uiLot);
	uiDress = GetPostDress(psLot->uiUse);
	sHours.uiFrom = (uint16)((uiDress == PDR_Office) ? 8 * 60 + 15 * Random(0, 7) : ((uiDress == PDR_Work) ? 6 * 60 + 30 + 15 * Random(0, 8) : 8 * 60 + 15 * Random(0, 11)));
	sHours.uiTo = (uint16)(sHours.uiFrom + 8 * 60 + 15 * Random(0, 6));
	sHours.uiDays = 0x1f;
	if (uiDress != PDR_Office)
	{
		iSooner = Random(0, DAYS_IN_WEEK - 1);
		sHours.uiDays = (uint8)(((0x1f << iSooner) | (0x1f >> (DAYS_IN_WEEK - iSooner))) & DAYS_ALL);
	}
	sHours.uiWhat = 0;
	sHours.uiStrength = 0;
	sHours.uiChance = TIMETABLE_CERTAIN;
	sHours.uiVary = 5;
	uiWage = (uint16)Random((int16)gasHomeTerms[uiHomeKind].uiWageLeast, (int16)gasHomeTerms[uiHomeKind].uiWageMost);
	GivePost(uiWho, AddPost(GetInsideOf(psLot), &sHours, uiWage, uiDress, 0));
	if (psWork->uiLast != BEHAVIOUR_NONE)
	{
		AddTie(uiWho, psWork->uiLast, PTI_Workmate, -20, 45, CTR_TimeTogether);
		AddTie(psWork->uiLast, uiWho, PTI_Workmate, -20, 45, CTR_TimeTogether);
	}
	psWork->uiLast = uiWho;
}


//////////////////////////////////////////////////////////////////////////
//
// Everyone where they'd be some time before it, and then that time goes by, so that they're in the middle of things.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::Begin(uint16 uiMinute)
{
	uint16	uiWho;
	int32	iFrom;

	iFrom = FIRST_DAY * MINUTES_IN_DAY + uiMinute - 1 - RUN_UP_MINUTES;
	SetTime((uint16)(iFrom / MINUTES_IN_DAY), (uint16)(iFrom % MINUTES_IN_DAY));
	for (uiWho = 0; uiWho < NumWhos(); uiWho++)
	{
		PutWhereTheyAre(uiWho);
	}
	mbRunningUp = true;
	PassTime(RUN_UP_MINUTES);
	mbRunningUp = false;
	StartWalks();
}


//////////////////////////////////////////////////////////////////////////
//
// At work or at school in its hours, or else at home, as well fed and rested as most would be.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::PutWhereTheyAre(uint16 uiWho)
{
	SCreature*	psCreature;
	uint16		uiUp;
	uint8		ui;
	int32		iTired;

	psCreature = GetCreature(uiWho);
	uiUp = (uint16)((muiMinute + 2 * MINUTES_IN_DAY - 7 * 60 - psCreature->iHours * 15) % MINUTES_IN_DAY);
	iTired = (uiUp < 16 * 60) ? 245 - uiUp / 6 : 90 + (uiUp - 16 * 60) / 3;
	for (ui = 0; ui < CN_Num; ui++)
	{
		psCreature->auiLevels[ui] = (uint8)Random(110, 250);
	}
	psCreature->auiLevels[CN_Tiredness] = (uint8)Lesser(Greater(iTired + Random(-15, 15), 20), 255);
	psCreature->auiLevels[CN_Safety] = NEED_MET;
	if (IsDue(uiWho, 0))
	{
		SetPlace(uiWho, GetPost(GetPerson(uiWho)->uiPost)->sPlace);
		DressFor(uiWho, GetPost(GetPerson(uiWho)->uiPost)->uiDress);
	}
	else
	{
		SetPlace(uiWho, psCreature->sHome);
		if (psCreature->uiAge != CAG_Baby)
		{
			DressFor(uiWho, (uint8)(IsNight(uiWho) ? PDR_Bed : PDR_Home));
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// With nobody watching.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::PassTime(uint16 uiMinutes)
{
	uint16	uiWho;

	for (; uiMinutes > 0; uiMinutes--)
	{
		NextMinute();
		for (uiWho = 0; uiWho < NumWhos(); uiWho++)
		{
			TakeTurn(uiWho);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever's going from one building to another is found somewhere on the way.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::StartWalks(void)
{
	uint16	uiWho;
	int32	iTicks;

	for (uiWho = 0; uiWho < NumWhos(); uiWho++)
	{
		Follow(uiWho);
		if (mcWalkers.IsWalking(uiWho))
		{
			iTicks = (uint16)(muiNow - mpSteps->Get(uiWho)->uiBegan) * TICKS_IN_MINUTE;
			mcWalkers.Advance(uiWho, iTicks);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What's being watched: every game cell that's no further than iFar from sMiddle, each way.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::SetShown(SInt32Vec2 sMiddle, int32 iFar)
{
	if (mcWalkers.SetShown(sMiddle, iFar))
	{
		FindLying();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A twentieth of a second.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::Tick(void)
{
	uint16	uiMinute;
	uint16	uiWho;
	size	ui;

	uiMinute = muiMinute;
	mpStepper->Tick(this);
	if (uiMinute != muiMinute)
	{
		FindLying();
	}
	mcWalkers.Tick(&mauiArrived);
	for (ui = 0; ui < mauiArrived.NumElements(); ui++)
	{
		uiWho = *mauiArrived.Get(ui);
		mpSteps->Arrive(uiWho);
		TakeSeenTurn(uiWho);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Someone who's walking is wherever they've got to.  In the middle of a road they think of nothing but getting over
// it.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::TakeTurn(uint16 uiWho)
{
	if (mcWalkers.IsWalking(uiWho))
	{
		if (mcWalkers.IsCrossing(uiWho))
		{
			PassMinute(uiWho);
			return;
		}
		SetPlace(uiWho, mcWalkers.GetPlace(uiWho));
	}
	CPersonWorld::TakeTurn(uiWho);
	Follow(uiWho);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::TakeSeenTurn(uint16 uiWho)
{
	CPersonWorld::TakeSeenTurn(uiWho);
	Follow(uiWho);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether what they're at now is getting somewhere.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::IsGoing(uint16 uiWho)
{
	const STaskStep*	psStep;

	psStep = mpSteps->GetStep(this, uiWho);
	return (psStep != NULL) && (psStep->uiAct == TA_Go) && ((mpSteps->Get(uiWho)->uiFlags & DOING_ARRIVED) == 0);
}


//////////////////////////////////////////////////////////////////////////
//
// Has them walk where their step takes them, or stop if they've thought better of it.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::Follow(uint16 uiWho)
{
	SPlace	sFrom;
	SPlace	sTo;

	if (mbRunningUp)
	{
		return;
	}
	sFrom = GetPlace(uiWho);
	if (!IsGoing(uiWho))
	{
		mcWalkers.Stop(uiWho);
		mpSteps->SetSeen(uiWho, mcWalkers.IsShown(sFrom));
		return;
	}
	sTo = mpSteps->Get(uiWho)->sPlace;
	if (mcWalkers.IsWalking(uiWho))
	{
		if (mcWalkers.Get(uiWho)->sGoal.Is(sTo))
		{
			return;
		}
		mcWalkers.Stop(uiWho);
	}
	if (sFrom.Is(sTo) || (msParts.pcWays->IsSameLot(sFrom, sTo) && !mcWalkers.IsShown(sFrom) && !mcWalkers.IsShown(sTo)))
	{
		mpSteps->SetSeen(uiWho, false);		//The time it would take is all there is to it.
		return;
	}
	mpSteps->SetSeen(uiWho, true);
	mcWalkers.Start(uiWho, sFrom, sTo);
}


//////////////////////////////////////////////////////////////////////////
//
// Minutes at the pace they walk at, reckoned and not looked for.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityBehaviour::GetDistance(uint16 uiWho, SPlace sFrom, SPlace sTo)
{
	CIndoorWays*	pcWays;
	SInt32Vec2		sOne;
	SInt32Vec2		sOther;
	uint16			uiDoor;
	int32			iFar;		//In fine cells.

	if (sFrom.Is(sTo))
	{
		return 0;
	}
	pcWays = msParts.pcWays;
	if (pcWays->IsSameLot(sFrom, sTo))
	{
		iFar = pcWays->GetFar(sFrom, sTo);
	}
	else
	{
		iFar = 0;
		sOne = GetPlaceCell(sFrom);
		uiDoor = pcWays->GetDoorOf(sFrom);
		if (uiDoor != CITY_NONE)
		{
			sOne = pcWays->GetDoor(uiDoor)->sOutside;
			iFar += pcWays->GetFar(sFrom, MakeCityPlace(pcWays->GetDoor(uiDoor)->sInside, 0));
		}
		sOther = GetPlaceCell(sTo);
		uiDoor = pcWays->GetDoorOf(sTo);
		if (uiDoor != CITY_NONE)
		{
			sOther = pcWays->GetDoor(uiDoor)->sOutside;
			iFar += pcWays->GetFar(MakeCityPlace(pcWays->GetDoor(uiDoor)->sInside, 0), sTo);
		}
		iFar += (abs(sOne.x - sOther.x) + abs(sOne.y - sOther.y)) * PATTERN_SIZE * WAY_LONGER;
	}
	iFar = iFar * WALK_UNITS / (mcWalkers.Get(uiWho)->uiPace * TICKS_IN_MINUTE);
	return (uint16)Greater(Lesser(iFar, FAR_MOST), 1);
}


//////////////////////////////////////////////////////////////////////////
//
// Where they've really got to if they're walking, and one end or the other if not.
//
//////////////////////////////////////////////////////////////////////////
SPlace CCityBehaviour::GetPlaceOnWay(uint16 uiWho, SPlace sFrom, SPlace sTo, uint16 uiMinutes, uint16 uiAll)
{
	SPlace	sPlace;

	if (mcWalkers.IsWalking(uiWho))
	{
		sPlace = mcWalkers.GetPlace(uiWho);
		mcWalkers.Stop(uiWho);
		return sPlace;
	}
	return (uiMinutes * 2 < uiAll) ? sFrom : sTo;
}


//////////////////////////////////////////////////////////////////////////
//
// Out in the street by their own door.
//
//////////////////////////////////////////////////////////////////////////
SPlace CCityBehaviour::GetOutside(uint16 uiWho)
{
	SInt32Vec2	sCell;

	sCell = GetHomeCell(uiWho);
	return MakeCityPlace(SInt32Vec2(sCell.x * PATTERN_SIZE + PATTERN_SIZE / 2, sCell.y * PATTERN_SIZE + PATTERN_SIZE / 2), 0);
}


//////////////////////////////////////////////////////////////////////////
//
// At the first of an area's spots that are for it, if it has one: otherwise what's there is left.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::UseSpot(uint16 uiArea, uint8 uiAt, SStepAt* psAt)
{
	uint32	uiSpot;

	uiSpot = (uiArea != BEHAVIOUR_NONE) ? msParts.pcHomes->FindSpot(uiArea, uiAt) : HOME_SPOTS_NONE;
	if (uiSpot != HOME_SPOTS_NONE)
	{
		psAt->sPlace = msParts.pcHomes->GetSpot(uiSpot)->sPlace;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// One that nobody has, and nobody will before they've done with it.  Someone who finds none stands.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::FindSeat(uint16 uiWho, SStepAt* psAt)
{
	SRoomSpot*	psSpot;
	uint32		uiSpot;
	uint16		uiArea;
	uint16		uiFar;
	uint16		uiNearest;
	int32		i;

	uiNearest = BEHAVIOUR_NONE;
	for (i = 0; (i < 2) && (uiNearest == BEHAVIOUR_NONE); i++)
	{
		uiArea = (i == 0) ? GetCreature(uiWho)->uiHome : GetHomeArea(uiWho)->uiShared;
		for (uiSpot = (uiArea != BEHAVIOUR_NONE) ? msParts.pcHomes->FindSpot(uiArea, PAT_Seat) : HOME_SPOTS_NONE; uiSpot != HOME_SPOTS_NONE; uiSpot = msParts.pcHomes->FindSpot(uiArea, PAT_Seat, uiSpot))
		{
			psSpot = msParts.pcHomes->GetSpot(uiSpot);
			uiFar = (uint16)(msParts.pcWays->GetFar(GetPlace(uiWho), psSpot->sPlace) + ((HashMix32(uiWho * 7 + uiSpot + muiNow / 90) & 7) * 3));
			if ((uiFar < uiNearest) && mpOffers->CanTake(psSpot->uiOffer, uiWho, muiNow))
			{
				uiNearest = uiFar;
				psAt->sPlace = psSpot->sPlace;
				psAt->uiOffer = psSpot->uiOffer;
			}
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::FindAt(uint16 uiWho, uint8 uiAt, const STaskStep* psStep, SStepAt* psAt)
{
	SHomeArea*	psArea;
	uint16		uiHome;

	uiHome = GetCreature(uiWho)->uiHome;
	psArea = GetHomeArea(uiWho);
	switch (uiAt)
	{
	case PAT_Wardrobe:
		psAt->sPlace = (GetPerson(uiWho)->uiWardrobe != ITEM_NONE) ? mpItems->GetHolder(GetPerson(uiWho)->uiWardrobe)->sPlace : psAt->sPlace;
		return true;
	case PAT_Cooker:
		UseSpot(psArea->uiShared, PAT_Cooker, psAt);
		UseSpot(uiHome, PAT_Cooker, psAt);
		return true;
	case PAT_Larder:
	case PAT_Bin:
		UseSpot(uiHome, PAT_Cooker, psAt);
		if (masHolders.Get(uiHome)->uiLarder != ITEM_NONE)
		{
			psAt->sPlace = mpItems->GetHolder(masHolders.Get(uiHome)->uiLarder)->sPlace;
		}
		return true;
	case PAT_Seat:
		return FindSeat(uiWho, psAt);
	case PAT_Bins:
		psAt->sPlace = GetOutside(uiWho);
		UseSpot(psArea->uiShared, PAT_Bins, psAt);
		return true;
	case PAT_Washer:
		if (psArea->uiShops != BEHAVIOUR_NONE)
		{
			psAt->sPlace = msParts.pcHomes->GetSpot(msParts.pcHomes->GetArea(psArea->uiShops)->uiFirstSpot)->sPlace;
		}
		UseSpot(psArea->uiShared, PAT_Washer, psAt);
		UseSpot(uiHome, PAT_Washer, psAt);
		return true;
	case PAT_Shop:
		if (psArea->uiShops == BEHAVIOUR_NONE)
		{
			return false;
		}
		psAt->sPlace = msParts.pcHomes->GetSpot(msParts.pcHomes->GetArea(psArea->uiShops)->uiFirstSpot)->sPlace;
		return true;
	case PAT_Outside:
		psAt->sPlace = GetOutside(uiWho);
		return true;
	default:
		return CPersonWorld::FindAt(uiWho, uiAt, psStep, psAt);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// In a room of their own, or in one of their building's that's everybody's.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::IsHome(uint16 uiWho)
{
	SHomeArea*	psArea;
	SCityRoom*	psRoom;
	uint16		uiRoom;

	if (GetPlaceStorey(GetPlace(uiWho)) == CITY_PLACE_INSIDE)
	{
		return false;
	}
	uiRoom = msParts.pcWays->GetRoomAt(GetPlace(uiWho));
	if (uiRoom == CITY_NONE)
	{
		return false;
	}
	psArea = GetHomeArea(uiWho);
	psRoom = msParts.pcCity->mcRooms.GetRoom(uiRoom);
	return (psRoom->uiHome == psArea->uiHome) || ((psRoom->uiLot == psArea->uiLot) && ((psRoom->uiHome == CITY_NONE) || IsSleepersKind(msParts.pcCity->mcRooms.GetHome(psRoom->uiHome)->uiKind)));
}


//////////////////////////////////////////////////////////////////////////
//
// Their own home, their building, and the nearest shops.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::LookAround(uint16 uiWho, CChooser* pcChooser)
{
	SHomeArea*	psArea;

	CPersonWorld::LookAround(uiWho, pcChooser);
	psArea = GetHomeArea(uiWho);
	if (psArea->uiShared != BEHAVIOUR_NONE)
	{
		pcChooser->LookIn(psArea->uiShared);
	}
	if (psArea->uiShops != BEHAVIOUR_NONE)
	{
		pcChooser->LookIn(psArea->uiShops);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What it is at a lot's shops is always the same.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityBehaviour::GetPrice(uint32 uiOffer)
{
	SOffer*	psOffer;

	psOffer = mpOffers->Get(uiOffer);
	if (psOffer->uiTask == PTA_EatFromMachine)
	{
		return PRICE_OF_MACHINE;
	}
	return (psOffer->uiTask == PTA_EatOut) ? (uint16)(PRICE_EATING_OUT + HashMix32(psOffer->uiArea) % (PRICE_DEAREST - PRICE_EATING_OUT + 1)) : (uint16)0;
}


//////////////////////////////////////////////////////////////////////////
//
// Work and school have a canteen and all else, until they're gone into.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::IsServed(uint16 uiWho)
{
	return (GetPlaceStorey(GetPlace(uiWho)) == CITY_PLACE_INSIDE) && IsAtPost(uiWho);
}


//////////////////////////////////////////////////////////////////////////
//
// In something of their own that's for it.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::DressFor(uint16 uiWho, uint8 uiDress)
{
	SPerson*	psPerson;

	psPerson = GetPerson(uiWho);
	if (psPerson->uiWardrobe != ITEM_NONE)
	{
		DressFromWardrobe(&mpItems, psPerson->uiWardrobe, psPerson->uiWorn, GetLook(uiWho), uiWho, GetAgeOfWear(GetCreature(uiWho)->uiAge), uiDress, HashMix32(muiSeed + uiWho * 31 + muiNow));
	}
	return CPersonWorld::DressFor(uiWho, uiDress);
}


//////////////////////////////////////////////////////////////////////////
//
// The spot someone's at, HOME_SPOTS_NONE for none.
//
//////////////////////////////////////////////////////////////////////////
uint32 CCityBehaviour::FindSpotOf(uint16 uiWho)
{
	const STaskStep*	psStep;
	SDoing*				psDoing;
	uint32				uiSpot;
	SPlace				sPlace;

	sPlace = GetPlace(uiWho);
	psDoing = mpSteps->Get(uiWho);
	psStep = mpSteps->GetStep(this, uiWho);
	if (psStep != NULL)
	{
		uiSpot = msParts.pcHomes->GetSpotOfOffer((psStep->uiAt == AT_Offer) ? psDoing->sWant.uiOffer : psDoing->uiFound);
		if ((uiSpot != HOME_SPOTS_NONE) && msParts.pcHomes->GetSpot(uiSpot)->sPlace.Is(sPlace))
		{
			return uiSpot;
		}
	}
	uiSpot = msParts.pcHomes->FindSpotAt(GetCreature(uiWho)->uiHome, sPlace);
	if ((uiSpot == HOME_SPOTS_NONE) && (GetHomeArea(uiWho)->uiShared != BEHAVIOUR_NONE))
	{
		uiSpot = msParts.pcHomes->FindSpotAt(GetHomeArea(uiWho)->uiShared, sPlace);
	}
	return uiSpot;
}


//////////////////////////////////////////////////////////////////////////
//
// The one there's a picture of that's nearest to a step's (PERSON_POSE).
//
//////////////////////////////////////////////////////////////////////////
EPersonPose GetPoseOf(uint8 uiPose)
{
	static const uint8	aauiPoses[CPO_Lying + 1][PAR_InPockets + 1] =
	{
		//Down.			Forward.				To the head.		Reaching.				In pockets.
		{PO_Standing,	PO_StandingForward,		PO_StandingToHead,	PO_StandingReaching,	PO_StandingInPockets},
		{PO_Leaning,	PO_Leaning,				PO_LeaningToHead,	PO_Leaning,				PO_LeaningInPockets},
		{PO_Walking,	PO_WalkingForward,		PO_WalkingToHead,	PO_WalkingForward,		PO_WalkingInPockets},
		{PO_Dawdling,	PO_Dawdling,			PO_DawdlingToHead,	PO_Dawdling,			PO_DawdlingInPockets},
		{PO_Running,	PO_RunningForward,		PO_Running,			PO_RunningForward,		PO_Running},
		{PO_Sitting,	PO_SittingForward,		PO_SittingToHead,	PO_SittingReaching,		PO_Sitting},
		{PO_CrouchingForward,	PO_CrouchingForward,	PO_CrouchingForward,	PO_CrouchingReaching,	PO_CrouchingForward},
		{PO_Lying,		PO_Lying,				PO_Lying,			PO_Lying,				PO_Lying},
	};
	uint8	uiLegs;
	uint8	uiArms;

	uiLegs = (uint8)(uiPose & CREATURE_LEGS);
	uiArms = (uint8)(uiPose >> PERSON_ARMS_SHIFT);
	return (EPersonPose)aauiPoses[(uiLegs > CPO_Lying) ? CPO_Standing : uiLegs][(uiArms > PAR_InPockets) ? PAR_Down : uiArms];
}


//////////////////////////////////////////////////////////////////////////
//
// The baby that someone's seeing to at this moment, or BEHAVIOUR_NONE.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityBehaviour::GetTended(uint16 uiWho)
{
	const STaskStep*	psStep;
	SDoing*				psDoing;

	psDoing = mpSteps->Get(uiWho);
	if (mpSteps->IsFree(uiWho) || (psDoing->sWant.uiTask != CTA_Tend) || (psDoing->sWant.sReason.uiWho == BEHAVIOUR_NONE))
	{
		return BEHAVIOUR_NONE;
	}
	psStep = mpSteps->GetStep(this, uiWho);
	return ((psStep != NULL) && (psStep->uiAct == TA_Do) && (GetCreature(psDoing->sWant.sReason.uiWho)->uiAge == CAG_Baby)) ? psDoing->sWant.sReason.uiWho : (uint16)BEHAVIOUR_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether one of those it lives with has a baby in their arms.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::IsHeld(uint16 uiBaby)
{
	SHousehold*	psHousehold;
	uint8		uiMember;

	psHousehold = GetHouseholdOf(uiBaby);
	for (uiMember = 0; uiMember < psHousehold->uiPeople; uiMember++)
	{
		if (GetTended((uint16)(psHousehold->uiFirst + uiMember)) == uiBaby)
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// What an item looks like, TH_None for one that isn't drawn.
//
//////////////////////////////////////////////////////////////////////////
EPersonThing GetThingOf(uint8 uiKind, uint8 uiState)
{
	switch (uiKind)
	{
	case PIT_Food:		return (uiState == FOOD_COOKED) ? TH_Meal : TH_Food;
	case PIT_Bag:		return TH_Bag;
	case PIT_Rubbish:	return TH_Rubbish;
	case PIT_Sack:		return TH_Sack;
	case PIT_Washing:	return TH_Washing;
	default:			return TH_None;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Everything that lies about near what's watched.  Two things in one place are a little apart.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::FindLying(void)
{
	SItemShown	sItem;
	SInt32Vec2	sFine;
	SPlace		sPlace;
	uint32		uiItem;
	uint32		uiApart;

	masLying.ReInit();
	for (uiItem = 0; uiItem < mpItems->GetItemsEnd(); uiItem++)
	{
		if (!mpItems->IsItem(uiItem) || (mpItems->GetWhere(uiItem) != IW_Lying))
		{
			continue;
		}
		sPlace = mpItems->GetPlace(uiItem);
		sItem.eThing = GetThingOf(mpItems->GetKind(uiItem), mpItems->GetState(uiItem));
		if ((sItem.eThing == TH_None) || !mcWalkers.IsShown(sPlace) || (GetPlaceStorey(sPlace) == CITY_PLACE_INSIDE))
		{
			continue;
		}
		sFine = GetPlaceFine(sPlace);
		uiApart = HashMix32(uiItem);
		sItem.iStorey = GetPlaceStorey(sPlace);
		sItem.sPlace.Init(sFine.x * WALK_UNITS + (int32)(uiApart % WALK_UNITS), sFine.y * WALK_UNITS + (int32)(uiApart / WALK_UNITS % WALK_UNITS), msParts.pcWays->GetFloorHeight(sFine, sItem.iStorey));
		masLying.Add(&sItem);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
size CCityBehaviour::NumLyingShown(void) { return masLying.NumElements(); }
SItemShown* CCityBehaviour::GetLyingShown(size ui) { return masLying.Get(ui); }


//////////////////////////////////////////////////////////////////////////
//
// How someone's to be drawn.  False if they can't be seen: they're somewhere that isn't gone into, or in a lift, or too far
// from what's watched to be worked out, or a baby in someone's arms.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::GetShown(uint16 uiWho, SPersonShown* psDest)
{
	const STaskStep*	psStep;
	SCityWalker*		psWalker;
	SRoomSpot*			psSpot;
	SInt32Vec2			sFine;
	SPlace				sPlace;
	uint32				uiSpot;
	uint32				uiItem;
	uint8				uiPose;
	uint8				uiLegs;
	bool				bOn;

	psDest->psWear = GetLook(uiWho);
	psDest->bBaby = GetCreature(uiWho)->uiAge == CAG_Baby;
	psDest->uiWalked = 0;
	psDest->eCarried = TH_None;
	uiItem = mpItems->GetFirstCarried(uiWho);
	if (uiItem != ITEM_NONE)
	{
		psDest->eCarried = GetThingOf(mpItems->GetKind(uiItem), mpItems->GetState(uiItem));
	}
	if (GetTended(uiWho) != BEHAVIOUR_NONE)
	{
		psDest->eCarried = TH_BabyHeld;
	}
	psStep = mpSteps->GetStep(this, uiWho);
	uiPose = (psStep != NULL) ? psStep->uiPose : (uint8)PERSON_POSE(CPO_Standing, PAR_Down);
	psWalker = mcWalkers.Get(uiWho);
	if (mcWalkers.IsSeen(uiWho))
	{
		if (psDest->eCarried != TH_None)
		{
			uiPose = PERSON_POSE(uiPose & CREATURE_LEGS, PAR_Forward);
		}
		psDest->sPlace = psWalker->sPlace;
		psDest->uiFacing = psWalker->uiFacing;
		psDest->iStorey = psWalker->iStorey;
		psDest->uiWalked = psWalker->uiWalked;
		psDest->ePose = ((psWalker->sPlace.x == psWalker->sNext.x) && (psWalker->sPlace.y == psWalker->sNext.y)) ? PO_Standing : GetPoseOf(uiPose);
		return true;
	}
	sPlace = GetPlace(uiWho);
	if (((psWalker->uiLeg != WK_None) && (psWalker->uiLeg != WK_Waiting)) || (GetPlaceStorey(sPlace) == CITY_PLACE_INSIDE))
	{
		return false;
	}

	if (psDest->bBaby && IsHeld(uiWho))
	{
		return false;
	}
	if (psDest->eCarried == TH_BabyHeld)
	{
		uiPose = PERSON_POSE(uiPose & CREATURE_LEGS, PAR_Forward);
	}

	uiSpot = psDest->bBaby ? *mauiBeds.Get(uiWho) : FindSpotOf(uiWho);
	psSpot = (uiSpot != HOME_SPOTS_NONE) ? msParts.pcHomes->GetSpot(uiSpot) : NULL;
	if ((psStep != NULL) && (psStep->uiAct == TA_Go))
	{
		uiPose = PERSON_POSE(CPO_Standing, PAR_Down);
	}
	uiLegs = (uint8)(psDest->bBaby ? CPO_Lying : (uiPose & CREATURE_LEGS));
	bOn = (psSpot != NULL) && (((uiLegs == CPO_Sitting) && (psSpot->uiUse == SU_Sit)) || ((uiLegs == CPO_Lying) && (psSpot->uiUse == SU_Lie)) || ((psStep != NULL) && (psStep->uiAct == TA_Do) && (psSpot->uiUse == SU_In)));
	psDest->iStorey = GetPlaceStorey(sPlace);
	if (bOn)
	{
		psDest->sPlace = psSpot->sBody;
		psDest->uiFacing = psSpot->uiBodyFacing;
		psDest->ePose = psDest->bBaby ? PO_Lying : GetPoseOf(uiPose);
		return true;
	}
	if (uiLegs == CPO_Sitting)
	{
		uiPose = PERSON_POSE(CPO_Standing, uiPose >> PERSON_ARMS_SHIFT);	//There was nowhere to sit.
	}
	sFine = GetPlaceFine(sPlace);
	psDest->sPlace.Init(sFine.x * WALK_UNITS + WALK_UNITS / 2, sFine.y * WALK_UNITS + WALK_UNITS / 2, msParts.pcWays->GetFloorHeight(sFine, psDest->iStorey));
	psDest->uiFacing = (uint8)(((psSpot != NULL) && (psSpot->uiUse != SU_Floor)) ? psSpot->uiFacing : ((HashMix32(uiWho) + (muiNow + uiWho) / 11) & 3));
	psDest->ePose = GetPoseOf(uiPose);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// On their way along a street or through a building.
//
//////////////////////////////////////////////////////////////////////////
size CCityBehaviour::NumOut(void)
{
	return mcWalkers.NumWalking();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
size CCityBehaviour::NumAtPosts(void)
{
	size	uiNum;
	uint16	uiWho;

	uiNum = 0;
	for (uiWho = 0; uiWho < NumWhos(); uiWho++)
	{
		uiNum += IsAtPost(uiWho) ? 1 : 0;
	}
	return uiNum;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
size CCityBehaviour::NumAsleep(void)
{
	size	uiNum;
	uint16	uiWho;

	uiNum = 0;
	for (uiWho = 0; uiWho < NumWhos(); uiWho++)
	{
		uiNum += IsAsleep(uiWho) ? 1 : 0;
	}
	return uiNum;
}


//////////////////////////////////////////////////////////////////////////
//
// A family has one name, and flatmates each have their own.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::AppendName(CChars* pszDest, uint16 uiWho)
{
	SCreatureTie*	psTie;
	uint16			uiFirst;

	uiFirst = GetHouseholdOf(uiWho)->uiFirst;
	psTie = mpTies->Find(uiWho, uiFirst);
	uiFirst = ((psTie != NULL) && ((psTie->uiKind == CTI_Family) || (psTie->uiKind == CTI_Partner))) ? uiFirst : uiWho;
	pszDest->Append(GetGivenName(HashMix32(muiSeed * 131 + uiWho)))->Append(" ")->Append(GetFamilyName(HashMix32(muiSeed * 137 + uiFirst)));
}


//////////////////////////////////////////////////////////////////////////
//
// Such as "Mira Okafor, 34: watching television, bored".
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::Describe(CChars* pszDest, uint16 uiWho)
{
	static const char*	aszNeeds[CN_Num] = { "hungry", "tired", "needing the toilet", "wanting a wash", "lonely", "bored", "frightened" };
	SWant*				psWant;
	SDoing*				psDoing;

	AppendName(pszDest, uiWho);
	pszDest->Append(", ")->Append((int)(GetCreature(uiWho)->uiBorn / 365))->Append(": ");
	if (mpSteps->IsFree(uiWho))
	{
		pszDest->Append((GetCreature(uiWho)->uiAge != CAG_Baby) ? "doing nothing" : (IsAsleep(uiWho) ? "asleep" : "awake"));
		return;
	}
	psDoing = mpSteps->Get(uiWho);
	psWant = &psDoing->sWant;
	pszDest->Append(GetTask(psWant->uiTask)->szName);
	pszDest->Append((IsGoing(uiWho) && mcWalkers.IsWalking(uiWho) && (psWant->uiTask != CTA_GoHome)) ? " (on the way there)" : "");
	switch (psWant->sReason.uiLevel)
	{
	case BL_Reaction:
		pszDest->Append(", avoiding ");
		break;
	case BL_Need:
		if (psWant->sReason.uiWhat < CN_Num)
		{
			pszDest->Append(", ")->Append(aszNeeds[psWant->sReason.uiWhat]);
		}
		return;
	case BL_Duty:
		if (psWant->sReason.uiWhat < PDU_Chore + PCH_Num)
		{
			pszDest->Append(", because ")->Append(gaszPersonDuties[psWant->sReason.uiWhat]);
		}
		return;
	case BL_Tie:
		pszDest->Append(", for ");
		break;
	default:
		return;
	}
	if (psWant->sReason.uiWho != BEHAVIOUR_NONE)
	{
		AppendName(pszDest, psWant->sReason.uiWho);
	}
}
