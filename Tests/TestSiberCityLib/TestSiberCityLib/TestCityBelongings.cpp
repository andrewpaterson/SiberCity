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
#include <string.h>
#include "BaseLib/Logger.h"
#include "BaseLib/StringHelper.h"
#include "StandardLib/Objects.h"
#include "SiberCityLib/BelongingsCard.h"
#include "SiberCityLib/Carriers.h"
#include "SiberCityLib/CityMaker.h"
#include "SiberCityLib/FoundingVehicles.h"
#include "SiberCityLib/ParkingPlaces.h"
#include "SiberCityLib/SubjectCard.h"
#include "TestCityHelpers.h"


#define BELONGINGS_PEOPLE	1200
#define BELONGINGS_FROM		(8 * 60)
#define BELONGINGS_DAYS		4
#define BELONGINGS_CHORES	240		//Minutes.
#define BELONGINGS_EACH		60		//Households that are made rich or poor.
#define BELONGINGS_RICH		4000
#define BELONGINGS_POOR		3


//////////////////////////////////////////////////////////////////////////
//
// Each prop is one thing at most, each thing that can be seen is found by any of its props, and every kind of shop has
// something.
//
//////////////////////////////////////////////////////////////////////////
static void TestValuableTable(void)
{
	const SValuable*	psValuable;
	uint8				uiSold;
	uint8				uiThing;
	uint8				ui;
	bool				bWeapon;
	int32				iOrnaments;
	int32				iKeepsakes;

	uiSold = 0;
	iOrnaments = 0;
	iKeepsakes = 0;
	for (uiThing = 0; uiThing < VA_Num; uiThing++)
	{
		psValuable = GetValuable(uiThing);
		bWeapon = psValuable->uiWeapon != WE_None;
		AssertTrue(psValuable->uiWorth >= (bWeapon ? 4 : (IsToy(uiThing) ? 6 : (IsKeepsake(uiThing) ? 12 : 40))));
		AssertTrue((psValuable->uiLiked > 0) != (IsKeepsake(uiThing) || bWeapon));		//Those are for visitors, or for a reason,
		AssertTrue(!IsKeepsake(uiThing) || (psValuable->uiSold == 0));		//and keepsakes aren't on a shelf.
		AssertTrue(psValuable->uiLiked <= 100);
		AssertTrue((psValuable->uiSold == 0) || (psValuable->uiSize <= TZ_ForTwo));	//Nobody has a van of their own for more.
		uiSold |= psValuable->uiSold;
		iOrnaments += IsOrnament(uiThing) ? 1 : 0;
		iKeepsakes += IsKeepsake(uiThing) ? 1 : 0;
		for (ui = 0; ui < VALUABLE_PROPS; ui++)
		{
			if (psValuable->auiProps[ui] != 0)
			{
				AssertInt(uiThing, FindValuableOf(psValuable->auiProps[ui]));
			}
		}
	}
	AssertInt(20, iOrnaments);
	AssertInt(8, iKeepsakes);
	AssertInt(SOLD_PAWN | SOLD_REPAIR | SOLD_MARKET | SOLD_CROOKED | SOLD_TOYS, uiSold);
	AssertTrue(GetValuable(VA_Num) == NULL);
	AssertInt(VALUABLE_NONE, FindValuableOf(0));
	AssertInt(VALUABLE_NONE, FindValuableOf(PR_Sofa));
	AssertInt(0, GetSoldIn(RK_Living));
}


//////////////////////////////////////////////////////////////////////////
//
// How many of a city's props are gone for now.  Those where vehicles park always are.
//
//////////////////////////////////////////////////////////////////////////
static int32 CountGone(CCity* pcCity)
{
	SCityProp*	psProp;
	size		uiProps;
	int32		iGone;
	int32		x;
	int32		y;

	iGone = 0;
	for (y = 0; y < pcCity->GetGrid()->GetDepth(); y++)
	{
		for (x = 0; x < pcCity->GetGrid()->GetWidth(); x++)
		{
			for (uiProps = pcCity->GetGrid()->GetProps(x, y, &psProp); uiProps > 0; uiProps--, psProp++)
			{
				iGone += (((psProp->uiState & PROP_GONE) != 0) && !IsVehicle(psProp->uiProp)) ? 1 : 0;
			}
		}
	}
	return iGone;
}


