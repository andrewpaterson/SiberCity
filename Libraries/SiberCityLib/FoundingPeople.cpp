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
#include "CityFounding.h"
#include "FoundingPeople.h"
#include "HomeTables.h"
#include "PersonClothes.h"
#include "ServiceHours.h"


#define FRIENDS_APART		300	//How far a friend's number is from theirs, at most.
#define FRIENDS_LOOKS		8	//How many the nearest is taken of,
#define FRIENDS_FAR_1_IN	4	//except for one friend in so many, who may live anywhere.
#define THING_OWNED			85	//Of 100 things there's a place for in somebody's home, how many they have,
#define ORNAMENT_OWNED		70	//of those that are ornaments,
#define SMALL_THING_OWNED	60	//and of what they'd like that's worth no more
#define SMALL_THING_MOST	360	//than this.


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CFoundingPeople::Init(CCityFounding* pcFounding)
{
	mpcFounding = pcFounding;
	mpcPeople = pcFounding->GetPeople();
}


//////////////////////////////////////////////////////////////////////////
//
// The kind, the rent and the holders of each home, whose number is that of its area.
//
//////////////////////////////////////////////////////////////////////////
void CFoundingPeople::AddDwellings(void)
{
	const SHomeTerms*	psTerms;
	SHomeHolders		sHolders;
	SDwelling*			psDwelling;
	SHomeArea*			psArea;
	SOffer*				psOffer;
	SRoomSpot*			psSpot;
	uint32				uiSpot;
	uint32				uiOffer;
	uint16				ui;

	for (uiOffer = 0; uiOffer < mpcPeople->GetOffers()->NumOffers(); uiOffer++)
	{
		psOffer = mpcPeople->GetOffers()->Get(uiOffer);
		if ((psOffer->uiTask == PTA_GoToBed) || (psOffer->uiTask == PTA_PlayOnFloor))
		{
			psOffer->uiRole = HOME_NOBODYS;		//Until there's somebody to sleep there, or a child to play.
		}
	}
	for (ui = 0; ui < mpcPeople->GetParts()->pcHomes->NumDwellings(); ui++)
	{
		psArea = mpcPeople->GetArea(ui);
		psTerms = &gasHomeTerms[psArea->uiKind];
		psDwelling = mpcPeople->GetHouseholds()->GetDwelling(ui);
		psDwelling->uiRung = psTerms->uiRung;
		psDwelling->uiBeds = (uint8)(psArea->uiBeds + psArea->uiCots);
		sHolders.uiLarder = ITEM_NONE;
		sHolders.uiBin = ITEM_NONE;
		uiSpot = mpcPeople->GetParts()->pcHomes->FindTaskSpot(ui, PTA_EatAtHome);
		if (uiSpot != HOME_SPOTS_NONE)
		{
			psSpot = mpcPeople->GetSpot(uiSpot);
			sHolders.uiLarder = mpcPeople->GetItems()->AddHolder(psSpot->sPlace, HOLDER_LARDER, LARDER_ROOM);
			sHolders.uiBin = mpcPeople->GetItems()->AddHolder(psSpot->sPlace, HOLDER_BIN, BIN_FULL + 3);
			psOffer = mpcPeople->GetOffers()->Get(psSpot->uiOffer);
			psOffer->uiHolder = sHolders.uiLarder;
			psOffer->uiItemKind = PIT_Food;
		}
		mpcPeople->AddHolders(&sHolders);
	}
	mpcPeople->SetRents();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CFoundingPeople::AddPeople(CPeoplePlan* pcPlan)
{
	SPlannedHousehold*	psHousehold;
	SPlannedPerson*		psPlanned;
	SCreature*			psCreature;
	SPersonWear			sWear;
	uint16				uiWho;
	size				ui;
	uint8				uiMember;

	for (ui = 0; ui < pcPlan->NumHouseholds(); ui++)
	{
		psHousehold = pcPlan->GetHousehold(ui);
		for (uiMember = 0; uiMember < psHousehold->uiPeople; uiMember++)
		{
			uiWho = (uint16)(psHousehold->uiFirst + uiMember);
			psPlanned = pcPlan->GetPerson(uiWho);
			psCreature = mpcPeople->GetCreature(uiWho);
			psCreature->uiAge = psPlanned->uiAge;
			psCreature->uiBorn = (uint16)(psPlanned->uiYears * DAYS_IN_YEAR + mpcPeople->Random(0, DAYS_IN_YEAR - 1));
			mpcPeople->MakePersonality(uiWho, ((uiMember > 0) && !psHousehold->bFlatmates) ? psHousehold->uiFirst : (uint16)BEHAVIOUR_NONE);
			mpcPeople->MakeNature(uiWho);
			mpcPeople->GetPerson(uiWho)->uiColour = (uint8)mpcPeople->Random(0, PERSON_LIGHTS - 1);
			MakePersonWear(&sWear, HashMix32(mpcPeople->GetSeed() * 7919 + uiWho), GetAgeOfWear(psPlanned->uiAge), psPlanned->bWoman);
			sWear.uiLight = mpcPeople->GetPerson(uiWho)->uiColour;
			mpcPeople->AddRecord()->Init(uiWho, psHousehold->bFlatmates ? uiWho : psHousehold->uiFirst, &sWear);
		}
		mpcPeople->AddHousehold(psHousehold->uiDwelling, psHousehold->uiFirst, psHousehold->uiPeople, psHousehold->iMoney);
		if (psHousehold->uiDwelling == BEHAVIOUR_NONE)
		{
			mpcPeople->GetVisitors()->Add(psHousehold->uiFirst, psHousehold->bComesByCar);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// From one to another, if there's room for it.  Family who work together are family first.
//
//////////////////////////////////////////////////////////////////////////
void CFoundingPeople::AddTie(uint16 uiWho, uint16 uiOther, uint8 uiKind, int16 iLeast, int16 iMost, uint8 uiReason)
{
	SCreatureTie*	psTie;

	if ((uiWho == uiOther) || (uiWho >= mpcPeople->NumWhos()) || (uiOther >= mpcPeople->NumWhos()) || !mpcPeople->HasHome(uiWho) || !mpcPeople->HasHome(uiOther) || ((mpcPeople->GetCreature(uiOther)->uiAge == CAG_Baby) && (uiKind != CTI_Family)))
	{
		return;
	}
	psTie = mpcPeople->GetTies()->Find(uiWho, uiOther);
	if ((psTie == NULL) || ((uiKind < CTI_Own) && (psTie->uiKind >= CTI_Own)))
	{
		mpcPeople->GetTies()->Add(uiWho, uiOther, uiKind, (int8)mpcPeople->Random(iLeast, iMost), uiReason, mpcPeople->GetDay());
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Somebody whose number's no more than iFar from theirs, and so who lives not far away, however few there are.
//
//////////////////////////////////////////////////////////////////////////
uint16 CFoundingPeople::GetNearInNumber(uint16 uiWho, int16 iFar)
{
	int32	iOther;

	iOther = ((int32)uiWho + mpcPeople->Random((int16)-iFar, iFar)) % (int32)mpcPeople->NumWhos();
	return (uint16)((iOther < 0) ? iOther + mpcPeople->NumWhos() : iOther);
}


//////////////////////////////////////////////////////////////////////////
//
// Somebody of their age, who mostly lives near: the nearest of a few.  One in some is a friend from anywhere.  BEHAVIOUR_NONE if there's
// nobody of their age among those that are looked at.
//
//////////////////////////////////////////////////////////////////////////
uint16 CFoundingPeople::FindFriend(uint16 uiWho)
{
	SInt32Vec2	sHome;
	uint16		uiOther;
	uint16		uiBest;
	int32		iFar;
	int32		iBest;
	int32		iLooks;

	sHome = mpcPeople->GetHomeCell(uiWho);
	uiBest = BEHAVIOUR_NONE;
	iBest = INT32_MAX;
	for (iLooks = (mpcPeople->Random(1, FRIENDS_FAR_1_IN) == 1) ? 1 : FRIENDS_LOOKS; iLooks > 0; iLooks--)
	{
		uiOther = GetNearInNumber(uiWho, FRIENDS_APART);
		if ((uiOther == uiWho) || (mpcPeople->GetCreature(uiOther)->uiAge != mpcPeople->GetCreature(uiWho)->uiAge) || (mpcPeople->GetPerson(uiOther)->uiHousehold == mpcPeople->GetPerson(uiWho)->uiHousehold))
		{
			continue;
		}
		iFar = GetCellsApart(sHome, mpcPeople->GetHomeCell(uiOther));
		if (iFar < iBest)
		{
			iBest = iFar;
			uiBest = uiOther;
		}
	}
	return uiBest;
}


//////////////////////////////////////////////////////////////////////////
//
// Before the rest of the family: there's only room for so many, and whoever has no tie to a baby doesn't see to it.
//
//////////////////////////////////////////////////////////////////////////
void CFoundingPeople::AddTiesToBabies(SPlannedHousehold* psHousehold, uint16 uiWho)
{
	uint16	uiOther;
	uint8	ui;

	for (ui = 0; ui < psHousehold->uiPeople; ui++)
	{
		uiOther = (uint16)(psHousehold->uiFirst + ui);
		if (!psHousehold->bFlatmates && (mpcPeople->GetCreature(uiOther)->uiAge == CAG_Baby))
		{
			AddTie(uiWho, uiOther, CTI_Family, 35, 85, CTR_TimeTogether);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Those they live with, some who live near and some who don't, and now and then somebody they can't abide.  Neither need
// feel what the other does.
//
//////////////////////////////////////////////////////////////////////////
void CFoundingPeople::AddTies(CPeoplePlan* pcPlan)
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
		if (psHousehold->bPartners)
		{
			mpcPeople->GetCouples()->Add(psHousehold->uiFirst, (uint16)(psHousehold->uiFirst + 1), CU_Together);
		}
		for (uiOne = 0; uiOne < psHousehold->uiPeople; uiOne++)
		{
			uiWho = (uint16)(psHousehold->uiFirst + uiOne);
			AddTiesToBabies(psHousehold, uiWho);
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
		if (psHousehold->uiDwelling == BEHAVIOUR_NONE)
		{
			break;		//Visitors know nobody here, and are the last.
		}
		if ((ui + 1 < pcPlan->NumHouseholds()) && (pcPlan->GetHousehold(ui + 1)->uiDwelling != BEHAVIOUR_NONE))
		{
			psNext = pcPlan->GetHousehold(ui + 1);
			if (mpcPeople->GetArea(psNext->uiDwelling)->uiLot == mpcPeople->GetArea(psHousehold->uiDwelling)->uiLot)
			{
				AddTie(uiWho, psNext->uiFirst, PTI_Neighbour, -25, 35, CTR_TimeTogether);
				AddTie(psNext->uiFirst, uiWho, PTI_Neighbour, -25, 35, CTR_TimeTogether);
			}
		}
		for (uiOne = 0; uiOne < psHousehold->uiPeople; uiOne++)
		{
			uiWho = (uint16)(psHousehold->uiFirst + uiOne);
			for (iFriends = (mpcPeople->GetCreature(uiWho)->uiAge == CAG_Baby) ? (int16)0 : mpcPeople->Random(0, 2); iFriends > 0; iFriends--)
			{
				uiOther = FindFriend(uiWho);
				if (uiOther != BEHAVIOUR_NONE)
				{
					AddTie(uiWho, uiOther, PTI_Friend, 25, 65, CTR_TimeTogether);
					AddTie(uiOther, uiWho, PTI_Friend, 15, 65, CTR_TimeTogether);
				}
			}
			if ((mpcPeople->GetCreature(uiWho)->uiAge >= CAG_Teen) && (mpcPeople->Random(0, 99) < 6))
			{
				uiOther = GetNearInNumber(uiWho, 60);
				AddTie(uiWho, uiOther, PTI_Neighbour, -80, -45, CTR_Quarrel);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What they own, and where each household's things are.
//
//////////////////////////////////////////////////////////////////////////
void CFoundingPeople::AddBelongings(void)
{
	SHousehold*	psHousehold;
	SPerson*	psPerson;
	SPlace		sNowhere;
	uint8		uiDress;
	uint16		uiWho;
	uint16		ui;
	int16		iItems;

	sNowhere.Init(0, 0);
	for (uiWho = 0; uiWho < mpcPeople->NumWhos(); uiWho++)
	{
		psPerson = mpcPeople->GetPerson(uiWho);
		if (mpcPeople->GetCreature(uiWho)->uiAge != CAG_Baby)
		{
			psPerson->uiWardrobe = mpcPeople->GetItems()->AddHolder(sNowhere, HOLDER_WARDROBE, CLOTHES_ROOM);
			psPerson->uiWorn = mpcPeople->GetItems()->AddHolder(sNowhere, HOLDER_WORN, PS_Max);
			uiDress = (psPerson->uiPost != BEHAVIOUR_NONE) ? mpcPeople->GetWork()->Get(psPerson->uiPost)->uiDress : (uint8)PDR_Street;
			FillWardrobe(mpcPeople->GetItems(), psPerson->uiWardrobe, mpcPeople->GetLook(uiWho), uiWho, GetAgeOfWear(mpcPeople->GetCreature(uiWho)->uiAge), uiDress);
		}
	}
	for (ui = 0; ui < mpcPeople->GetHouseholds()->NumHouseholds(); ui++)
	{
		psHousehold = mpcPeople->GetHouseholds()->Get(ui);
		if (psHousehold->uiDwelling == BEHAVIOUR_NONE)
		{
			continue;
		}
		mpcPeople->Settle(ui);
		if (psHousehold->uiLarder != ITEM_NONE)
		{
			for (iItems = (int16)Lesser(mpcPeople->Random(psHousehold->uiPeople, (int16)(psHousehold->uiPeople * 6)), LARDER_ROOM); iItems > 0; iItems--)
			{
				mpcPeople->GetItems()->AddHeld(PIT_Food, FOOD_RAW, psHousehold->uiLarder);
			}
			for (iItems = mpcPeople->Random(0, BIN_FULL - 1); iItems > 0; iItems--)
			{
				mpcPeople->GetItems()->AddHeld(PIT_Rubbish, 0, psHousehold->uiBin);
			}
		}
		AddThings(ui);
	}
	mpcPeople->GetBelongings()->AddShelves();
	mpcPeople->GetSent()->AddHolders();
	mpcPeople->GetBins()->AddHolders();
	mpcPeople->GetMachines()->AddHolders();
	mpcPeople->GetBelongings()->FillShelves();
	mpcPeople->GetRounds()->ForgetBrought();
	mpcPeople->GetBelongings()->Show();
	mpcPeople->GetCodes()->Make(mpcPeople->GetParts()->pcCity->GetRooms(), mpcPeople->GetSeed());
	mpcPeople->GetDoors()->TellFriends();
	AddVehicles();
}


//////////////////////////////////////////////////////////////////////////
//
// Who has a car depends on how the grown-ups of each household get to work.
//
//////////////////////////////////////////////////////////////////////////
void CFoundingPeople::AddVehicles(void)
{
	CArrayTemplate<SCommute>	asCommutes;		//By household.
	SPerson*					psPerson;
	SCommute*					psCommute;
	SInt32Vec2					sWork;
	uint16						uiWho;
	int32						iFar;
	int32						iMost;
	int32						iRide;

	asCommutes.Init();
	asCommutes.AddNum(mpcPeople->GetHouseholds()->NumHouseholds());
	asCommutes.Zero();
	for (uiWho = 0; uiWho < mpcPeople->NumWhos(); uiWho++)
	{
		psPerson = mpcPeople->GetPerson(uiWho);
		if (psPerson->uiHousehold == BEHAVIOUR_NONE)
		{
			continue;
		}
		psCommute = asCommutes.Get(psPerson->uiHousehold);
		psCommute->sHome = mpcPeople->GetHomeCell(uiWho);
		psCommute->bTeen = psCommute->bTeen || (mpcPeople->GetCreature(uiWho)->uiAge == CAG_Teen);
		psCommute->bChild = psCommute->bChild || (mpcPeople->GetCreature(uiWho)->uiAge == CAG_Child);
		if ((psPerson->uiPost == BEHAVIOUR_NONE) || (mpcPeople->GetCreature(uiWho)->uiAge < CAG_Grown))
		{
			continue;
		}
		sWork = GetPlaceCell(mpcPeople->GetWork()->Get(psPerson->uiPost)->sPlace);
		iFar = GetCellsApart(mpcPeople->GetHomeCell(uiWho), sWork);
		iMost = GetRideMost(&mpcPeople->GetWork()->Get(psPerson->uiPost)->sHours);
		if (iFar > psCommute->iFar)
		{
			psCommute->sWork = sWork;
			psCommute->iFar = iFar;
			iRide = mpcPeople->GetWayTimes()->GetRideTicks(psCommute->sHome, sWork);
			psCommute->iTicks = mpcPeople->GetWayTimes()->GetFarOrRide(uiWho, iFar * PATTERN_SIZE, (iRide <= iMost * TICKS_IN_MINUTE) ? iRide : INT32_MAX) * WALK_CELL_TICKS / PATTERN_SIZE;
		}
	}
	mpcFounding->GetVehicles()->MakeHouseholds(mpcPeople->GetParts()->pcHomes, mpcPeople->GetHouseholds(), &asCommutes, mpcPeople->GetSeed());
	asCommutes.Kill();
	MakeLoans();
	mpcPeople->GetOwners()->Make(mpcPeople, mpcPeople->GetSeed());
	mpcFounding->GetGangs()->AddFamilies();
	mpcPeople->GetWeapons()->StockShops();		//Which shops sell smuggled ones goes by whose they are.
	mpcPeople->GetMoney()->Make(mpcPeople);
	mpcPeople->GetBusinesses()->FindBoards();
}


//////////////////////////////////////////////////////////////////////////
//
// Some have only just begun to pay for their home, and others nearly have.
//
//////////////////////////////////////////////////////////////////////////
void CFoundingPeople::MakeLoans(void)
{
	CHouseholds*	pcHouseholds;
	uint16			ui;
	uint32			uiHash;
	int32			iPrice;

	pcHouseholds = mpcPeople->GetHouseholds();
	for (ui = 0; ui < pcHouseholds->NumHouseholds(); ui++)
	{
		uiHash = HashMix32(mpcPeople->GetSeed() + ui);
		iPrice = (pcHouseholds->Get(ui)->uiDwelling != BEHAVIOUR_NONE) ? pcHouseholds->GetDwelling(pcHouseholds->Get(ui)->uiDwelling)->iPrice : 0;
		if ((iPrice > 0) && (uiHash % 100 < HOMES_ON_LOAN))
		{
			pcHouseholds->SetLoan(ui, iPrice / 100 * (100 - HOME_DEPOSIT) / 100 * (100 + HOME_INTEREST));
			pcHouseholds->Get(ui)->iLoan = pcHouseholds->Get(ui)->iLoan / 100 * (int32)(5 + uiHash / 100 % 95);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Most of what there's room for in their home, and some of what's small and that they'd like.
//
//////////////////////////////////////////////////////////////////////////
void CFoundingPeople::AddThings(uint16 uiHousehold)
{
	const SValuable*	psValuable;
	uint64				uiThere;
	uint16				uiDwelling;
	uint16				uiFirst;
	uint16				uiWho;
	size				ui;
	uint8				uiThing;
	uint8				uiChance;

	uiDwelling = mpcPeople->GetHouseholds()->Get(uiHousehold)->uiDwelling;
	uiFirst = mpcPeople->GetHouseholds()->Get(uiHousehold)->uiFirst;
	uiThere = 0;
	for (ui = 0; ui < mpcPeople->GetHomeThings()->NumThings(uiDwelling); ui++)
	{
		uiThere |= (uint64)1 << mpcPeople->GetHomeThings()->GetThing(uiDwelling, ui)->uiThing;
	}
	for (uiWho = uiFirst; uiWho != BEHAVIOUR_NONE; uiWho = mpcPeople->GetHouseholds()->GetNext(uiWho))
	{
		uiThing = mpcPeople->GetWeapons()->GetKept(uiWho);
		if (uiThing != VALUABLE_NONE)
		{
			mpcPeople->GetBelongings()->Add(uiHousehold, uiThing, uiWho);
		}
	}
	for (uiThing = 0; uiThing < VA_Pipe; uiThing++)
	{
		psValuable = GetValuable(uiThing);
		if (psValuable->bOwn)
		{
			for (uiWho = uiFirst; uiWho != BEHAVIOUR_NONE; uiWho = mpcPeople->GetHouseholds()->GetNext(uiWho))
			{
				if ((mpcPeople->GetCreature(uiWho)->uiAge >= CAG_Grown) && mpcPeople->GetBelongings()->IsFor(uiWho, uiThing) && (mpcPeople->Random(0, 99) < SMALL_THING_OWNED))
				{
					mpcPeople->GetBelongings()->Add(uiHousehold, uiThing, uiWho);
				}
			}
			continue;
		}
		if ((uiThere & ((uint64)1 << uiThing)) != 0)
		{
			uiChance = (uint8)(IsOrnament(uiThing) ? ORNAMENT_OWNED : THING_OWNED);
		}
		else
		{
			uiChance = (uint8)(((psValuable->uiWorth <= SMALL_THING_MOST) && (psValuable->uiSize <= TZ_Armful) && mpcPeople->GetBelongings()->IsFor(uiFirst, uiThing)) ? SMALL_THING_OWNED : 0);
		}
		if (mpcPeople->Random(0, 99) < uiChance)
		{
			mpcPeople->GetBelongings()->Add(uiHousehold, uiThing);
		}
	}
}

