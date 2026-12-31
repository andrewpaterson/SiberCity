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
#include "CityRoutes.h"
#include "CityTraffic.h"
#include "DriveWays.h"
#include "HomeTables.h"
#include "PersonClothes.h"
#include "ServiceHours.h"
#include "ShopTables.h"


#define OFFICERS_A_VAN		16		//Two enforcers have one, so there's one of them to every eight officers.
#define WARDERS_A_SHIFT		2
#define PEOPLE_TO_A_TAXI	200
#define MEDICS_APART		64	//Game cells between the telephones that a medic waits by,
#define MEDIC_FROM_HOME		200	//and at most from where they live.
#define CLINIC_FROM_SLUM	240	//From a slum's middle to a clinic that's open at night for those who live there, at most.
#define TAXI_KEPT_FAR		40	//Game cells from its driver's home.
#define RANK_FAR			20	//Game cells from a bar.
#define RANK_BESIDE			2		//As far as this from where one stands there's room for the next.
#define RANK_FROM_HOME		110	//Game cells from where whoever waits there lives, at most.
#define RANKS_APART			150	//Game cells from the next that are as good as any more.
#define FRIENDS_APART		300	//How far a friend's number is from theirs, at most.
#define FRIENDS_LOOKS		8	//How many the nearest is taken of,
#define FRIENDS_FAR_1_IN	4	//except for one friend in so many, who may live anywhere.
#define RUN_UP_MINUTES		75	//Of everyone's day before it's first seen.
#define STATION_SHIFTS		2
#define STATION_SHIFT		(9 * 60 + 30)	//Minutes: longer than half of a day's trains, so that there's some time to change over.
#define STATION_OPENS		(5 * 60)
#define STATION_SHUTS		(23 * 60 + 30)
#define STATION_DAYS_APART	3
#define BOOTH_NEAR			7	//Game cells from the foot of a platform's stairs to the way into its ticket booth, at most.
#define FIRST_DAY			7	//A Monday.  The week's rent is paid on it.
#define WAGE_AMISS			2	//How much further off work seems for each of a day's wage that it's out by, in eighths of a game cell.
#define SHOPS_FIRST			4	//How many times nearer a shop with nobody in it seems than it is.
#define WAGE_LEAST			60	//Where a lot isn't gone into and has a post that nobody has.
#define WAGE_MOST			130
#define POSTS_TO_VACANCY	25	//How many there are to each that nobody has, to begin with.
#define THING_OWNED			85	//Of 100 things there's a place for in somebody's home, how many they have,
#define ORNAMENT_OWNED		70	//of those that are ornaments,
#define SMALL_THING_OWNED	60	//and of what they'd like that's worth no more
#define SMALL_THING_MOST	360	//than this.
#define WAY_MINUTES_MOST	180	//From door to door, to work, for those who have some to begin with.


//////////////////////////////////////////////////////////////////////////
//
// Everyone that pcPlan has, on a Monday at uiMinute, each where they'd be.
//
//////////////////////////////////////////////////////////////////////////
void CCityFounding::Make(CCityBehaviour* pcPeople, CPeoplePlan* pcPlan, uint16 uiMinute)
{
	mpcPeople = pcPeople;
	msParts = *pcPeople->GetParts();
	AddDwellings();
	AddPeople(pcPlan);
	AddGangs();
	AddStreets();
	FillGangs();
	AddGrudges();
	AddPosts(pcPlan);
	AddTies(pcPlan);
	AddBelongings();
	MeasureEveryWay();
	Begin(uiMinute);
}


