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
#include "BaseLib/Logger.h"
#include "ProceduralLib/PersonTasks.h"
#include "SiberCityLib/CityMaker.h"
#include "SiberCityLib/CitySimulation.h"
#include "SiberCityLib/ShopTables.h"
#include "SiberCityLib/Valuables.h"
#include "StandardLib/Objects.h"
#include "TestLib/Assert.h"
#include "TestCityHelpers.h"


#define STORES_SEED			3
#define STORES_FROM			(15 * 60)	//The minute of the day at which people start to be watched, for
#define STORES_MINUTES		240			//so long: many shop on their way home.
#define TOYS_MOST			(VA_Bonsai - VA_Ball)


//////////////////////////////////////////////////////////////////////////
//
// A supermarket has a bay of trolleys, a till that's paid at and somewhere behind it for a cashier, and shelves.  A toy shop has toys, and
// nothing else.
//
//////////////////////////////////////////////////////////////////////////
static void TestStoresAreFitted(CCityBehaviour* pcPeople)
{
	CCityHomes*	pcHomes;
	CCityRooms*	pcRooms;
	SHomeArea*	psArea;
	uint32		uiItem;
	uint32		uiShelf;
	uint16		uiShop;
	uint8		uiRoom;
	int32		iSupermarkets;
	int32		iToyShops;
	int32		iOther;

	pcHomes = pcPeople->GetParts()->pcHomes;
	pcRooms = pcPeople->GetParts()->pcCity->GetRooms();
	iSupermarkets = 0;
	iToyShops = 0;
	iOther = 0;
	for (uiShop = (uint16)pcHomes->NumDwellings(); uiShop < pcHomes->NumAreas(); uiShop++)
	{
		psArea = pcHomes->GetArea(uiShop);
		if ((psArea->uiArea != HA_Shop) || (psArea->uiHome == CITY_NONE))
		{
			continue;
		}
		uiRoom = pcRooms->GetRoom(pcRooms->GetHome(psArea->uiHome)->uiFirstRoom)->uiKind;
		AssertTrue((pcHomes->FindSpot(uiShop, PAT_Trolley) == HOME_SPOTS_NONE) || (uiRoom == RK_Supermarket));
		if (uiRoom == RK_Supermarket)
		{
			AssertTrue(pcHomes->FindSpot(uiShop, PAT_Trolley) != HOME_SPOTS_NONE);
			AssertTrue(pcHomes->FindSpot(uiShop, PAT_Till) != HOME_SPOTS_NONE);
			AssertTrue(pcHomes->FindSpot(uiShop, PAT_Post) != HOME_SPOTS_NONE);
			AssertTrue(pcHomes->FindSpot(uiShop, PAT_Goods) != HOME_SPOTS_NONE);
			AssertTrue((psArea->uiServices & (1u << SV_Food)) != 0);
			iSupermarkets++;
		}
		else if (uiRoom == RK_ToyShop)
		{
			AssertInt(SOLD_TOYS, pcPeople->GetBelongings()->GetSoldAt(uiShop));
			uiShelf = pcPeople->GetBelongings()->FindShelfOf(uiShop);
			AssertTrue(uiShelf != ITEM_NONE);
			AssertTrue(pcPeople->CountHeld(uiShelf, PIT_Valuable) >= TOYS_MOST);
			for (uiItem = pcPeople->GetItems()->GetFirstHeld(uiShelf); uiItem != ITEM_NONE; uiItem = pcPeople->GetItems()->GetNext(uiItem))
			{
				iOther += IsToy(pcPeople->GetItems()->GetState(uiItem)) ? 0 : 1;
			}
			iToyShops++;
		}
	}
	AssertTrue(iSupermarkets >= 3);
	AssertTrue(iToyShops >= 2);
	AssertInt(0, iOther);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a shop's window is on a side that's seen, with a storey over it for a sign to be on.
//
//////////////////////////////////////////////////////////////////////////
static bool HasFrontSeen(CCity* pcCity, uint16 uiRoom)
{
	SCityWindow*	psWindow;
	uint32			uiFirst;
	uint32			ui;
	int32			x;
	int32			y;

	uiFirst = pcCity->GetWindows()->GetFirst(uiRoom);
	for (ui = uiFirst; ui < uiFirst + pcCity->GetWindows()->NumIn(uiRoom); ui++)
	{
		psWindow = pcCity->GetWindows()->Get(ui);
		x = psWindow->uiX * PATTERN_SIZE + ((psWindow->uiSide == CS_East) ? PATTERN_SIZE - 1 : PATTERN_SIZE / 2);
		y = psWindow->uiY * PATTERN_SIZE + ((psWindow->uiSide == CS_South) ? PATTERN_SIZE - 1 : PATTERN_SIZE / 2);
		if ((psWindow->uiStorey == 0) && (psWindow->uiGlazing == GZ_Shop) && IsSeenSide(psWindow->uiSide) &&
			(pcCity->GetGrid()->GetKind(x, y, pcCity->GetGrid()->GetStoreyHeight(psWindow->uiX, psWindow->uiY, 1) + PATTERN_SIZE) != FK_Air))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static bool HasShopNeon(CCity* pcCity, uint16 uiRoom)
{
	SCityProp*	psProps;
	size		uiProps;
	int32		x;
	int32		y;

	for (y = 1; y < pcCity->GetGrid()->GetDepth(); y++)
	{
		for (x = 1; x < pcCity->GetGrid()->GetWidth(); x++)
		{
			if ((pcCity->GetRooms()->GetRoomAt(x, y - 1, 0) != uiRoom) && (pcCity->GetRooms()->GetRoomAt(x - 1, y, 0) != uiRoom))
			{
				continue;
			}
			for (uiProps = pcCity->GetGrid()->GetProps(x, y, &psProps); uiProps > 0; uiProps--, psProps++)
			{
				if (IsShopNeon(psProps->uiProp))
				{
					return true;
				}
			}
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Each hangs outside its own kind of shop, and every one of them has it that has somewhere for it.
//
//////////////////////////////////////////////////////////////////////////
static void TestShopSigns(CCity* pcCity)
{
	SCityProp*	psProps;
	size		uiProps;
	size		ui;
	uint16		uiNorth;
	uint16		uiWest;
	uint8		uiKind;
	int32		iTrolleys;
	int32		iRobots;
	int32		iFronts;
	int32		iWithout;
	int32		iWrong;
	int32		x;
	int32		y;

	iTrolleys = 0;
	iRobots = 0;
	iWrong = 0;
	iFronts = 0;
	iWithout = 0;
	for (y = 1; y < pcCity->GetGrid()->GetDepth(); y++)
	{
		for (x = 1; x < pcCity->GetGrid()->GetWidth(); x++)
		{
			uiProps = pcCity->GetGrid()->GetProps(x, y, &psProps);
			for (ui = 0; ui < uiProps; ui++)
			{
				if (!IsShopNeon(psProps[ui].uiProp))
				{
					continue;
				}
				uiKind = (uint8)((psProps[ui].uiProp == PR_NeonTrolley) ? RK_Supermarket : RK_ToyShop);
				uiNorth = pcCity->GetRooms()->GetRoomAt(x, y - 1, 0);
				uiWest = pcCity->GetRooms()->GetRoomAt(x - 1, y, 0);
				iWrong += (((uiNorth != CITY_NONE) && (pcCity->GetRooms()->GetRoom(uiNorth)->uiKind == uiKind)) || ((uiWest != CITY_NONE) && (pcCity->GetRooms()->GetRoom(uiWest)->uiKind == uiKind))) ? 0 : 1;
				iTrolleys += (uiKind == RK_Supermarket) ? 1 : 0;
				iRobots += (uiKind == RK_ToyShop) ? 1 : 0;
			}
		}
	}
	AssertInt(0, iWrong);
	for (ui = 0; ui < pcCity->GetRooms()->NumRooms(); ui++)
	{
		uiKind = pcCity->GetRooms()->GetRoom((uint16)ui)->uiKind;
		if (((uiKind == RK_Supermarket) || (uiKind == RK_ToyShop)) && HasFrontSeen(pcCity, (uint16)ui))
		{
			iFronts++;
			iWithout += HasShopNeon(pcCity, (uint16)ui) ? 0 : 1;
		}
	}
	gcLogger.Info2(IntToString(iTrolleys), " trolleys and ", IntToString(iRobots), " robots for ", IntToString(iFronts), " shops", NULL);
	AssertInt(0, iWithout);
	AssertTrue(iFronts >= 2);
	AssertTrue(iTrolleys >= 1);
	AssertTrue(iRobots >= 1);
}


//////////////////////////////////////////////////////////////////////////
//
// Only a home with a child in it wants toys, and a parent only sets out for them to where they're sold.
//
//////////////////////////////////////////////////////////////////////////
static void TestToysAreForChildren(CCityBehaviour* pcPeople)
{
	uint16	uiWho;
	uint16	uiHousehold;
	uint16	uiShop;
	uint8	uiThing;
	uint64	uiHas;
	int32	iWithToys;
	int32	iWrong;
	int32	iFor;
	int32	iSent;

	iWithToys = 0;
	iWrong = 0;
	iFor = 0;
	for (uiHousehold = 0; uiHousehold < pcPeople->GetHouseholds()->NumHouseholds(); uiHousehold++)
	{
		uiWho = pcPeople->GetHouseholds()->Get(uiHousehold)->uiFirst;
		if ((uiWho == BEHAVIOUR_NONE) || !pcPeople->HasHome(uiWho))
		{
			continue;
		}
		uiHas = pcPeople->GetBelongings()->Get(uiHousehold);
		for (uiThing = VA_Ball; uiThing < VA_Bonsai; uiThing++)
		{
			iWithToys += ((uiHas & ((uint64)1 << uiThing)) != 0) ? 1 : 0;
			iFor += pcPeople->GetBelongings()->IsFor(uiWho, uiThing) ? 1 : 0;
			iWrong += (!pcPeople->GetChildren()->IsChildIn(uiHousehold) && (pcPeople->GetBelongings()->IsFor(uiWho, uiThing) || ((uiHas & ((uint64)1 << uiThing)) != 0))) ? 1 : 0;
		}
	}
	AssertInt(0, iWrong);
	AssertTrue(iWithToys > 50);
	AssertTrue(iFor > iWithToys);		//There's something left for them to buy.

	iSent = 0;
	for (uiShop = (uint16)pcPeople->GetParts()->pcHomes->NumDwellings(); uiShop < pcPeople->GetParts()->pcHomes->NumAreas(); uiShop++)
	{
		if (pcPeople->GetBelongings()->GetSoldAt(uiShop) != SOLD_TOYS)
		{
			continue;
		}
		for (uiWho = 0; uiWho < pcPeople->NumWhos(); uiWho++)
		{
			uiHousehold = pcPeople->GetPerson(uiWho)->uiHousehold;
			if ((uiHousehold == BEHAVIOUR_NONE) || !pcPeople->HasHome(uiWho) || (pcPeople->GetLending()->FindGiftFor(uiWho) != BEHAVIOUR_NONE))
			{
				continue;
			}
			AssertTrue(!pcPeople->GetBelongings()->MayHaveFor(uiWho, uiShop) || pcPeople->GetChildren()->IsChildIn(uiHousehold));
			iSent += pcPeople->GetBelongings()->MayHaveFor(uiWho, uiShop) ? 1 : 0;
		}
		break;
	}
	AssertTrue(iSent > 0);
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever's in a supermarket has a trolley from its bay until they've brought it back, and it fills up on the way.  Nobody carries what's in
// it, and nobody has one anywhere else.  A child on the floor plays with a toy that its home has, and no two of a home with one.
//
//////////////////////////////////////////////////////////////////////////
static void TestTrolleysAndToysAreUsed(CCitySimulation* pcSimulation)
{
	CCityBehaviour*			pcPeople;
	CArrayTemplate<uint16>	auiLast;
	SPersonShown			sPerson;
	SPropShown				sTrolley;
	SOffer					sPlay;
	uint32					uiShop;
	uint16					uiWho;
	uint16					uiOther;
	uint16					uiTrolley;
	uint8					uiToy;
	int32					iMinute;
	int32					iEmptied;
	int32					iSeen;
	int32					iFull;
	int32					iPlaying;
	int32					iWithToy;
	int32					iSame;

	pcPeople = pcSimulation->GetBehaviour();
	memset(&sPlay, 0, sizeof(SOffer));
	sPlay.uiTask = PTA_PlayOnFloor;
	sPlay.uiAmount = 80;
	InitFilled(&auiLast, pcPeople->NumWhos(), (uint16)PR_Max);
	iEmptied = 0;
	iSeen = 0;
	iFull = 0;
	iPlaying = 0;
	iWithToy = 0;
	iSame = 0;
	for (iMinute = 0; iMinute < STORES_MINUTES; iMinute++)
	{
		TickMinutes(pcSimulation, 1);
		for (uiWho = 0; uiWho < pcPeople->NumWhos(); uiWho++)
		{
			uiTrolley = pcPeople->GetShops()->GetTrolley(uiWho);
			if (uiTrolley != PR_Max)
			{
				AssertInt(PTA_Shop, pcPeople->GetTaskOf(uiWho));
				uiShop = pcPeople->GetShops()->GetAt(pcPeople->GetPlace(uiWho));
				AssertTrue((uiShop == BEHAVIOUR_NONE) || (pcPeople->GetParts()->pcHomes->FindSpot((uint16)uiShop, PAT_Trolley) != HOME_SPOTS_NONE));
				iEmptied += ((*auiLast.Get(uiWho) != PR_Max) && (uiTrolley < *auiLast.Get(uiWho))) ? 1 : 0;
				iFull += (uiTrolley == PR_PushedTrolleyFull) ? 1 : 0;
				if (pcPeople->GetPeopleShown()->GetShown(uiWho, &sPerson))
				{
					AssertInt(TH_None, sPerson.eCarried);
					AssertTrue(pcPeople->GetPeopleShown()->FindTrolley(uiWho, &sPerson, &sTrolley));
					AssertInt(uiTrolley, sTrolley.uiProp);
					AssertInt(sPerson.iStorey, sTrolley.iStorey);
					iSeen++;
				}
			}
			*auiLast.Get(uiWho) = uiTrolley;

			uiToy = pcPeople->GetChildren()->FindToy(uiWho);
			iPlaying += (pcPeople->GetTaskOf(uiWho) == PTA_PlayOnFloor) ? 1 : 0;
			if (uiToy != VALUABLE_NONE)
			{
				AssertTrue(IsToy(uiToy));
				AssertTrue((pcPeople->GetBelongings()->Get(pcPeople->GetPerson(uiWho)->uiHousehold) & ((uint64)1 << uiToy)) != 0);
				AssertTrue(pcPeople->GetAmount(uiWho, &sPlay) > sPlay.uiAmount);
				for (uiOther = pcPeople->GetHouseholdOf(uiWho)->uiFirst; uiOther != BEHAVIOUR_NONE; uiOther = pcPeople->GetHouseholds()->GetNext(uiOther))
				{
					iSame += ((uiOther != uiWho) && (pcPeople->GetChildren()->FindToy(uiOther) == uiToy)) ? 1 : 0;
				}
				iWithToy++;
			}
		}
	}
	gcLogger.Info2(IntToString(iSeen), " looks at somebody with a trolley, ", IntToString(iFull), " of them full.  Children played for ", IntToString(iPlaying), " minutes, and ", IntToString(iWithToy), " with a toy", NULL);
	AssertInt(0, iEmptied);
	AssertInt(0, iSame);
	AssertTrue(iSeen > 100);
	AssertTrue(iFull > 30);
	AssertTrue(iWithToy * 2 > iPlaying);
	auiLast.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void TestCityStores(void)
{
	Ptr<CCitySimulation>	pSimulation;
	CCity					cCity;

	BeginTests();
	ObjectsInit();

	cCity.Init();
	MakeCity(&cCity, STORES_SEED, 128);
	pSimulation = OPMalloc<CCitySimulation>(&cCity, STORES_FROM);

	TestShopSigns(&cCity);
	TestStoresAreFitted(pSimulation->GetBehaviour());
	TestToysAreForChildren(pSimulation->GetBehaviour());
	TestTrolleysAndToysAreUsed(&pSimulation);

	pSimulation = NULL;
	cCity.Kill();
	ObjectsKill(false);
	TestStatistics();
}

