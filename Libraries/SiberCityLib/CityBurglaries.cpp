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
//////////////////////////////////////////////////////////////////////////
//
// Which homes and shops somebody gets into, how they do it, who hears it and what's done about it afterwards.
//
//////////////////////////////////////////////////////////////////////////
#include "BaseLib/HashOf.h"
#include "CityBehaviour.h"
#include "City.h"


#define BURGLE_LUCK			128		//How much of which home it is is chance.
#define BURGLE_RUNG			8		//What each rung of the ladder of homes is worth to them,
#define BURGLE_OWN_DOOR		60		//a door of its own,
#define BURGLE_OPEN			12		//one that isn't locked today,
#define BURGLE_WINDOW		75		//a window that's open and can be got in at,
#define BURGLE_POOR			(-50)	//one with no lock, where there's nothing worth it,
#define BURGLE_STRONG		(-120)	//and one that's been made stronger.
#define BURGLE_SHOP_ONE_IN	6		//Of those by night, how many are of a shop.
#define BURGLE_NIGHT_FROM	23		//Hours.
#define BURGLE_NIGHT_TO		5
#define PARTNER_COMES		14		//Game cells that whoever looks out for them comes from.
#define PARTNER_CHANCE		75		//Of 100, how often there's somebody.
#define WATCHED_CHANCE		25		//Of 100 doors that they don't know the code of, how often they've seen it pressed.
#define FORCED_CHANCE		85		//The same, how often one gives,
#define STRONG_CHANCE		25		//and how often a strong one does.
#define HEARD_CHANCE		45		//The same, how often a neighbour who's in hears it,
#define HEARD_LATELY		80		//and how often if there was a burglary in the building or next door not long ago.
#define NEIGHBOUR_FAR		2		//Game cells.
#define DOOR_PRICE			90
#define DOOR_KEEPS			60		//They don't have it made stronger with less than this left.


//////////////////////////////////////////////////////////////////////////
//
// A home that nobody's in, or now and then by night a shop, whoever's to do it and mostly somebody to look out for them.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::FindBurglary(SCrime* psDest)
{
	CArrayTemplate<uint16>	auiProne;
	SPlace					sDoor;
	uint16					uiArea;
	uint16					uiAreaEnd;
	uint16					uiBy;
	int32					iScore;
	int32					iBest;
	bool					bShops;

	bShops = ((muiMinute >= BURGLE_NIGHT_FROM * 60) || (muiMinute < BURGLE_NIGHT_TO * 60)) && (HashMix32(GetMinuteOfAll()) % BURGLE_SHOP_ONE_IN == 0);
	uiArea = (uint16)(bShops ? msParts.pcHomes->NumDwellings() : 0);
	uiAreaEnd = (uint16)(bShops ? msParts.pcHomes->NumAreas() : msParts.pcHomes->NumDwellings());
	auiProne.Init();
	FindProne(&auiProne);
	iBest = INT32_MIN;
	for (; uiArea < uiAreaEnd; uiArea++)
	{
		iScore = GetWorthBurgling(uiArea) + (int32)(HashMix32(GetMinuteOfAll() * 65599u + uiArea) % BURGLE_LUCK);
		if ((iScore <= iBest) || !(bShops ? IsShopToBurgle(uiArea) : IsHomeToBurgle(uiArea)))
		{
			continue;
		}
		sDoor = GetOutsideOf(uiArea);
		uiBy = FindShopThief(sDoor, &auiProne);
		if ((uiBy == BEHAVIOUR_NONE) || (GetHomeArea(uiBy)->uiHome == GetArea(uiArea)->uiHome))
		{
			continue;
		}
		iBest = iScore;
		psDest->uiWho = uiBy;
		psDest->uiWhat = uiArea;
		psDest->uiAgainst = (uint16)(bShops ? BEHAVIOUR_NONE : mpHouseholds->Get(mpHouseholds->GetDwelling(uiArea)->uiHousehold)->uiFirst);
	}
	if (iBest != INT32_MIN)
	{
		psDest->sPlace = FindWhereKept(psDest->uiWhat);
		psDest->uiWith = (HashMix32(GetMinuteOfAll() * 31u) % 100 < PARTNER_CHANCE) ? FindPartner(psDest, &auiProne) : (uint16)BEHAVIOUR_NONE;
	}
	auiProne.Kill();
	return iBest != INT32_MIN;
}