//////////////////////////////////////////////////////////////////////////
//
// Everything in a home is seen if whoever lives there has it, and not if they don't.  Both happen.  What stood in one that somebody has moved
// out of is only gone by the next morning.
//
//////////////////////////////////////////////////////////////////////////
static void CheckShown(CCityBehaviour* pcPeople)
{
	SHomeThing*	psThing;
	uint64		uiHas;
	uint16		uiHousehold;
	uint16		uiDwelling;
	size		ui;
	int32		iWrong;
	int32		iThere;
	int32		iGone;
	bool		bThere;

	iWrong = 0;
	iThere = 0;
	iGone = 0;
	for (uiDwelling = 0; uiDwelling < pcPeople->GetHouseholds()->NumDwellings(); uiDwelling++)
	{
		uiHousehold = pcPeople->GetHouseholds()->GetDwelling(uiDwelling)->uiHousehold;
		uiHas = (uiHousehold != BEHAVIOUR_NONE) ? pcPeople->GetBelongings()->Get(uiHousehold) : (uint64)0;
		for (ui = 0; ui < pcPeople->GetHomeThings()->NumThings(uiDwelling); ui++)
		{
			psThing = pcPeople->GetHomeThings()->GetThing(uiDwelling, ui);
			bThere = (psThing->psProp->uiState & PROP_GONE) == 0;
			iThere += bThere ? 1 : 0;
			iGone += bThere ? 0 : 1;
			iWrong += (bThere != ((uiHas & ((uint64)1 << psThing->uiThing)) != 0)) ? 1 : 0;
		}
	}
	gcLogger.Info2(IntToString(iThere), " things are seen in people's homes and ", IntToString(iGone), " places are empty", NULL);
	AssertInt(0, iWrong);
	AssertTrue(iThere > 50);
	AssertTrue(iGone > 10);
}


