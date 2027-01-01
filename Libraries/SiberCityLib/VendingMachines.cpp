/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2027 Andrew Paterson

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
#include "BaseLib/IntegerHelper.h"
#include "BaseLib/HashOf.h"
#include "CityBehaviour.h"
#include "HomeTables.h"
#include "TableRows.h"
#include "VendingMachines.h"


#define VENDED_PERSON		13		//So that not everybody at a machine has something else along with their meal:
#define VENDED_ALONG_ONE_IN	3		//one in so many does.
#define VENDED_FUN			12		//What it's worth to them.
#define VENDING_SHORT		4		//One is short once it has less than a part in so many of the meals that it has room for.
#define VENDING_COMING		240		//Minutes that nobody else is sent to one for.
#define VENDING_LOOKS		10		//Every so many minutes those that nobody comes to are looked for:
#define VENDING_ALONE		240		//short for so many minutes in a city that has no warehouse,
#define VENDING_MISSED		1440	//or for so many where no van has come.
#define VENDING_BY			12		//Fine cells from where people stand at one to whoever fills it.


static const SVendedKind	gasVended[] =
{
	{"soy milk",		VM_Cold,		40,	6,	true,	true},
	{"soda",			VM_Cold,		20,	5,	false,	true},
	{"beer",			VM_Cold,		20,	8,	false,	true},
	{"noodles",			VM_Hot,			30,	9,	true,	false},
	{"soup",			VM_Hot,			30,	8,	true,	true},
	{"canned coffee",	VM_Hot,			20,	5,	false,	true},
	{"crisps",			VM_Sundries,	30,	6,	true,	false},
	{"sweets",			VM_Sundries,	30,	5,	true,	false},
	{"cigarettes",		VM_Sundries,	12,	14,	false,	false},
	{"batteries",		VM_Sundries,	12,	10,	false,	false},
	{"cassettes",		VM_Sundries,	10,	16,	false,	false},
	{"umbrellas",		VM_Sundries,	6,	20,	false,	false},
};


static const uint8	gauiMenuFeeds[] = {80, 110, 80};		//How much a meal from each raises what it's eaten for.


static_assert(NUM_ROWS(gasVended) == VE_Max, "A row for each thing that's sold.");
static_assert(NUM_ROWS(gauiMenuFeeds) == VM_Max, "One for each menu.");
static_assert(PIT_Stock + VE_Max <= PIT_Own, "What's in them goes before a town's clothes.");
static_assert(FOOD_VENDED + VE_Max - 1 <= ITEM_STATE_MASK, "All that's known of a meal is in its state.");


const SVendedKind* GetVendedKind(uint8 uiVended) { return &gasVended[uiVended]; }
bool IsVended(uint8 uiFoodState) { return (uiFoodState >= FOOD_VENDED) && (uiFoodState < FOOD_VENDED + VE_Max); }