//////////////////////////////////////////////////////////////////////////
//
// As they'd see it from the street.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityBehaviour::GetWorthBurgling(uint16 uiArea)
{
	uint16	uiUnit;
	int32	iWorth;

	uiUnit = GetArea(uiArea)->uiHome;
	if (uiUnit == CITY_NONE)
	{
		return 0;
	}
	iWorth = (uiArea < msParts.pcHomes->NumDwellings()) ? (int32)mpHouseholds->GetDwelling(uiArea)->uiRung * BURGLE_RUNG : 0;
	iWorth += HasOwnDoor(uiUnit) ? BURGLE_OWN_DOOR : 0;
	iWorth += mcCodes.HasLock(uiUnit) ? (IsLeftOpen(uiUnit) ? BURGLE_OPEN : 0) : BURGLE_POOR;
	iWorth += (FindWindowInto(uiUnit, NULL) != CITY_WINDOW_NONE) ? BURGLE_WINDOW : 0;
	return iWorth + (mcCodes.IsStrong(uiUnit) ? BURGLE_STRONG : 0);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether nobody else's home, firm or shop is got to by the same door from the street.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::HasOwnDoor(uint16 uiUnit)
{
	SCityHome*	psHome;
	SCityHome*	psOther;
	uint16		uiDoor;
	size		ui;

	psHome = msParts.pcCity->GetRooms()->GetHome(uiUnit);
	uiDoor = msParts.pcWays->GetRoomWay(psHome->uiFirstRoom)->uiDoor;
	if (uiDoor == CITY_NONE)
	{
		return false;
	}
	//Those of one lot are together.
	for (ui = uiUnit; ui > 0; ui--)
	{
		psOther = msParts.pcCity->GetRooms()->GetHome(ui - 1);
		if (psOther->uiLot != psHome->uiLot)
		{
			break;
		}
		if (msParts.pcWays->GetRoomWay(psOther->uiFirstRoom)->uiDoor == uiDoor)
		{
			return false;
		}
	}
	for (ui = (size)uiUnit + 1; ui < msParts.pcCity->GetRooms()->NumHomes(); ui++)
	{
		psOther = msParts.pcCity->GetRooms()->GetHome(ui);
		if (psOther->uiLot != psHome->uiLot)
		{
			break;
		}
		if (msParts.pcWays->GetRoomWay(psOther->uiFirstRoom)->uiDoor == uiDoor)
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// With everybody out, and nobody there who was robbed not long ago.  Not where many sleep in one room.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::IsHomeToBurgle(uint16 uiDwelling)
{
	uint16	uiHousehold;
	uint16	uiWho;

	uiHousehold = mpHouseholds->GetDwelling(uiDwelling)->uiHousehold;
	if ((GetArea(uiDwelling)->uiHome == CITY_NONE) || (uiHousehold == BEHAVIOUR_NONE) || IsSleepersKind(GetArea(uiDwelling)->uiKind) || (mpHouseholds->Get(uiHousehold)->uiFirst == BEHAVIOUR_NONE) || !IsEverybodyOut(uiHousehold))
	{
		return false;
	}
	for (uiWho = mpHouseholds->Get(uiHousehold)->uiFirst; uiWho != BEHAVIOUR_NONE; uiWho = mpHouseholds->GetNext(uiWho))
	{
		if (IsRobbedLately(uiWho) || IsAimedAt(uiWho) || (GetGrief()->GetSadness(uiWho) != 0))
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Shut, with something on its shelves.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::IsShopToBurgle(uint16 uiShop)
{
	SHomeArea*	psArea;
	size		ui;

	psArea = GetArea(uiShop);
	if ((psArea->uiArea != HA_Shop) || (psArea->uiHome == CITY_NONE) || (GetShelf(uiShop) == ITEM_NONE) || (CountHeld(GetShelf(uiShop), PIT_Valuable) == 0) || !IsLocked(psArea->uiHome))
	{
		return false;
	}
	for (ui = 0; ui < NumCrimes(); ui++)
	{
		if ((GetCrime(ui)->uiWhat == uiShop) && (GetCrime(ui)->uiKind != CRM_CarTheft))
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// In the street by its door.
//
//////////////////////////////////////////////////////////////////////////
SPlace CCityBehaviour::GetOutsideOf(uint16 uiArea)
{
	SCityLot*	psLot;
	uint16		uiUnit;
	uint16		uiDoor;

	uiUnit = GetArea(uiArea)->uiHome;
	uiDoor = (uiUnit != CITY_NONE) ? msParts.pcWays->GetRoomWay(msParts.pcCity->GetRooms()->GetHome(uiUnit)->uiFirstRoom)->uiDoor : (uint16)CITY_NONE;
	if (uiDoor != CITY_NONE)
	{
		return MakeCellPlace(msParts.pcWays->GetDoor(uiDoor)->sOutside);
	}
	psLot = GetLot(GetArea(uiArea)->uiLot);
	return MakeCellPlace(SInt32Vec2(psLot->uiDoorX, psLot->uiDoorY));
}


//////////////////////////////////////////////////////////////////////////
//
// By a wardrobe in a home, or by a shop's shelves.
//
//////////////////////////////////////////////////////////////////////////
SPlace CCityBehaviour::FindWhereKept(uint16 uiArea)
{
	uint32	uiSpot;

	if (GetArea(uiArea)->uiArea == HA_Shop)
	{
		return mpItems->GetHolder(GetShelf(uiArea))->sPlace;
	}
	uiSpot = msParts.pcHomes->FindSpot(uiArea, PAT_Wardrobe);
	return GetSpot((uiSpot != HOME_SPOTS_NONE) ? uiSpot : GetArea(uiArea)->uiFirstSpot)->sPlace;
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever's nearest to them and as ready for it, or BEHAVIOUR_NONE.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityBehaviour::FindPartner(SCrime* psCrime, CArrayTemplate<uint16>* pauiProne)
{
	SInt32Vec2	sCell;
	uint16		uiWith;
	uint16		uiFound;
	size		ui;
	int32		iFar;
	int32		iNearest;

	sCell = GetPlaceCell(GetPlace(psCrime->uiWho));
	uiFound = BEHAVIOUR_NONE;
	iNearest = PARTNER_COMES + 1;
	for (ui = 0; ui < pauiProne->NumElements(); ui++)
	{
		uiWith = *pauiProne->Get(ui);
		iFar = GetCellsApart(sCell, GetPlaceCell(GetPlace(uiWith)));
		if ((uiWith != psCrime->uiWho) && (iFar < iNearest) && (GetHomeArea(uiWith)->uiHome != GetArea(psCrime->uiWhat)->uiHome) && (mpTies->GetFeeling(psCrime->uiWho, uiWith) >= 0))
		{
			iNearest = iFar;
			uiFound = uiWith;
		}
	}
	return uiFound;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
uint8 CCityBehaviour::FindWayIn(SCrime* psCrime)
{
	uint16	uiUnit;

	uiUnit = GetArea(psCrime->uiWhat)->uiHome;
	if ((FindCrimeBy(psCrime->uiWho) == psCrime) && (FindWindowInto(uiUnit, NULL) != CITY_WINDOW_NONE))
	{
		return WI_Open;		//They don't need the door.
	}
	if (KnowsCode(psCrime->uiWho, uiUnit) && mcCodes.HasLock(uiUnit))
	{
		return WI_Code;
	}
	if (!IsLocked(uiUnit))
	{
		return WI_Open;
	}
	if (Random(0, 99) < WATCHED_CHANCE)
	{
		return WI_Watched;
	}
	return (Random(0, 99) < (mcCodes.IsStrong(uiUnit) ? STRONG_CHANCE : FORCED_CHANCE)) ? WI_Forced : WI_None;
}


//////////////////////////////////////////////////////////////////////////
//
// The nearest of those who are at home in the building, or next door, and awake.  They listen for it if there's been one there lately.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityBehaviour::FindWhoHears(SCrime* psCrime)
{
	SInt32Vec2	sCell;
	uint16		uiWho;
	uint16		uiFound;
	int32		iFar;
	int32		iNearest;
	bool		bLately;

	sCell = GetPlaceCell(GetOutsideOf(psCrime->uiWhat));
	uiFound = BEHAVIOUR_NONE;
	iNearest = INT32_MAX;
	bLately = false;
	for (uiWho = 0; uiWho < NumWhos(); uiWho++)
	{
		if ((uiWho == psCrime->uiWho) || (uiWho == psCrime->uiWith) || !HasHome(uiWho))
		{
			continue;
		}
		iFar = (GetHomeArea(uiWho)->uiLot == GetArea(psCrime->uiWhat)->uiLot) ? 0 : GetCellsApart(sCell, GetHomeCell(uiWho));
		if (iFar > NEIGHBOUR_FAR)
		{
			continue;
		}
		bLately = bLately || IsRobbedLately(uiWho);
		if ((iFar < iNearest) && (GetCreature(uiWho)->uiAge >= CAG_Teen) && (GetCreature(uiWho)->uiLife == CLF_Well) && !IsAsleep(uiWho) && IsHome(uiWho))
		{
			iNearest = iFar;
			uiFound = uiWho;
		}
	}
	return (Random(0, 99) < (bLately ? HEARD_LATELY : HEARD_CHANCE)) ? uiFound : (uint16)BEHAVIOUR_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// Another code, and a stronger door if it was forced and they can pay for one.  A shop always can.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::MakeSafe(uint16 uiWhat, uint16 uiHow)
{
	uint16	uiHousehold;
	uint16	uiUnit;

	uiUnit = GetArea(uiWhat)->uiHome;
	mcCodes.Change(uiUnit);
	MakeWindowsSafe(uiWhat);
	if (uiHow != WI_Forced)
	{
		return;
	}
	if (uiWhat >= msParts.pcHomes->NumDwellings())
	{
		mcCodes.Strengthen(uiUnit);
		return;
	}
	uiHousehold = mpHouseholds->GetDwelling(uiWhat)->uiHousehold;
	if ((uiHousehold != BEHAVIOUR_NONE) && (mpHouseholds->Get(uiHousehold)->iMoney >= DOOR_PRICE + DOOR_KEEPS) && PayFor(mpHouseholds->Get(uiHousehold)->uiFirst, DOOR_PRICE))
	{
		mcCodes.Strengthen(uiUnit);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// They've got its door open, or that of what it's got to through.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::HasBrokenIn(uint16 uiWho, uint16 uiUnit)
{
	SCrime*	psCrime;
	SJob*	psJob;
	uint16	uiInto;

	psJob = FindJobOf(uiWho);
	if ((psJob != NULL) && (psJob->uiState > JS_Gathers))
	{
		uiInto = GetArea(psJob->uiWhat)->uiHome;
		return (uiInto == uiUnit) || (mcCodes.GetOuter(uiInto) == uiUnit);
	}
	psCrime = FindCrimeBy(uiWho);
	if ((psCrime == NULL) || (psCrime->uiKind != CRM_Burglary) || (psCrime->uiWho != uiWho) || (psCrime->uiState == CRS_Going))
	{
		return false;
	}
	uiInto = GetArea(psCrime->uiWhat)->uiHome;
	return (uiInto == uiUnit) || (mcCodes.GetOuter(uiInto) == uiUnit);
}
