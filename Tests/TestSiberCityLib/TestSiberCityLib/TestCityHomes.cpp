/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela SiberCity

Codaphela SiberCity is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela SiberCity is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela SiberCity.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include <stdlib.h>
#include <string.h>
#include "BaseLib/IntegerHelper.h"
#include "BaseLib/Logger.h"
#include "ProceduralLib/PersonTasks.h"
#include "SiberCityLib/CitySimulation.h"
#include "SiberCityLib/PersonCard.h"
#include "SiberCityLib/PersonClothes.h"
#include "SiberCityLib/PersonDescription.h"
#include "SiberCityLib/PersonReport.h"
#include "SiberCityLib/ShopTables.h"
#include "StandardLib/Objects.h"
#include "SiberCityLib/ParkingPlaces.h"
#include "TestLib/Assert.h"
#include "TestCityHelpers.h"


//////////////////////////////////////////////////////////////////////////
//
// Whether something can be done in a dwelling, or in the rooms of its lot that are everybody's.
//
//////////////////////////////////////////////////////////////////////////
static bool HasTask(CCityHomes* pcHomes, SHomeArea* psArea, uint16 uiArea, uint16 uiTask)
{
	return (pcHomes->FindTaskSpot(uiArea, uiTask) != HOME_SPOTS_NONE) || ((psArea->uiShared != BEHAVIOUR_NONE) && (pcHomes->FindTaskSpot(psArea->uiShared, uiTask) != HOME_SPOTS_NONE));
}


//////////////////////////////////////////////////////////////////////////
//
// What stands in a home says what's done there, and it's got to from the floor beside it.  There's a place to sleep for
// as many as the home's for, somewhere for each of them to stand, and all but the poorest have a toilet and somewhere to
// wash.  A home that's let as one has somewhere to keep food.
//
//////////////////////////////////////////////////////////////////////////
static void TestCityHomesSpots(CCityHomes* pcHomes, CIndoorWays* pcWays)
{
	SHomeArea*	psArea;
	SRoomSpot*	psSpot;
	SInt32Vec2	sFine;
	uint32		uiSpot;
	uint16		ui;
	int32		iFar;
	int32		iBeds;
	int32		iWrongRoom;
	int32		iTooFar;
	int32		iTooFewBeds;
	int32		iNoToilet;
	int32		iNoWash;
	int32		iNoFood;
	int32		iNoFloor;
	int32		iNoShops;
	int32		iNoArea;	//Spots that are said to be in another's.

	iWrongRoom = 0;
	iTooFar = 0;
	iTooFewBeds = 0;
	iNoToilet = 0;
	iNoWash = 0;
	iNoFood = 0;
	iNoFloor = 0;
	iNoShops = 0;
	iNoArea = 0;
	AssertTrue(pcHomes->NumDwellings() > 300);
	for (ui = 0; ui < pcHomes->NumDwellings(); ui++)
	{
		psArea = pcHomes->GetArea(ui);
		iBeds = 0;
		for (uiSpot = psArea->uiFirstSpot; uiSpot < psArea->uiFirstSpot + psArea->uiSpots; uiSpot++)
		{
			psSpot = pcHomes->GetSpot(uiSpot);
			iBeds += (psSpot->uiTask == PTA_GoToBed) ? 1 : 0;
			iWrongRoom += (pcWays->GetRoomAt(psSpot->sPlace) != psSpot->uiRoom) ? 1 : 0;
			iNoArea += (pcHomes->GetAreaAt(psSpot->sPlace) != (IsSleepersKind(psArea->uiKind) ? psArea->uiShared : ui)) ? 1 : 0;
			sFine = GetPlaceFine(psSpot->sPlace);
			iFar = abs(sFine.x * WALK_UNITS + WALK_UNITS / 2 - psSpot->sBody.x) + abs(sFine.y * WALK_UNITS + WALK_UNITS / 2 - psSpot->sBody.y);
			iTooFar += (iFar > 13 * WALK_UNITS) ? 1 : 0;
		}
		iTooFewBeds += ((iBeds < psArea->uiBeds) || (psArea->uiBeds == 0)) ? 1 : 0;
		if (psArea->uiKind != HK_Shack)
		{
			iNoToilet += HasTask(pcHomes, psArea, ui, PTA_Toilet) ? 0 : 1;
			iNoWash += (HasTask(pcHomes, psArea, ui, PTA_Shower) || HasTask(pcHomes, psArea, ui, PTA_Bathe) || HasTask(pcHomes, psArea, ui, PTA_WashDressed)) ? 0 : 1;
		}
		if (!IsSleepersKind(psArea->uiKind) && (psArea->uiKind != HK_HotelRoom))
		{
			iNoFood += HasTask(pcHomes, psArea, ui, PTA_EatAtHome) ? 0 : 1;
		}
		iNoFloor += (pcHomes->FindFloorSpot(ui, 0) == HOME_SPOTS_NONE) ? 1 : 0;
		iNoShops += ((pcHomes->GetNearShop(psArea->uiLot, SV_Food, 0) == BEHAVIOUR_NONE) || (pcHomes->GetNearShop(psArea->uiLot, SV_Eating, 0) == BEHAVIOUR_NONE)) ? 1 : 0;
	}
	AssertInt(0, iWrongRoom);
	AssertInt(0, iTooFar);
	AssertInt(0, iTooFewBeds);
	AssertInt(0, iNoFloor);
	AssertInt(0, iNoShops);
	AssertInt(0, iNoArea);
	AssertTrue(iNoToilet * 50 < (int32)pcHomes->NumDwellings());
	AssertTrue(iNoWash * 50 < (int32)pcHomes->NumDwellings());
	AssertTrue(iNoFood * 50 < (int32)pcHomes->NumDwellings());
}


