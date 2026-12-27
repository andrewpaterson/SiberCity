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


#define HELD_APART				32		//WALK_UNITS further from whoever holds a child's hand than they walk, as they're drawn.
#define STANDERS_TICKS			8		//Between looks for those who stand about.
#define QUEUE_APART				2		//Fine cells between one in a queue and the next.
#define PEOPLE_CARRY			3
#define PLACE_LISTS				4096	//That what's left lying is shared out among.
#define RUN_UP_MINUTES			75		//Of everyone's day before it's first seen.
#define FIRST_DAY				7		//A Monday.  The week's rent is paid on it.
#define WAY_LONGER				5 / 4	//Than straight there: the ways round, and waiting to cross.
#define WAY_LONGER_INDOORS		5 / 4	//The ways round there, and the others who are about.
#define WAY_LONGER_ONE_IN	3		//The way to work is taken to be longer by one part in so many,
#define WAY_SPARE			10		//and so many minutes,
#define WAY_ALLOWED_MOST	210		//but nobody allows more than this for it.
#define FAR_MOST				60000
#define WAY_AS_RECKONED			16
#define WAY_WAITING				9 / 8	//Than the way itself, for waiting to cross.
#define WAY_LONGEST				64
#define WAY_LEARNT_FROM			20		//Minutes.  Nothing's learnt from less of a walk.
#define ROUND_NEAR				40		//Fine cells from their desk that those who work at one go to see to something.
#define BEAT_FAR				28		//Game cells from their station, each way, that constables go.
#define BEAT_TRIES				24
#define IN_BED_STEP				3		//Of PTA_LieInWard.
#define WAGE_AMISS				2		//How much further off work seems for each of a day's wage that it's out by, in eighths of a game cell.
#define SHOPS_FIRST				4		//How many times nearer a shop with nobody in it seems than it is.
#define WAGE_LEAST				60		//Where a lot isn't gone into and has a post that nobody has.
#define WAGE_MOST				130
#define POSTS_TO_VACANCY		25		//How many there are to each that nobody has, to begin with.
#define AT_WORK_FAR				20		//Minutes from their post that someone's still at work.
#define WAY_MINUTES_MOST		180		//From door to door, to work, for those who have some to begin with.
#define WORK_OFFICE_FAR			200		//Minutes that they'd go to be found a post.
#define WORK_OFFICE_OPENS		(8 * 60 + 30)
#define WORK_OFFICE_SHUTS		(16 * 60)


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
	mcStanding.Init();
	mcSeatSteps.Init();
	masCompany.Init();
	mcTroubles.Init();
	mcFights.Init();
	masOnlookers.Init();
	masTalks.Init();
	masInvites.Init();
	muiTicks = 0;
	muiMinuteAt = 0;
	masMoods.Init();
	masQuarrels.Init();
	masPushed.Init();
	mcLayers.Init();
	mauiUp.Init();
	mauiCustomers.Init();
	masLooks.Init();
	mauiNamed.Init();
	mauiBeds.Init();
	masHolders.Init();
	mauiPostSpots.Init();
	mauiLonger.Init();
	mbFromHome = false;
	mauiArrived.Init();
	masLying.Init();
	mauiOpen.Init();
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
	U_Unknown(CStandingPlaces, mcStanding);
	U_Unknown(CSeatSteps, mcSeatSteps);
	U_Unknown(CArrayTemplate<SCompany>, masCompany);
	U_Unknown(CCityTroubles, mcTroubles);
	U_Unknown(CArrayTemplate<SOnlooker>, masOnlookers);
	U_Unknown(CArrayTemplate<STalk>, masTalks);
	U_Unknown(CArrayTemplate<SInvite>, masInvites);
	U_UInt32(muiTicks);
	U_UInt32(muiMinuteAt);
	U_Unknown(CArrayTemplate<SCityMood>, masMoods);
	U_Unknown(CArrayTemplate<SCityQuarrel>, masQuarrels);
	U_Unknown(CArrayTemplate<SCityQuarrel>, masPushed);
	U_Unknown(CCityLayers, mcLayers);
	U_Unknown(CArrayTemplate<uint8>, mauiUp);
	U_Unknown(CArrayTemplate<uint32>, mauiCustomers);
	U_Unknown(CArrayTemplate<SPersonWear>, masLooks);
	U_Unknown(CArrayTemplate<uint16>, mauiNamed);
	U_Unknown(CArrayTemplate<uint32>, mauiBeds);
	U_Unknown(CArrayTemplate<SHomeHolders>, masHolders);
	U_Unknown(CArrayTemplate<uint32>, mauiPostSpots);
	U_Unknown(CArrayTemplate<uint8>, mauiLonger);
	U_Bool(mbFromHome);
	U_Unknown(CArrayTemplate<uint16>, mauiArrived);
	U_Unknown(CArrayTemplate<SItemShown>, masLying);
	U_Unknown(CArrayTemplate<uint32>, mauiOpen);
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
	mauiOpen.Kill();
	masLying.Kill();
	mauiArrived.Kill();
	mauiLonger.Kill();
	mauiPostSpots.Kill();
	masHolders.Kill();
	mauiBeds.Kill();
	mauiNamed.Kill();
	masLooks.Kill();
	mauiCustomers.Kill();
	mauiUp.Kill();
	mcLayers.Kill();
	masPushed.Kill();
	masQuarrels.Kill();
	masMoods.Kill();
	masCompany.Kill();
	masInvites.Kill();
	masTalks.Kill();
	masOnlookers.Kill();
	mcFights.Kill();
	mcTroubles.Kill();
	mcSeatSteps.Kill();
	mcStanding.Kill();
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
	ReturnOnFalse(mauiNamed.Write(pcFile));
	ReturnOnFalse(mauiBeds.Write(pcFile));
	ReturnOnFalse(masHolders.Write(pcFile));
	ReturnOnFalse(mauiPostSpots.Write(pcFile));
	ReturnOnFalse(mauiLonger.Write(pcFile));
	return mcLayers.Save(pcFile);
}