//////////////////////////////////////////////////////////////////////////
//
// What one of the designs of machine sells.
//
//////////////////////////////////////////////////////////////////////////
uint8 GetVendingMenu(uint16 uiProp) { return (uiProp == PR_VendingMachine2) ? (uint8)VM_Hot : ((uiProp == PR_VendingMachine3) ? (uint8)VM_Sundries : (uint8)VM_Cold); }


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CVendingMachines::Init(CCityBehaviour* pcPeople)
{
	mpcPeople = pcPeople;
	masMachines.Init();
	masSaved.Init();
	mbVans = false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CVendingMachines::Kill(void)
{
	masSaved.Kill();
	masMachines.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Every one that somebody can stand at.  Which design it is is only known of what's put there.
//
//////////////////////////////////////////////////////////////////////////
void CVendingMachines::FindMachines(void)
{
	SVendingMachine	sMachine;
	SRoomSpot*		psSpot;
	SCityProp*		psProp;
	CCityGrid*		pcGrid;
	SInt32Vec3		sCorner;
	SInt32Vec2		sCell;
	SInt32Vec2		sAt;
	size			uiProps;
	int32			iNearest;
	int32			iFar;
	int32			i;

	pcGrid = mpcPeople->GetParts()->pcCity->GetGrid();
	mbVans = HasWarehouse();
	masMachines.ReInit();
	for (sMachine.uiSpot = 0; sMachine.uiSpot < mpcPeople->GetParts()->pcHomes->NumSpots(); sMachine.uiSpot++)
	{
		psSpot = mpcPeople->GetSpot(sMachine.uiSpot);
		if (psSpot->uiTask != PTA_EatFromMachine)
		{
			continue;
		}
		sMachine.uiHolder = ITEM_NONE;
		sMachine.uiComing = 0;
		sMachine.uiShort = 0;
		sMachine.uiMenu = VM_Cold;
		sCell = GetPlaceCell(psSpot->sPlace);
		iNearest = INT32_MAX;
		for (i = 0; i < 9; i++)
		{
			sAt.Init(sCell.x + i % 3 - 1, sCell.y + i / 3 - 1);
			for (uiProps = mpcPeople->GetParts()->pcCity->GetLayout()->IsInside(sAt.x, sAt.y) ? pcGrid->GetProps(sAt.x, sAt.y, &psProp) : 0; uiProps > 0; uiProps--, psProp++)
			{
				if (GetPlainProp(psProp->uiProp) != PR_VendingMachine)
				{
					continue;
				}
				sCorner = pcGrid->GetPropPlace(sAt.x, sAt.y, psProp);
				iFar = abs(sCorner.x + PATTERN_SIZE / 2 - GetPlaceFine(psSpot->sPlace).x) + abs(sCorner.y + PATTERN_SIZE / 2 - GetPlaceFine(psSpot->sPlace).y) + abs(sCorner.z - psSpot->sBody.z / WALK_UNITS) * PATTERN_SIZE;
				if (iFar < iNearest)
				{
					iNearest = iFar;
					sMachine.uiMenu = GetVendingMenu(psProp->uiProp);
				}
			}
		}
		masMachines.Add(&sMachine);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether there's one that vans bring things from.
//
//////////////////////////////////////////////////////////////////////////
bool CVendingMachines::HasWarehouse(void)
{
	SHomeArea*	psArea;
	uint16		uiArea;

	for (uiArea = 0; uiArea < mpcPeople->GetParts()->pcHomes->NumAreas(); uiArea++)
	{
		psArea = mpcPeople->GetArea(uiArea);
		if ((psArea->uiArea == HA_Firm) && (psArea->uiKind == HK_Warehouse) && (psArea->uiSpots > 0))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// The offer to eat there is on while there's a meal in it.
//
//////////////////////////////////////////////////////////////////////////
void CVendingMachines::SetOffer(SVendingMachine* psMachine)
{
	SOffer*	psOffer;

	psOffer = mpcPeople->GetOffers()->Get(mpcPeople->GetSpot(psMachine->uiSpot)->uiOffer);
	psOffer->uiHolder = psMachine->uiHolder;
	psOffer->uiItemKind = PIT_Meal;
	psOffer->uiAmount = gauiMenuFeeds[psMachine->uiMenu];
}


//////////////////////////////////////////////////////////////////////////
//
// When a city begins they've been used for some time.
//
//////////////////////////////////////////////////////////////////////////
void CVendingMachines::AddHolders(void)
{
	SVendingMachine*	psMachine;
	uint32				uiHash;
	size				ui;
	uint8				uiVended;

	FindMachines();
	for (ui = 0; ui < masMachines.NumElements(); ui++)
	{
		psMachine = masMachines.Get(ui);
		psMachine->uiHolder = mpcPeople->GetItems()->AddHolder(mpcPeople->GetSpot(psMachine->uiSpot)->sPlace, HOLDER_VENDING, MENU_MOST + 1);
		SetOffer(psMachine);
		for (uiVended = 0; uiVended < VE_Max; uiVended++)
		{
			if (gasVended[uiVended].uiMenu == psMachine->uiMenu)
			{
				uiHash = HashMix32(mpcPeople->GetSeed() * 193 + (uint32)ui * VE_Max + uiVended);
				SetLeft(psMachine, uiVended, gasVended[uiVended].uiRoom - (int32)(uiHash % (uint32)(gasVended[uiVended].uiRoom * 2 / 3)));
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// After the city's been read.  False if they aren't the ones that it had.
//
//////////////////////////////////////////////////////////////////////////
bool CVendingMachines::FindHolders(void)
{
	uint32	ui;
	size	uiMachine;

	FindMachines();
	for (uiMachine = 0; (uiMachine < masMachines.NumElements()) && (masSaved.NumElements() == masMachines.NumElements()); uiMachine++)
	{
		masMachines.Get(uiMachine)->uiComing = masSaved.Get(uiMachine)->uiComing;
		masMachines.Get(uiMachine)->uiShort = masSaved.Get(uiMachine)->uiShort;
	}
	masSaved.ReInit();
	uiMachine = 0;
	for (ui = 0; ui < mpcPeople->GetItems()->NumHolders(); ui++)
	{
		if (mpcPeople->GetItems()->GetHolder(ui)->uiKind != HOLDER_VENDING)
		{
			continue;
		}
		if ((uiMachine >= masMachines.NumElements()) || !mpcPeople->GetItems()->GetHolder(ui)->sPlace.Is(mpcPeople->GetSpot(masMachines.Get(uiMachine)->uiSpot)->sPlace))
		{
			masMachines.ReInit();
			return false;
		}
		masMachines.Get(uiMachine)->uiHolder = ui;
		SetOffer(masMachines.Get(uiMachine));
		uiMachine++;
	}
	if (uiMachine != masMachines.NumElements())
	{
		masMachines.ReInit();
		return false;
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// When each was found to be short and somebody last set out to it.  What's in them is saved with everything else that's held.
//
//////////////////////////////////////////////////////////////////////////
bool CVendingMachines::Write(CObjectWriter* pcFile)
{
	SVendingTimes*	psTimes;
	size			ui;
	bool			bResult;

	masSaved.ReInit();
	for (ui = 0; ui < masMachines.NumElements(); ui++)
	{
		psTimes = masSaved.Add();
		psTimes->uiComing = masMachines.Get(ui)->uiComing;
		psTimes->uiShort = masMachines.Get(ui)->uiShort;
	}
	bResult = masSaved.Write(pcFile);
	masSaved.ReInit();
	return bResult;
}
bool CVendingMachines::Read(CObjectReader* pcFile) { return masSaved.Read(pcFile); }


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
size CVendingMachines::NumMachines(void) { return masMachines.NumElements(); }
SVendingMachine* CVendingMachines::Get(size uiMachine) { return masMachines.Get(uiMachine); }


//////////////////////////////////////////////////////////////////////////
//
// NULL if there's none there.
//
//////////////////////////////////////////////////////////////////////////
SVendingMachine* CVendingMachines::FindOfSpot(uint32 uiSpot)
{
	size	uiFrom;
	size	uiTo;
	size	uiMiddle;

	uiFrom = 0;
	uiTo = masMachines.NumElements();
	while (uiFrom < uiTo)
	{
		uiMiddle = (uiFrom + uiTo) / 2;
		if (masMachines.Get(uiMiddle)->uiSpot == uiSpot)
		{
			return masMachines.Get(uiMiddle);
		}
		if (masMachines.Get(uiMiddle)->uiSpot < uiSpot)
		{
			uiFrom = uiMiddle + 1;
		}
		else
		{
			uiTo = uiMiddle;
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The one that an offer's of.  Theirs are the offers that they hold something for, and all of them were given their holders one after another.
//
//////////////////////////////////////////////////////////////////////////
SVendingMachine* CVendingMachines::FindOfOffer(uint32 uiOffer)
{
	SVendingMachine*	psMachine;
	uint32				uiHolder;

	uiHolder = mpcPeople->GetOffers()->Get(uiOffer)->uiHolder;
	if ((masMachines.NumElements() == 0) || (uiHolder == ITEM_NONE) || (uiHolder < masMachines.Get(0)->uiHolder) || (uiHolder - masMachines.Get(0)->uiHolder >= masMachines.NumElements()))
	{
		return NULL;
	}
	psMachine = masMachines.Get(uiHolder - masMachines.Get(0)->uiHolder);
	return (mpcPeople->GetSpot(psMachine->uiSpot)->uiOffer == uiOffer) ? psMachine : NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The one that whoever's there stands by, the emptiest of them if there are two.  NULL if there's none.
//
//////////////////////////////////////////////////////////////////////////
SVendingMachine* CVendingMachines::FindBy(SPlace sPlace)
{
	SVendingMachine*	psBest;
	SInt32Vec2			sFine;
	SInt32Vec2			sStand;
	size				ui;

	psBest = NULL;
	sFine = GetPlaceFine(sPlace);
	for (ui = 0; ui < masMachines.NumElements(); ui++)
	{
		if (GetPlaceStorey(mpcPeople->GetSpot(masMachines.Get(ui)->uiSpot)->sPlace) != GetPlaceStorey(sPlace))
		{
			continue;
		}
		sStand = GetPlaceFine(mpcPeople->GetSpot(masMachines.Get(ui)->uiSpot)->sPlace);
		if ((abs(sStand.x - sFine.x) + abs(sStand.y - sFine.y) <= VENDING_BY) && ((psBest == NULL) || (CountMeals(masMachines.Get(ui)) < CountMeals(psBest))))
		{
			psBest = masMachines.Get(ui);
		}
	}
	return psBest;
}


//////////////////////////////////////////////////////////////////////////
//
// The one that's used from in front of a machine that's put somewhere.  NULL if nobody can get to it.
//
//////////////////////////////////////////////////////////////////////////
SVendingMachine* CVendingMachines::FindOfProp(SInt32Vec2 sCell, const SCityProp* psProp)
{
	SVendingMachine*	psBest;
	SRoomSpot*			psSpot;
	SInt32Vec3			sCorner;
	SInt32Vec2			sStand;
	size				ui;
	int32				iBest;
	int32				iFar;

	sCorner = mpcPeople->GetParts()->pcCity->GetGrid()->GetPropPlace(sCell.x, sCell.y, psProp);
	psBest = NULL;
	iBest = PATTERN_SIZE * 2;
	for (ui = 0; ui < masMachines.NumElements(); ui++)
	{
		psSpot = mpcPeople->GetSpot(masMachines.Get(ui)->uiSpot);
		sStand = GetPlaceFine(psSpot->sPlace);
		iFar = abs(sCorner.x + PATTERN_SIZE / 2 - sStand.x) + abs(sCorner.y + PATTERN_SIZE / 2 - sStand.y) + abs(sCorner.z - psSpot->sBody.z / WALK_UNITS) * PATTERN_SIZE;
		if (iFar < iBest)
		{
			iBest = iFar;
			psBest = masMachines.Get(ui);
		}
	}
	return psBest;
}


//////////////////////////////////////////////////////////////////////////
//
// How many it has of one of the things that it sells, and of all that are a meal.
//
//////////////////////////////////////////////////////////////////////////
int32 CVendingMachines::CountLeft(SVendingMachine* psMachine, uint8 uiVended)
{
	uint32	uiItem;

	uiItem = (psMachine->uiHolder != ITEM_NONE) ? mpcPeople->GetItems()->FindHeld(psMachine->uiHolder, (uint8)(PIT_Stock + uiVended)) : ITEM_NONE;
	return (uiItem != ITEM_NONE) ? (int32)mpcPeople->GetItems()->GetState(uiItem) : 0;
}


int32 CVendingMachines::CountMeals(SVendingMachine* psMachine)
{
	int32	iMeals;
	uint8	uiVended;

	iMeals = 0;
	for (uiVended = 0; uiVended < VE_Max; uiVended++)
	{
		iMeals += ((gasVended[uiVended].uiMenu == psMachine->uiMenu) && gasVended[uiVended].bMeal) ? CountLeft(psMachine, uiVended) : 0;
	}
	return iMeals;
}


//////////////////////////////////////////////////////////////////////////
//
// Its window's dark then.
//
//////////////////////////////////////////////////////////////////////////
bool CVendingMachines::IsSoldOut(uint32 uiSpot)
{
	SVendingMachine*	psMachine;

	psMachine = FindOfSpot(uiSpot);
	return (psMachine != NULL) && (CountMeals(psMachine) == 0);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether somebody should be sent to fill it.
//
//////////////////////////////////////////////////////////////////////////
bool CVendingMachines::IsShort(SVendingMachine* psMachine)
{
	int32	iRoom;
	uint8	uiVended;

	iRoom = 0;
	for (uiVended = 0; uiVended < VE_Max; uiVended++)
	{
		iRoom += ((gasVended[uiVended].uiMenu == psMachine->uiMenu) && gasVended[uiVended].bMeal) ? gasVended[uiVended].uiRoom : 0;
	}
	return CountMeals(psMachine) * VENDING_SHORT < iRoom;
}


//////////////////////////////////////////////////////////////////////////
//
// How many there are of one thing from now on.
//
//////////////////////////////////////////////////////////////////////////
void CVendingMachines::SetLeft(SVendingMachine* psMachine, uint8 uiVended, int32 iLeft)
{
	CItemStore*	pcItems;
	uint32		uiItem;
	uint32		uiMeal;

	pcItems = mpcPeople->GetItems();
	uiItem = pcItems->FindHeld(psMachine->uiHolder, (uint8)(PIT_Stock + uiVended));
	if (uiItem == ITEM_NONE)
	{
		pcItems->AddHeld((uint8)(PIT_Stock + uiVended), (uint8)iLeft, psMachine->uiHolder);
	}
	else
	{
		pcItems->SetState(uiItem, (uint8)iLeft);
	}
	uiMeal = pcItems->FindHeld(psMachine->uiHolder, PIT_Meal);
	if ((CountMeals(psMachine) > 0) && (uiMeal == ITEM_NONE))
	{
		pcItems->AddHeld(PIT_Meal, 0, psMachine->uiHolder);
	}
	else if ((CountMeals(psMachine) == 0) && (uiMeal != ITEM_NONE))
	{
		pcItems->Remove(uiMeal);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The meal that whoever's next has: what there's most of.  VE_Max if it's sold out.
//
//////////////////////////////////////////////////////////////////////////
uint8 CVendingMachines::GetNext(SVendingMachine* psMachine)
{
	uint8	uiBest;
	uint8	uiVended;
	int32	iMost;

	uiBest = VE_Max;
	iMost = 0;
	for (uiVended = 0; uiVended < VE_Max; uiVended++)
	{
		if ((gasVended[uiVended].uiMenu == psMachine->uiMenu) && gasVended[uiVended].bMeal && (CountLeft(psMachine, uiVended) > iMost))
		{
			iMost = CountLeft(psMachine, uiVended);
			uiBest = uiVended;
		}
	}
	return uiBest;
}


//////////////////////////////////////////////////////////////////////////
//
// Of the next meal there.
//
//////////////////////////////////////////////////////////////////////////
uint16 CVendingMachines::GetPrice(uint32 uiOffer)
{
	SVendingMachine*	psMachine;
	uint8				uiNext;

	psMachine = FindOfOffer(uiOffer);
	uiNext = (psMachine != NULL) ? GetNext(psMachine) : (uint8)VE_Max;
	return (uiNext != VE_Max) ? gasVended[uiNext].uiPrice : (uint16)PRICE_OF_MACHINE;
}


//////////////////////////////////////////////////////////////////////////
//
// The meal that they've paid for, and something else along with it now and then.  False if somebody had the last one while they were on their way.
//
//////////////////////////////////////////////////////////////////////////
bool CVendingMachines::Serve(uint16 uiWho, uint32 uiOffer)
{
	SVendingMachine*	psMachine;
	uint8				uiNext;

	psMachine = FindOfOffer(uiOffer);
	uiNext = (psMachine != NULL) ? GetNext(psMachine) : (uint8)VE_Max;
	if (uiNext == VE_Max)
	{
		return false;
	}
	SetLeft(psMachine, uiNext, CountLeft(psMachine, uiNext) - 1);
	mpcPeople->GetItems()->AddCarried(PIT_Food, (uint8)(FOOD_VENDED + uiNext), uiWho);
	BuyAlong(uiWho, psMachine);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Cigarettes are for those who smoke, and children have neither those nor beer.
//
//////////////////////////////////////////////////////////////////////////
bool CVendingMachines::MayBuy(uint16 uiWho, uint8 uiVended)
{
	switch (uiVended)
	{
	case VE_Cigarettes:
		return (mpcPeople->GetPerson(uiWho)->uiHabits & HABIT_SMOKES) != 0;

	case VE_Beer:
	case VE_Coffee:
		return mpcPeople->GetCreature(uiWho)->uiAge >= CAG_Grown;

	default:
		return true;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Something that isn't a meal goes into their pocket, if they feel like it and have the money.
//
//////////////////////////////////////////////////////////////////////////
void CVendingMachines::BuyAlong(uint16 uiWho, SVendingMachine* psMachine)
{
	uint32	uiHash;
	uint8	auiSold[VE_Max];
	uint8	uiVended;
	int32	iSold;

	uiHash = HashMix32(mpcPeople->GetSeed() + uiWho * (uint32)VENDED_PERSON + mpcPeople->GetMinuteOfAll());
	if (uiHash % VENDED_ALONG_ONE_IN != 0)
	{
		return;
	}
	iSold = 0;
	for (uiVended = 0; uiVended < VE_Max; uiVended++)
	{
		if ((gasVended[uiVended].uiMenu == psMachine->uiMenu) && !gasVended[uiVended].bMeal && (CountLeft(psMachine, uiVended) > 0) && MayBuy(uiWho, uiVended))
		{
			auiSold[iSold] = uiVended;
			iSold++;
		}
	}
	if (iSold == 0)
	{
		return;
	}
	uiVended = auiSold[(uiHash >> 8) % (uint32)iSold];
	if (mpcPeople->PayFor(uiWho, gasVended[uiVended].uiPrice))
	{
		SetLeft(psMachine, uiVended, CountLeft(psMachine, uiVended) - 1);
		mpcPeople->GetCreature(uiWho)->auiLevels[CN_Fun] = (uint8)Lesser(mpcPeople->GetCreature(uiWho)->auiLevels[CN_Fun] + VENDED_FUN, UINT8_MAX);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// With as much as there's room for.
//
//////////////////////////////////////////////////////////////////////////
void CVendingMachines::Fill(SVendingMachine* psMachine)
{
	uint8	uiVended;

	for (uiVended = 0; uiVended < VE_Max; uiVended++)
	{
		if (gasVended[uiVended].uiMenu == psMachine->uiMenu)
		{
			SetLeft(psMachine, uiVended, gasVended[uiVended].uiRoom);
		}
	}
	psMachine->uiComing = 0;
	psMachine->uiShort = 0;
}


//////////////////////////////////////////////////////////////////////////
//
// Those that have been short for long are filled by whoever owns them, from outside the city: a small town has no warehouse, and there
// may be one that no van can stop by.  Whole buildings would go hungry otherwise.
//
//////////////////////////////////////////////////////////////////////////
void CVendingMachines::NextMinute(void)
{
	SVendingMachine*	psMachine;
	uint32				uiNow;
	size				ui;

	if (mpcPeople->GetNow() % VENDING_LOOKS != 0)
	{
		return;
	}
	uiNow = mpcPeople->GetMinuteOfAll();
	for (ui = 0; ui < masMachines.NumElements(); ui++)
	{
		psMachine = masMachines.Get(ui);
		if (!IsShort(psMachine))
		{
			psMachine->uiShort = 0;
		}
		else if (psMachine->uiShort == 0)
		{
			psMachine->uiShort = uiNow;
		}
		else if (uiNow >= psMachine->uiShort + (mbVans ? VENDING_MISSED : VENDING_ALONE))
		{
			Fill(psMachine);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The spot of the emptiest that's short of meals and that nobody's on their way to, for a van that's iNear to iFar game cells from it and can stand within iWalk
// of it.  HOME_SPOTS_NONE if there's none.
//
//////////////////////////////////////////////////////////////////////////
uint32 CVendingMachines::FindToFill(uint16 uiWho, uint16 uiVehicle, int32 iNear, int32 iFar, int32 iWalk)
{
	SVendingMachine*	psMachine;
	SVendingMachine*	psBest;
	SInt32Vec2			sFrom;
	SInt32Vec2			sStreet;
	size				ui;
	int32				iAway;
	int32				iWorth;
	int32				iBest;

	sFrom = GetPlaceCell(mpcPeople->GetPlace(uiWho));
	psBest = NULL;
	iBest = INT32_MAX;
	for (ui = 0; ui < masMachines.NumElements(); ui++)
	{
		psMachine = masMachines.Get(ui);
		iAway = GetCellsApart(sFrom, GetPlaceCell(mpcPeople->GetSpot(psMachine->uiSpot)->sPlace));
		if ((iAway < iNear) || (iAway > iFar) || ((psMachine->uiComing != 0) && (mpcPeople->GetMinuteOfAll() < psMachine->uiComing + VENDING_COMING)) || !IsShort(psMachine))
		{
			continue;
		}
		iWorth = iAway + CountMeals(psMachine) * iNear;
		if (iWorth >= iBest)
		{
			continue;
		}
		sStreet = mpcPeople->GetParts()->pcWays->GetDoors()->GetStreetCell(mpcPeople->GetSpot(psMachine->uiSpot)->sPlace);
		if (mpcPeople->GetDrives()->CanBeDrivenTo(uiVehicle, sStreet, iWalk))
		{
			iBest = iWorth;
			psBest = psMachine;
		}
	}
	if (psBest == NULL)
	{
		return HOME_SPOTS_NONE;
	}
	psBest->uiComing = mpcPeople->GetMinuteOfAll();
	return psBest->uiSpot;
}