//////////////////////////////////////////////////////////////////////////
//
// The kind, the rent and the holders of each home, whose number is that of its area.
//
//////////////////////////////////////////////////////////////////////////
void CCityFounding::AddDwellings(void)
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
	for (ui = 0; ui < msParts.pcHomes->NumDwellings(); ui++)
	{
		psArea = mpcPeople->GetArea(ui);
		psTerms = &gasHomeTerms[psArea->uiKind];
		psDwelling = mpcPeople->GetHouseholds()->GetDwelling(ui);
		psDwelling->uiRung = psTerms->uiRung;
		psDwelling->uiBeds = (uint8)(psArea->uiBeds + psArea->uiCots);
		sHolders.uiLarder = ITEM_NONE;
		sHolders.uiBin = ITEM_NONE;
		uiSpot = msParts.pcHomes->FindTaskSpot(ui, PTA_EatAtHome);
		if (uiSpot != HOME_SPOTS_NONE)
		{
			psSpot = mpcPeople->GetSpot(uiSpot);
			sHolders.uiLarder = mpcPeople->GetItems()->AddHolder(psSpot->sPlace, HOLDER_LARDER, LARDER_ROOM);
			sHolders.uiBin = mpcPeople->GetItems()->AddHolder(psSpot->sPlace, HOLDER_BIN, BIN_FULL + 3);
			psOffer = mpcPeople->GetOffers()->Get(psSpot->uiOffer);
			psOffer->uiHolder = sHolders.uiLarder;
			psOffer->uiItemKind = PIT_Food;
		}
		mpcPeople->masHolders.Add(&sHolders);
	}
	mpcPeople->SetRents();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityFounding::AddPeople(CPeoplePlan* pcPlan)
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
			mpcPeople->masRecords.Add()->Init(uiWho, psHousehold->bFlatmates ? uiWho : psHousehold->uiFirst, &sWear);
		}
		mpcPeople->AddHousehold(psHousehold->uiDwelling, psHousehold->uiFirst, psHousehold->uiPeople, psHousehold->iMoney);
		if (psHousehold->uiDwelling == BEHAVIOUR_NONE)
		{
			mpcPeople->GetVisitors()->Add(psHousehold->uiFirst);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// From one to another, if there's room for it.  Family who work together are family first.
//
//////////////////////////////////////////////////////////////////////////
void CCityFounding::AddTie(uint16 uiWho, uint16 uiOther, uint8 uiKind, int16 iLeast, int16 iMost, uint8 uiReason)
{
	SCreatureTie*	psTie;

	if ((uiWho == uiOther) || (uiWho >= mpcPeople->NumWhos()) || (uiOther >= mpcPeople->NumWhos()) || !mpcPeople->HasHome(uiWho) || !mpcPeople->HasHome(uiOther) || ((mpcPeople->GetCreature(uiOther)->uiAge == CAG_Baby) && (uiKind != CTI_Family)))
	{
		return;
	}
	psTie = mpcPeople->GetTies()->Find(uiWho, uiOther);
	if ((psTie == NULL) || ((uiKind < CTI_Own) && (psTie->uiKind >= CTI_Own)))
	{
		mpcPeople->GetTies()->Add(uiWho, uiOther, uiKind, (int8)mpcPeople->Random(iLeast, iMost), uiReason, mpcPeople->muiDay);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Somebody whose number's no more than iFar from theirs, and so who lives not far away, however few there are.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityFounding::GetNearInNumber(uint16 uiWho, int16 iFar)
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
uint16 CCityFounding::FindFriend(uint16 uiWho)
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
void CCityFounding::AddTiesToBabies(SPlannedHousehold* psHousehold, uint16 uiWho)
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
void CCityFounding::AddTies(CPeoplePlan* pcPlan)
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
void CCityFounding::AddBelongings(void)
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
	mpcPeople->GetBelongings()->FillShelves();
	mpcPeople->GetRounds()->ForgetBrought();
	mpcPeople->GetBelongings()->Show();
	mpcPeople->GetCodes()->Make(msParts.pcCity->GetRooms(), mpcPeople->GetSeed());
	mpcPeople->GetDoors()->TellFriends();
	AddVehicles();
}


//////////////////////////////////////////////////////////////////////////
//
// Who has a car depends on how the grown-ups of each household get to work.
//
//////////////////////////////////////////////////////////////////////////
void CCityFounding::AddVehicles(void)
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
	mpcPeople->GetVehicles()->MakeHouseholds(msParts.pcHomes, mpcPeople->GetHouseholds(), &asCommutes, mpcPeople->GetSeed());
	asCommutes.Kill();
	MakeLoans();
	mpcPeople->GetOwners()->Make(mpcPeople, mpcPeople->GetSeed());
	AddFamilies();
	mpcPeople->GetWeapons()->StockShops();		//Which shops sell smuggled ones goes by whose they are.
	mpcPeople->GetMoney()->Make(mpcPeople);
	mpcPeople->GetBusinesses()->FindBoards();
}


//////////////////////////////////////////////////////////////////////////
//
// Some have only just begun to pay for their home, and others nearly have.
//
//////////////////////////////////////////////////////////////////////////
void CCityFounding::MakeLoans(void)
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
void CCityFounding::AddThings(uint16 uiHousehold)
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
	for (ui = 0; ui < mpcPeople->mcThings.NumThings(uiDwelling); ui++)
	{
		uiThere |= (uint64)1 << mpcPeople->mcThings.GetThing(uiDwelling, ui)->uiThing;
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


//////////////////////////////////////////////////////////////////////////
//
// Whether those who work in a lot do it in its rooms, and not somewhere inside that nobody sees.
//
//////////////////////////////////////////////////////////////////////////
bool CCityFounding::IsGoneInto(size uiLot)
{
	switch (mpcPeople->GetLot(uiLot)->uiUse)
	{
	case LU_Offices:
	case LU_DataHall:
	case LU_Shops:
		return true;
	case LU_Factory:
	case LU_Warehouse:
	case LU_PowerStation:
	case LU_Police:
	case LU_Clinic:
	case LU_School:
	case LU_Arch:
		return msParts.pcHomes->IsWorkLot(uiLot);
	default:
		return false;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Every desk, counter and machine that someone works at where the rooms are gone into, and so many places in each lot that
// isn't gone into.
//
//////////////////////////////////////////////////////////////////////////
void CCityFounding::FindWorkplaces(CArrayTemplate<SCityWork>* pasWork)
{
	CArrayTemplate<uint16>	auiPosts;	//In an area, by kind.
	SHomeArea*				psArea;
	SCityLot*				psLot;
	SCityWork				sWork;
	uint32					uiSpot;
	uint8					uiKind;
	size					ui;

	sWork.uiSpot = HOME_SPOTS_NONE;
	sWork.uiShift = 0;
	sWork.uiFilled = 0;
	sWork.uiLast = BEHAVIOUR_NONE;
	for (ui = 0; ui < msParts.pcCity->GetRecords()->NumLots(); ui++)
	{
		psLot = mpcPeople->GetLot(ui);
		if ((psLot->uiJobs > 0) && !IsGoneInto(ui) && msParts.pcPaths->IsWalkable(psLot->uiDoorX, psLot->uiDoorY))
		{
			sWork.uiLot = (uint16)ui;
			sWork.uiArea = BEHAVIOUR_NONE;
			sWork.uiKind = WORK_KIND_NONE;
			sWork.uiPlaces = psLot->uiJobs;
			pasWork->Add(&sWork);
		}
	}
	auiPosts.Init();
	auiPosts.AddNum(NumWorkKinds());
	for (ui = msParts.pcHomes->NumDwellings(); ui < msParts.pcHomes->NumAreas(); ui++)
	{
		psArea = mpcPeople->GetArea(ui);
		if ((psArea->uiArea != HA_Staff) && (psArea->uiArea != HA_Firm) && (psArea->uiArea != HA_Shop))
		{
			continue;
		}
		auiPosts.Zero();
		for (uiSpot = psArea->uiFirstSpot; uiSpot < psArea->uiFirstSpot + psArea->uiSpots; uiSpot++)
		{
			uiKind = msParts.pcHomes->GetWorkKindOf(uiSpot);
			if (uiKind != WORK_KIND_NONE)
			{
				(*auiPosts.Get(uiKind))++;
			}
		}
		for (uiKind = 0; uiKind < NumWorkKinds(); uiKind++)
		{
			sWork.uiLot = psArea->uiLot;
			sWork.uiArea = (uint16)ui;
			sWork.uiKind = uiKind;
			sWork.uiPlaces = (uint16)(*auiPosts.Get(uiKind) * NumWorkShifts(GetWorkKind(uiKind)->uiShifts));
			if (sWork.uiPlaces > 0)
			{
				pasWork->Add(&sWork);
			}
		}
	}
	auiPosts.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The storeys of schools that have desks, and the schools that aren't gone into.
//
//////////////////////////////////////////////////////////////////////////
void CCityFounding::FindSchools(CArrayTemplate<SCitySchool>* pasSchools)
{
	SHomeArea*	psArea;
	SCityLot*	psLot;
	SCitySchool	sSchool;
	size		ui;

	for (ui = msParts.pcHomes->NumDwellings(); ui < msParts.pcHomes->NumAreas(); ui++)
	{
		psArea = mpcPeople->GetArea(ui);
		sSchool.uiLot = psArea->uiLot;
		sSchool.uiArea = (uint16)ui;
		sSchool.uiDesk = (psArea->uiKind == HK_School) ? msParts.pcHomes->FindSpot((uint16)ui, CPA_SchoolDesk) : HOME_SPOTS_NONE;
		if (sSchool.uiDesk != HOME_SPOTS_NONE)
		{
			pasSchools->Add(&sSchool);
		}
	}
	for (ui = 0; ui < msParts.pcCity->GetRecords()->NumLots(); ui++)
	{
		psLot = mpcPeople->GetLot(ui);
		if ((psLot->uiUse == LU_School) && !IsGoneInto(ui) && msParts.pcPaths->IsWalkable(psLot->uiDoorX, psLot->uiDoorY))
		{
			sSchool.uiLot = (uint16)ui;
			sSchool.uiArea = BEHAVIOUR_NONE;
			sSchool.uiDesk = HOME_SPOTS_NONE;
			pasSchools->Add(&sSchool);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The next there is at a place of work, at uiWage or as near it as that work pays.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityFounding::AddPostIn(SCityWork* psWork, uint16 uiWage)
{
	const SWorkKind*	psKind;
	SHomeArea*			psArea;
	STimetableEntry		sHours;
	SCityLot*			psLot;
	uint16				uiPost;
	uint8				uiDress;
	int16				iSooner;
	int32				iShift;

	psWork->uiPlaces--;
	psWork->uiFilled++;
	if (psWork->uiKind == WORK_KIND_NONE)
	{
		psLot = mpcPeople->GetLot(psWork->uiLot);
		uiDress = GetPostDress(psLot->uiUse);
		sHours.uiFrom = (uint16)((uiDress == PDR_Office) ? 8 * 60 + 15 * mpcPeople->Random(0, 7) : ((uiDress == PDR_Work) ? 6 * 60 + 30 + 15 * mpcPeople->Random(0, 8) : 8 * 60 + 15 * mpcPeople->Random(0, 11)));
		sHours.uiTo = (uint16)(sHours.uiFrom + 8 * 60 + 15 * mpcPeople->Random(0, 6));
		sHours.uiDays = 0x1f;
		if (uiDress != PDR_Office)
		{
			iSooner = mpcPeople->Random(0, DAYS_IN_WEEK - 1);
			sHours.uiDays = (uint8)(((0x1f << iSooner) | (0x1f >> (DAYS_IN_WEEK - iSooner))) & DAYS_ALL);
		}
		sHours.uiWhat = 0;
		sHours.uiStrength = 0;
		sHours.uiChance = TIMETABLE_CERTAIN;
		sHours.uiVary = 5;
		return mpcPeople->GetWork()->AddAt(GetInsideOf(psLot), &sHours, uiWage, uiDress, 0, HOME_SPOTS_NONE);
	}

	psKind = GetWorkKind(psWork->uiKind);
	if (psWork->uiShift == 0)
	{
		psArea = mpcPeople->GetArea(psWork->uiArea);
		psWork->uiSpot = (psWork->uiSpot == HOME_SPOTS_NONE) ? psArea->uiFirstSpot : psWork->uiSpot + 1;
		while (msParts.pcHomes->GetWorkKindOf(psWork->uiSpot) != psWork->uiKind)
		{
			psWork->uiSpot++;
		}
	}
	iShift = (psKind->uiShifts == WS_Stall) ? (mpcPeople->GetArea(psWork->uiArea)->bLate ? 1 : 0) : psWork->uiShift;
	MakeWorkHours(&sHours, psKind->uiShifts, iShift, HashMix32(mpcPeople->GetSeed() * 149 + psWork->uiSpot * 2 + psWork->uiShift));
	psWork->uiShift = (uint8)((psWork->uiShift + 1) % NumWorkShifts(psKind->uiShifts));
	uiWage = (uint16)Lesser(Greater(uiWage, psKind->uiWageLeast), psKind->uiWageMost);
	uiPost = mpcPeople->GetWork()->AddAt(mpcPeople->GetSpot(psWork->uiSpot)->sPlace, &sHours, uiWage, psKind->uiDress, psKind->uiRank, psWork->uiSpot);
	mpcPeople->GetWork()->Get(uiPost)->uiWorkplace = psWork->uiArea;
	mpcPeople->GetWork()->Get(uiPost)->uiTask = (uint8)psKind->uiTask;
	return uiPost;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether it's a shop's, and there's an hour that nobody's there who should be.  A prison's to have two warders at every hour, and one of
// each of the others.
//
//////////////////////////////////////////////////////////////////////////
bool CCityFounding::IsShortOfStaff(SCityWork* psWork)
{
	if (IsPrisonWork(psWork))
	{
		return (psWork->uiPlaces > 0) && (psWork->uiFilled < NumWorkShifts(GetWorkKind(psWork->uiKind)->uiShifts) * ((GetWorkKind(psWork->uiKind)->uiDress == PDR_Warder) ? WARDERS_A_SHIFT : 1));
	}
	return (psWork->uiPlaces > 0) && (psWork->uiArea != BEHAVIOUR_NONE) && (mpcPeople->GetArea(psWork->uiArea)->uiArea == HA_Shop) && (psWork->uiFilled < NumWorkShifts(GetWorkKind(psWork->uiKind)->uiShifts));
}


//////////////////////////////////////////////////////////////////////////
//
// Whether it's what a constable or whoever's at the charge desk does.
//
//////////////////////////////////////////////////////////////////////////
bool CCityFounding::IsPoliceWork(SCityWork* psWork)
{
	return (psWork->uiKind != WORK_KIND_NONE) && (GetWorkKind(psWork->uiKind)->uiDress == PDR_Police);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether it's in the city's prison.
//
//////////////////////////////////////////////////////////////////////////
bool CCityFounding::IsPrisonWork(SCityWork* psWork) { return (psWork->uiKind != WORK_KIND_NONE) && (GetWorkKind(psWork->uiKind)->uiHome == HK_Prison); }


//////////////////////////////////////////////////////////////////////////
//
// Whether it's at one of the few banks and car dealers that a city has.
//
//////////////////////////////////////////////////////////////////////////
bool CCityFounding::IsRareWork(SCityWork* psWork)
{
	uint8	uiOpens;

	uiOpens = (psWork->uiKind != WORK_KIND_NONE) ? GetWorkKind(psWork->uiKind)->uiOpens : (uint8)SV_None;
	return (uiOpens == SV_Bank) || (uiOpens == SV_Cars);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether it's at a food stall in the street.
//
//////////////////////////////////////////////////////////////////////////
bool CCityFounding::IsStallWork(SCityWork* psWork) { return (psWork->uiArea != BEHAVIOUR_NONE) && msParts.pcHomes->IsStall(psWork->uiArea); }


//////////////////////////////////////////////////////////////////////////
//
// How long the ride is from somebody's front door to each workplace, if that isn't known already.
//
//////////////////////////////////////////////////////////////////////////
void CCityFounding::FindRides(SInt32Vec2 sHome, CArrayTemplate<SCityWork>* pasWork)
{
	SCityLot*	psLot;
	size		ui;

	if ((maiRides.NumElements() == pasWork->NumElements()) && (msRidesFrom.x == sHome.x) && (msRidesFrom.y == sHome.y))
	{
		return;
	}
	msRidesFrom = sHome;
	maiRides.ReInit();
	maiRides.AddNum(pasWork->NumElements());
	for (ui = 0; ui < pasWork->NumElements(); ui++)
	{
		psLot = mpcPeople->GetLot(pasWork->Get(ui)->uiLot);
		*maiRides.Get(ui) = mpcPeople->GetWayTimes()->GetRideTicks(sHome, SInt32Vec2(psLot->uiDoorX, psLot->uiDoorY));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// At about the nearest place of work that has room for one more and pays what those who live where they do have.  A shop that
// would be shut without them comes before others.  False if there's none.
//
//////////////////////////////////////////////////////////////////////////
bool CCityFounding::AddWork(uint16 uiWho, CArrayTemplate<SCityWork>* pasWork, CArrayTemplate<SWorkmates>* pasWorkmates, uint8 uiHomeKind)
{
	const SWorkKind*	psKind;
	SCityWork*			psWork;
	SCityLot*			psLot;
	SWorkmates			sWorkmates;
	SPlace				sDoor;
	SInt32Vec2			sHome;
	uint16				uiWage;
	size				uiBest;
	size				ui;
	int32				iFar;
	int32				iAmiss;
	int32				iBest;

	sDoor = mpcPeople->GetSpots()->GetOutside(uiWho);
	uiWage = (uint16)mpcPeople->Random((int16)gasHomeTerms[uiHomeKind].uiWageLeast, (int16)gasHomeTerms[uiHomeKind].uiWageMost);
	mpcPeople->GetWayTimes()->SetFromHome(uiWho);
	sHome = mpcPeople->GetHomeCell(uiWho);
	FindRides(sHome, pasWork);
	uiBest = 0;
	iBest = INT32_MAX;
	for (ui = 0; ui < pasWork->NumElements(); ui++)
	{
		psWork = pasWork->Get(ui);
		if (psWork->uiPlaces == 0)
		{
			continue;
		}
		psLot = mpcPeople->GetLot(psWork->uiLot);
		mpcPeople->GetWayTimes()->SetRideMost(GetRideMostIn(psWork));
		iFar = mpcPeople->GetWayTimes()->GetFarFromHome(uiWho, sHome, SInt32Vec2(psLot->uiDoorX, psLot->uiDoorY), *maiRides.Get(ui)) * (WORK_NEARER + (int32)(HashMix32(uiWho * 1000u + (uint32)ui) & 7));
		if (iFar > WAY_TO_POST_MOST * WORK_NEARER)
		{
			continue;
		}
		if (psWork->uiKind != WORK_KIND_NONE)
		{
			psKind = GetWorkKind(psWork->uiKind);
			iAmiss = Greater(Greater((int32)psKind->uiWageLeast - uiWage, (int32)uiWage - psKind->uiWageMost), 0);
			iFar += iAmiss * WAGE_AMISS;
			iFar = (IsShortOfStaff(psWork) && !IsStallWork(psWork)) ? iFar / SHOPS_FIRST : iFar;
		}
		if ((iFar < iBest) && (mpcPeople->GetDistance(uiWho, sDoor, GetInsideOf(psLot)) <= WAY_MINUTES_MOST))
		{
			iBest = iFar;
			uiBest = ui;
		}
	}
	mpcPeople->GetWayTimes()->EndFromHome();
	if (iBest == INT32_MAX)
	{
		return false;
	}
	psWork = pasWork->Get(uiBest);
	sWorkmates.uiPost = AddPostIn(psWork, uiWage);
	sWorkmates.uiBefore = psWork->uiLast;
	mpcPeople->GetWork()->Give(uiWho, sWorkmates.uiPost);
	if (sWorkmates.uiBefore != BEHAVIOUR_NONE)
	{
		pasWorkmates->Add(&sWorkmates);
	}
	psWork->uiLast = sWorkmates.uiPost;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// A desk of their own at the nearest that has one, if they could get to it on foot or by bus.  The way is measured from their home already.
//
//////////////////////////////////////////////////////////////////////////
void CCityFounding::AddSchool(uint16 uiWho, CArrayTemplate<SCitySchool>* pasSchools)
{
	const STimetableEntry*	psHours;
	SCitySchool*			psSchool;
	SCitySchool*			psBest;
	SCityLot*				psLot;
	SPlace					sPlace;
	uint16					uiPost;
	size					ui;
	int32					iFar;
	int32					iBest;

	psBest = NULL;
	iBest = WAY_TO_POST_MOST + 1;
	for (ui = 0; ui < pasSchools->NumElements(); ui++)
	{
		psSchool = pasSchools->Get(ui);
		if ((psSchool->uiArea != BEHAVIOUR_NONE) && (psSchool->uiDesk == HOME_SPOTS_NONE))
		{
			continue;	//Every desk's somebody's.
		}
		psLot = mpcPeople->GetLot(psSchool->uiLot);
		iFar = mpcPeople->GetWayTimes()->GetFarFromHome(uiWho, SInt32Vec2(psLot->uiDoorX, psLot->uiDoorY));
		if (iFar < iBest)
		{
			iBest = iFar;
			psBest = psSchool;
		}
	}
	if (psBest == NULL)
	{
		return;
	}
	psHours = (mpcPeople->GetCreature(uiWho)->uiAge == CAG_Child) ? &gsChildSchool : &gsTeenSchool;
	sPlace = (psBest->uiDesk != HOME_SPOTS_NONE) ? mpcPeople->GetSpot(psBest->uiDesk)->sPlace : GetInsideOf(mpcPeople->GetLot(psBest->uiLot));
	uiPost = mpcPeople->GetWork()->AddAt(sPlace, psHours, 0, PDR_Office, 0, psBest->uiDesk);
	if (psBest->uiArea != BEHAVIOUR_NONE)
	{
		mpcPeople->GetWork()->Get(uiPost)->uiWorkplace = psBest->uiArea;
		psBest->uiDesk = msParts.pcHomes->FindSpot(psBest->uiArea, CPA_SchoolDesk, psBest->uiDesk);
	}
	mpcPeople->GetWork()->Give(uiWho, uiPost);
}


//////////////////////////////////////////////////////////////////////////
//
// How many minutes' ride whoever gets the next post there could live from it, for its hours.  One that isn't in any room is worked by day.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityFounding::GetRideMostIn(SCityWork* psWork)
{
	const SWorkKind*	psKind;
	STimetableEntry		sHours;

	if (psWork->uiKind == WORK_KIND_NONE)
	{
		return MINUTES_IN_DAY;
	}
	psKind = GetWorkKind(psWork->uiKind);
	MakeWorkHours(&sHours, psKind->uiShifts, (psKind->uiShifts == WS_Stall) ? (mpcPeople->GetArea(psWork->uiArea)->bLate ? 1 : 0) : psWork->uiShift, 0);
	return GetRideMost(&sHours);
}


//////////////////////////////////////////////////////////////////////////
//
// Which of them has the least far to go to work at sDoor, or as many as there are if it's too far for all of them.
//
//////////////////////////////////////////////////////////////////////////
size CCityFounding::FindNearestFree(CArrayTemplate<SJobless>* pasFree, SInt32Vec2 sDoor, int32 iRideMost)
{
	SJobless*	psFree;
	size		uiBest;
	size		ui;
	int32		iFar;
	int32		iRide;
	int32		iBest;

	iBest = INT32_MAX;
	uiBest = 0;
	for (ui = 0; ui < pasFree->NumElements(); ui++)
	{
		psFree = pasFree->Get(ui);
		iRide = mpcPeople->GetWayTimes()->GetRideTicks(sDoor, psFree->sHome);
		iFar = mpcPeople->GetWayTimes()->GetFarOrRide(psFree->uiWho, GetCellsApart(psFree->sHome, sDoor) * PATTERN_SIZE, (iRide <= iRideMost * TICKS_IN_MINUTE) ? iRide : INT32_MAX) / PATTERN_SIZE;
		if (iFar < iBest)
		{
			iBest = iFar;
			uiBest = ui;
		}
	}
	return (iBest <= WAY_TO_POST_MOST) ? uiBest : pasFree->NumElements();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec2 CCityFounding::GetDoorOf(uint16 uiLot) { return SInt32Vec2(mpcPeople->GetLot(uiLot)->uiDoorX, mpcPeople->GetLot(uiLot)->uiDoorY); }


//////////////////////////////////////////////////////////////////////////
//
// Those who get a place there are taken out of pasFree.
//
//////////////////////////////////////////////////////////////////////////
void CCityFounding::FillShop(SCityWork* psWork, CArrayTemplate<SJobless>* pasFree)
{
	const SWorkKind*	psKind;
	size				uiBest;

	while (IsShortOfStaff(psWork) && !pasFree->IsEmpty())
	{
		uiBest = FindNearestFree(pasFree, GetDoorOf(psWork->uiLot), GetRideMostIn(psWork));
		if (uiBest == pasFree->NumElements())
		{
			return;
		}
		psKind = GetWorkKind(psWork->uiKind);
		mpcPeople->GetWork()->Give(pasFree->Get(uiBest)->uiWho, AddPostIn(psWork, (uint16)mpcPeople->Random((int16)psKind->uiWageLeast, (int16)psKind->uiWageMost)));
		pasFree->RemoveAt(uiBest);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Those who are grown and have no work.
//
//////////////////////////////////////////////////////////////////////////
void CCityFounding::FindJobless(CArrayTemplate<SJobless>* pasFree)
{
	SJobless	sFree;
	uint16		uiWho;

	for (uiWho = 0; uiWho < mpcPeople->NumWhos(); uiWho++)
	{
		if ((mpcPeople->GetCreature(uiWho)->uiAge == CAG_Grown) && (mpcPeople->GetPerson(uiWho)->uiPost == BEHAVIOUR_NONE) && (mpcPeople->GetGangs()->GetOf(uiWho) == GANG_NONE) && mpcPeople->HasHome(uiWho))
		{
			sFree.uiWho = uiWho;
			sFree.sHome = mpcPeople->GetHomeCell(uiWho);
			pasFree->Add(&sFree);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A shop that nobody was found for among those who live near has whoever's nearest and has no work.  The police, the prison,
// the banks and the car dealers come first, as there are fewer of those than there are shops, and the stalls in the street last.
//
//////////////////////////////////////////////////////////////////////////
void CCityFounding::FillShops(CArrayTemplate<SCityWork>* pasWork)
{
	CArrayTemplate<SJobless>	asFree;
	SCityWork*					psWork;
	size						ui;
	int32						i;

	asFree.Init();
	FindJobless(&asFree);
	for (i = 0; i < 3; i++)
	{
		for (ui = 0; ui < pasWork->NumElements(); ui++)
		{
			psWork = pasWork->Get(ui);
			if (i == ((IsPoliceWork(psWork) || IsRareWork(psWork) || IsPrisonWork(psWork)) ? 0 : (IsStallWork(psWork) ? 2 : 1)))
			{
				FillShop(psWork, &asFree);
			}
		}
	}
	asFree.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether somebody's to work at a spot of a workplace, at any hours.
//
//////////////////////////////////////////////////////////////////////////
bool CCityFounding::IsPostAt(uint16 uiArea, uint32 uiSpot)
{
	uint16	uiPost;

	for (uiPost = 0; uiPost < mpcPeople->GetWork()->Num(); uiPost++)
	{
		if ((mpcPeople->GetWork()->Get(uiPost)->uiWorkplace == uiArea) && (mpcPeople->GetWork()->GetSpotOf(uiPost) == uiSpot))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Where nobody else works or is wanted: one that others only come by, if there is one, and otherwise any.
//
//////////////////////////////////////////////////////////////////////////
uint32 CCityFounding::FindDriversSpot(uint16 uiArea)
{
	SHomeArea*	psArea;
	uint32		uiSpot;

	for (uiSpot = msParts.pcHomes->FindSpot(uiArea, PAT_Round); uiSpot != HOME_SPOTS_NONE; uiSpot = msParts.pcHomes->FindSpot(uiArea, PAT_Round, uiSpot))
	{
		if ((msParts.pcHomes->GetWorkKindOf(uiSpot) == WORK_KIND_NONE) && !IsPostAt(uiArea, uiSpot))
		{
			return uiSpot;
		}
	}
	psArea = mpcPeople->GetArea(uiArea);
	for (uiSpot = psArea->uiFirstSpot; uiSpot < psArea->uiFirstSpot + psArea->uiSpots; uiSpot++)
	{
		if ((msParts.pcHomes->GetWorkKindOf(uiSpot) == WORK_KIND_NONE) && !IsPostAt(uiArea, uiSpot))
		{
			return uiSpot;
		}
	}
	return HOME_SPOTS_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// The post of whoever drives it on one shift, where they go before each round.  BEHAVIOUR_NONE if there's no room there for one more, or it
// isn't driven then.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityFounding::AddDriver(uint16 uiVehicle, int32 iShift)
{
	const SWorkKind*	psKind;
	SOwnedVehicle*		psVehicle;
	SHomeArea*			psArea;
	STimetableEntry		sHours;
	uint32				uiSpot;
	uint16				uiPost;

	psVehicle = mpcPeople->GetVehicles()->Get(uiVehicle);
	psArea = mpcPeople->GetArea(psVehicle->uiOwner);
	psKind = GetWorkKind(FindDriverKind(psArea->uiKind, psVehicle->uiKind));
	uiSpot = (iShift < NumWorkShifts(psKind->uiShifts)) ? FindDriversSpot(psVehicle->uiOwner) : HOME_SPOTS_NONE;
	if (uiSpot == HOME_SPOTS_NONE)
	{
		return BEHAVIOUR_NONE;
	}
	MakeWorkHours(&sHours, psKind->uiShifts, iShift, HashMix32(mpcPeople->GetSeed() * 167 + uiVehicle));
	uiPost = mpcPeople->GetWork()->AddAt(mpcPeople->GetSpot(uiSpot)->sPlace, &sHours, (uint16)mpcPeople->Random((int16)psKind->uiWageLeast, (int16)psKind->uiWageMost), psKind->uiDress, psKind->uiRank, uiSpot);
	mpcPeople->GetWork()->Get(uiPost)->uiWorkplace = psVehicle->uiOwner;
	mpcPeople->GetWork()->Get(uiPost)->uiTask = (uint8)psKind->uiTask;
	mpcPeople->GetVehicles()->SetPost(uiVehicle, iShift, uiPost);
	return uiPost;
}


//////////////////////////////////////////////////////////////////////////
//
// A van for every so many officers, which two enforcers share by day and by night, at the largest stations first.  Every city that has any
// police has one, if they've a vehicle that nobody drives.
//
//////////////////////////////////////////////////////////////////////////
void CCityFounding::AddArmoured(void)
{
	CArrayTemplate<uint16>	auiOfficers;		//Of each area.
	SOwnedVehicle*			psVehicle;
	SPost*					psPost;
	uint16*					puiLeft;
	uint16					uiStation;
	uint16					uiNone;
	uint16					ui;
	int32					iOfficers;
	int32					iVans;

	auiOfficers.Init();
	uiNone = 0;
	for (ui = 0; ui < msParts.pcHomes->NumAreas(); ui++)
	{
		auiOfficers.Add(&uiNone);
	}
	iOfficers = 0;
	for (ui = 0; ui < mpcPeople->GetWork()->Num(); ui++)
	{
		psPost = mpcPeople->GetWork()->Get(ui);
		if ((psPost->uiDress == PDR_Police) && (psPost->uiWorkplace != BEHAVIOUR_NONE))
		{
			(*auiOfficers.Get(psPost->uiWorkplace))++;
			iOfficers++;
		}
	}
	for (ui = 0; ui < mpcPeople->GetVehicles()->NumVehicles(); ui++)
	{
		psVehicle = mpcPeople->GetVehicles()->Get(ui);
		iOfficers += ((psVehicle->uiKind == VK_Police) && (psVehicle->uiOwner != BEHAVIOUR_NONE)) ? VEHICLE_SHIFTS : 0;
	}
	iVans = Greater((iOfficers + OFFICERS_A_VAN / 2) / OFFICERS_A_VAN, 1);
	for (uiStation = FindLargestStation(&auiOfficers); (iVans > 0) && (uiStation != BEHAVIOUR_NONE); uiStation = FindLargestStation(&auiOfficers))
	{
		puiLeft = auiOfficers.Get(uiStation);
		if (mpcPeople->GetVehicles()->MakeArmoured(msParts.pcHomes, uiStation))
		{
			iVans--;
			*puiLeft = (uint16)Greater(*puiLeft - OFFICERS_A_VAN, 0);		//Whichever has the most left has the next.
		}
		else
		{
			*puiLeft = 0;
		}
	}
	auiOfficers.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The place of work with the most, or BEHAVIOUR_NONE if there's none left.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityFounding::FindLargestStation(CArrayTemplate<uint16>* pauiOfficers)
{
	SHomeArea*	psArea;
	uint16		uiBest;
	uint16		uiMost;
	uint16		ui;

	uiBest = BEHAVIOUR_NONE;
	uiMost = 0;
	for (ui = (uint16)msParts.pcHomes->NumDwellings(); ui < msParts.pcHomes->NumAreas(); ui++)
	{
		psArea = mpcPeople->GetArea(ui);
		if ((psArea->uiKind == HK_Police) && (psArea->uiSpots > 0) && (*pauiOfficers->Get(ui) > uiMost) && (FindDriversSpot(ui) != HOME_SPOTS_NONE))
		{
			uiMost = *pauiOfficers->Get(ui);
			uiBest = ui;
		}
	}
	return uiBest;
}


//////////////////////////////////////////////////////////////////////////
//
// Somebody for each vehicle that a shop or a works has, and each of the city's that's looked after by one, from among those who have no
// work yet.  Their ways there are made shorter when the work's shared out.
//
//////////////////////////////////////////////////////////////////////////
void CCityFounding::AddDrivers(void)
{
	CArrayTemplate<SJobless>	asFree;
	SOwnedVehicle*				psVehicle;
	uint16						ui;

	asFree.Init();
	FindJobless(&asFree);
	mpcPeople->GetVehicles()->MakeWork(msParts.pcHomes, mpcPeople->GetSeed());
	AddArmoured();
	for (ui = 0; ui < mpcPeople->GetVehicles()->NumVehicles(); ui++)
	{
		if (mpcPeople->GetVehicles()->Get(ui)->uiKind == VK_ArmouredVan)
		{
			AddDriversOf(&asFree, ui);		//Before there's nobody left without work.
		}
	}
	for (ui = 0; ui < mpcPeople->GetVehicles()->NumVehicles(); ui++)
	{
		psVehicle = mpcPeople->GetVehicles()->Get(ui);
		if ((psVehicle->uiKind != VK_ArmouredVan) && (psVehicle->uiOwnerKind != VO_Household) && (psVehicle->uiOwner != BEHAVIOUR_NONE))
		{
			AddDriversOf(&asFree, ui);
		}
	}
	asFree.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever's nearest of those who may, for each shift, or one of those who work there already if they're needed.
//
//////////////////////////////////////////////////////////////////////////
void CCityFounding::AddDriversOf(CArrayTemplate<SJobless>* pasFree, uint16 uiVehicle)
{
	SInt32Vec2	sDoor;
	uint16		uiPost;
	uint16		uiWho;
	size		uiBest;
	int32		iShift;
	int32		iMost;

	sDoor = GetDoorOf(mpcPeople->GetArea(mpcPeople->GetVehicles()->Get(uiVehicle)->uiOwner)->uiLot);
	for (iShift = 0; iShift < NumWorkShifts(WS_Always); iShift++)
	{
		uiPost = AddDriver(uiVehicle, iShift);
		if (uiPost == BEHAVIOUR_NONE)
		{
			continue;
		}
		iMost = GetRideMost(&mpcPeople->GetWork()->Get(uiPost)->sHours);
		for (uiBest = FindNearestFree(pasFree, sDoor, iMost); uiBest < pasFree->NumElements(); uiBest = FindNearestFree(pasFree, sDoor, iMost))
		{
			uiWho = pasFree->Get(uiBest)->uiWho;
			pasFree->RemoveAt(uiBest);
			if (mpcPeople->GetWork()->MayTake(uiWho, uiPost))
			{
				mpcPeople->GetWork()->Give(uiWho, uiPost);
				break;
			}
		}
		if ((mpcPeople->GetWork()->Get(uiPost)->uiWho == BEHAVIOUR_NONE) && (mpcPeople->GetVehicles()->Get(uiVehicle)->uiKind == VK_ArmouredVan))
		{
			mpcPeople->GetWork()->Fill(uiPost);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The city's bus drivers, from among those who still have no work.  Whatever nobody's found for is there for whoever looks for some later.
//
//////////////////////////////////////////////////////////////////////////
void CCityFounding::AddBusDrivers(void)
{
	CArrayTemplate<SJobless>	asFree;
	CBusShifts					cShifts;
	const SWorkKind*			psKind;
	SBusShift*					psShift;
	uint16						uiPost;
	size						uiBest;
	size						ui;

	if (msParts.pcTraffic == NULL)
	{
		return;
	}
	asFree.Init();
	cShifts.Init();
	FindSteadyJobless(&asFree);
	cShifts.Make(&msParts, mpcPeople->NumWhos());
	psKind = GetWorkKind(FindDriverKind(HK_Depot, VK_Bus));
	for (ui = 0; ui < cShifts.NumShifts(); ui++)
	{
		psShift = cShifts.Get(ui);
		uiBest = FindBusDriver(&asFree, &cShifts, ui);
		uiPost = mpcPeople->GetWork()->AddAt(psShift->sChange.sPlace, &psShift->sHours, (uint16)mpcPeople->Random((int16)psKind->uiWageLeast, (int16)psKind->uiWageMost), psKind->uiDress, psKind->uiRank, HOME_SPOTS_NONE);
		mpcPeople->GetWork()->Get(uiPost)->uiWorkplace = POST_NO_WORKPLACE;
		mpcPeople->GetWork()->Get(uiPost)->uiTask = (uint8)psKind->uiTask;
		mpcPeople->GetCrews()->AddDuty(uiPost, psShift->sChange.uiLine, psShift->sChange.uiCall);
		if (uiBest < asFree.NumElements())
		{
			mpcPeople->GetWork()->Give(asFree.Get(uiBest)->uiWho, uiPost);
			asFree.RemoveAt(uiBest);
		}
	}
	cShifts.Kill();
	asFree.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Those who can be out for all of a shift: nobody who has a baby.
//
//////////////////////////////////////////////////////////////////////////
void CCityFounding::FindSteadyJobless(CArrayTemplate<SJobless>* pasDest)
{
	size	ui;

	FindJobless(pasDest);
	for (ui = pasDest->NumElements(); ui > 0; ui--)
	{
		if (mpcPeople->HasBaby(pasDest->Get(ui - 1)->uiWho))
		{
			pasDest->RemoveAt(ui - 1);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Somebody to sell tickets, in the booth there, and somebody to mind the platform, at the foot of each platform's stairs and for each shift.  Those of a station's two platforms are off on
// different days, so there's always somebody at a station.
//
//////////////////////////////////////////////////////////////////////////
void CCityFounding::AddStationStaff(void)
{
	CArrayTemplate<SJobless>	asFree;
	CCityRides*					pcRides;
	SRideStop*					psStop;
	size						ui;
	int32						iShift;
	int32						iDayOff;

	pcRides = (msParts.pcRoutes != NULL) ? msParts.pcRoutes->GetRides() : NULL;
	if (pcRides == NULL)
	{
		return;
	}
	asFree.Init();
	FindSteadyJobless(&asFree);
	for (ui = 0; ui < pcRides->NumStops(); ui++)
	{
		psStop = pcRides->GetStop(ui);
		for (iShift = 0; (psStop->uiPlatform != 0) && (psStop->uiFeet > 0) && (iShift < STATION_SHIFTS); iShift++)
		{
			iDayOff = psStop->uiStation + (psStop->uiPlatform - 1) * STATION_DAYS_APART;
			AddStationPost(&asFree, PTA_SellTickets, psStop->asFeet[0], iShift, iDayOff);
			AddStationPost(&asFree, PTA_MindPlatform, psStop->asFeet[psStop->uiFeet - 1], iShift, iDayOff);
		}
	}
	asFree.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Of the city's own.  Whoever lives nearest has it, if anybody's near enough.
//
//////////////////////////////////////////////////////////////////////////
void CCityFounding::AddStationPost(CArrayTemplate<SJobless>* pasFree, uint16 uiTask, SInt32Vec2 sFoot, int32 iShift, int32 iDayOff)
{
	const SWorkKind*	psKind;
	STimetableEntry		sHours;
	uint16				uiPost;
	uint32				uiSpot;
	size				uiBest;

	psKind = GetWorkKind(FindWorkKindOf(uiTask));
	uiSpot = (uiTask == PTA_SellTickets) ? FindBoothBy(sFoot) : HOME_SPOTS_NONE;
	memset(&sHours, 0, sizeof(STimetableEntry));
	sHours.uiFrom = (uint16)((iShift == 0) ? STATION_OPENS : STATION_SHUTS - STATION_SHIFT);
	sHours.uiTo = (uint16)(sHours.uiFrom + STATION_SHIFT);
	sHours.uiDays = (uint8)(DAYS_ALL & ~((1 << (iDayOff % DAYS_IN_WEEK)) | (1 << ((iDayOff + 1) % DAYS_IN_WEEK))));
	sHours.uiChance = TIMETABLE_CERTAIN;
	uiPost = mpcPeople->GetWork()->AddAt((uiSpot != HOME_SPOTS_NONE) ? mpcPeople->GetSpot(uiSpot)->sPlace : GetStreetPlace(sFoot), &sHours, (uint16)mpcPeople->Random((int16)psKind->uiWageLeast, (int16)psKind->uiWageMost), psKind->uiDress, psKind->uiRank, uiSpot);
	mpcPeople->GetWork()->Get(uiPost)->uiWorkplace = POST_NO_WORKPLACE;
	mpcPeople->GetWork()->Get(uiPost)->uiTask = (uint8)uiTask;
	uiBest = FindNearestTo(pasFree, sFoot, WAY_TO_POST_MOST);
	if (uiBest < pasFree->NumElements())
	{
		mpcPeople->GetWork()->Give(pasFree->Get(uiBest)->uiWho, uiPost);
		pasFree->RemoveAt(uiBest);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The place in the ticket booth that's nearest to the foot of a platform's stairs, or HOME_SPOTS_NONE if there's none by it.
//
//////////////////////////////////////////////////////////////////////////
uint32 CCityFounding::FindBoothBy(SInt32Vec2 sFoot)
{
	uint16	uiOutdoors;
	uint32	uiBest;
	uint32	uiSpot;
	int32	iFar;
	int32	iBest;

	uiBest = HOME_SPOTS_NONE;
	iBest = BOOTH_NEAR + 1;
	uiOutdoors = msParts.pcHomes->GetOutdoors();
	if (uiOutdoors == BEHAVIOUR_NONE)
	{
		return HOME_SPOTS_NONE;
	}
	for (uiSpot = msParts.pcHomes->FindSpot(uiOutdoors, CPA_TicketBooth); uiSpot != HOME_SPOTS_NONE; uiSpot = msParts.pcHomes->FindSpot(uiOutdoors, CPA_TicketBooth, uiSpot))
	{
		iFar = GetCellsApart(GetPlaceCell(mpcPeople->GetSpot(uiSpot)->sPlace), sFoot);
		if (iFar < iBest)
		{
			iBest = iFar;
			uiBest = uiSpot;
		}
	}
	return uiBest;
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever lives nearest to somewhere, fewer than iMost game cells from it, or as many as there are if nobody does.  Those within WAY_TO_POST_MOST can
// walk there at any hour.
//
//////////////////////////////////////////////////////////////////////////
size CCityFounding::FindNearestTo(CArrayTemplate<SJobless>* pasFree, SInt32Vec2 sCell, int32 iMost)
{
	size	uiBest;
	size	ui;
	int32	iFar;
	int32	iBest;

	uiBest = pasFree->NumElements();
	iBest = iMost;
	for (ui = 0; ui < pasFree->NumElements(); ui++)
	{
		iFar = GetCellsApart(pasFree->Get(ui)->sHome, sCell);
		if (iFar < iBest)
		{
			iBest = iFar;
			uiBest = ui;
		}
	}
	return uiBest;
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever lives nearest to where the shift should begin, or to the next stop along where anybody's near enough to walk there at any hour.  As many as
// there are if there's nobody.
//
//////////////////////////////////////////////////////////////////////////
size CCityFounding::FindBusDriver(CArrayTemplate<SJobless>* pasFree, CBusShifts* pcShifts, size uiShift)
{
	CArrayTemplate<SBusChange>	asChanges;
	SInt32Vec2					sBegins;
	size						uiChange;
	size						uiBest;

	asChanges.Init();
	pcShifts->FindChanges(uiShift, &asChanges);
	pcShifts->SetChange(uiShift, asChanges.Get(0));
	uiBest = pasFree->NumElements();
	for (uiChange = 0; (uiBest == pasFree->NumElements()) && (uiChange < asChanges.NumElements()); uiChange++)
	{
		sBegins = msParts.pcWays->GetStreetCell(asChanges.Get(uiChange)->sPlace);
		uiBest = FindNearestTo(pasFree, sBegins, WAY_TO_POST_MOST);
		if (uiBest < pasFree->NumElements())
		{
			pcShifts->SetChange(uiShift, asChanges.Get(uiChange));
		}
	}
	asChanges.Kill();
	return uiBest;
}


//////////////////////////////////////////////////////////////////////////
//
// Where a taxi waits: by somewhere to park near one of the bars not far from its driver's home, as it's those who go home from
// there that want one, and as far from the others as there is.  False if it can't be driven there from where it's kept.
//
//////////////////////////////////////////////////////////////////////////
bool CCityFounding::FindTaxiRank(uint16 uiKept, SInt32Vec2 sHome, CArrayTemplate<SInt32Vec2>* pasRanks, SPlace* psDest)
{
	COwnedVehicles*	pcVehicles;
	CDriveWays*		pcWays;
	SHomeArea*		psArea;
	SInt32Vec2		sBar;
	uint16			uiPlace;
	uint16			ui;
	size			uiRank;
	int32			iAway;
	int32			iBest;

	pcVehicles = mpcPeople->GetVehicles();
	pcWays = msParts.pcTraffic->GetTrips()->GetDriveWays();
	iBest = -1;
	for (ui = (uint16)msParts.pcHomes->NumDwellings(); ui < msParts.pcHomes->NumAreas(); ui++)
	{
		psArea = mpcPeople->GetArea(ui);
		if ((psArea->uiArea != HA_Shop) || (psArea->uiSpots == 0) || ((psArea->uiServices & ((1 << SV_Bar) | (1 << SV_Club))) == 0))
		{
			continue;
		}
		sBar = GetPlaceCell(mpcPeople->GetSpot(psArea->uiFirstSpot)->sPlace);
		iAway = RANKS_APART;
		for (uiRank = 0; uiRank < pasRanks->NumElements(); uiRank++)
		{
			iAway = Lesser(iAway, GetCellsApart(*pasRanks->Get(uiRank), sBar));
		}
		uiPlace = ((iAway > iBest) && (GetCellsApart(sHome, sBar) < RANK_FROM_HOME)) ? pcVehicles->FindPlace(sBar, RANK_FAR) : (uint16)BEHAVIOUR_NONE;
		if ((uiPlace != BEHAVIOUR_NONE) && pcWays->IsReached(uiPlace) && (pcWays->GetTicks(uiKept, uiPlace) != INT32_MAX) && (pcWays->GetTicks(uiPlace, uiKept) != INT32_MAX))
		{
			iBest = iAway;
			*psDest = GetStreetPlace(pcWays->GetFoot(uiPlace)->sCell);
		}
	}
	return iBest >= 0;
}


//////////////////////////////////////////////////////////////////////////
//
// By the street's telephones, far enough apart that one of them's soon with whoever's hurt.  They're those who live nearest, as whoever lives
// far away would soon lose the post.
//
//////////////////////////////////////////////////////////////////////////
void CCityFounding::AddMedics(CPeoplePlan* pcPlan)
{
	CArrayTemplate<SJobless>	asFree;
	CArrayTemplate<SInt32Vec2>	asPlaces;
	SInt32Vec2					sCell;
	uint32						uiSpot;
	uint16						uiOutdoors;
	size						ui;
	bool						bNear;

	uiOutdoors = msParts.pcHomes->GetOutdoors();
	if (uiOutdoors == BEHAVIOUR_NONE)
	{
		return;
	}
	asPlaces.Init();
	asFree.Init();
	FindMedics(pcPlan, &asFree);
	for (uiSpot = msParts.pcHomes->FindSpot(uiOutdoors, PAT_Phone); uiSpot != HOME_SPOTS_NONE; uiSpot = msParts.pcHomes->FindSpot(uiOutdoors, PAT_Phone, uiSpot))
	{
		sCell = GetPlaceCell(mpcPeople->GetSpot(uiSpot)->sPlace);
		bNear = false;
		for (ui = 0; ui < asPlaces.NumElements(); ui++)
		{
			bNear = bNear || (GetCellsApart(*asPlaces.Get(ui), sCell) < MEDICS_APART);
		}
		if (!bNear)
		{
			asPlaces.Add(&sCell);
			AddMedicsAt(GetStreetPlace(sCell), &asFree);
		}
	}
	AddNightClinics(&asFree);
	asFree.Kill();
	asPlaces.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Those who are grown and live here, but not whoever looks after somebody small.
//
//////////////////////////////////////////////////////////////////////////
void CCityFounding::FindMedics(CPeoplePlan* pcPlan, CArrayTemplate<SJobless>* pasFree)
{
	SPlannedHousehold*	psHousehold;
	SJobless			sFree;
	size				ui;
	uint8				uiMember;
	bool				bYoung;

	for (ui = 0; ui < pcPlan->NumHouseholds(); ui++)
	{
		psHousehold = pcPlan->GetHousehold(ui);
		if (psHousehold->uiDwelling == BEHAVIOUR_NONE)
		{
			break;		//Visitors are the last.
		}
		bYoung = false;
		for (uiMember = 0; uiMember < psHousehold->uiPeople; uiMember++)
		{
			bYoung = bYoung || (mpcPeople->GetCreature((uint16)(psHousehold->uiFirst + uiMember))->uiAge <= CAG_Child);
		}
		for (uiMember = 0; uiMember < psHousehold->uiPeople; uiMember++)
		{
			sFree.uiWho = (uint16)(psHousehold->uiFirst + uiMember);
			sFree.sHome = mpcPeople->GetHomeCell(sFree.uiWho);
			if ((mpcPeople->GetCreature(sFree.uiWho)->uiAge == CAG_Grown) && (mpcPeople->GetGangs()->GetOf(sFree.uiWho) == GANG_NONE) && (!bYoung || (uiMember == 0)))
			{
				pasFree->Add(&sFree);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// By day and by night, with never a gap.  Nobody's there where none lives near enough.
//
//////////////////////////////////////////////////////////////////////////
void CCityFounding::AddMedicsAt(SPlace sPlace, CArrayTemplate<SJobless>* pasFree)
{
	const SWorkKind*	psKind;
	STimetableEntry		sHours;
	uint16				uiPost;
	int32				iShift;

	psKind = GetWorkKind(FindWorkKind(RK_None, HK_None, PR_MedicBag));
	for (iShift = 0; iShift < NumWorkShifts(psKind->uiShifts); iShift++)
	{
		MakeWorkHours(&sHours, psKind->uiShifts, iShift, HashMix32(mpcPeople->GetSeed() * 269 + (uint32)mpcPeople->GetWork()->Num()));
		uiPost = mpcPeople->GetWork()->AddAt(sPlace, &sHours, (uint16)mpcPeople->Random((int16)psKind->uiWageLeast, (int16)psKind->uiWageMost), psKind->uiDress, psKind->uiRank, HOME_SPOTS_NONE);
		mpcPeople->GetWork()->Get(uiPost)->uiTask = (uint8)psKind->uiTask;
		GiveToNearest(uiPost, pasFree);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// To whoever lives nearest of those, who isn't among them then.  To nobody if they all live too far away.
//
//////////////////////////////////////////////////////////////////////////
void CCityFounding::GiveToNearest(uint16 uiPost, CArrayTemplate<SJobless>* pasFree)
{
	size	uiBest;

	uiBest = FindNearestTo(pasFree, GetPlaceCell(mpcPeople->GetWork()->Get(uiPost)->sPlace), MEDIC_FROM_HOME);
	if (uiBest < pasFree->NumElements())
	{
		mpcPeople->GetWork()->Give(pasFree->Get(uiBest)->uiWho, uiPost);
		pasFree->RemoveAt(uiBest);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The clinic that's nearest to each slum has somebody there at night too, whom the city pays.
//
//////////////////////////////////////////////////////////////////////////
void CCityFounding::AddNightClinics(CArrayTemplate<SJobless>* pasFree)
{
	CArrayTemplate<uint16>	auiOpen;
	SLayoutBlock*			psBlock;
	uint16					uiClinic;
	size					ui;

	auiOpen.Init();
	for (ui = 0; ui < msParts.pcCity->GetLayout()->GetBlocks()->NumElements(); ui++)
	{
		psBlock = msParts.pcCity->GetLayout()->GetBlocks()->Get(ui);
		uiClinic = (psBlock->eDistrict == CD_Slum) ? FindClinicNear(SInt32Vec2((psBlock->cRect.GetLeft() + psBlock->cRect.GetRight()) / 2, (psBlock->cRect.GetTop() + psBlock->cRect.GetBottom()) / 2)) : (uint16)BEHAVIOUR_NONE;
		if ((uiClinic != BEHAVIOUR_NONE) && !auiOpen.Contains(&uiClinic))
		{
			auiOpen.Add(&uiClinic);
			AddNightMedics(uiClinic, pasFree);
		}
	}
	auiOpen.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Where a clinic's medic works.  HOME_SPOTS_NONE if it's no clinic, or has no room for one.
//
//////////////////////////////////////////////////////////////////////////
uint32 CCityFounding::FindMedicsChair(uint16 uiClinic)
{
	SHomeArea*	psArea;
	uint32		uiSpot;
	uint8		uiKind;

	psArea = mpcPeople->GetArea(uiClinic);
	for (uiSpot = psArea->uiFirstSpot; (psArea->uiArea == HA_Shop) && (uiSpot < psArea->uiFirstSpot + psArea->uiSpots); uiSpot++)
	{
		uiKind = msParts.pcHomes->GetWorkKindOf(uiSpot);
		if ((uiKind != WORK_KIND_NONE) && (GetWorkKind(uiKind)->uiOpens == SV_Clinic))
		{
			return uiSpot;
		}
	}
	return HOME_SPOTS_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// BEHAVIOUR_NONE if there's none near enough.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityFounding::FindClinicNear(SInt32Vec2 sMiddle)
{
	uint32	uiSpot;
	uint16	uiBest;
	uint16	ui;
	int32	iNearest;
	int32	iFar;

	uiBest = BEHAVIOUR_NONE;
	iNearest = CLINIC_FROM_SLUM;
	for (ui = (uint16)msParts.pcHomes->NumDwellings(); ui < msParts.pcHomes->NumAreas(); ui++)
	{
		uiSpot = FindMedicsChair(ui);
		if (uiSpot == HOME_SPOTS_NONE)
		{
			continue;
		}
		iFar = GetCellsApart(GetPlaceCell(mpcPeople->GetSpot(uiSpot)->sPlace), sMiddle);
		if (iFar < iNearest)
		{
			iNearest = iFar;
			uiBest = ui;
		}
	}
	return uiBest;
}


//////////////////////////////////////////////////////////////////////////
//
// At the same chair as whoever's there by day.
//
//////////////////////////////////////////////////////////////////////////
void CCityFounding::AddNightMedics(uint16 uiClinic, CArrayTemplate<SJobless>* pasFree)
{
	const SWorkKind*	psKind;
	STimetableEntry		sHours;
	uint32				uiSpot;
	uint16				uiPost;
	int32				iShift;

	uiSpot = FindMedicsChair(uiClinic);
	psKind = GetWorkKind(msParts.pcHomes->GetWorkKindOf(uiSpot));
	for (iShift = 0; iShift < NumWorkShifts(WS_Night); iShift++)
	{
		MakeWorkHours(&sHours, WS_Night, iShift, 0);
		uiPost = mpcPeople->GetWork()->AddAt(mpcPeople->GetSpot(uiSpot)->sPlace, &sHours, (uint16)mpcPeople->Random((int16)psKind->uiWageLeast, (int16)psKind->uiWageMost), psKind->uiDress, psKind->uiRank, uiSpot);
		mpcPeople->GetWork()->Get(uiPost)->uiWorkplace = uiClinic;
		mpcPeople->GetWork()->Get(uiPost)->uiTask = (uint8)psKind->uiTask;
		GiveToNearest(uiPost, pasFree);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Where its driver stands by it: not where another's does, if there's room beside them.
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec2 CCityFounding::FindRankSpot(SInt32Vec2 sFoot, CArrayTemplate<SInt32Vec2>* pasRanks)
{
	SInt32Vec2	sCell;
	int32		iFar;
	bool		bTaken;
	size		ui;

	for (iFar = 0; iFar <= RANK_BESIDE; iFar++)
	{
		for (sCell.y = sFoot.y - iFar; sCell.y <= sFoot.y + iFar; sCell.y++)
		{
			for (sCell.x = sFoot.x - iFar; sCell.x <= sFoot.x + iFar; sCell.x++)
			{
				bTaken = !msParts.pcPaths->IsWalkable(sCell.x, sCell.y) || !msParts.pcPaths->IsWithin(sFoot, sCell, 2 * RANK_BESIDE);
				for (ui = 0; (ui < pasRanks->NumElements()) && !bTaken; ui++)
				{
					bTaken = (pasRanks->Get(ui)->x == sCell.x) && (pasRanks->Get(ui)->y == sCell.y);
				}
				if (!bTaken)
				{
					return sCell;
				}
			}
		}
	}
	return sFoot;
}


//////////////////////////////////////////////////////////////////////////
//
// Some of those who still have no work drive a taxi, which they keep by their home.  They're out from the afternoon until the bars shut.
//
//////////////////////////////////////////////////////////////////////////
void CCityFounding::AddTaxis(void)
{
	CArrayTemplate<SJobless>	asFree;
	CArrayTemplate<SInt32Vec2>	asRanks;
	const SWorkKind*			psKind;
	STimetableEntry				sHours;
	SPlace						sRank;
	SInt32Vec2					sCell;
	uint16						uiHousehold;
	uint16						uiKept;
	uint16						uiVehicle;
	uint16						uiPost;
	size						uiWanted;
	size						uiAt;

	if ((msParts.pcTraffic == NULL) || (msParts.pcTraffic->GetTrips()->Num() == 0) || (msParts.pcHomes->NumAreas() == msParts.pcHomes->NumDwellings()))
	{
		return;
	}
	psKind = GetWorkKind(FindDriverKind(HK_None, VK_Car));
	asRanks.Init();
	asFree.Init();
	FindJobless(&asFree);
	for (uiWanted = mpcPeople->NumWhos() / PEOPLE_TO_A_TAXI; (uiWanted > 0) && (asFree.NumElements() > 0); )
	{
		uiAt = HashMix32(mpcPeople->GetSeed() * 233 + (uint32)asFree.NumElements()) % asFree.NumElements();
		uiHousehold = mpcPeople->GetPerson(asFree.Get(uiAt)->uiWho)->uiHousehold;
		uiKept = ((uiHousehold != BEHAVIOUR_NONE) && (mpcPeople->GetVehicles()->GetOf(uiHousehold) == BEHAVIOUR_NONE)) ? mpcPeople->GetVehicles()->FindPlace(asFree.Get(uiAt)->sHome, TAXI_KEPT_FAR) : (uint16)BEHAVIOUR_NONE;
		if ((uiKept != BEHAVIOUR_NONE) && FindTaxiRank(uiKept, asFree.Get(uiAt)->sHome, &asRanks, &sRank))
		{
			uiVehicle = mpcPeople->GetVehicles()->AddTaxi(uiKept, uiHousehold);
			sCell = FindRankSpot(GetPlaceCell(sRank), &asRanks);
			sRank = GetStreetPlace(sCell);
			asRanks.Add(&sCell);
			MakeWorkHours(&sHours, psKind->uiShifts, 0, HashMix32(mpcPeople->GetSeed() * 241 + uiVehicle));
			uiPost = mpcPeople->GetWork()->AddAt(sRank, &sHours, (uint16)mpcPeople->Random((int16)psKind->uiWageLeast, (int16)psKind->uiWageMost), psKind->uiDress, psKind->uiRank, HOME_SPOTS_NONE);
			mpcPeople->GetWork()->Get(uiPost)->uiTask = (uint8)psKind->uiTask;
			mpcPeople->GetVehicles()->SetPost(uiVehicle, 0, uiPost);
			mpcPeople->GetWork()->Give(asFree.Get(uiAt)->uiWho, uiPost);
			uiWanted--;
		}
		asFree.RemoveAt(uiAt);
	}
	asFree.Kill();
	asRanks.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever's in charge of a firm that has people comes up from below, and a few of the desks that are left want
// someone.  The rest are only desks.
//
//////////////////////////////////////////////////////////////////////////
void CCityFounding::AddVacancies(CArrayTemplate<SCityWork>* pasWork)
{
	const SWorkKind*	psKind;
	SCityWork*			psWork;
	size				ui;
	int32				iLeft;
	int32				iWanted;

	iLeft = 0;
	for (ui = 0; ui < pasWork->NumElements(); ui++)
	{
		psWork = pasWork->Get(ui);
		if ((psWork->uiKind == WORK_KIND_NONE) || (GetWorkKind(psWork->uiKind)->uiRank == 0))
		{
			iLeft += psWork->uiPlaces;
			continue;
		}
		psKind = GetWorkKind(psWork->uiKind);
		while (psWork->uiPlaces > 0)
		{
			mpcPeople->GetWork()->Fill(AddPostIn(psWork, (uint16)mpcPeople->Random((int16)psKind->uiWageLeast, (int16)((psKind->uiWageLeast + psKind->uiWageMost) / 2))));
		}
	}
	iWanted = (int32)mpcPeople->GetWork()->Num() / POSTS_TO_VACANCY;
	for (ui = 0; ui < pasWork->NumElements(); ui++)
	{
		psWork = pasWork->Get(ui);
		for (; psWork->uiPlaces > 0; iLeft--)
		{
			if ((int32)(HashMix32(mpcPeople->GetSeed() * 151 + (uint32)iLeft) % (uint32)iLeft) >= iWanted)
			{
				psWork->uiPlaces--;
				continue;
			}
			iWanted--;
			psKind = (psWork->uiKind != WORK_KIND_NONE) ? GetWorkKind(psWork->uiKind) : NULL;
			AddPostIn(psWork, (psKind != NULL) ? (uint16)mpcPeople->Random((int16)psKind->uiWageLeast, (int16)psKind->uiWageMost) : (uint16)mpcPeople->Random(WAGE_LEAST, WAGE_MOST));
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A post at each of the city's nurseries' cots, that no baby has yet.
//
//////////////////////////////////////////////////////////////////////////
void CCityFounding::AddCots(void)
{
	STimetableEntry	sHours;
	uint32			uiSpot;
	size			ui;

	sHours = gsChildSchool;
	sHours.uiDays = 0;
	for (ui = msParts.pcHomes->NumDwellings(); ui < msParts.pcHomes->NumAreas(); ui++)
	{
		if (mpcPeople->GetArea(ui)->uiKind != HK_School)
		{
			continue;
		}
		uiSpot = msParts.pcHomes->FindSpot((uint16)ui, CPA_NurseryCot);
		for (; uiSpot != HOME_SPOTS_NONE; uiSpot = msParts.pcHomes->FindSpot((uint16)ui, CPA_NurseryCot, uiSpot))
		{
			mpcPeople->GetWork()->AddAt(mpcPeople->GetSpot(uiSpot)->sPlace, &sHours, 0, PDR_Home, 0, uiSpot);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Somewhere to work for most who are grown, and a school for those who aren't, if there's one they could walk to.
//
//////////////////////////////////////////////////////////////////////////
void CCityFounding::AddPosts(CPeoplePlan* pcPlan)
{
	CArrayTemplate<SCityWork>	asWork;
	CArrayTemplate<SCitySchool>	asSchools;
	CArrayTemplate<SWorkmates>	asWorkmates;
	CArrayTemplate<SInt32Vec2>	asHomes;	//By household.
	CArrayTemplate<SJobless>	asSeekers;	//Those who looked for work and found none.
	SPlannedHousehold*			psHousehold;
	SJobless					sSeeker;
	SInt32Vec2					sHome;
	uint16						uiWho;
	uint8						uiAge;
	uint8						uiKind;
	uint8						uiMember;
	size						ui;
	bool						bYoung;
	bool						bBaby;

	maiRides.Init();
	asWork.Init();
	FindWorkplaces(&asWork);
	asSchools.Init();
	FindSchools(&asSchools);
	asWorkmates.Init();
	asSeekers.Init();
	asHomes.Init();
	for (ui = 0; ui < pcPlan->NumHouseholds(); ui++)
	{
		sHome = mpcPeople->GetHomeCell(pcPlan->GetHousehold(ui)->uiFirst);
		asHomes.Add(&sHome);
	}

	AddMedics(pcPlan);
	for (ui = 0; ui < pcPlan->NumHouseholds(); ui++)
	{
		psHousehold = pcPlan->GetHousehold(ui);
		if (psHousehold->uiDwelling == BEHAVIOUR_NONE)
		{
			continue;
		}
		uiKind = mpcPeople->GetArea(psHousehold->uiDwelling)->uiKind;
		bYoung = false;
		bBaby = false;
		for (uiMember = 0; uiMember < psHousehold->uiPeople; uiMember++)
		{
			bYoung = bYoung || (mpcPeople->GetCreature((uint16)(psHousehold->uiFirst + uiMember))->uiAge <= CAG_Child);
			bBaby = bBaby || (mpcPeople->GetCreature((uint16)(psHousehold->uiFirst + uiMember))->uiAge == CAG_Baby);
		}
		msParts.pcPaths->Measure(&asHomes, ui);
		for (uiMember = 0; uiMember < psHousehold->uiPeople; uiMember++)
		{
			uiWho = (uint16)(psHousehold->uiFirst + uiMember);
			uiAge = mpcPeople->GetCreature(uiWho)->uiAge;
			if (uiAge == CAG_Grown)
			{
				if (bYoung && (uiMember == 1) && ((mpcPeople->Random(0, 99) < 55) || bBaby))
				{
					continue;	//They look after whoever's small.
				}
				if ((mpcPeople->GetPerson(uiWho)->uiPost == BEHAVIOUR_NONE) && (mpcPeople->GetGangs()->GetOf(uiWho) == GANG_NONE) && (mpcPeople->Random(0, 99) >= gasHomeTerms[uiKind].uiJobless) && !AddWork(uiWho, &asWork, &asWorkmates, uiKind))
				{
					sSeeker.uiWho = uiWho;
					sSeeker.sHome = *asHomes.Get(ui);
					asSeekers.Add(&sSeeker);
				}
			}
			else if ((uiAge == CAG_Child) || (uiAge == CAG_Teen))
			{
				AddSchool(uiWho, &asSchools);
			}
		}
	}
	FillNightWork(&asWork, &asSeekers);
	FillShops(&asWork);
	AddDrivers();
	AddBusDrivers();
	AddStationStaff();
	ShareOutWork();
	AddWorkmates(&asWorkmates);
	AddVacancies(&asWork);		//Whoever's moved up leaves a post empty.
	AddCots();
	AddTaxis();
	for (ui = 0; ui < mpcPeople->GetHouseholds()->NumHouseholds(); ui++)
	{
		mpcPeople->FitNursery((uint16)ui);
	}
	asHomes.Kill();
	asSeekers.Kill();
	asWorkmates.Kill();
	asSchools.Kill();
	asWork.Kill();
	maiRides.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Once everybody has the post that they begin with, and somewhere to sleep.
//
//////////////////////////////////////////////////////////////////////////
void CCityFounding::MeasureEveryWay(void)
{
	CArrayTemplate<uint16>		auiWho;		//Those who have a post,
	CArrayTemplate<SInt32Vec2>	asHomes;	//and where each lives.
	SInt32Vec2					sHome;
	uint16						uiWho;
	size						ui;

	auiWho.Init();
	asHomes.Init();
	for (uiWho = 0; uiWho < mpcPeople->NumWhos(); uiWho++)
	{
		if (mpcPeople->GetPerson(uiWho)->uiPost != BEHAVIOUR_NONE)
		{
			sHome = mpcPeople->GetHomeCell(uiWho);
			auiWho.Add(&uiWho);
			asHomes.Add(&sHome);
		}
	}
	for (ui = 0; ui < auiWho.NumElements(); ui++)
	{
		msParts.pcPaths->Measure(&asHomes, ui);
		mpcPeople->GetWayTimes()->MeasureToWork(*auiWho.Get(ui));
	}
	asHomes.Kill();
	auiWho.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// At work or at school in its hours, or else at home, as well fed and rested as most would be.
//
//////////////////////////////////////////////////////////////////////////
void CCityFounding::PutWhereTheyAre(uint16 uiWho)
{
	SCreature*	psCreature;
	uint16		uiUp;
	uint8		ui;
	int32		iTired;

	psCreature = mpcPeople->GetCreature(uiWho);
	uiUp = (uint16)((mpcPeople->muiMinute + 2 * MINUTES_IN_DAY - 7 * 60 - psCreature->iHours * 15) % MINUTES_IN_DAY);
	iTired = (uiUp < 17 * 60) ? 245 - uiUp / 6 : 75 + (uiUp - 17 * 60) / 2;
	for (ui = 0; ui < CN_Num; ui++)
	{
		psCreature->auiLevels[ui] = (uint8)mpcPeople->Random(110, 250);
	}
	psCreature->auiLevels[CN_Tiredness] = (uint8)Lesser(Greater(iTired + mpcPeople->Random(-15, 15), 20), 255);
	psCreature->auiLevels[CN_Safety] = NEED_MET;
	if (mpcPeople->IsDueAbout(uiWho))
	{
		mpcPeople->SetPlace(uiWho, mpcPeople->GetWork()->GetOf(uiWho)->sPlace);
		mpcPeople->DressFor(uiWho, mpcPeople->GetWork()->GetOf(uiWho)->uiDress);
	}
	else
	{
		mpcPeople->SetPlace(uiWho, psCreature->sHome);
		if (psCreature->uiAge != CAG_Baby)
		{
			mpcPeople->DressFor(uiWho, (uint8)(mpcPeople->IsNight(uiWho) ? PDR_Bed : PDR_Home));
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// With nobody watching.
//
//////////////////////////////////////////////////////////////////////////
void CCityFounding::PassTime(uint16 uiMinutes)
{
	uint16	uiWho;

	for (; uiMinutes > 0; uiMinutes--)
	{
		mpcPeople->NextMinute();
		for (uiWho = 0; uiWho < mpcPeople->NumWhos(); uiWho++)
		{
			mpcPeople->TakeTurn(uiWho);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Everyone where they'd be some time before it, and then that time goes by, so that they're in the middle of things.
//
//////////////////////////////////////////////////////////////////////////
void CCityFounding::Begin(uint16 uiMinute)
{
	uint16	uiWho;
	int32	iFrom;

	iFrom = FIRST_DAY * MINUTES_IN_DAY + uiMinute - 1 - RUN_UP_MINUTES;
	mpcPeople->SetTime((uint16)(iFrom / MINUTES_IN_DAY), (uint16)(iFrom % MINUTES_IN_DAY));
	for (uiWho = 0; uiWho < mpcPeople->NumWhos(); uiWho++)
	{
		//Not everyone who has no work last asked for some at the same time.
		mpcPeople->GetPerson(uiWho)->uiAtPost = (uint16)(mpcPeople->muiNow - ((mpcPeople->GetPerson(uiWho)->uiPost == BEHAVIOUR_NONE) ? mpcPeople->Random(0, 4 * MINUTES_IN_DAY) : 0));
		if (mpcPeople->HasHome(uiWho))
		{
			PutWhereTheyAre(uiWho);
		}
	}
	mpcPeople->mbRunningUp = true;
	PassTime(RUN_UP_MINUTES);
	mpcPeople->mbRunningUp = false;
	mpcPeople->GetVisitors()->Begin();
	mpcPeople->StartWalks();
	mpcPeople->GetRoomsNow()->Count(mpcPeople->GetTicks() - BLINDS_DOWN);
	mpcPeople->GetRoomAir()->Settle();
}