//////////////////////////////////////////////////////////////////////////
//
// Every spot something's done at is offered in its own area and nowhere else, and is found again from what's offered.
//
//////////////////////////////////////////////////////////////////////////
static void TestCityHomesOffers(CCityHomes* pcHomes)
{
	Ptr<COfferTable>	pOffers;
	SHomeArea*			psArea;
	SRoomSpot*			psSpot;
	SOffer*				psOffer;
	uint32				ui;
	uint16				uiArea;
	int32				iUnlike;
	int32				iNotFound;
	int32				iOffered;

	pOffers = OPMalloc<COfferTable>((uint16)10, (uint16)pcHomes->NumAreas());
	pcHomes->AddOffers(&pOffers);
	iUnlike = 0;
	iNotFound = 0;
	iOffered = 0;
	for (uiArea = 0; uiArea < pcHomes->NumAreas(); uiArea++)
	{
		psArea = pcHomes->GetArea(uiArea);
		for (ui = psArea->uiFirstSpot; ui < psArea->uiFirstSpot + psArea->uiSpots; ui++)
		{
			psSpot = pcHomes->GetSpot(ui);
			if (psSpot->uiOffer == ITEM_NONE)
			{
				iNotFound += (psSpot->uiTask != BEHAVIOUR_NONE) ? 1 : 0;
				continue;
			}
			iOffered++;
			psOffer = pOffers->Get(psSpot->uiOffer);
			iUnlike += ((psOffer->uiTask == psSpot->uiTask) && (psOffer->uiArea == uiArea) && psOffer->sPlace.Is(psSpot->sPlace)) ? 0 : 1;
			iNotFound += (pcHomes->GetSpotOfOffer(psSpot->uiOffer) == ui) ? 0 : 1;
		}
	}
	AssertInt(0, iUnlike);
	AssertInt(0, iNotFound);
	AssertInt((int32)pOffers->NumOffers(), iOffered);
	pOffers = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Homes, but for a few of them, have as many people as they've beds for and no more; whoever's a child lives with
// someone who isn't; and no more people are made than are wanted.  Of the studios for two, some are empty and many are one person's.
//
//////////////////////////////////////////////////////////////////////////
static void TestPeoplePlan(CCityHomes* pcHomes)
{
	CPeoplePlan			cPlan;
	SPlannedHousehold*	psHousehold;
	SHomeArea*			psArea;
	size				ui;
	uint8				uiMember;
	int32				iCrowded;
	int32				iAlone;
	int32				iMinders;
	int32				iYoung;
	int32				iApart;
	int32				iForTwo;
	int32				iForTwoLived;
	int32				iForTwoAlone;
	uint16				uiNext;

	cPlan.Init();
	cPlan.Make(pcHomes, 5, 60000);
	AssertTrue((cPlan.NumHouseholds() > pcHomes->NumDwellings() * 9 / 10) && (cPlan.NumHouseholds() < pcHomes->NumDwellings()));
	iCrowded = 0;
	iAlone = 0;
	iApart = 0;
	iForTwo = 0;
	iForTwoLived = 0;
	iForTwoAlone = 0;
	for (ui = 0; ui < pcHomes->NumDwellings(); ui++)
	{
		psArea = pcHomes->GetArea(ui);
		iForTwo += ((psArea->uiKind == HK_Studio) && (psArea->uiBeds == 2) && (psArea->uiCots == 0)) ? 1 : 0;
	}
	uiNext = 0;
	for (ui = 0; ui < cPlan.NumHouseholds(); ui++)
	{
		psHousehold = cPlan.GetHousehold(ui);
		psArea = pcHomes->GetArea(psHousehold->uiDwelling);
		iCrowded += ((psHousehold->uiPeople == 0) || (psHousehold->uiPeople > psArea->uiBeds + psArea->uiCots)) ? 1 : 0;
		iApart += (psHousehold->uiFirst != uiNext) ? 1 : 0;
		uiNext = (uint16)(uiNext + psHousehold->uiPeople);
		if ((psArea->uiKind == HK_Studio) && (psArea->uiBeds == 2) && (psArea->uiCots == 0))
		{
			iForTwoLived++;
			iForTwoAlone += (psHousehold->uiPeople == 1) ? 1 : 0;
		}
		iMinders = 0;
		iYoung = 0;
		for (uiMember = 0; uiMember < psHousehold->uiPeople; uiMember++)
		{
			iMinders += (cPlan.GetPerson((size)psHousehold->uiFirst + uiMember)->uiAge >= CAG_Grown) ? 1 : 0;
			iYoung += (cPlan.GetPerson((size)psHousehold->uiFirst + uiMember)->uiAge < CAG_Grown) ? 1 : 0;
		}
		iAlone += ((iMinders == 0) || ((iYoung > 0) && IsSleepersKind(psArea->uiKind))) ? 1 : 0;
	}
	AssertInt(0, iCrowded);
	AssertInt(0, iAlone);
	AssertInt(0, iApart);
	AssertSize(uiNext, cPlan.NumPeople());
	gcLogger.Info2("Studios for two: ", IntToString(iForTwo), ", ", IntToString(iForTwoLived), " of them lived in and ", IntToString(iForTwoAlone), " of those by one person", NULL);
	AssertTrue(iForTwo > 50);
	AssertTrue((iForTwoLived * 100 >= iForTwo * 65) && (iForTwoLived * 100 <= iForTwo * 92));
	AssertTrue((iForTwoAlone * 100 >= iForTwoLived * 33) && (iForTwoAlone * 100 <= iForTwoLived * 65));

	cPlan.Make(pcHomes, 5, 300);
	AssertTrue((cPlan.NumPeople() <= 300) && (cPlan.NumPeople() > 200));
	cPlan.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Each has a bed of their own or their half of one, in their own home, and what they've on is theirs.
//
//////////////////////////////////////////////////////////////////////////
static void CheckAtHome(CCityBehaviour* pcPeople, CCityHomes* pcHomes, CIndoorWays* pcWays)
{
	CArrayTemplate<uint8>	auiTaken;
	SHomeArea*				psArea;
	SPerson*				psPerson;
	SCreature*				psCreature;
	uint32					uiSpot;
	uint32					uiItem;
	uint16					uiWho;
	int32					iBeds;
	int32					iShared;
	int32					iElsewhere;
	int32					iNaked;
	int32					iNotClothes;

	InitFilled(&auiTaken, pcHomes->NumSpots(), (uint8)0);
	iShared = 0;
	iElsewhere = 0;
	iNaked = 0;
	iNotClothes = 0;
	for (uiWho = 0; uiWho < pcPeople->NumWhos(); uiWho++)
	{
		psCreature = pcPeople->GetCreature(uiWho);
		psPerson = pcPeople->GetPerson(uiWho);
		psArea = pcHomes->GetArea(psCreature->uiHome);
		iElsewhere += (pcWays->GetLotOf(psCreature->sHome) == psArea->uiLot) ? 0 : 1;
		iBeds = 0;
		for (uiSpot = psArea->uiFirstSpot; uiSpot < psArea->uiFirstSpot + psArea->uiSpots; uiSpot++)
		{
			if ((pcHomes->GetSpot(uiSpot)->uiTask == PTA_GoToBed) && (pcPeople->GetBed(uiWho) == uiSpot))
			{
				iBeds++;
				iShared += *auiTaken.Get(uiSpot);
				*auiTaken.Get(uiSpot) = 1;
			}
		}
		if (psCreature->uiAge == CAG_Baby)
		{
			continue;
		}
		iElsewhere += (iBeds == 1) ? 0 : 1;
		iNaked += (pcPeople->GetItems()->GetHolder(psPerson->uiWardrobe)->uiItems + pcPeople->GetItems()->GetHolder(psPerson->uiWorn)->uiItems >= 9) ? 0 : 1;
		for (uiItem = pcPeople->GetItems()->GetFirstHeld(psPerson->uiWorn); uiItem != ITEM_NONE; uiItem = pcPeople->GetItems()->GetNext(uiItem))
		{
			iNotClothes += (GetClothesSlot(pcPeople->GetItems()->GetKind(uiItem)) != PS_Max) ? 0 : 1;
		}
	}
	AssertInt(0, iShared);
	AssertInt(0, iElsewhere);
	AssertInt(0, iNaked);
	AssertInt(0, iNotClothes);
	auiTaken.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static void CheckTraits(SCreature* psCreature, SPerson* psPerson, const char* szExpected)
{
	CPersonCard	cCard;
	CChars		szTraits;
	int32		i;

	cCard.Init();
	cCard.FindTraits(psCreature, psPerson);
	szTraits.Init();
	for (i = 0; i < cCard.iTraits; i++)
	{
		szTraits.Append((i == 0) ? "" : ", ")->Append(cCard.apszTraits[i]);
	}
	AssertString(szExpected, szTraits.Text());
	szTraits.Kill();
	cCard.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// What someone is said to be like.
//
//////////////////////////////////////////////////////////////////////////
static void TestPersonTraits(void)
{
	SCreature	sCreature;
	SPerson		sPerson;

	sCreature.Init(0);
	sPerson.Init();
	CheckTraits(&sCreature, &sPerson, "");

	sCreature.uiScales = SetScaleSide(0, CSC_Bold, SS_First);
	CheckTraits(&sCreature, &sPerson, "Bold");

	sPerson.uiScales = SetScaleSide(0, PSC_Tidy, SS_First);
	sCreature.iHours = NIGHT_OWL;
	CheckTraits(&sCreature, &sPerson, "Bold, Tidy, Night owl");

	sCreature.uiScales = SetScaleSide(sCreature.uiScales, CSC_Bold, SS_Second);
	sCreature.iHours = -NIGHT_OWL / 2;
	sPerson.uiHabits = HABIT_SMOKES | HABIT_GAMBLES;
	CheckTraits(&sCreature, &sPerson, "Timid, Tidy, Up early, Smokes, Gambles");
}


//////////////////////////////////////////////////////////////////////////
//
// Someone has the same name every time their city's made.
//
//////////////////////////////////////////////////////////////////////////
static void TestPersonName(CCityBehaviour* pcPeople, uint16 uiWho, const char* szExpected)
{
	CChars	szName;

	szName.Init();
	AppendPersonName(&szName, pcPeople, uiWho);
	AssertString(szExpected, szName.Text());
	szName.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static bool IsLinked(CCardText* pcText, uint16 uiWho)
{
	size	ui;

	for (ui = 0; ui < pcText->asLinks.NumElements(); ui++)
	{
		if ((pcText->asLinks.Get(ui)->uiLink == RL_Person) && (pcText->asLinks.Get(ui)->uiWho == uiWho))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// The first is whoever the report's of, and none begins before the one that it follows has ended.  A person's is their name, and leads
// to where they are.  Everyone who lives with them is linked, as is whoever's been told the code of their door, and their home and work are
// where they are.
//
//////////////////////////////////////////////////////////////////////////
static void TestReportLinks(CCityBehaviour* pcPeople, CIndoorWays* pcWays)
{
	CCardText		cText;
	SReportLink*	psLink;
	SHousehold*		psHousehold;
	CDoorCodes*		pcCodes;
	CChars			szName;
	uint16			uiWho;
	uint16			uiOther;
	size			uiEnd;
	size			ui;
	int32			aiLinks[RL_Max];
	int32			iWrong;

	pcCodes = pcPeople->GetCodes();
	for (uiWho = 0; uiWho < pcPeople->NumWhos(); uiWho += 7)
	{
		cText.Init();
		AppendPersonReport(&cText, pcPeople, uiWho);
		AssertInt(uiWho, cText.asLinks.Get(0)->uiWho);
		AssertInt(0, cText.asLinks.Get(0)->uiStart);

		memset(aiLinks, 0, sizeof(aiLinks));
		iWrong = 0;
		uiEnd = 0;
		psHousehold = pcPeople->GetHouseholdOf(uiWho);
		for (ui = 0; ui < cText.asLinks.NumElements(); ui++)
		{
			psLink = cText.asLinks.Get(ui);
			aiLinks[psLink->uiLink]++;
			iWrong += ((psLink->uiStart < uiEnd) || (psLink->uiLength == 0)) ? 1 : 0;
			uiEnd = (size)psLink->uiStart + psLink->uiLength;
			if (psLink->uiLink == RL_Person)
			{
				szName.Init();
				AppendPersonName(&szName, pcPeople, psLink->uiWho);
				iWrong += ((szName.Length() == psLink->uiLength) && (strncmp(cText.szText.Text() + psLink->uiStart, szName.Text(), szName.Length()) == 0)) ? 0 : 1;
				iWrong += GetReportLinkPlace(pcPeople, psLink).Is(pcPeople->GetPlace(psLink->uiWho)) ? 0 : 1;
				szName.Kill();
			}
			else if (psLink->uiLink == RL_Home)
			{
				iWrong += (pcWays->GetLotOf(GetReportLinkPlace(pcPeople, psLink)) == pcPeople->GetParts()->pcHomes->GetArea(psHousehold->uiDwelling)->uiLot) ? 0 : 1;
			}
			else
			{
				iWrong += GetReportLinkPlace(pcPeople, psLink).Is(pcPeople->GetWork()->Get(pcPeople->GetPerson(uiWho)->uiPost)->sPlace) ? 0 : 1;
			}
		}
		iWrong += (uiEnd > cText.szText.Length()) ? 1 : 0;
		for (uiOther = psHousehold->uiFirst; uiOther != BEHAVIOUR_NONE; uiOther = pcPeople->GetHouseholds()->GetNext(uiOther))
		{
			iWrong += IsLinked(&cText, uiOther) ? 0 : 1;
		}
		for (ui = 0; (psHousehold->uiDwelling != BEHAVIOUR_NONE) && (ui < pcCodes->NumTold()); ui++)
		{
			iWrong += ((pcCodes->GetTold(ui)->uiUnit == pcPeople->GetParts()->pcHomes->GetArea(psHousehold->uiDwelling)->uiHome) && !IsLinked(&cText, pcCodes->GetTold(ui)->uiWho)) ? 1 : 0;
		}
		AssertInt(0, iWrong);
		AssertBool(psHousehold->uiDwelling != BEHAVIOUR_NONE, aiLinks[RL_Home] > 0);
		AssertTrue((aiLinks[RL_Post] > 0) == ((pcPeople->GetPerson(uiWho)->uiPost != BEHAVIOUR_NONE) && (pcPeople->GetGangs()->GetOf(uiWho) == GANG_NONE)));
		cText.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Those going somewhere else in the building they're in, whom nobody was watching, and how many are out of sight in one on
// their way somewhere further, though there's a way through it to be seen on.
//
//////////////////////////////////////////////////////////////////////////
static int32 CountUnseenWalks(CCityBehaviour* pcPeople, CIndoorWays* pcWays, CArrayTemplate<uint16>* pauiWho)
{
	CArrayTemplate<SIndoorStep>	asWay;
	const STaskStep*			psStep;
	SCityWalker*				psWalker;
	SRouteLeg*					psLeg;
	SDoing*						psDoing;
	uint16						uiWho;
	int32						iHidden;

	asWay.Init();
	pauiWho->ReInit();
	iHidden = 0;
	for (uiWho = 0; uiWho < pcPeople->NumWhos(); uiWho++)
	{
		psWalker = pcPeople->GetWalkers()->Get(uiWho);
		psDoing = pcPeople->GetSteps()->Get(uiWho);
		psStep = pcPeople->GetSteps()->GetStep(uiWho);
		if (psWalker->uiLeg == WK_Hidden)
		{
			psLeg = psWalker->asRoute.Get(psWalker->uiRoute);
			iHidden += ((psLeg->uiKind == RL_Indoors) && pcWays->FindWay(&asWay, psLeg->sFrom, psLeg->sTo)) ? 1 : 0;
		}
		else if ((psWalker->uiLeg == WK_None) && (psStep != NULL) && (psStep->uiAct == TA_Go) && ((psDoing->uiFlags & DOING_ARRIVED) == 0) && !pcPeople->GetPlace(uiWho).Is(psDoing->sPlace))
		{
			pauiWho->Add(&uiWho);
		}
	}
	asWay.Kill();
	return iHidden;
}


//////////////////////////////////////////////////////////////////////////
//
// Somewhere that comes to be watched has those who were on their way through it already walking, as far on as they'd be,
// and none who'll be there without having been seen to come.
//
//////////////////////////////////////////////////////////////////////////
static void TestWalksPickedUp(CCity* pcCity)
{
	Ptr<CCitySimulation>	pSimulation;
	CCityBehaviour*			pcPeople;
	CArrayTemplate<uint16>	auiGoing;
	CArrayTemplate<uint16>	auiLeft;
	SCityWalker*			psWalker;
	SPersonShown			sShown;
	SInt32Vec2				sMiddle;
	uint16					uiWho;
	size					ui;
	int32					i;
	int32					iHidden;
	int32					iOnTheirWay;

	auiGoing.Init();
	auiLeft.Init();
	pSimulation = OPMalloc<CCitySimulation>(pcCity, 18 * 60, 1500, 0);
	pcPeople = pSimulation->GetBehaviour();
	iHidden = 0;
	for (i = 0; (i < 1200) && ((iHidden == 0) || (auiGoing.NumElements() < 5)); i++)
	{
		pSimulation->Tick();
		iHidden = CountUnseenWalks(pcPeople, pSimulation->GetWays(), &auiGoing);
	}
	AssertTrue(iHidden > 0);
	AssertTrue(auiGoing.NumElements() >= 5);

	sMiddle.Init(0, 0);
	pcPeople->SetShown(sMiddle, 10000);
	AssertInt(0, CountUnseenWalks(pcPeople, pSimulation->GetWays(), &auiLeft));
	AssertSize(0, auiLeft.NumElements());
	iOnTheirWay = 0;
	for (ui = 0; ui < auiGoing.NumElements(); ui++)
	{
		uiWho = *auiGoing.Get(ui);
		psWalker = pcPeople->GetWalkers()->Get(uiWho);
		AssertTrue(pcPeople->GetWalkers()->IsWalking(uiWho));
		AssertTrue(pcPeople->GetPeopleShown()->GetShown(uiWho, &sShown) || (psWalker->iHidden > 0) || psWalker->bUnseen || (psWalker->uiRoute >= psWalker->asRoute.NumElements()));	//In a lift, or just there.
		iOnTheirWay += (psWalker->uiWalked > 0) ? 1 : 0;
	}
	AssertTrue(iOnTheirWay > 0);

	//They get there.
	for (i = 0; i < 1200; i++)
	{
		pSimulation->Tick();
	}
	CheckAtHome(pcPeople, pSimulation->GetHomes(), pSimulation->GetWays());
	pSimulation = NULL;
	auiLeft.Kill();
	auiGoing.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Most homes have a bin, and whoever puts something in it stands in front of it, and not before the fridge.
//
//////////////////////////////////////////////////////////////////////////
static void TestHomeBins(CCity* pcCity)
{
	Ptr<CCitySimulation>	pSimulation;
	CCityBehaviour*			pcPeople;
	CCityHomes*				pcHomes;
	SStepAt					sAt;
	uint32					uiSpot;
	uint16					uiWho;
	int32					iHome;
	int32					iBins;
	int32					iElsewhere;

	pSimulation = OPMalloc<CCitySimulation>(pcCity, 12 * 60, 2000, 0);
	pcPeople = pSimulation->GetBehaviour();
	pcHomes = pSimulation->GetHomes();
	iHome = 0;
	iBins = 0;
	iElsewhere = 0;
	for (uiWho = 0; uiWho < pcPeople->NumWhos(); uiWho++)
	{
		if ((pcPeople->GetCreature(uiWho)->uiHome == BEHAVIOUR_NONE) || pcPeople->GetRounds()->HasLost(uiWho))
		{
			continue;
		}
		iHome++;
		uiSpot = pcHomes->FindSpot(pcPeople->GetCreature(uiWho)->uiHome, PAT_Bin);
		if (uiSpot != HOME_SPOTS_NONE)
		{
			iBins++;
			sAt.sPlace = pcPeople->GetPlace(uiWho);
			pcPeople->GetSpots()->FindAt(uiWho, PAT_Bin, NULL, &sAt);
			while ((uiSpot != HOME_SPOTS_NONE) && !pcHomes->GetSpot(uiSpot)->sPlace.Is(sAt.sPlace))
			{
				uiSpot = pcHomes->FindSpot(pcPeople->GetCreature(uiWho)->uiHome, PAT_Bin, uiSpot);
			}
			iElsewhere += (uiSpot != HOME_SPOTS_NONE) ? 0 : 1;
		}
	}
	gcLogger.Info2("Of ", IntToString(iHome), " who live somewhere ", IntToString(iBins), " have a bin of their own", NULL);
	AssertTrue(iBins * 5 > iHome * 2);
	AssertInt(0, iElsewhere);
	pSimulation = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever's at home is seen there, there's something to say of each of them, and at night they're in bed.
//
//////////////////////////////////////////////////////////////////////////
static void TestCityBehaviourAtHome(CCity* pcCity)
{
	Ptr<CCitySimulation>	pSimulation;
	CCityBehaviour*			pcPeople;
	CCardText				cText;
	uint16					uiPost;
	uint16					uiWho;
	int32					i;
	int32					iShown;
	int32					iTried;
	int32					iHeld;
	int32					iInside;
	int32					iAbed;
	SPersonShown			sShown;

	pSimulation = OPMalloc<CCitySimulation>(pcCity, 19 * 60, 1500, 0);
	pcPeople = pSimulation->GetBehaviour();
	CheckAtHome(pcPeople, pSimulation->GetHomes(), pSimulation->GetWays());

	//Those at home can be seen there, but for babies who are held and are seen with whoever holds them.  And each has
	//something to be said of them.
	iShown = 0;
	iHeld = 0;
	iTried = 0;
	for (uiWho = 0; uiWho < pcPeople->NumWhos(); uiWho++)
	{
		if (!pcPeople->GetWalkers()->IsWalking(uiWho) && pcPeople->IsHome(uiWho))
		{
			iTried++;
			iHeld += pcPeople->IsHeld(uiWho) ? 1 : 0;
			iShown += pcPeople->GetPeopleShown()->GetShown(uiWho, &sShown) ? 1 : 0;
		}
	}
	gcLogger.Info2(IntToString(iTried), " of ", IntToString((int32)pcPeople->NumWhos()), " at home and not walking", NULL);
	AssertTrue(iTried > (int32)pcPeople->NumWhos() / 5);
	AssertInt(iTried, iShown + iHeld);
	for (uiWho = 0; uiWho < pcPeople->NumWhos(); uiWho += 50)
	{
		cText.Init();
		AppendPersonReport(&cText, pcPeople, uiWho);
		AssertTrue(cText.szText.Occurrences('\n') >= 3);
		AssertTrue(cText.szText.Contains("\nLives outside the city") || cText.szText.Contains(GetHomePhrase(pcPeople->GetHomeArea(uiWho)->uiKind)));
		AssertTrue(cText.szText.Contains(" in money, "));
		uiPost = pcPeople->GetPerson(uiWho)->uiPost;
		AssertTrue((uiPost == BEHAVIOUR_NONE) || !cText.szText.Contains(" in the street\n") || (pcPeople->GetWork()->Get(uiPost)->uiWorkplace == POST_NO_WORKPLACE) || pSimulation->GetHomes()->IsStall(pcPeople->GetWork()->Get(uiPost)->uiWorkplace) || (pcPeople->GetLotOfPost(uiPost) == CITY_NONE));
		cText.Kill();
	}
	TestReportLinks(pcPeople, pSimulation->GetWays());
	TestPersonName(pcPeople, 0, "Lee Phiri");
	TestPersonName(pcPeople, 1, "Quinn Phiri");
	TestPersonName(pcPeople, 300, "Robin Jovanovic");
	for (i = 0; i < 200; i++)
	{
		pSimulation->Tick();
	}
	CheckAtHome(pcPeople, pSimulation->GetHomes(), pSimulation->GetWays());

	//At night those who sleep in pods aren't seen, and those in beds are.
	pSimulation = OPMalloc<CCitySimulation>(pcCity, 2 * 60, 1500, 0);
	pcPeople = pSimulation->GetBehaviour();
	iInside = 0;
	iAbed = 0;
	for (uiWho = 0; uiWho < pcPeople->NumWhos(); uiWho++)
	{
		if (pcPeople->GetPeopleShown()->GetShown(uiWho, &sShown))
		{
			if (sShown.bInside && (pcPeople->GetSpot(pcPeople->GetSpots()->FindOf(uiWho))->uiProp == PR_AlleyToilet))
			{
				continue;	//Up in the night.
			}
			AssertTrue(!sShown.bInside || (sShown.ePose == PO_Lying));
			iInside += sShown.bInside ? 1 : 0;
			iAbed += (!sShown.bInside && (sShown.ePose == PO_Lying)) ? 1 : 0;
		}
	}
	AssertTrue(iInside > 0);
	AssertTrue(iAbed > 0);
	pSimulation = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// How far it is to everywhere is one more than to the nearest of the game
// cells round it that can be stepped from, and nothing can be stepped to
// from what's reached that isn't.
//
//////////////////////////////////////////////////////////////////////////
void TestMeasured(CFootPaths* pcPaths, CIndoorWays* pcWays, int32 iWidth, int32 iDepth)
{
	SInt32Vec2	sFrom;
	SInt32Vec2	sStep;
	uint16		uiFar;
	uint16		uiBeside;
	uint16		uiNearest;
	uint16		uiDoor;
	int32		iWrong;
	int32		iReached;
	int32		iSide;
	int32		x;
	int32		y;

	for (uiDoor = 0; uiDoor < 40; uiDoor += 8)
	{
		sFrom = pcWays->GetDoors()->Get(uiDoor)->sOutside;
		AssertTrue(pcPaths->IsWalkable(sFrom.x, sFrom.y));
		pcPaths->GetMeasures()->Measure(sFrom);
		AssertInt(0, pcPaths->GetMeasures()->GetMeasured(sFrom));
		iWrong = 0;
		iReached = 0;
		for (y = 0; y < iDepth; y++)
		{
			for (x = 0; x < iWidth; x++)
			{
				uiFar = pcPaths->GetMeasures()->GetMeasured(SInt32Vec2(x, y));
				if (!pcPaths->IsWalkable(x, y))
				{
					iWrong += (uiFar != FOOT_FAR_NONE) ? 1 : 0;
					continue;
				}
				uiNearest = FOOT_FAR_NONE;
				for (iSide = 0; iSide < CS_Max; iSide++)
				{
					sStep = GetSideStep((ECitySide)iSide);
					uiBeside = pcPaths->GetMeasures()->GetMeasured(SInt32Vec2(x + sStep.x, y + sStep.y));
					if ((uiBeside < uiNearest) && pcPaths->CanStep(x + sStep.x, y + sStep.y, x, y))
					{
						uiNearest = uiBeside;
					}
				}
				iReached += (uiFar != FOOT_FAR_NONE) ? 1 : 0;
				if ((x != sFrom.x) || (y != sFrom.y))
				{
					iWrong += (uiFar != ((uiNearest == FOOT_FAR_NONE) ? FOOT_FAR_NONE : uiNearest + 1)) ? 1 : 0;
				}
			}
		}
		AssertInt(0, iWrong);
		AssertTrue(iReached > 50);
	}

	//Nowhere's reached from where nobody can walk.
	pcPaths->GetMeasures()->Measure(SInt32Vec2(-1, 0));
	AssertInt(FOOT_FAR_NONE, pcPaths->GetMeasures()->GetMeasured(sFrom));
}


//////////////////////////////////////////////////////////////////////////
//
// How far everywhere is from each of a list is the same as from that one by itself, where some are in it twice, some can't be
// walked from and there are more than are kept.
//
//////////////////////////////////////////////////////////////////////////
void TestMeasuredTogether(CCity* pcCity)
{
	CFootPaths					cTogether;
	CFootPaths					cAlone;
	CArrayTemplate<SInt32Vec2>	asFrom;
	SInt32Vec2					sCell;
	size						ui;
	int32						iWidth;
	int32						iCells;
	int32						iWrong;
	int32						iReached;
	int32						i;

	InitTestPaths(&cTogether, pcCity);
	InitTestPaths(&cAlone, pcCity);
	iWidth = pcCity->GetGrid()->GetWidth();
	iCells = iWidth * pcCity->GetGrid()->GetDepth();
	asFrom.Init();
	for (i = 0; i < FOOT_MEASURES * 5; i++)
	{
		sCell.Init((i / 2 * 211) % iCells % iWidth, (i / 2 * 211) % iCells / iWidth);
		asFrom.Add(&sCell);
	}
	iWrong = 0;
	iReached = 0;
	for (ui = 0; ui < asFrom.NumElements(); ui++)
	{
		cTogether.GetMeasures()->Measure(&asFrom, ui);
		cAlone.GetMeasures()->Measure(*asFrom.Get(ui));
		for (i = (int32)(ui % 7); i < iCells; i += 7)
		{
			sCell.Init(i % iWidth, i / iWidth);
			iWrong += (cTogether.GetMeasures()->GetMeasured(sCell) != cAlone.GetMeasures()->GetMeasured(sCell)) ? 1 : 0;
			iReached += (cTogether.GetMeasures()->GetMeasured(sCell) != FOOT_FAR_NONE) ? 1 : 0;
		}
	}
	AssertInt(0, iWrong);
	AssertTrue(iReached > 10000);

	//One that was measured long ago isn't kept, and is the same again.
	cTogether.GetMeasures()->Measure(*asFrom.Get(0));
	cAlone.GetMeasures()->Measure(*asFrom.Get(0));
	for (i = 0; i < iCells; i++)
	{
		sCell.Init(i % iWidth, i / iWidth);
		iWrong += (cTogether.GetMeasures()->GetMeasured(sCell) != cAlone.GetMeasures()->GetMeasured(sCell)) ? 1 : 0;
	}
	AssertInt(0, iWrong);
	asFrom.Kill();
	cAlone.Kill();
	cTogether.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a scooter may stand on the pavement there or beside it, which is walked round though there's nothing (TestScooterBays).
//
//////////////////////////////////////////////////////////////////////////
static bool IsByScooterBay(CCity* pcCity, int32 x, int32 y)
{
	SParkingPlace*	psPlace;
	size			ui;

	for (ui = 0; ui < pcCity->GetGrid()->GetParking()->NumElements(); ui++)
	{
		psPlace = pcCity->GetGrid()->GetParking()->Get(ui);
		if (IsInScooterBay(pcCity->GetLayout(), psPlace) && (abs(psPlace->uiX - x) + abs(psPlace->uiY - y) <= 1))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether anything's in the way of somebody whose feet are at iSurface, asked of every fine cell by itself.
//
//////////////////////////////////////////////////////////////////////////
static bool IsAnySolid(CCityGrid* pcGrid, SInt32Vec2 sFine, int32 iSurface)
{
	SInt32Vec2	sStep;
	bool		bSolid;
	int32		iSide;
	int32		z;

	bSolid = false;
	for (z = (iSurface + WALK_UNITS / 2) / WALK_UNITS + 1; z < (iSurface + WALK_UNITS / 2) / WALK_UNITS + PERSON_HEIGHT; z++)
	{
		bSolid = bSolid || IsFineKindSolid(pcGrid->GetKind(sFine.x, sFine.y, z));
		for (iSide = 0; iSide < CS_Max; iSide++)
		{
			sStep = GetSideStep((ECitySide)iSide);
			bSolid = bSolid || IsFineKindSolid(pcGrid->GetKind(sFine.x + sStep.x, sFine.y + sStep.y, z));
		}
	}
	return bSolid;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether somebody whose feet are that high, in WALK_UNITS, would be in a pond and not on the bridge over it.
//
//////////////////////////////////////////////////////////////////////////
static bool IsInWater(CCityGrid* pcGrid, SInt32Vec2 sFine, int32 iSurface)
{
	int32	iWater;

	iWater = pcGrid->GetGroundHeight(sFine.x / PATTERN_SIZE, sFine.y / PATTERN_SIZE) + 1;
	return (pcGrid->GetKind(sFine.x, sFine.y, iWater) == FK_Water) && (iSurface == iWater * WALK_UNITS);
}


//What the ground's like, looked at again each time.
class CTestRoom : public CFootRoom
{
public:
	int32	LookAtSurface(int32 x, int32 y) { return FindSurface(x, y); }
	bool	LookAtClear(int32 x, int32 y) { return IsClear(x, y); }
};


//////////////////////////////////////////////////////////////////////////
//
// What's kept of how high the ground is and where there's room to stand, on
// the streets or in the road, is what's there, the first time it's asked for
// and after.
//
//////////////////////////////////////////////////////////////////////////
void TestGroundKept(CCity* pcCity)
{
	CFootPaths	cPaths;
	CTestRoom	cRoom;
	SInt32Vec2	sFine;
	SInt32Vec3	sSpot;
	int32		iWrong;
	int32		iVaried;
	int32		iBlocked;
	int32		iRoad;
	int32		iHigh;
	int32		iTimes;
	int32		x;
	int32		y;
	int32		i;
	bool		bVaried;

	InitTestPaths(&cPaths, pcCity);
	cRoom.Init(&cPaths);
	cRoom.Make();
	iWrong = 0;
	iVaried = 0;
	iBlocked = 0;
	iRoad = 0;
	for (iTimes = 0; iTimes < 2; iTimes++)
	{
		for (y = 0; y < pcCity->GetGrid()->GetDepth(); y += 3)
		{
			for (x = y % 2; x < pcCity->GetGrid()->GetWidth(); x += 2)
			{
				bVaried = false;
				iHigh = cRoom.LookAtSurface(x * PATTERN_SIZE, y * PATTERN_SIZE);
				for (i = 0; i < PATTERN_SIZE * PATTERN_SIZE; i++)
				{
					sFine.Init(x * PATTERN_SIZE + i % PATTERN_SIZE, y * PATTERN_SIZE + i / PATTERN_SIZE);
					iWrong += (cPaths.GetRoom()->GetSurface(sFine.x, sFine.y) != cRoom.LookAtSurface(sFine.x, sFine.y)) ? 1 : 0;
					iWrong += (cPaths.GetRoom()->CanStand(sFine) != (cPaths.IsWalkable(x, y) && cRoom.LookAtClear(sFine.x, sFine.y))) ? 1 : 0;
					iWrong += (cPaths.GetRoom()->CanStandInRoad(sFine) != (cPaths.GetRoom()->IsRoad(x, y) && cRoom.LookAtClear(sFine.x, sFine.y))) ? 1 : 0;
					iWrong += ((cRoom.LookAtClear(sFine.x, sFine.y) == (IsAnySolid(pcCity->GetGrid(), sFine, cRoom.LookAtSurface(sFine.x, sFine.y)) || IsInWater(pcCity->GetGrid(), sFine, cRoom.LookAtSurface(sFine.x, sFine.y)))) && !IsByScooterBay(pcCity, x, y)) ? 1 : 0;
					iRoad += (cPaths.GetRoom()->IsRoad(x, y) && !cPaths.GetRoom()->CanStandInRoad(sFine)) ? 1 : 0;
					bVaried = bVaried || (cRoom.LookAtSurface(sFine.x, sFine.y) != iHigh);
					iBlocked += (cPaths.IsWalkable(x, y) && !cPaths.GetRoom()->CanStand(sFine)) ? 1 : 0;
				}
				iVaried += bVaried ? 1 : 0;
				if (cPaths.IsWalkable(x, y))
				{
					sSpot = cPaths.GetRoom()->GetSpot(SInt32Vec2(x, y), SInt32Vec2(3, 5));
					iWrong += (sSpot.z != cRoom.LookAtSurface(sSpot.x / WALK_UNITS, sSpot.y / WALK_UNITS)) ? 1 : 0;
				}
			}
		}
	}
	AssertInt(0, iWrong);
	AssertTrue(iVaried > 20);
	AssertTrue(iBlocked > 100);
	AssertTrue(iRoad > 100);
	cRoom.Kill();
	cPaths.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Where each task's done in each area is the first of its spots for it, and the rest are gone on to from there in turn.
//
//////////////////////////////////////////////////////////////////////////
void TestTaskSpots(CCityHomes* pcHomes)
{
	SHomeArea*	psArea;
	uint32		uiSpot;
	uint32		uiFirst;
	uint32		uiNext;
	uint16		uiTask;
	size		ui;
	int32		iWrong;
	int32		iFound;
	int32		iAfter;

	iWrong = 0;
	iFound = 0;
	iAfter = 0;
	for (ui = 0; ui < pcHomes->NumAreas(); ui++)
	{
		psArea = pcHomes->GetArea(ui);
		for (uiTask = 0; uiTask < 256; uiTask++)
		{
			uiFirst = HOME_SPOTS_NONE;
			for (uiSpot = psArea->uiFirstSpot; (uiFirst == HOME_SPOTS_NONE) && (uiSpot < psArea->uiFirstSpot + psArea->uiSpots); uiSpot++)
			{
				uiFirst = (pcHomes->GetSpot(uiSpot)->uiTask == uiTask) ? uiSpot : uiFirst;
			}
			iWrong += (pcHomes->FindTaskSpot((uint16)ui, uiTask) != uiFirst) ? 1 : 0;
			uiNext = uiFirst;
			for (uiSpot = uiFirst; (uiFirst != HOME_SPOTS_NONE) && (uiSpot < psArea->uiFirstSpot + psArea->uiSpots); uiSpot++)
			{
				if (pcHomes->GetSpot(uiSpot)->uiTask == uiTask)
				{
					iWrong += (uiNext != uiSpot) ? 1 : 0;
					uiNext = pcHomes->FindTaskSpot((uint16)ui, uiTask, uiSpot);
					iAfter += (uiNext != HOME_SPOTS_NONE) ? 1 : 0;
				}
			}
			iWrong += (uiNext != HOME_SPOTS_NONE) ? 1 : 0;
			iFound += (uiFirst != HOME_SPOTS_NONE) ? 1 : 0;
		}
	}
	AssertInt(0, iWrong);
	AssertTrue(iFound > 1000);
	AssertTrue(iAfter > 100);

	iWrong = 0;
	for (uiSpot = 0; uiSpot < (uint32)pcHomes->NumSpots(); uiSpot++)
	{
		iWrong += (pcHomes->GetService(uiSpot) != GetServiceOf(pcHomes->GetSpot(uiSpot)->uiTask)) ? 1 : 0;
	}
	AssertInt(0, iWrong);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void TestCityHomes(void)
{
	STestCity	sCity;

	BeginTests();
	ObjectsInit();

	InitTestCity(&sCity, 5, 192, 160);		//It has pods.

	TestMeasured(&sCity.cPaths, &sCity.cWays, 192, 160);
	TestGroundKept(&sCity.cCity);
	TestMeasuredTogether(&sCity.cCity);
	TestTaskSpots(&sCity.cHomes);
	TestCityHomesSpots(&sCity.cHomes, &sCity.cWays);
	TestCityHomesOffers(&sCity.cHomes);
	TestPeoplePlan(&sCity.cHomes);
	TestPersonTraits();
	TestCityBehaviourAtHome(&sCity.cCity);
	TestHomeBins(&sCity.cCity);
	TestWalksPickedUp(&sCity.cCity);

	KillTestCity(&sCity);
	ObjectsKill(false);
	TestStatistics();
}