//////////////////////////////////////////////////////////////////////////
//
// It wants its city before anything else (GoOn).
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::Load(CObjectReader* pcFile)
{
	mcWalkers.Init();
	mcStanding.Init();
	mcSeatSteps.Init();
	masCompany.Init();
	mcTroubles.Init();
	mcFights.Init();
	masOnlookers.Init();
	masTalks.Init();
	masInvites.Init();
	muiTicks = 0;
	muiMinuteAt = 0;
	masMoods.Init();
	masQuarrels.Init();
	masPushed.Init();
	mcLayers.Init();
	mauiUp.Init();
	mauiCustomers.Init();
	mauiArrived.Init();
	masLying.Init();
	mauiOpen.Init();
	ReturnOnFalse(CPersonWorld::Load(pcFile));
	ReturnOnFalse(masLooks.Read(pcFile));
	ReturnOnFalse(mauiNamed.Read(pcFile));
	ReturnOnFalse(mauiBeds.Read(pcFile));
	ReturnOnFalse(masHolders.Read(pcFile));
	ReturnOnFalse(mauiPostSpots.Read(pcFile));
	ReturnOnFalse(mauiLonger.Read(pcFile));
	return mcLayers.Load(pcFile);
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
	FindOpen();
	StartWalks();
	CountInRooms();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::SetParts(const SCityParts* psParts)
{
	SCompany	sCompany;
	uint16		uiWho;

	msParts = *psParts;
	mcLayers.Make(msParts.pcCity);
	mauiUp.ReInit();
	mauiUp.AddNum(msParts.pcCity->mcRooms.NumRooms());
	mauiUp.Zero();
	mauiCustomers.ReInit();
	mauiCustomers.AddNum(msParts.pcCity->mcRooms.NumRooms());
	mauiCustomers.Zero();
	mcWalkers.Make(msParts.pcPaths, msParts.pcWays, msParts.pcRoutes, msParts.pcTraffic, NumWhos(), muiSeed);
	mcStanding.Make(msParts.pcHomes, msParts.pcWays, msParts.pcPaths, msParts.pcTraffic, NumWhos());
	mcSeatSteps.Make(NumWhos());
	sCompany.sGoal.Init(0, 0);
	sCompany.uiLed = 0;
	sCompany.uiWaits = 0;
	sCompany.uiWaited = 0;
	masCompany.ReInit();
	mcTroubles.Make(msParts.pcWays, msParts.pcPaths);
	mcFights.Make(msParts.pcWays, msParts.pcPaths, msParts.pcTraffic, &mcStanding, muiSeed);
	masOnlookers.ReInit();
	masOnlookers.AddNum(NumWhos());
	masTalks.ReInit();
	masTalks.AddNum(NumWhos());
	masInvites.ReInit();
	masInvites.AddNum(NumWhos());
	TellPaths();
	masQuarrels.ReInit();
	masPushed.ReInit();
	masMoods.ReInit();
	masMoods.GrowToAtLeastNumElements(NumWhos());
	for (uiWho = 0; uiWho < NumWhos(); uiWho++)
	{
		GetMood(uiWho)->Init();
		masCompany.Add(&sCompany);
		GetOnlooker(uiWho)->Init();
		GetTalk(uiWho)->Init();
		GetInvite(uiWho)->Init();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
const SCityParts* CCityBehaviour::GetParts(void) { return &msParts; }
CCityWalkers* CCityBehaviour::GetWalkers(void) { return &mcWalkers; }
CCityLayers* CCityBehaviour::GetLayers(void) { return &mcLayers; }
SPersonWear* CCityBehaviour::GetLook(uint16 uiWho) { return masLooks.Get(uiWho); }
uint32 CCityBehaviour::GetBed(uint16 uiWho) { return *mauiBeds.Get(uiWho); }
SCityMood* CCityBehaviour::GetMood(uint16 uiWho) { return masMoods.Get(uiWho); }
SHomeHolders* CCityBehaviour::GetHolders(uint16 uiDwelling) { return masHolders.Get(uiDwelling); }
uint32 CCityBehaviour::GetPostSpot(uint16 uiPost) { return *mauiPostSpots.Get(uiPost); }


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
	SetRents();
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
	uint16				uiNamed;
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
			uiNamed = psHousehold->bFlatmates ? uiWho : psHousehold->uiFirst;
			mauiNamed.Add(&uiNamed);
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
	bool		bBig;

	psHousehold = mpHouseholds->Get(uiHousehold);
	psArea = msParts.pcHomes->GetArea(psHousehold->uiDwelling);
	for (uiWho = psHousehold->uiFirst; uiWho != BEHAVIOUR_NONE; uiWho = mpHouseholds->GetNext(uiWho))
	{
		*mauiBeds.Get(uiWho) = HOME_SPOTS_NONE;
	}
	for (ui = psArea->uiFirstSpot; ui < psArea->uiFirstSpot + psArea->uiSpots; ui++)
	{
		psSpot = msParts.pcHomes->GetSpot(ui);
		if ((psSpot->uiTask == PTA_GoToBed) || (psSpot->uiTask == PTA_PlayOnFloor))
		{
			mpOffers->Get(psSpot->uiOffer)->uiRole = HOME_NOBODYS;
		}
	}
	for (uiPass = 0; uiPass < 3; uiPass++)
	{
		//Those two, then each in a bed of their own, and then whoever's left where there's a place.
		uiMember = 0;
		uiWho = psHousehold->uiFirst;
		for (ui = psArea->uiFirstSpot; ui < psArea->uiFirstSpot + psArea->uiSpots; ui++)
		{
			psSpot = msParts.pcHomes->GetSpot(ui);
			bBig = (psSpot->uiProp == PR_DoubleBed) || (psSpot->uiProp == PR_BigBed);
			if ((psSpot->uiTask != PTA_GoToBed) || (mpOffers->Get(psSpot->uiOffer)->uiRole != HOME_NOBODYS) || ((uiPass == 0) && !bBig) || ((uiPass == 1) && bBig && (psSpot->uiPlace > 0)))
			{
				continue;
			}
			while ((uiWho != BEHAVIOUR_NONE) && ((*mauiBeds.Get(uiWho) != HOME_SPOTS_NONE) || (GetCreature(uiWho)->uiAge == CAG_Baby) || ((uiPass == 0) && !HasPartnerHere(uiWho))))
			{
				uiWho = mpHouseholds->GetNext(uiWho);
				uiMember++;
			}
			if (uiWho == BEHAVIOUR_NONE)
			{
				break;
			}
			*mauiBeds.Get(uiWho) = ui;
			mpOffers->Get(psSpot->uiOffer)->uiRole = (uint8)(uiMember + 1);
		}
	}
	for (uiWho = psHousehold->uiFirst; uiWho != BEHAVIOUR_NONE; uiWho = mpHouseholds->GetNext(uiWho))
	{
		for (ui = psArea->uiFirstSpot; ui < psArea->uiFirstSpot + psArea->uiSpots; ui++)
		{
			psSpot = msParts.pcHomes->GetSpot(ui);
			if ((GetCreature(uiWho)->uiAge == CAG_Baby) && (psSpot->uiProp == PR_Cot))
			{
				*mauiBeds.Get(uiWho) = ui;
			}
			else if ((GetCreature(uiWho)->uiAge == CAG_Child) && (psSpot->uiTask == PTA_PlayOnFloor))
			{
				mpOffers->Get(psSpot->uiOffer)->uiRole = 0;		//Any child of theirs.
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
	uiMember = 0;
	for (uiWho = psHousehold->uiFirst; uiWho != BEHAVIOUR_NONE; uiWho = mpHouseholds->GetNext(uiWho))
	{
		psCreature = GetCreature(uiWho);
		uiBed = *mauiBeds.Get(uiWho);
		uiSpot = msParts.pcHomes->FindFloorSpot(psHousehold->uiDwelling, uiMember);
		uiMember++;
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
// From one to another, if there's room for it.  Family who work together are family first.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::AddTie(uint16 uiWho, uint16 uiOther, uint8 uiKind, int16 iLeast, int16 iMost, uint8 uiReason)
{
	if ((uiWho != uiOther) && (uiOther < NumWhos()) && (GetCreature(uiOther)->uiAge != CAG_Baby || (uiKind == CTI_Family)) && ((mpTies->Find(uiWho, uiOther) == NULL) || ((uiKind < CTI_Own) && (mpTies->Find(uiWho, uiOther)->uiKind >= CTI_Own))))
	{
		mpTies->Add(uiWho, uiOther, uiKind, (int8)Random(iLeast, iMost), uiReason, muiDay);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Somebody whose number's no more than iFar from theirs, and so who lives not far away, however few there are.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityBehaviour::GetNearInNumber(uint16 uiWho, int16 iFar)
{
	int32	iOther;

	iOther = ((int32)uiWho + Random((int16)-iFar, iFar)) % (int32)NumWhos();
	return (uint16)((iOther < 0) ? iOther + NumWhos() : iOther);
}


//////////////////////////////////////////////////////////////////////////
//
// Before the rest of the family: there's only room for so many, and whoever has no tie to a baby doesn't see to it.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::AddTiesToBabies(SPlannedHousehold* psHousehold, uint16 uiWho)
{
	uint16	uiOther;
	uint8	ui;

	for (ui = 0; ui < psHousehold->uiPeople; ui++)
	{
		uiOther = (uint16)(psHousehold->uiFirst + ui);
		if (!psHousehold->bFlatmates && (GetCreature(uiOther)->uiAge == CAG_Baby))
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
		if (psHousehold->bPartners)
		{
			AddCouple(psHousehold->uiFirst, (uint16)(psHousehold->uiFirst + 1), CU_Together);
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
				uiOther = GetNearInNumber(uiWho, 300);
				if (GetCreature(uiOther)->uiAge == GetCreature(uiWho)->uiAge)
				{
					AddTie(uiWho, uiOther, PTI_Friend, 25, 65, CTR_TimeTogether);
					AddTie(uiOther, uiWho, PTI_Friend, 15, 65, CTR_TimeTogether);
				}
			}
			if ((GetCreature(uiWho)->uiAge >= CAG_Teen) && (Random(0, 99) < 6))
			{
				uiOther = GetNearInNumber(uiWho, 60);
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
// Somewhere to work for most who are grown, and a school for those who aren't, if there's one they could walk to.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::AddPosts(CPeoplePlan* pcPlan)
{
	CArrayTemplate<SCityWork>	asWork;
	CArrayTemplate<SCitySchool>	asSchools;
	SPlannedHousehold*			psHousehold;
	uint16						uiWho;
	uint8						uiAge;
	uint8						uiKind;
	uint8						uiMember;
	uint8						uiLonger;
	size						ui;
	bool						bYoung;

	uiLonger = WAY_AS_RECKONED;
	for (uiWho = 0; uiWho < NumWhos(); uiWho++)
	{
		mauiLonger.Add(&uiLonger);
	}
	asWork.Init();
	FindWorkplaces(&asWork);
	asSchools.Init();
	FindSchools(&asSchools);

	for (ui = 0; ui < pcPlan->NumHouseholds(); ui++)
	{
		psHousehold = pcPlan->GetHousehold(ui);
		uiKind = msParts.pcHomes->GetArea(psHousehold->uiDwelling)->uiKind;
		uiAge = GetCreature((uint16)(psHousehold->uiFirst + psHousehold->uiPeople - 1))->uiAge;
		bYoung = uiAge <= CAG_Child;
		msParts.pcPaths->Measure(GetHomeCell(psHousehold->uiFirst));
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
				AddSchool(uiWho, &asSchools);
			}
		}
	}
	FillShops(&asWork);
	AddVacancies(&asWork);
	AddCots();
	for (ui = 0; ui < mpHouseholds->NumHouseholds(); ui++)
	{
		FitNursery((uint16)ui);
	}
	asSchools.Kill();
	asWork.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether those who work in a lot do it in its rooms, and not somewhere inside that nobody sees.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::IsGoneInto(size uiLot)
{
	switch (msParts.pcCity->mcRecords.GetLot(uiLot)->uiUse)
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
void CCityBehaviour::FindWorkplaces(CArrayTemplate<SCityWork>* pasWork)
{
	SHomeArea*	psArea;
	SCityLot*	psLot;
	SCityWork	sWork;
	uint32		uiSpot;
	uint8		uiKind;
	size		ui;

	sWork.uiSpot = HOME_SPOTS_NONE;
	sWork.uiShift = 0;
	sWork.uiFilled = 0;
	sWork.uiLast = BEHAVIOUR_NONE;
	for (ui = 0; ui < msParts.pcCity->mcRecords.NumLots(); ui++)
	{
		psLot = msParts.pcCity->mcRecords.GetLot(ui);
		if ((psLot->uiJobs > 0) && !IsGoneInto(ui) && msParts.pcPaths->IsWalkable(psLot->uiDoorX, psLot->uiDoorY))
		{
			sWork.uiLot = (uint16)ui;
			sWork.uiArea = BEHAVIOUR_NONE;
			sWork.uiKind = WORK_KIND_NONE;
			sWork.uiPlaces = psLot->uiJobs;
			pasWork->Add(&sWork);
		}
	}
	for (ui = msParts.pcHomes->NumDwellings(); ui < msParts.pcHomes->NumAreas(); ui++)
	{
		psArea = msParts.pcHomes->GetArea(ui);
		if ((psArea->uiArea != HA_Staff) && (psArea->uiArea != HA_Firm) && (psArea->uiArea != HA_Shop))
		{
			continue;
		}
		for (uiKind = 0; uiKind < NumWorkKinds(); uiKind++)
		{
			sWork.uiLot = psArea->uiLot;
			sWork.uiArea = (uint16)ui;
			sWork.uiKind = uiKind;
			sWork.uiPlaces = 0;
			for (uiSpot = psArea->uiFirstSpot; uiSpot < psArea->uiFirstSpot + psArea->uiSpots; uiSpot++)
			{
				sWork.uiPlaces = (uint16)(sWork.uiPlaces + ((msParts.pcHomes->GetWorkKindOf(uiSpot) == uiKind) ? NumWorkShifts(GetWorkKind(uiKind)->uiShifts) : 0));
			}
			if (sWork.uiPlaces > 0)
			{
				pasWork->Add(&sWork);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// At about the nearest place of work that has room for one more and pays what those who live where they do have, where
// they get to know someone.  A shop that would be shut without them comes before others.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::AddWork(uint16 uiWho, CArrayTemplate<SCityWork>* pasWork, uint8 uiHomeKind)
{
	const SWorkKind*	psKind;
	SCityWork*			psWork;
	SCityLot*			psLot;
	SPlace				sDoor;
	uint16				uiWage;
	size				uiBest;
	size				ui;
	int32				iFar;
	int32				iAmiss;
	int32				iBest;

	sDoor = GetOutside(uiWho);
	uiWage = (uint16)Random((int16)gasHomeTerms[uiHomeKind].uiWageLeast, (int16)gasHomeTerms[uiHomeKind].uiWageMost);
	mbFromHome = true;
	uiBest = 0;
	iBest = INT32_MAX;
	for (ui = 0; ui < pasWork->NumElements(); ui++)
	{
		psWork = pasWork->Get(ui);
		if (psWork->uiPlaces == 0)
		{
			continue;
		}
		psLot = msParts.pcCity->mcRecords.GetLot(psWork->uiLot);
		iFar = GetFarFromHome(uiWho, SInt32Vec2(psLot->uiDoorX, psLot->uiDoorY)) * (WORK_NEARER + (int32)(HashMix32(uiWho * 1000u + (uint32)ui) & 7));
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
		if ((iFar < iBest) && (GetDistance(uiWho, sDoor, GetInsideOf(psLot)) <= WAY_MINUTES_MOST))
		{
			iBest = iFar;
			uiBest = ui;
		}
	}
	mbFromHome = false;
	if (iBest == INT32_MAX)
	{
		return;
	}
	psWork = pasWork->Get(uiBest);
	GivePost(uiWho, AddPostIn(psWork, uiWage));
	if (psWork->uiLast != BEHAVIOUR_NONE)
	{
		AddTie(uiWho, psWork->uiLast, PTI_Workmate, -20, 45, CTR_TimeTogether);
		AddTie(psWork->uiLast, uiWho, PTI_Workmate, -20, 45, CTR_TimeTogether);
	}
	psWork->uiLast = uiWho;
}


//////////////////////////////////////////////////////////////////////////
//
// Of the city's own, with where it's worked at.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityBehaviour::AddPostAt(SPlace sPlace, const STimetableEntry* psHours, uint16 uiWage, uint8 uiDress, uint8 uiRank, uint32 uiSpot)
{
	uint16	uiPost;

	uiPost = AddPost(sPlace, psHours, uiWage, uiDress, uiRank);
	mauiPostSpots.Add(&uiSpot);
	return uiPost;
}


//////////////////////////////////////////////////////////////////////////
//
// The next there is at a place of work, at uiWage or as near it as that work pays.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityBehaviour::AddPostIn(SCityWork* psWork, uint16 uiWage)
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
		return AddPostAt(GetInsideOf(psLot), &sHours, uiWage, uiDress, 0, HOME_SPOTS_NONE);
	}

	psKind = GetWorkKind(psWork->uiKind);
	if (psWork->uiShift == 0)
	{
		psArea = msParts.pcHomes->GetArea(psWork->uiArea);
		psWork->uiSpot = (psWork->uiSpot == HOME_SPOTS_NONE) ? psArea->uiFirstSpot : psWork->uiSpot + 1;
		while (msParts.pcHomes->GetWorkKindOf(psWork->uiSpot) != psWork->uiKind)
		{
			psWork->uiSpot++;
		}
	}
	iShift = (psKind->uiShifts == WS_Stall) ? (msParts.pcHomes->GetArea(psWork->uiArea)->bLate ? 1 : 0) : psWork->uiShift;
	MakeWorkHours(&sHours, psKind->uiShifts, iShift, HashMix32(muiSeed * 149 + psWork->uiSpot * 2 + psWork->uiShift));
	psWork->uiShift = (uint8)((psWork->uiShift + 1) % NumWorkShifts(psKind->uiShifts));
	uiWage = (uint16)Lesser(Greater(uiWage, psKind->uiWageLeast), psKind->uiWageMost);
	uiPost = AddPostAt(msParts.pcHomes->GetSpot(psWork->uiSpot)->sPlace, &sHours, uiWage, psKind->uiDress, psKind->uiRank, psWork->uiSpot);
	GetPost(uiPost)->uiWorkplace = psWork->uiArea;
	GetPost(uiPost)->uiTask = (uint8)psKind->uiTask;
	return uiPost;
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever's in charge of a firm that has people comes up from below, and a few of the desks that are left want
// someone.  The rest are only desks.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::AddVacancies(CArrayTemplate<SCityWork>* pasWork)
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
			FillPost(AddPostIn(psWork, (uint16)Random((int16)psKind->uiWageLeast, (int16)((psKind->uiWageLeast + psKind->uiWageMost) / 2))));
		}
	}
	iWanted = (int32)NumPosts() / POSTS_TO_VACANCY;
	for (ui = 0; ui < pasWork->NumElements(); ui++)
	{
		psWork = pasWork->Get(ui);
		for (; psWork->uiPlaces > 0; iLeft--)
		{
			if ((int32)(HashMix32(muiSeed * 151 + (uint32)iLeft) % (uint32)iLeft) >= iWanted)
			{
				psWork->uiPlaces--;
				continue;
			}
			iWanted--;
			psKind = (psWork->uiKind != WORK_KIND_NONE) ? GetWorkKind(psWork->uiKind) : NULL;
			AddPostIn(psWork, (psKind != NULL) ? (uint16)Random((int16)psKind->uiWageLeast, (int16)psKind->uiWageMost) : (uint16)Random(WAGE_LEAST, WAGE_MOST));
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityBehaviour::GetLotOfPost(uint16 uiPost)
{
	uint32	uiSpot;

	uiSpot = *mauiPostSpots.Get(uiPost);
	if ((uiSpot != HOME_SPOTS_NONE) && (msParts.pcHomes->GetSpot(uiSpot)->uiRoom == CITY_NONE))
	{
		return msParts.pcHomes->GetArea(GetPost(uiPost)->uiWorkplace)->uiLot;
	}
	if (uiSpot != HOME_SPOTS_NONE)
	{
		return msParts.pcCity->mcRooms.GetRoom(msParts.pcHomes->GetSpot(uiSpot)->uiRoom)->uiLot;
	}
	return FindLotInside(msParts.pcCity->mcRecords.GetLots(), GetPost(uiPost)->sPlace);
}


//////////////////////////////////////////////////////////////////////////
//
// What whoever has a post does there, NULL if it's somewhere that isn't gone into.
//
//////////////////////////////////////////////////////////////////////////
const SWorkKind* CCityBehaviour::GetWorkOf(uint16 uiPost)
{
	uint8	uiKind;

	uiKind = (*mauiPostSpots.Get(uiPost) != HOME_SPOTS_NONE) ? msParts.pcHomes->GetWorkKindOf(*mauiPostSpots.Get(uiPost)) : (uint8)WORK_KIND_NONE;
	return (uiKind != WORK_KIND_NONE) ? GetWorkKind(uiKind) : NULL;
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
		//Not everyone who has no work last asked for some at the same time.
		GetPerson(uiWho)->uiAtPost = (uint16)(muiNow - ((GetPerson(uiWho)->uiPost == BEHAVIOUR_NONE) ? Random(0, 4 * MINUTES_IN_DAY) : 0));
		PutWhereTheyAre(uiWho);
	}
	mbRunningUp = true;
	PassTime(RUN_UP_MINUTES);
	mbRunningUp = false;
	StartWalks();
	CountInRooms();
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
	if (IsDue(uiWho, 0) || IsDue(uiWho, EARLY_MOST))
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
// Whoever stays where they are has that place first, or somebody who was there before the city was saved might be put somewhere
// else.  Whoever's going from one building to another is found somewhere on the way.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::StartWalks(void)
{
	uint16	uiWho;

	for (uiWho = 0; uiWho < NumWhos(); uiWho++)
	{
		if (!IsGoing(uiWho))
		{
			mcStanding.Take(uiWho, GetPlace(uiWho));
		}
	}
	for (uiWho = 0; uiWho < NumWhos(); uiWho++)
	{
		if (IsGoing(uiWho))
		{
			PickUpWalk(uiWho);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Has them walk where they're going, from as far on as they'd be by now.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::PickUpWalk(uint16 uiWho)
{
	Follow(uiWho);
	if (mcWalkers.IsWalking(uiWho))
	{
		mcWalkers.Advance(uiWho, (uint16)(muiNow - mpSteps->Get(uiWho)->uiBegan) * TICKS_IN_MINUTE);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever's getting about in a building that has come to be watched, and was only taking the time it would, is seen to
// walk the rest of the way.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::FindGoing(void)
{
	uint16	uiWho;

	for (uiWho = 0; uiWho < NumWhos(); uiWho++)
	{
		if (!mcWalkers.IsWalking(uiWho) && IsGoing(uiWho) && (mcWalkers.IsShown(GetPlace(uiWho)) || mcWalkers.IsShown(mpSteps->Get(uiWho)->sPlace)))
		{
			PickUpWalk(uiWho);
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
		FindGoing();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A twentieth of a second.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::Tick(void)
{
	SPlace	sAt;
	uint16	uiMinute;
	uint16	uiWho;
	size	ui;

	uiMinute = muiMinute;
	mpStepper->Tick(this);
	if (uiMinute != muiMinute)
	{
		muiMinuteAt = muiTicks;
		FindLying();
	}
	if (muiTicks % STANDERS_TICKS == 0)
	{
		FindStanders();
	}
	muiTicks++;
	mcStanding.SetTick(muiTicks);
	PassFightsSeen();
	mcWalkers.Tick(&mauiArrived);
	for (ui = 0; ui < mauiArrived.NumElements(); ui++)
	{
		uiWho = *mauiArrived.Get(ui);
		sAt = mcWalkers.Get(uiWho)->sGoal;
		if (!IsGoing(uiWho))
		{
			SetPlace(uiWho, sAt);			//Only to where they stand while they're at it.
			continue;
		}
		LearnWay(uiWho);
		mpSteps->Get(uiWho)->sPlace = sAt;
		mpSteps->Arrive(uiWho);
		TakeSeenTurn(uiWho);
	}
	PassMoods();
}


//////////////////////////////////////////////////////////////////////////
//
// Those who walk go round whoever stands where people walk.  Somebody on a chair or in a bed isn't in the way.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::FindStanders(void)
{
	SPersonShown	sShown;
	uint16			uiWho;

	mcWalkers.ClearStanders();
	for (uiWho = 0; uiWho < NumWhos(); uiWho++)
	{
		if (!mcWalkers.IsSeen(uiWho) && mcWalkers.IsShown(GetPlace(uiWho)) && FindShown(uiWho, &sShown) &&
			((sShown.ePose < PO_Sitting) || (sShown.ePose > PO_SittingReaching)) && (sShown.ePose != PO_Lying) && !sShown.bInside && !sShown.bBaby)
		{
			mcWalkers.AddStander(uiWho, sShown.sPlace);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// They find out how long the way there is, against what would be reckoned.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::GivePost(uint16 uiWho, uint16 uiPost)
{
	CPersonWorld::GivePost(uiWho, uiPost);
	if (GetCreature(uiWho)->uiAge >= CAG_Grown)
	{
		FitNursery(GetPerson(uiWho)->uiHousehold);
	}
	if (uiPost != BEHAVIOUR_NONE)
	{
		MeasureWay(uiWho);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// How long the way to their post is, against what would be reckoned.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::MeasureWay(uint16 uiWho)
{
	SInt32Vec2	sHome;
	SInt32Vec2	sWork;
	SPlace		sPost;
	uint16		uiDoor;
	int32		iReckoned;
	int32		iFar;

	sPost = GetPost(GetPerson(uiWho)->uiPost)->sPlace;
	sHome = GetHomeCell(uiWho);
	uiDoor = msParts.pcWays->GetDoorOf(sPost);
	sWork = (uiDoor != CITY_NONE) ? msParts.pcWays->GetDoor(uiDoor)->sOutside : GetPlaceCell(sPost);
	msParts.pcPaths->Measure(sHome);
	iFar = GetFarByAny(uiWho, sHome, sWork, msParts.pcPaths->GetMeasured(sWork) * PATTERN_SIZE * WAY_WAITING) * WAY_AS_RECKONED;
	iReckoned = Greater(GetFarByAny(uiWho, sHome, sWork, (abs(sHome.x - sWork.x) + abs(sHome.y - sWork.y)) * PATTERN_SIZE * WAY_LONGER), 1);
	*mauiLonger.Get(uiWho) = (uint8)Lesser(Greater(iFar / iReckoned, WAY_AS_RECKONED / 2), WAY_LONGEST);
}


//////////////////////////////////////////////////////////////////////////
//
// By how far each really is from their home, on foot.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityBehaviour::FindPost(uint16 uiWho)
{
	uint16	uiPost;

	msParts.pcPaths->Measure(GetHomeCell(uiWho));
	mbFromHome = true;
	uiPost = CPersonWorld::FindPost(uiWho);
	mbFromHome = false;
	return uiPost;
}


//////////////////////////////////////////////////////////////////////////
//
// One who's walked to work or to school knows better how long it takes.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::LearnWay(uint16 uiWho)
{
	SDoing*	psDoing;
	uint8*	puiLonger;
	uint16	uiPost;
	int32	iReckoned;
	int32	iTook;
	int32	iLonger;

	psDoing = mpSteps->Get(uiWho);
	uiPost = GetPerson(uiWho)->uiPost;
	if ((uiPost == BEHAVIOUR_NONE) || !psDoing->sPlace.Is(GetPost(uiPost)->sPlace))
	{
		return;
	}
	puiLonger = mauiLonger.Get(uiWho);
	iReckoned = (int32)(uint16)(psDoing->uiEnds - psDoing->uiBegan);
	iTook = (int32)(uint16)(muiNow - psDoing->uiBegan);
	if (iReckoned < WAY_LEARNT_FROM)
	{
		return;
	}
	iLonger = Lesser(Greater(iTook * *puiLonger / iReckoned, WAY_AS_RECKONED / 2), WAY_LONGEST);
	*puiLonger = (uint8)((*puiLonger * 3 + iLonger + 2) / 4);
}


//////////////////////////////////////////////////////////////////////////
//
// Someone who's walking is wherever they've got to.  In the middle of a road they think of nothing but getting over
// it, and there's no getting off a bus between stops.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::TakeTurn(uint16 uiWho)
{
	PassJam(uiWho);
	if (mcWalkers.IsWalking(uiWho))
	{
		if (mcWalkers.IsCrossing(uiWho) || mcWalkers.IsAboard(uiWho))
		{
			PassMinute(uiWho);
			return;
		}
		SetPlace(uiWho, mcWalkers.GetPlace(uiWho));
	}
	else if (IsShutIn(uiWho))
	{
		PassMinute(uiWho);
		return;
	}
	CPersonWorld::TakeTurn(uiWho);
	Follow(uiWho);
	AskAlong(uiWho);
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
// Has them walk where their step takes them, or to where they stand while they're at it.  They stop if they've thought better of it.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::Follow(uint16 uiWho)
{
	const STaskStep*	psStep;
	SInt32Vec3			sFeet;
	SPlace				sFrom;
	SPlace				sTo;
	bool				bGoing;

	sFrom = GetPlace(uiWho);
	bGoing = IsGoing(uiWho);
	if (!bGoing && IsFighting(uiWho))
	{
		WatchFight(FindFightOf(uiWho));
		if (mcFights.FindOf(uiWho) != NULL)
		{
			return;
		}
	}
	if (bGoing && !IsQueuing(uiWho))
	{
		mcStanding.Take(uiWho, mpSteps->Get(uiWho)->sPlace);		//So that others who've a choice go elsewhere.
	}
	sTo = bGoing ? (IsQueuing(uiWho) ? FindInQueue(uiWho) : mpSteps->Get(uiWho)->sPlace) : FindStanding(uiWho);
	if (mbRunningUp)
	{
		if (!bGoing)
		{
			SetPlace(uiWho, sTo);
		}
		return;
	}
	if (!bGoing && (sFrom.Is(sTo) || !mcWalkers.IsShown(sFrom)))
	{
		mcWalkers.Stop(uiWho);
		SetPlace(uiWho, sTo);
		mpSteps->SetSeen(uiWho, mcWalkers.IsShown(sFrom));
		return;
	}
	if (bGoing && sFrom.Is(sTo))
	{
		mpSteps->Get(uiWho)->sPlace = sTo;		//They're in the queue already.
	}
	psStep = mpSteps->GetStep(this, uiWho);
	mcWalkers.SetRunning(uiWho, (psStep != NULL) && ((psStep->uiPose & CREATURE_LEGS) == CPO_Running));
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
	if ((GetPlaceStorey(sFrom) == 0) && (msParts.pcWays->GetRoomAt(sFrom) == CITY_NONE))
	{
		sFeet = GetFeet(uiWho);
		sFeet.z = msParts.pcWays->GetFloorHeight(GetPlaceFine(sFrom), 0);
		mcWalkers.StandAt(uiWho, sFeet, 0);		//Not from the middle of the game cell.
	}
	mcWalkers.SetKeep(uiWho, FindKeep(uiWho));
	mcWalkers.SetShuns(uiWho, FindShuns(uiWho));
	mcWalkers.SetRoadFrom(uiWho, FindRoadFrom(uiWho));
	mcWalkers.SetCutsFrom(uiWho, FindCutsFrom(uiWho));
	mcWalkers.Start(uiWho, sFrom, sTo);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether somebody else has what they've come for, and they're behind them in the queue for it.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::IsQueuing(uint16 uiWho)
{
	const STaskStep*	psStep;
	uint32				uiOffer;

	psStep = mpSteps->GetStep(this, uiWho);
	uiOffer = mpSteps->Get(uiWho)->sWant.uiOffer;
	return (psStep != NULL) && (psStep->uiAt == AT_Offer) && ((psStep->uiAct == TA_Go) || (psStep->uiAct == TA_Wait)) && (uiOffer != ITEM_NONE) && (mpOffers->GetPlaceInQueue(uiOffer, uiWho) != 0);
}


//////////////////////////////////////////////////////////////////////////
//
// Their place in the line behind whoever's there: straight back from it, or near by where there's no room for a line.
//
//////////////////////////////////////////////////////////////////////////
SPlace CCityBehaviour::FindInQueue(uint16 uiWho)
{
	SRoomSpot*	psSpot;
	SInt32Vec2	sFine;
	SInt32Vec2	sBack;
	SPlace		sOffer;
	SPlace		sLine;
	SPlace		sMine;
	uint32		uiOffer;
	uint32		uiSpot;
	int32		iBack;

	uiOffer = mpSteps->Get(uiWho)->sWant.uiOffer;
	sOffer = mpOffers->Get(uiOffer)->sPlace;
	uiSpot = msParts.pcHomes->GetSpotOfOffer(uiOffer);
	if (uiSpot != HOME_SPOTS_NONE)
	{
		psSpot = msParts.pcHomes->GetSpot(uiSpot);
		iBack = mpOffers->GetPlaceInQueue(uiOffer, uiWho) * QUEUE_APART;
		sBack = GetSideStep(GetOppositeSide((ECitySide)psSpot->uiFacing));
		sFine = GetPlaceFine(sOffer);
		sFine.Init(sFine.x + sBack.x * iBack, sFine.y + sBack.y * iBack);
		if ((sFine.x >= 0) && (sFine.y >= 0))
		{
			sLine = MakeCityPlace(sFine, GetPlaceStorey(sOffer));
			if ((msParts.pcWays->GetRoomAt(sLine) == msParts.pcWays->GetRoomAt(sOffer)) && mcStanding.CanStand(sLine) && mcStanding.IsFreeOfOthers(uiWho, sLine) && mcStanding.Take(uiWho, sLine))
			{
				return sLine;
			}
		}
	}
	if (mcStanding.GetMine(uiWho, &sMine) && (msParts.pcWays->GetRoomAt(sMine) == msParts.pcWays->GetRoomAt(sOffer)) && !sMine.Is(sOffer))
	{
		return sMine;			//Whoever was before them hasn't moved up yet, or there's no line.
	}
	return (mcStanding.FindFree(uiWho, sOffer, &sMine) && mcStanding.Take(uiWho, sMine)) ? sMine : sOffer;
}


//////////////////////////////////////////////////////////////////////////
//
// Where they stand while they're at what they do.  Mostly that's where it's done.  Somebody who only stands about or is with
// another has a place of their own, not where another is and not in front of what others use, and some of them go over to a wall that's near.
//
//////////////////////////////////////////////////////////////////////////
SPlace CCityBehaviour::FindStanding(uint16 uiWho)
{
	const STaskStep*	psStep;
	SDoing*				psDoing;
	SInt32Vec2			sFine;
	SInt32Vec2			sStep;
	SPlace				sPlace;
	SPlace				sMine;
	int32				iFar;
	uint8				uiSide;
	bool				bIdle;
	bool				bCompany;
	bool				bMine;

	sPlace = GetPlace(uiWho);
	psStep = mpSteps->GetStep(this, uiWho);
	psDoing = mpSteps->Get(uiWho);
	if ((GetPlaceStorey(sPlace) == CITY_PLACE_INSIDE) || (GetCreature(uiWho)->uiAge == CAG_Baby))
	{
		mcStanding.Leave(uiWho);
		return sPlace;
	}
	if ((psStep != NULL) && (psStep->uiAt == AT_Offer) && (psDoing->sWant.uiOffer != ITEM_NONE))
	{
		sPlace = IsQueuing(uiWho) ? FindInQueue(uiWho) : mpOffers->Get(psDoing->sWant.uiOffer)->sPlace;
		mcStanding.Take(uiWho, sPlace);
		return sPlace;
	}
	bIdle = (psStep != NULL) && ((psDoing->sWant.uiTask == PTA_SitAbout) || (psDoing->sWant.uiTask == CTA_Linger) || (psDoing->sWant.uiTask == PTA_Smoke));
	bIdle = bIdle && ((psStep->uiAt != AT_Found) || (psDoing->uiFound == ITEM_NONE)) && !IsAtPost(uiWho);
	bMine = mcStanding.GetMine(uiWho, &sMine);
	if (bMine && bIdle && IsLeaner(uiWho) && mcStanding.FindWall(uiWho, sMine, &uiSide, &iFar) && (iFar != 0))
	{
		sStep = GetSideStep((ECitySide)uiSide);
		sFine = GetPlaceFine(sMine);
		sFine.Init(sFine.x + sStep.x * iFar, sFine.y + sStep.y * iFar);
		sMine = MakeCityPlace(sFine, GetPlaceStorey(sMine));
		bMine = mcStanding.Take(uiWho, sMine);
	}
	if (bMine && (!bIdle || !mcStanding.IsFront(sMine)))
	{
		return sMine;
	}
	if ((bMine || mcStanding.Take(uiWho, sPlace)) && (!bIdle || !mcStanding.IsFront(sPlace)))
	{
		return sPlace;
	}
	bCompany = (psStep != NULL) && (IsVisitTask(psDoing->sWant.uiTask) || (psDoing->sWant.uiTask == PTA_PlayWith) || (psDoing->sWant.uiTask == PTA_SeeToBed)) && ((psStep->uiAt != AT_Found) || (psDoing->uiFound == ITEM_NONE));
	if ((bIdle || bCompany) && mcStanding.FindFree(uiWho, sPlace, &sMine) && mcStanding.Take(uiWho, sMine))
	{
		return sMine;
	}
	return sPlace;
}


//////////////////////////////////////////////////////////////////////////
//
// Along the streets as fine cells of walking, that it's iWalk of on foot: less if there's a bus that's sooner.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityBehaviour::GetFarByAny(uint16 uiWho, SInt32Vec2 sFrom, SInt32Vec2 sTo, int32 iWalk)
{
	int32	iTicks;

	if ((msParts.pcRoutes == NULL) || (msParts.pcRoutes->GetRides() == NULL) || (abs(sFrom.x - sTo.x) + abs(sFrom.y - sTo.y) < ROUTE_RIDE_FAR))
	{
		return iWalk;
	}
	iTicks = msParts.pcRoutes->GetRides()->GetTicks(sFrom, sTo);
	return (iTicks != INT32_MAX) ? Lesser(iWalk, iTicks * mcWalkers.Get(uiWho)->uiPace / WALK_UNITS) : iWalk;
}


//////////////////////////////////////////////////////////////////////////
//
// The same in game cells, from their home, which the paths have been measured from already.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityBehaviour::GetFarFromHome(uint16 uiWho, SInt32Vec2 sTo)
{
	return GetFarByAny(uiWho, GetHomeCell(uiWho), sTo, (int32)msParts.pcPaths->GetMeasured(sTo) * PATTERN_SIZE) / PATTERN_SIZE;
}


//////////////////////////////////////////////////////////////////////////
//
// The way to work takes longer than it's reckoned to, with the stairs, the lifts, the crossings and whoever's in the way, and
// they've been there often enough to know.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityBehaviour::GetWayToPost(uint16 uiWho)
{
	uint16	uiTravel;

	uiTravel = CPersonWorld::GetWayToPost(uiWho);
	return (uint16)Lesser(uiTravel + uiTravel / WAY_LONGER_ONE_IN + WAY_SPARE, WAY_ALLOWED_MOST);
}



//////////////////////////////////////////////////////////////////////////
//
// Minutes at the pace they walk at, reckoned and not looked for.  How long it is to where they work they know by now.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityBehaviour::GetDistance(uint16 uiWho, SPlace sFrom, SPlace sTo)
{
	CIndoorWays*	pcWays;
	SInt32Vec2		sOne;
	SInt32Vec2		sOther;
	uint16			uiDoor;
	uint16			uiPost;
	int32			iFar;		//In fine cells.
	int32			iStreets;

	if (sFrom.Is(sTo))
	{
		return 0;
	}
	pcWays = msParts.pcWays;
	if (pcWays->IsSameLot(sFrom, sTo))
	{
		iFar = pcWays->GetFar(sFrom, sTo) * WAY_LONGER_INDOORS;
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
		iFar = iFar * WAY_LONGER_INDOORS;
		if (mbFromHome)
		{
			iFar += GetFarByAny(uiWho, sOne, sOther, msParts.pcPaths->GetMeasured(sOther) * PATTERN_SIZE * WAY_WAITING);
		}
		else
		{
			uiPost = GetPerson(uiWho)->uiPost;
			iStreets = GetFarByAny(uiWho, sOne, sOther, (abs(sOne.x - sOther.x) + abs(sOne.y - sOther.y)) * PATTERN_SIZE * WAY_LONGER);
			if ((uiPost != BEHAVIOUR_NONE) && GetPost(uiPost)->sPlace.Is(sTo))
			{
				iStreets = iStreets * *mauiLonger.Get(uiWho) / WAY_AS_RECKONED;
				iFar = iFar * Greater(*mauiLonger.Get(uiWho), WAY_AS_RECKONED) / WAY_AS_RECKONED;		//It may be there that they're held up.
			}
			iFar += iStreets;
		}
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
// Out in the street by their own door, or by that of where they work if they're there.
//
//////////////////////////////////////////////////////////////////////////
SPlace CCityBehaviour::GetOutside(uint16 uiWho)
{
	SCityLot*	psLot;
	SInt32Vec2	sCell;
	uint16		uiWork;

	sCell = GetHomeCell(uiWho);
	uiWork = GetWorkArea(uiWho);
	if (uiWork != BEHAVIOUR_NONE)
	{
		psLot = msParts.pcCity->mcRecords.GetLot(msParts.pcHomes->GetArea(uiWork)->uiLot);
		sCell.Init(psLot->uiDoorX, psLot->uiDoorY);
	}
	return MakeCityPlace(SInt32Vec2(sCell.x * PATTERN_SIZE + PATTERN_SIZE / 2, sCell.y * PATTERN_SIZE + PATTERN_SIZE / 2), 0);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether somebody else is there, or is on their way to it.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::IsAnothers(uint16 uiWho, SPlace sPlace)
{
	uint16	uiOther;

	uiOther = mcStanding.GetWho(sPlace);
	return (uiOther != STANDING_NOBODY) && (uiOther != uiWho);
}


//////////////////////////////////////////////////////////////////////////
//
// Another of an area's spots that are for the same if somebody has that one.  The same one if they're all taken: then they wait
// for it.
//
//////////////////////////////////////////////////////////////////////////
uint32 CCityBehaviour::FindFreeSpot(uint16 uiWho, uint16 uiArea, uint8 uiAt, uint32 uiSpot)
{
	uint32	uiOther;

	if ((uiSpot == HOME_SPOTS_NONE) || !IsAnothers(uiWho, msParts.pcHomes->GetSpot(uiSpot)->sPlace))
	{
		return uiSpot;
	}
	for (uiOther = msParts.pcHomes->FindSpot(uiArea, uiAt); uiOther != HOME_SPOTS_NONE; uiOther = msParts.pcHomes->FindSpot(uiArea, uiAt, uiOther))
	{
		if (!IsAnothers(uiWho, msParts.pcHomes->GetSpot(uiOther)->sPlace))
		{
			return uiOther;
		}
	}
	return uiSpot;
}


//////////////////////////////////////////////////////////////////////////
//
// At the first of an area's spots that are for it and that's free, if it has one: otherwise what's there is left.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::UseSpot(uint16 uiWho, uint16 uiArea, uint8 uiAt, SStepAt* psAt)
{
	uint32	uiSpot;

	uiSpot = (uiArea != BEHAVIOUR_NONE) ? FindFreeSpot(uiWho, uiArea, uiAt, msParts.pcHomes->FindSpot(uiArea, uiAt)) : HOME_SPOTS_NONE;
	if (uiSpot != HOME_SPOTS_NONE)
	{
		psAt->sPlace = msParts.pcHomes->GetSpot(uiSpot)->sPlace;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// An area's nearest that's free, if it's nearer than *puiNearest.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::FindSeatIn(uint16 uiWho, uint16 uiArea, uint16* puiNearest, SStepAt* psAt)
{
	SRoomSpot*	psSpot;
	uint32		uiSpot;
	uint16		uiFar;

	uiSpot = (uiArea != BEHAVIOUR_NONE) ? msParts.pcHomes->FindSpot(uiArea, PAT_Seat) : HOME_SPOTS_NONE;
	for (; uiSpot != HOME_SPOTS_NONE; uiSpot = msParts.pcHomes->FindSpot(uiArea, PAT_Seat, uiSpot))
	{
		psSpot = msParts.pcHomes->GetSpot(uiSpot);
		uiFar = (uint16)(msParts.pcWays->GetFar(GetSeatSide(uiWho), psSpot->sPlace) + ((HashMix32(uiWho * 7 + uiSpot + muiNow / 90) & 7) * 3));
		if ((uiFar < *puiNearest) && mpOffers->CanTake(psSpot->uiOffer, uiWho, muiNow))
		{
			*puiNearest = uiFar;
			psAt->sPlace = psSpot->sPlace;
			psAt->uiOffer = psSpot->uiOffer;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Where they work or go to school, if it's in rooms that are gone into and they're there or about in its hours: BEHAVIOUR_NONE if not.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityBehaviour::GetWorkArea(uint16 uiWho)
{
	SPost*	psPost;

	if ((GetPerson(uiWho)->uiPost == BEHAVIOUR_NONE) || (!IsDue(uiWho, 0) && !IsDue(uiWho, EARLY_MOST)))
	{
		return BEHAVIOUR_NONE;
	}
	psPost = GetPost(GetPerson(uiWho)->uiPost);
	if ((psPost->uiWorkplace == POST_NO_WORKPLACE) || (GetDistance(uiWho, GetPlace(uiWho), psPost->sPlace) > AT_WORK_FAR))
	{
		return BEHAVIOUR_NONE;
	}
	return psPost->uiWorkplace;
}


//////////////////////////////////////////////////////////////////////////
//
// Something to see to where they work, near them unless they're on their rounds, or where they are if there's nothing.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::FindRound(uint16 uiWho, SStepAt* psAt)
{
	uint32	uiSpot;
	uint32	uiFound;
	uint32	uiChance;
	uint16	uiArea;
	uint16	uiSeen;
	bool	bRounds;

	uiArea = GetWorkArea(uiWho);
	if (uiArea == BEHAVIOUR_NONE)
	{
		return;
	}
	bRounds = mpSteps->Get(uiWho)->sWant.uiTask == PTA_Rounds;
	uiFound = HOME_SPOTS_NONE;
	uiSeen = 0;
	uiChance = HashMix32(muiSeed + uiWho * 157u + ((uint32)muiNow << 16));
	for (uiSpot = msParts.pcHomes->FindSpot(uiArea, PAT_Round); uiSpot != HOME_SPOTS_NONE; uiSpot = msParts.pcHomes->FindSpot(uiArea, PAT_Round, uiSpot))
	{
		if ((bRounds || (msParts.pcWays->GetFar(GetPlace(uiWho), msParts.pcHomes->GetSpot(uiSpot)->sPlace) <= ROUND_NEAR)) && !IsAnothers(uiWho, msParts.pcHomes->GetSpot(uiSpot)->sPlace))
		{
			uiSeen++;
			uiFound = (HashMix32(uiChance + uiSpot) % uiSeen == 0) ? uiSpot : uiFound;
		}
	}
	if (uiFound != HOME_SPOTS_NONE)
	{
		psAt->sPlace = msParts.pcHomes->GetSpot(uiFound)->sPlace;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Somewhere in the streets near where they work, that takes them down another each time.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::FindBeat(uint16 uiWho, SStepAt* psAt)
{
	SCityLot*	psLot;
	SInt32Vec2	sCell;
	uint16		uiPost;
	int32		i;

	uiPost = GetPerson(uiWho)->uiPost;
	psLot = (uiPost != BEHAVIOUR_NONE) ? msParts.pcCity->mcRecords.GetLot(GetLotOfPost(uiPost)) : NULL;
	for (i = 0; (psLot != NULL) && (i < BEAT_TRIES); i++)
	{
		sCell.x = psLot->uiDoorX + Random(-BEAT_FAR, BEAT_FAR);
		sCell.y = psLot->uiDoorY + Random(-BEAT_FAR, BEAT_FAR);
		if (msParts.pcPaths->IsWalkable(sCell.x, sCell.y))
		{
			psAt->sPlace = MakeCityPlace(SInt32Vec2(sCell.x * PATTERN_SIZE + PATTERN_SIZE / 2, sCell.y * PATTERN_SIZE + PATTERN_SIZE / 2), 0);
			return;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The nearest counter where work's to be had, if it's open when they'd be there.
//
//////////////////////////////////////////////////////////////////////////
uint32 CCityBehaviour::FindWorkOffice(uint16 uiWho)
{
	SRoomSpot*	psSpot;
	uint32		uiBest;
	uint16		uiFar;
	uint16		uiNearest;
	size		ui;

	if ((muiDay % DAYS_IN_WEEK >= 5) || (muiMinute >= WORK_OFFICE_SHUTS))
	{
		return ITEM_NONE;
	}
	uiBest = ITEM_NONE;
	uiNearest = WORK_OFFICE_FAR + 1;
	for (ui = 0; ui < msParts.pcHomes->NumOffices(); ui++)
	{
		psSpot = msParts.pcHomes->GetSpot(msParts.pcHomes->GetOffice(ui));
		uiFar = GetDistance(uiWho, GetPlace(uiWho), psSpot->sPlace);
		if (uiFar < uiNearest)
		{
			uiNearest = uiFar;
			uiBest = psSpot->uiOffer;
		}
	}
	return ((muiMinute + uiNearest >= WORK_OFFICE_OPENS) && (muiMinute + uiNearest < WORK_OFFICE_SHUTS)) ? uiBest : ITEM_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// One that nobody has, and nobody will before they've done with it: where they eat or drink out or wait for their washing,
// or at work, or at home.  Someone who finds none stands.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::FindSeat(uint16 uiWho, SStepAt* psAt)
{
	SHomeArea*	psWork;
	SWant*		psWant;
	uint16		uiNearest;
	uint16		uiWork;

	uiNearest = BEHAVIOUR_NONE;
	psWant = &mpSteps->Get(uiWho)->sWant;
	if (((psWant->uiTask == PTA_EatOut) || (psWant->uiTask == PTA_Drink)) && (psWant->uiOffer != ITEM_NONE))
	{
		FindSeatIn(uiWho, mpOffers->Get(psWant->uiOffer)->uiArea, &uiNearest, psAt);
		return true;
	}
	if (psWant->uiTask == PTA_Laundry)
	{
		uiWork = msParts.pcHomes->GetAreaAt(GetPlace(uiWho));
		if ((uiWork != BEHAVIOUR_NONE) && (msParts.pcHomes->GetArea(uiWork)->uiArea == HA_Shop))
		{
			FindSeatIn(uiWho, uiWork, &uiNearest, psAt);
			return true;
		}
	}
	uiWork = GetWorkArea(uiWho);
	if (uiWork != BEHAVIOUR_NONE)
	{
		psWork = msParts.pcHomes->GetArea(uiWork);
		FindSeatIn(uiWho, uiWork, &uiNearest, psAt);
		FindSeatIn(uiWho, psWork->uiStaff, &uiNearest, psAt);
		return true;
	}
	FindSeatIn(uiWho, GetCreature(uiWho)->uiHome, &uiNearest, psAt);
	if (uiNearest == BEHAVIOUR_NONE)
	{
		FindSeatIn(uiWho, GetHomeArea(uiWho)->uiShared, &uiNearest, psAt);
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
	SPlace		sPlace;
	uint16		uiHome;

	uiHome = GetCreature(uiWho)->uiHome;
	psArea = GetHomeArea(uiWho);
	switch (uiAt)
	{
	case PAT_Wardrobe:
		psAt->sPlace = (GetPerson(uiWho)->uiWardrobe != ITEM_NONE) ? mpItems->GetHolder(GetPerson(uiWho)->uiWardrobe)->sPlace : psAt->sPlace;
		return true;
	case PAT_Cooker:
		UseSpot(uiWho, psArea->uiShared, PAT_Cooker, psAt);
		UseSpot(uiWho, uiHome, PAT_Cooker, psAt);
		return true;
	case PAT_Larder:
	case PAT_Bin:
		UseSpot(uiWho, uiHome, PAT_Cooker, psAt);
		if (masHolders.Get(uiHome)->uiLarder != ITEM_NONE)
		{
			psAt->sPlace = mpItems->GetHolder(masHolders.Get(uiHome)->uiLarder)->sPlace;
		}
		return true;
	case CAT_Them:
		return FindBesideThem(uiWho, psAt);
	case PAT_Seat:
		return FindSeat(uiWho, psAt);
	case PAT_SeatByThem:
		FindSeatByThem(uiWho, psAt);
		return true;
	case PAT_Round:
		FindRound(uiWho, psAt);
		return true;
	case PAT_Beat:
		FindBeat(uiWho, psAt);
		return true;
	case PAT_Stroll:
		return FindStroll(uiWho, psAt);
	case PAT_Yard:
		return FindYard(uiWho, psAt);
	case PAT_Bins:
		psAt->sPlace = GetOutside(uiWho);
		UseSpot(uiWho, psArea->uiShared, PAT_Bins, psAt);
		return true;
	case PAT_Washer:
		if ((msParts.pcHomes->FindSpot(uiHome, PAT_Washer) == HOME_SPOTS_NONE) && ((psArea->uiShared == BEHAVIOUR_NONE) || (msParts.pcHomes->FindSpot(psArea->uiShared, PAT_Washer) == HOME_SPOTS_NONE)))
		{
			return FindInShop(uiWho, uiAt, psAt);
		}
		UseSpot(uiWho, psArea->uiShared, PAT_Washer, psAt);
		UseSpot(uiWho, uiHome, PAT_Washer, psAt);
		return true;
	case PAT_Goods:
	case PAT_Shop:
	case PAT_Till:
	case PAT_Locker:
		return FindInShop(uiWho, uiAt, psAt);
	case PAT_Outside:
		psAt->sPlace = GetOutside(uiWho);
		if (mcStanding.FindFree(uiWho, psAt->sPlace, &sPlace) && mcStanding.Take(uiWho, sPlace))
		{
			psAt->sPlace = sPlace;
		}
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
// Their own home, their building, and the nearest shops.  At work it's only what's there, and somewhere to eat if there's
// nowhere there.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::LookAround(uint16 uiWho, CChooser* pcChooser)
{
	SHomeArea*	psArea;
	uint16		uiWork;
	bool		bFed;

	uiWork = GetWorkArea(uiWho);
	if (uiWork != BEHAVIOUR_NONE)
	{
		psArea = msParts.pcHomes->GetArea(uiWork);
		if (psArea->uiArea == HA_Shop)
		{
			LookAtTask(pcChooser, uiWork, PTA_Toilet);
			LookAtTask(pcChooser, uiWork, PTA_EatOut);
			if (msParts.pcHomes->IsStall(uiWork))
			{
				LookByStall(uiWho, uiWork, pcChooser);
			}
		}
		else
		{
			pcChooser->LookIn(uiWork);
		}
		bFed = (psArea->uiArea == HA_Shop) && (IsOpen(uiWork, SV_Eating) || IsOpen(uiWork, SV_Stall));
		if ((psArea->uiStaff != BEHAVIOUR_NONE) && (psArea->uiStaff != uiWork))
		{
			pcChooser->LookIn(psArea->uiStaff);
			bFed = bFed || (msParts.pcHomes->FindTaskSpot(psArea->uiStaff, PTA_EatOut) != HOME_SPOTS_NONE);
		}
		if (psArea->uiShared != BEHAVIOUR_NONE)
		{
			pcChooser->LookIn(psArea->uiShared);
		}
		if (!bFed)
		{
			LookForMeal(uiWho, pcChooser);
		}
		return;
	}
	if ((mpSteps->Get(uiWho)->sWant.sReason.uiLevel == BL_Duty) && !msParts.pcWays->IsSameLot(GetPlace(uiWho), GetCreature(uiWho)->sHome))
	{
		return;	//On their way they wait until they're there, and don't go back for it.
	}
	CPersonWorld::LookAround(uiWho, pcChooser);
	psArea = GetHomeArea(uiWho);
	if (psArea->uiShared != BEHAVIOUR_NONE)
	{
		pcChooser->LookIn(psArea->uiShared);
	}
	LookAroundTown(uiWho, pcChooser);
}


//////////////////////////////////////////////////////////////////////////
//
// What it is at one shop is always the same.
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
	if (msParts.pcHomes->GetArea(psOffer->uiArea)->uiArea == HA_Staff)
	{
		return PRICE_OF_CANTEEN;
	}
	return GetServicePrice(psOffer->uiTask, psOffer->uiArea);
}


//////////////////////////////////////////////////////////////////////////
//
// Their own pod, if they sleep in one: nobody else sees into it.
//
//////////////////////////////////////////////////////////////////////////
uint32 CCityBehaviour::FindBedToRest(uint16 uiWho)
{
	SRoomSpot*	psBed;

	if (!IsHome(uiWho) || (*mauiBeds.Get(uiWho) == HOME_SPOTS_NONE) || (GetTended(uiWho) != BEHAVIOUR_NONE))
	{
		return ITEM_NONE;
	}
	psBed = msParts.pcHomes->GetSpot(*mauiBeds.Get(uiWho));
	return ((psBed->uiProp == PR_SleepingPods) && mpOffers->CanTake(psBed->uiOffer, uiWho, muiNow)) ? psBed->uiOffer : ITEM_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether somebody at their things, or about to get in above or below, has the floor before the pod that they're in.  Whoever
// only stands about doesn't keep them there.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::IsShutIn(uint16 uiWho)
{
	SPersonShown	sShown;
	SPlace			sPlace;
	SInt32Vec2		sFine;
	uint16			uiOther;
	uint16			uiTask;

	sPlace = GetPlace(uiWho);
	if (!mcWalkers.IsShown(sPlace) || !FindShown(uiWho, &sShown) || !sShown.bInside)
	{
		return false;
	}
	sFine = GetPlaceFine(sPlace);
	uiOther = mcWalkers.GetPassing()->FindStander(SInt32Vec3(sFine.x * WALK_UNITS + WALK_UNITS / 2, sFine.y * WALK_UNITS + WALK_UNITS / 2, msParts.pcWays->GetFloorHeight(sFine, GetPlaceStorey(sPlace))));
	if (uiOther == PASS_NONE)
	{
		return false;
	}
	uiTask = mpSteps->Get(uiOther)->sWant.uiTask;
	return (uiTask != PTA_SitAbout) && (uiTask != CTA_Linger);
}


//////////////////////////////////////////////////////////////////////////
//
// Work and school have a canteen and all else where they aren't gone into, and so has whoever lies in a hospital or a
// nursery, or is in a cell.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::IsServed(uint16 uiWho)
{
	SDoing*	psDoing;

	psDoing = mpSteps->Get(uiWho);
	if (((psDoing->sWant.uiTask == PTA_LieInWard) && (psDoing->uiStep >= IN_BED_STEP)) || IsLockedUp(uiWho))
	{
		return true;
	}
	return IsAtPost(uiWho) && ((GetPlaceStorey(GetPlace(uiWho)) == CITY_PLACE_INSIDE) || (GetCreature(uiWho)->uiAge == CAG_Baby));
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
	uint16				uiWork;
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
	if (IsAtPost(uiWho) && (*mauiPostSpots.Get(GetPerson(uiWho)->uiPost) != HOME_SPOTS_NONE))
	{
		return *mauiPostSpots.Get(GetPerson(uiWho)->uiPost);
	}
	uiWork = GetWorkArea(uiWho);
	if (uiWork != BEHAVIOUR_NONE)
	{
		return msParts.pcHomes->FindSpotAt(uiWork, sPlace);
	}
	uiWork = msParts.pcHomes->GetAreaAt(sPlace);
	if ((uiWork != BEHAVIOUR_NONE) && (msParts.pcHomes->GetArea(uiWork)->uiArea == HA_Shop))
	{
		return msParts.pcHomes->FindSpotAt(uiWork, sPlace);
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
// The baby that someone's seeing to or carrying at this moment, or BEHAVIOUR_NONE.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityBehaviour::GetTended(uint16 uiWho)
{
	const STaskStep*	psStep;
	SDoing*				psDoing;

	if (GetHeld(uiWho) != BEHAVIOUR_NONE)
	{
		return GetHeld(uiWho);
	}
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
	uint16		uiWho;

	psHousehold = GetHouseholdOf(uiBaby);
	for (uiWho = psHousehold->uiFirst; uiWho != BEHAVIOUR_NONE; uiWho = mpHouseholds->GetNext(uiWho))
	{
		if (GetTended(uiWho) == uiBaby)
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
	case PIT_Drink:		return TH_Drink;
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
	CItemStore*	pcItems;
	SItemShown	sItem;
	SInt32Vec2	sFine;
	SPlace		sPlace;
	uint32		uiItem;
	uint32		uiApart;

	pcItems = &mpItems;
	masLying.ReInit();
	for (uiItem = 0; uiItem < pcItems->GetItemsEnd(); uiItem++)
	{
		if (!pcItems->IsItem(uiItem) || (pcItems->GetWhere(uiItem) != IW_Lying))
		{
			continue;
		}
		sPlace = pcItems->GetPlace(uiItem);
		sItem.eThing = GetThingOf(pcItems->GetKind(uiItem), pcItems->GetState(uiItem));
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
bool CCityBehaviour::FindShown(uint16 uiWho, SPersonShown* psDest)
{
	const STaskStep*	psStep;
	SCityWalker*		psWalker;
	SRoomSpot*			psSpot;
	SInt32Vec2			sFine;
	SInt32Vec2			sApart;
	SPlace				sPlace;
	uint32				uiSpot;
	uint32				uiItem;
	uint8				uiPose;
	uint8				uiLegs;
	bool				bOn;
	bool				bAtSpot;

	psDest->psWear = GetLook(uiWho);
	psDest->bBaby = GetCreature(uiWho)->uiAge == CAG_Baby;
	psDest->uiWalked = 0;
	psDest->bRaised = false;
	psDest->bInside = false;
	psDest->bOn = false;
	psDest->uiSmoke = SK_None;
	psDest->bHeld = false;
	psDest->sHeldFrom.Init(0, 0, 0);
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
	if (ShowFighter(uiWho, psDest))
	{
		return true;
	}
	if (mcWalkers.IsSeen(uiWho))
	{
		if ((psDest->eCarried != TH_None) || (mcWalkers.IsBeside(uiWho) && IsArrestTask(mpSteps->Get(uiWho)->sWant.uiTask)))
		{
			uiPose = PERSON_POSE(uiPose & CREATURE_LEGS, PAR_Forward);
		}
		uiPose = mcWalkers.IsRunning(uiWho) ? (uint8)((uiPose & ~CREATURE_LEGS) | CPO_Running) : uiPose;
		psDest->sPlace = psWalker->sPlace;
		psDest->sPlace.z -= psWalker->sPassing.iDown;
		psDest->uiFacing = psWalker->uiFacing;
		psDest->iStorey = psWalker->iStorey;
		psDest->bRaised = mcWalkers.IsOnRide(psWalker);
		psDest->uiWalked = psWalker->uiWalked;
		psDest->bHeld = (psDest->eCarried == TH_None) && IsHandHeld(uiWho, &psDest->sHeldFrom);
		if (psDest->bHeld)
		{
			//At arm's length, or whoever's nearer would cover the hands.
			sApart.Init(psDest->sHeldFrom.x * HELD_APART / Greater(abs(psDest->sHeldFrom.x) + abs(psDest->sHeldFrom.y), 1), psDest->sHeldFrom.y * HELD_APART / Greater(abs(psDest->sHeldFrom.x) + abs(psDest->sHeldFrom.y), 1));
			psDest->sPlace.x -= sApart.x;
			psDest->sPlace.y -= sApart.y;
			psDest->sHeldFrom.x += sApart.x;
			psDest->sHeldFrom.y += sApart.y;
		}
		if (mcWalkers.IsStood(uiWho))
		{
			uiPose = (psDest->eCarried == TH_None) ? GetArguingPose(uiWho) : (uint8)PERSON_POSE(CPO_Standing, PAR_Forward);
			ShowStopped(uiWho, &uiPose, psDest);
		}
		else if (((uiPose & CREATURE_LEGS) != CPO_Walking) && ((uiPose & CREATURE_LEGS) != CPO_Dawdling) && ((uiPose & CREATURE_LEGS) != CPO_Running))
		{
			//They've begun what they'll do there, and are still on their way over to it.
			uiPose = (uint8)((uiPose & ~CREATURE_LEGS) | CPO_Walking);
		}
		psDest->ePose = GetPoseOf(uiPose);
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

	uiSpot = (psDest->bBaby && !IsAtPost(uiWho)) ? *mauiBeds.Get(uiWho) : FindSpotOf(uiWho);
	psSpot = (uiSpot != HOME_SPOTS_NONE) ? msParts.pcHomes->GetSpot(uiSpot) : NULL;
	if ((psStep != NULL) && (psStep->uiAct == TA_Go))
	{
		//Whoever's where they're to rest already is still in there.
		uiPose = ((mpSteps->Get(uiWho)->sWant.uiTask == PTA_RestInBed) && mpSteps->Get(uiWho)->sPlace.Is(sPlace)) ? PERSON_POSE(CPO_Lying, PAR_Forward) : PERSON_POSE(CPO_Standing, PAR_Down);
	}
	uiLegs = (uint8)(psDest->bBaby ? CPO_Lying : (uiPose & CREATURE_LEGS));
	bOn = (psSpot != NULL) && (((uiLegs == CPO_Sitting) && (psSpot->uiUse == SU_Sit)) || ((uiLegs == CPO_Lying) && (psSpot->uiUse == SU_Lie)) || ((psStep != NULL) && (psStep->uiAct == TA_Do) && (psSpot->uiUse == SU_In)));
	psDest->iStorey = GetPlaceStorey(sPlace);
	if (bOn)
	{
		psDest->bOn = true;
		psDest->sPlace = psSpot->sBody;
		psDest->uiFacing = psSpot->uiBodyFacing;
		psDest->ePose = psDest->bBaby ? PO_Lying : GetPoseOf(uiPose);
		psDest->bInside = psSpot->uiProp == PR_SleepingPods;
		if ((uiLegs == CPO_Sitting) && ShowTalk(uiWho, &uiPose, psDest))
		{
			psDest->ePose = GetPoseOf(uiPose);
		}
		return true;
	}
	if (uiLegs == CPO_Sitting)
	{
		uiPose = PERSON_POSE(CPO_Standing, uiPose >> PERSON_ARMS_SHIFT);	//There was nowhere to sit.
	}
	sFine = GetPlaceFine(sPlace);
	psDest->sPlace.Init(sFine.x * WALK_UNITS + WALK_UNITS / 2, sFine.y * WALK_UNITS + WALK_UNITS / 2, msParts.pcWays->GetFloorHeight(sFine, psDest->iStorey));
	if (IsQueuing(uiWho) && (msParts.pcHomes->GetSpotOfOffer(mpSteps->Get(uiWho)->sWant.uiOffer) != HOME_SPOTS_NONE))
	{
		psSpot = msParts.pcHomes->GetSpot(msParts.pcHomes->GetSpotOfOffer(mpSteps->Get(uiWho)->sWant.uiOffer));
	}
	bAtSpot = (psSpot != NULL) && (psSpot->uiUse != SU_Floor);
	psDest->uiFacing = bAtSpot ? psSpot->uiFacing : (uint8)(HashMix32(uiWho * 31u + (uint32)(sFine.y * 8191 + sFine.x)) & (CS_Max - 1));
	if (!psDest->bBaby)
	{
		ShowStanding(uiWho, psStep, bAtSpot, &uiPose, psDest);
	}
	if (!ShowTalk(uiWho, &uiPose, psDest))
	{
		FaceThem(uiWho, &psDest->uiFacing);
	}
	psDest->ePose = GetPoseOf(uiPose);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// As they're to be drawn now.  They step over to a seat or a bed from the floor before it, and off it again.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::GetShown(uint16 uiWho, SPersonShown* psDest)
{
	if (!FindShown(uiWho, psDest))
	{
		return false;
	}
	if (!psDest->bBaby && !psDest->bRaised && mcSeatSteps.Move(uiWho, (int32)muiTicks, psDest->iStorey, psDest->bOn, mcWalkers.IsSeen(uiWho) || (mcFights.FindOf(uiWho) != NULL), &psDest->sPlace, &psDest->uiFacing, &psDest->uiWalked))
	{
		psDest->ePose = GetPoseOf((uint8)PERSON_POSE(CPO_Walking, (psDest->eCarried == TH_None) ? PAR_Down : PAR_Forward));
		psDest->uiSmoke = SK_None;
		psDest->bInside = false;
		psDest->bOn = false;
	}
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
void CCityBehaviour::AppendName(CChars* pszDest, uint16 uiWho, CArrayTemplate<SReportLink>* pasLinks)
{
	size	uiStart;

	uiStart = pszDest->Length();
	pszDest->Append(GetGivenName(HashMix32(muiSeed * 131 + uiWho)))->Append(" ")->Append(GetFamilyName(HashMix32(muiSeed * 137 + *mauiNamed.Get(uiWho))));
	AddReportLink(pasLinks, pszDest, uiStart, RL_Person, uiWho);
}


//////////////////////////////////////////////////////////////////////////
//
// What the police want or hold them for.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::AppendWhatFor(CChars* pszDest, uint16 uiWho, CArrayTemplate<SReportLink>* pasLinks)
{
	SCase*	psCase;
	uint8	ui;

	for (ui = 0; ui < NumCases(); ui++)
	{
		psCase = GetCase(ui);
		if ((psCase->uiWho == uiWho) && (psCase->uiState >= CS_Sent) && (psCase->uiAgainst != BEHAVIOUR_NONE))
		{
			pszDest->Append((psCase->uiKind == CK_Theft) ? ", for robbing " : ", for hitting ");
			AppendName(pszDest, psCase->uiAgainst, pasLinks);
			return;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Such as "Mira Okafor, 34: watching television, bored".
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::Describe(CChars* pszDest, uint16 uiWho, CArrayTemplate<SReportLink>* pasLinks)
{
	static const char*	aszNeeds[CN_Num] = { "hungry", "tired", "needing the toilet", "wanting a wash", "lonely", "bored", "frightened" };
	SWant*				psWant;
	SDoing*				psDoing;

	AppendName(pszDest, uiWho, pasLinks);
	pszDest->Append(", ")->Append((int)(GetCreature(uiWho)->uiBorn / 365))->Append(": ");
	if (AppendMood(pszDest, uiWho, pasLinks))
	{
		return;
	}
	if (mpSteps->IsFree(uiWho))
	{
		pszDest->Append((GetCreature(uiWho)->uiAge != CAG_Baby) ? "doing nothing" : (IsAsleep(uiWho) ? "asleep" : "awake"));
		return;
	}
	psDoing = mpSteps->Get(uiWho);
	psWant = &psDoing->sWant;
	if (IsArrestTask(psWant->uiTask) && (psDoing->uiStep > 0) && (psWant->sReason.uiWho != BEHAVIOUR_NONE))
	{
		pszDest->Append("taking ");
		AppendName(pszDest, psWant->sReason.uiWho, pasLinks);
		pszDest->Append(" to the cells");
		AppendWhatFor(pszDest, psWant->sReason.uiWho, pasLinks);
		return;
	}
	pszDest->Append(GetTask(psWant->uiTask)->szName);
	pszDest->Append((IsGoing(uiWho) && mcWalkers.IsWalking(uiWho) && (psWant->uiTask != CTA_GoHome)) ? " (on the way there)" : "");
	AppendWaiting(pszDest, uiWho);
	AppendOnlook(pszDest, uiWho);
	AppendRoadside(pszDest, uiWho);
	if (IsTalking(uiWho) && !IsWith(uiWho, GetTalk(uiWho)->uiWith))
	{
		pszDest->Append(", talking to ");
		AppendName(pszDest, GetTalk(uiWho)->uiWith, pasLinks);
	}
	switch (psWant->sReason.uiLevel)
	{
	case BL_Reaction:
		pszDest->Append((psWant->uiTask == CTA_Leave) ? ", avoiding " : ((psWant->uiTask == PTA_BeHeld) ? ", taken in by " : ": "));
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
			if ((psWant->uiTask == PTA_Steal) && (psWant->sReason.uiWho != BEHAVIOUR_NONE))
			{
				pszDest->Append(": ");
				AppendName(pszDest, psWant->sReason.uiWho, pasLinks);
			}
		}
		return;
	case BL_Tie:
		pszDest->Append(((psWant->uiTask == PTA_SeeToBed) || IsVisitTask(psWant->uiTask)) ? ": " : (((GetInvite(uiWho)->uiTask == psWant->uiTask) || (psWant->uiTask == PTA_PlayWith)) ? ", with " : ", for "));
		break;
	default:
		return;
	}
	if (psWant->sReason.uiWho != BEHAVIOUR_NONE)
	{
		AppendName(pszDest, psWant->sReason.uiWho, pasLinks);
	}
	if ((psWant->uiTask == PTA_BeHeld) || IsArrestTask(psWant->uiTask))
	{
		AppendWhatFor(pszDest, (psWant->uiTask == PTA_BeHeld) ? uiWho : psWant->sReason.uiWho, pasLinks);
	}
}