//////////////////////////////////////////////////////////////////////////
//
// A household with a television that's to be seen in its home, or BEHAVIOUR_NONE.
//
//////////////////////////////////////////////////////////////////////////
static uint16 FindWithTelevision(CCityBehaviour* pcPeople, SHomeThing** ppsThing)
{
	SHomeThing*	psThing;
	uint16		uiHousehold;
	uint16		uiDwelling;
	size		ui;

	for (uiDwelling = 0; uiDwelling < pcPeople->GetHouseholds()->NumDwellings(); uiDwelling++)
	{
		uiHousehold = pcPeople->GetHouseholds()->GetDwelling(uiDwelling)->uiHousehold;
		for (ui = 0; (uiHousehold != BEHAVIOUR_NONE) && (ui < pcPeople->GetHomeThings()->NumThings(uiDwelling)); ui++)
		{
			psThing = pcPeople->GetHomeThings()->GetThing(uiDwelling, ui);
			if ((psThing->uiThing == VA_Television) && ((psThing->psProp->uiState & PROP_GONE) == 0))
			{
				*ppsThing = psThing;
				return uiHousehold;
			}
		}
	}
	return BEHAVIOUR_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// A home's bin stands full from when it holds enough to be taken out, and is empty again afterwards, and the window hears of both.
//
//////////////////////////////////////////////////////////////////////////
static void TestBinFills(CCityBehaviour* pcPeople)
{
	SHousehold*	psHousehold;
	SHomeThing*	psBin;
	uint16		uiHousehold;
	uint32		uiItem;
	int32		i;

	psBin = NULL;
	psHousehold = NULL;
	for (uiHousehold = 0; (psBin == NULL) && (uiHousehold < pcPeople->GetHouseholds()->NumHouseholds()); uiHousehold++)
	{
		psHousehold = pcPeople->GetHouseholds()->Get(uiHousehold);
		if ((psHousehold->uiDwelling != BEHAVIOUR_NONE) && (psHousehold->uiBin != ITEM_NONE) && (pcPeople->GetHomeThings()->NumBins(psHousehold->uiDwelling) > 0))
		{
			psBin = pcPeople->GetHomeThings()->GetBin(psHousehold->uiDwelling, 0);
		}
	}
	AssertTrue(psBin != NULL);
	if (psBin == NULL)
	{
		return;
	}
	AssertInt(PR_RubbishBin, GetPlainProp(psBin->psProp->uiProp));
	AssertInt(PR_FullRubbishBin, GetFullProp(PR_RubbishBin));

	for (uiItem = pcPeople->GetItems()->GetFirstHeld(psHousehold->uiBin); uiItem != ITEM_NONE; uiItem = pcPeople->GetItems()->GetFirstHeld(psHousehold->uiBin))
	{
		pcPeople->GetItems()->Remove(uiItem);
	}
	for (i = 0; i <= BIN_FULL; i++)
	{
		pcPeople->GetBelongings()->ShowBins();
		AssertInt((i < BIN_FULL) ? 0 : PROP_BROKEN, psBin->psProp->uiState & PROP_BROKEN);
		pcPeople->GetHomeThings()->TakeChanges(psBin->sCell, 1);
		pcPeople->GetItems()->AddHeld(PIT_Rubbish, 0, psHousehold->uiBin);
	}
	for (uiItem = pcPeople->GetItems()->GetFirstHeld(psHousehold->uiBin); uiItem != ITEM_NONE; uiItem = pcPeople->GetItems()->GetFirstHeld(psHousehold->uiBin))
	{
		pcPeople->GetItems()->Remove(uiItem);
	}
	pcPeople->GetBelongings()->ShowBins();
	AssertInt(0, psBin->psProp->uiState & PROP_BROKEN);
	AssertTrue(pcPeople->GetHomeThings()->TakeChanges(psBin->sCell, 1));
}


//////////////////////////////////////////////////////////////////////////
//
// A television that's taken goes from the room, the window hears of it if it's looking there, and it's said of whoever had it.
//
//////////////////////////////////////////////////////////////////////////
static void TestThingGone(CCityBehaviour* pcPeople)
{
	CBelongingsCard	cCard;
	SHomeThing*	psThing;
	SInt32Vec2	sElsewhere;
	uint32		uiItem;
	uint16		uiHousehold;
	uint8		uiThing;

	psThing = NULL;
	uiHousehold = FindWithTelevision(pcPeople, &psThing);
	AssertTrue(uiHousehold != BEHAVIOUR_NONE);
	if (uiHousehold == BEHAVIOUR_NONE)
	{
		return;
	}
	uiThing = VA_Television;
	cCard.Init();
	cCard.Make(pcPeople, pcPeople->GetHouseholds()->Get(uiHousehold)->uiFirst);
	AssertTrue(cCard.auiThings.Contains(&uiThing));
	cCard.Kill();

	pcPeople->GetHomeThings()->TakeChanges(psThing->sCell, 1);
	AssertFalse(pcPeople->GetHomeThings()->TakeChanges(psThing->sCell, 1));
	uiItem = pcPeople->GetItems()->GetFirstHeld(pcPeople->GetHouseholds()->Get(uiHousehold)->uiThings);
	while ((uiItem != ITEM_NONE) && (pcPeople->GetItems()->GetState(uiItem) != VA_Television))
	{
		uiItem = pcPeople->GetItems()->GetNext(uiItem);
	}
	AssertTrue(uiItem != ITEM_NONE);
	if (uiItem == ITEM_NONE)
	{
		return;
	}
	pcPeople->GetItems()->Remove(uiItem);
	pcPeople->GetBelongings()->Changed(uiHousehold);
	AssertInt(PROP_GONE, psThing->psProp->uiState);
	AssertTrue(pcPeople->GetHomeThings()->TakeChanges(psThing->sCell, 1));

	AssertTrue(pcPeople->GetBelongings()->Add(uiHousehold, VA_Television));
	AssertInt(0, psThing->psProp->uiState);
	sElsewhere.Init(psThing->sCell.x + 40, psThing->sCell.y);
	AssertFalse(pcPeople->GetHomeThings()->TakeChanges(sElsewhere, 20));
	AssertFalse(pcPeople->GetHomeThings()->TakeChanges(psThing->sCell, 20));	//It's been asked for once.
}


//////////////////////////////////////////////////////////////////////////
//
// How many things there are on shops' shelves.  Every shelf is found from where it stands.
//
//////////////////////////////////////////////////////////////////////////
static int32 CountOnShelves(CCityBehaviour* pcPeople, CCityHomes* pcHomes, int32* piShelves)
{
	CItemStore*	pcItems;
	uint32		uiShelf;
	uint32		uiItem;
	uint16		uiShop;
	int32		iThings;

	pcItems = pcPeople->GetItems();
	iThings = 0;
	*piShelves = 0;
	for (uiShop = 0; uiShop < pcHomes->NumAreas(); uiShop++)
	{
		uiShelf = pcPeople->GetBelongings()->FindShelfOf(uiShop);
		if (uiShelf == ITEM_NONE)
		{
			continue;
		}
		(*piShelves)++;
		AssertTrue(pcPeople->GetBelongings()->GetSoldAt(uiShop) != 0);
		AssertInt(HOLDER_SHELF, pcItems->GetHolder(uiShelf)->uiKind);
		AssertInt((int32)uiShelf, (int32)pcPeople->GetBelongings()->FindShelf(pcItems->GetHolder(uiShelf)->sPlace));
		for (uiItem = pcItems->GetFirstHeld(uiShelf); uiItem != ITEM_NONE; uiItem = pcItems->GetNext(uiItem))
		{
			AssertInt(PIT_Valuable, pcItems->GetKind(uiItem));
			iThings++;
		}
	}
	return iThings;
}


//////////////////////////////////////////////////////////////////////////
//
// The one has money and nothing of its own, the other the other way about.
//
//////////////////////////////////////////////////////////////////////////
static void MakeRich(CCityBehaviour* pcPeople, uint16 uiHousehold)
{
	SHousehold*	psHousehold;
	uint32		uiItem;

	psHousehold = pcPeople->GetHouseholds()->Get(uiHousehold);
	for (uiItem = pcPeople->GetItems()->GetFirstHeld(psHousehold->uiThings); uiItem != ITEM_NONE; uiItem = pcPeople->GetItems()->GetFirstHeld(psHousehold->uiThings))
	{
		pcPeople->GetItems()->Remove(uiItem);
	}
	pcPeople->GetBelongings()->Changed(uiHousehold);
	psHousehold->iMoney = BELONGINGS_RICH;
	psHousehold->uiDebt = 0;
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever's on a bus or over a road on the way to a chore still has it in hand, so nobody that they live with goes as well.
//
//////////////////////////////////////////////////////////////////////////
static void TestChoresKept(CCitySimulation* pcSimulation)
{
	CCityBehaviour*	pcPeople;
	const SWant*	psWant;
	SHousehold*		psHousehold;
	uint16			uiWho;
	uint8			uiChore;
	int32			iMinute;
	int32			iOnTheWay;
	int32			iLost;

	pcPeople = pcSimulation->GetBehaviour();
	iOnTheWay = 0;
	iLost = 0;
	for (iMinute = 0; iMinute < BELONGINGS_CHORES; iMinute++)
	{
		TickMinutes(pcSimulation, 1);
		for (uiWho = 0; uiWho < pcPeople->NumWhos(); uiWho++)
		{
			if (pcPeople->GetSteps()->IsFree(uiWho) || !pcPeople->GetWalkers()->IsWalking(uiWho) || (!pcPeople->GetWalkers()->IsAboard(uiWho) && !pcPeople->GetWalkers()->IsCrossing(uiWho)))
			{
				continue;
			}
			psWant = &pcPeople->GetSteps()->Get(uiWho)->sWant;
			if ((psWant->sReason.uiLevel != BL_Duty) || (psWant->sReason.uiWhat < PDU_Chore))
			{
				continue;
			}
			psHousehold = pcPeople->GetHouseholdOf(uiWho);
			uiChore = (uint8)(psWant->sReason.uiWhat - PDU_Chore);
			iOnTheWay++;
			iLost += ((psHousehold->auiClaimer[uiChore] == uiWho) && !IsMinutePast(pcPeople->GetNow(), psHousehold->auiClaimed[uiChore])) ? 0 : 1;
		}
	}
	gcLogger.Info2(IntToString(iOnTheWay), " times somebody was on a bus or over a road for a chore, and ", IntToString(iLost), " times it wasn't theirs any more", NULL);
	AssertTrue(iOnTheWay > 20);
	AssertInt(0, iLost);
}


//////////////////////////////////////////////////////////////////////////
//
// The poor pawn what they have and the rich buy what they haven't.
//
//////////////////////////////////////////////////////////////////////////
static void TestBoughtAndPawned(CCitySimulation* pcSimulation)
{
	CCityBehaviour*	pcPeople;
	SHousehold*		psHousehold;
	uint16			auiRich[BELONGINGS_EACH];
	uint16			auiPoor[BELONGINGS_EACH];
	uint16			ui;
	int32			iRich;
	int32			iPoor;
	int32			iBought;
	int32			iPawned;
	int32			iShelves;
	int32			iBefore;
	int32			iAfter;

	pcPeople = pcSimulation->GetBehaviour();
	iRich = 0;
	iPoor = 0;
	for (ui = 0; ui < pcPeople->GetHouseholds()->NumHouseholds(); ui++)
	{
		psHousehold = pcPeople->GetHouseholds()->Get(ui);
		if ((psHousehold->uiDwelling == BEHAVIOUR_NONE) || (pcPeople->GetCreature(psHousehold->uiFirst)->uiAge != CAG_Grown))
		{
			continue;
		}
		if ((iRich < BELONGINGS_EACH) && (ui % 2 == 0))
		{
			MakeRich(pcPeople, ui);
			auiRich[iRich++] = ui;
		}
		else if ((iPoor < BELONGINGS_EACH) && (ui % 2 != 0) && (pcPeople->GetBelongings()->Get(ui) != 0))
		{
			psHousehold->iMoney = BELONGINGS_POOR;
			pcPeople->GetHouseholds()->FitCash(ui);
			auiPoor[iPoor++] = ui;
		}
	}
	AssertInt(BELONGINGS_EACH, iRich);
	AssertInt(BELONGINGS_EACH, iPoor);
	iBefore = CountOnShelves(pcPeople, pcSimulation->GetHomes(), &iShelves);
	AssertTrue(iShelves > 0);
	AssertTrue(iBefore > iShelves * 5);

	TickMinutes(pcSimulation, BELONGINGS_DAYS * MINUTES_IN_DAY);
	iBought = 0;
	iPawned = 0;
	for (ui = 0; ui < BELONGINGS_EACH; ui++)
	{
		iBought += (pcPeople->GetBelongings()->Get(auiRich[ui]) != 0) ? 1 : 0;
		iPawned += (pcPeople->GetItems()->GetFirstHeld(pcPeople->GetHouseholds()->Get(auiPoor[ui])->uiPledged) != ITEM_NONE) ? 1 : 0;
	}
	iAfter = CountOnShelves(pcPeople, pcSimulation->GetHomes(), &iShelves);
	gcLogger.Info2("Of ", IntToString(BELONGINGS_EACH), " with money ", IntToString(iBought), " bought something, and of as many without ", IntToString(iPawned), " pawned something", NULL);
	gcLogger.Info2(IntToString(iShelves), " shops had ", IntToString(iBefore), " things and have ", IntToString(iAfter), NULL);
	AssertTrue(iBought > BELONGINGS_EACH / 20);		//From 4 to 14 of 60 did, by when it starts.
	AssertTrue(iPawned > 3);
	CheckShown(pcPeople);
}


//////////////////////////////////////////////////////////////////////////
//
// Every vehicle is somebody's: the city's own the city's, a van, a truck or a courier's scooter a workplace's, and a car, a saloon or a scooter a
// household's, which has one.  About one home in four or five has.  Each stands alone in a place that it may, and there are places left.  It's
// found from its nose and its tail, and it's said whose it is.
//
//////////////////////////////////////////////////////////////////////////
static void TestVehiclesOwned(CCityBehaviour* pcPeople, CCityHomes* pcHomes)
{
	CArrayTemplate<uint8>	auiCars;
	COwnedVehicles*			pcVehicles;
	CArrayTemplate<uint8>	auiParked;
	SOwnedVehicle*			psVehicle;
	SOwnedVehicle*			psFound;
	SParkingPlace*			psPlace;
	SDwelling*				psDwelling;
	CSubjectCard			cCard;
	size					ui;
	int32					aiOwners[VO_Dealer + 1];
	int32					iWrong;
	int32					iWithHome;
	int32					iWithHomeAndCar;
	int32					iTaxis;
	int32					iHomes;
	int32					iScooters;
	int32					iBakkies;
	int32					iVisitors;
	uint8					uiFor;

	pcVehicles = pcPeople->GetVehicles();
	InitFilled(&auiParked, pcPeople->GetParts()->pcCity->GetGrid()->GetParking()->NumElements(), (uint8)0);
	InitFilled(&auiCars, pcPeople->GetHouseholds()->NumHouseholds(), (uint8)0);
	memset(aiOwners, 0, sizeof(aiOwners));
	iTaxis = 0;
	iScooters = 0;
	iBakkies = 0;
	iVisitors = 0;
	iWrong = 0;
	for (ui = 0; ui < pcVehicles->NumVehicles(); ui++)
	{
		psVehicle = pcVehicles->Get(ui);
		if ((psVehicle->uiOwnerKind == VO_Household) && (pcPeople->GetHouseholds()->Get(psVehicle->uiOwner)->uiDwelling == BEHAVIOUR_NONE))
		{
			iWrong += (pcPeople->GetVisitors()->Find(pcPeople->GetHouseholds()->Get(psVehicle->uiOwner)->uiFirst) == NULL) ? 1 : 0;
			iVisitors++;		//TestCityVisitors has theirs.
			continue;
		}
		aiOwners[psVehicle->uiOwnerKind]++;
		psPlace = pcVehicles->GetPlace(psVehicle->uiPlace);
		iWrong += ((*auiParked.Get(psVehicle->uiPlace))++ != 0) ? 1 : 0;
		psFound = pcVehicles->FindAt(SInt32Vec2(psPlace->uiX, psPlace->uiY));
		iWrong += ((psFound != pcVehicles->FindAt(GetTailCell(psPlace))) || (psFound == NULL)) ? 1 : 0;
		iWrong += ((psFound != psVehicle) && ((psFound == NULL) || (psVehicle->uiKind != VK_Scooter) || (psFound->uiKind != VK_Scooter))) ? 1 : 0;		//Two scooters stand in one place in the road.
		psPlace = pcVehicles->GetPlace((psVehicle->uiOwnPlace != BEHAVIOUR_NONE) ? psVehicle->uiOwnPlace : psVehicle->uiPlace);
		uiFor = (psVehicle->uiOwnerKind == VO_City) ? ((psVehicle->uiKind == VK_ArmouredVan) ? (uint8)VK_Police : psVehicle->uiKind) : (uint8)PARKING_FOR_ANY;
		uiFor = ((psVehicle->uiKind == VK_Scooter) && IsForScooters(psPlace->uiKeptFor)) ? psPlace->uiKeptFor : uiFor;
		iWrong += ((psVehicle->uiOwnerKind != VO_Dealer) && (psPlace->uiKeptFor != uiFor) &&		//TestCityDealers has those.
			((psVehicle->uiOwnerKind != VO_Household) || !IsKeptForSale(psPlace->uiKeptFor))) ? 1 : 0;		//It's where they bought it until they drive it home.
		if (psVehicle->uiOwnerKind == VO_Household)
		{
			iWrong += ((psVehicle->uiKind != VK_Car) && (psVehicle->uiKind != VK_Saloon) && (psVehicle->uiKind != VK_Scooter) && (psVehicle->uiKind != VK_Bakkie)) ? 1 : 0;
			iWrong += ((psVehicle->uiKind == VK_Bakkie) && (pcPeople->GetHouseholds()->Get(psVehicle->uiOwner)->uiPeople > GetVehicleSeats(VK_Bakkie))) ? 1 : 0;
			iBakkies += (psVehicle->uiKind == VK_Bakkie) ? 1 : 0;
			iWrong += (pcPeople->GetHouseholds()->Get(psVehicle->uiOwner)->uiDwelling == BEHAVIOUR_NONE) ? 1 : 0;
			(*auiCars.Get(psVehicle->uiOwner))++;
			iTaxis += pcVehicles->IsTaxi(psVehicle) ? 1 : 0;
			iScooters += (psVehicle->uiKind == VK_Scooter) ? 1 : 0;
			iWrong += (pcVehicles->GetOneOf(psVehicle->uiOwner, (psVehicle->uiKind == VK_Scooter) ? 1 : 0) != (uint16)(psVehicle - pcVehicles->Get(0))) ? 1 : 0;	//It's their only one of the two kinds.
		}
		else if (psVehicle->uiOwnerKind == VO_Work)
		{
			iWrong += ((pcHomes->GetArea(psVehicle->uiOwner)->uiArea != HA_Firm) && (pcHomes->GetArea(psVehicle->uiOwner)->uiArea != HA_Shop)) ? 1 : 0;
		}
		else if (psVehicle->uiOwnerKind == VO_City)
		{
			iWrong += (psVehicle->uiKind < VEHICLE_KINDS) ? 1 : 0;
		}
		cCard.Init();
		cCard.MakeVehicle(pcPeople, (uint16)(psVehicle - pcVehicles->Get(0)));
		iWrong += (cCard.cDoing.Empty() || !cCard.cOwner.szText.StartsWith("Belongs to ")) ? 1 : 0;
		cCard.Kill();
	}
	iHomes = 0;
	iWithHome = 0;
	iWithHomeAndCar = 0;
	for (ui = 0; ui < pcPeople->GetHouseholds()->NumDwellings(); ui++)
	{
		psDwelling = pcPeople->GetHouseholds()->GetDwelling((uint16)ui);
		iHomes += (psDwelling->uiHousehold != BEHAVIOUR_NONE) ? 1 : 0;
		if ((psDwelling->uiHousehold != BEHAVIOUR_NONE) && (GetCarChance(pcHomes->GetArea(ui)->uiKind) > 50))
		{
			iWithHome++;
			iWithHomeAndCar += (*auiCars.Get(psDwelling->uiHousehold) != 0) ? 1 : 0;
		}
	}
	gcLogger.Info2(IntToString((int32)pcVehicles->NumVehicles()), " vehicles are parked: ", IntToString(aiOwners[VO_Household]), " are households', ", IntToString(iScooters), " of them scooters and ", IntToString(iBakkies), " bakkies, ", IntToString(aiOwners[VO_Work]), " for work and ", IntToString(aiOwners[VO_City]), " the city's.  ",
		IntToString(iWithHomeAndCar), " of ", IntToString(iWithHome), " with a home of their own have one, and ", IntToString(iHomes), " households live somewhere", NULL);
	AssertInt(0, iWrong);
	AssertTrue(aiOwners[VO_Work] > 0);
	AssertTrue(aiOwners[VO_City] > 0);
	AssertTrue(iVisitors > 0);
	AssertTrue(iWithHomeAndCar * 3 > iWithHome);
	AssertTrue((aiOwners[VO_Household] - iScooters) * 6 > iHomes);
	AssertTrue((aiOwners[VO_Household] - iScooters - iTaxis) * 4 <= iHomes);
	AssertTrue(iScooters * 40 > iHomes);
	AssertTrue((iBakkies > 0) && (iBakkies * 2 < aiOwners[VO_Household] - iScooters));
	AssertTrue(pcVehicles->NumVehicles() * 6 < auiParked.NumElements() * 5);
	AssertTrue(pcVehicles->FindAt(SInt32Vec2(-5, -5)) == NULL);

	//What's one household's can become another's.
	for (ui = 0; pcVehicles->Get(ui)->uiOwnerKind != VO_Household; ui++);
	psVehicle = pcVehicles->Get(ui);
	iWithHome = psVehicle->uiOwner;
	iHomes = (iWithHome == 3) ? 4 : 3;
	pcVehicles->Give((uint16)iWithHome, (uint16)iHomes);
	AssertInt(iHomes, psVehicle->uiOwner);
	AssertTrue(pcVehicles->FindOf((uint16)iWithHome) == NULL);
	psVehicle->uiOwner = (uint16)iWithHome;
	auiParked.Kill();
	auiCars.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void TestCityBelongings(void)
{
	CCity					cCity;
	Ptr<CCitySimulation>	pSimulation;

	BeginTests();
	ObjectsInit();

	TestValuableTable();
	cCity.Init();
	MakeCity(&cCity, 3, 256, 256);
	AssertInt(0, CountGone(&cCity));
	pSimulation = OPMalloc<CCitySimulation>(&cCity, BELONGINGS_FROM, BELONGINGS_PEOPLE);
	AssertTrue(CountGone(&cCity) > 0);
	CheckShown(pSimulation->GetBehaviour());
	TestThingGone(pSimulation->GetBehaviour());
	TestBinFills(pSimulation->GetBehaviour());
	TestVehiclesOwned(pSimulation->GetBehaviour(), pSimulation->GetHomes());
	TestChoresKept(&pSimulation);
	TestBoughtAndPawned(&pSimulation);
	pSimulation = NULL;
	AssertInt(0, CountGone(&cCity));	//As it was made.
	cCity.Kill();

	ObjectsKill();
	TestStatistics();
}

