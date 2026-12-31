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
#include <string.h>
#include "BaseLib/IntegerHelper.h"
#include "CityChance.h"
#include "TableRows.h"
#include "RoomPlanner.h"


#define REACH_FLATS			6		//Game cells a flat may be deep, a house's room, and a room of pods or bunks.
#define REACH_HOUSE			5
#define REACH_BEDS			4
#define STUDIOS_FOR_TWO		72		//Of 100 of them.
#define DORMITORIES			12		//Of 100 low blocks of flats that are dormitories instead, and
#define DORMITORIES_BY_WORK	58		//of 100 of those among the works.
#define BEDS_WIDE			4		//Game cells a room of them is: two rows and what's between.
#define BEDS_WASHROOM		13		//One of so many game cells of a storey of beds is a washroom's, and
#define BEDS_COMMON			16		//of so many is somewhere to sit.
#define BEDS_SHARED_LEAST	6		//Neither's made for less than this.
#define WAY_WORTH			8		//How many more game cells a new way has to serve than it takes.
#define STRIP_LEAST			3		//The least depth a flat has.
#define HOUSE_STRIP_LEAST	2
#define FLAT_NARROWEST		3
#define PENTHOUSE_STOREYS	8		//The least a building has for there to be any at its top.
#define REACH_OFFICES		5
#define BESIDE_BIG			4		//How far on each side of the stair there's a corridor for them to be against.
#define REACH_BY_STAIR		3		//How deep the small rooms are where there's one big one.
#define BIG_ROOM_GAP		2		//Game cells of the corridor that are left for the big room to be come into by.
#define BIG_ROOM_LEAST		6		//Less than this that's by itself goes to the rooms beside it.
#define FIRM_ROOMS			6		//One with this many has a storey's next strip taken by another.
#define RECEPTION_WIDE		4
#define RECEPTION_DEEP		3
#define MACHINE_WAY			7		//The most a way goes into a machine hall that has no stair.
#define REACH_SHOPS			7
#define STACK_HOME_LEAST	4		//Game cells of a home in the slum.
#define STACK_TWO_LEAST		13		//With this much there are two.
#define STACK_BED_CELLS		4
#define STACK_BEDS_MOST		4


static const SOfficeRoom	gasOfficeRooms[] =
{
	{SP_OfficeGround,	RK_Toilets,		2,	100,	false},
	{SP_OfficeGround,	RK_Employment,	5,	12,		false},
	{SP_OfficeGround,	RK_Bins,		2,	100,	false},
	{SP_OfficeGround,	RK_Canteen,		5,	85,		false},
	{SP_OfficeGround,	RK_Boiler,		2,	100,	false},
	{SP_OfficeGround,	RK_PostRoom,	3,	90,		true},
	{SP_OfficeGround,	RK_Archive,		3,	80,		true},
	{SP_Offices,		RK_Toilets,		2,	100,	false},
	{SP_Offices,		RK_Meeting,		3,	70,		true},
	{SP_Management,		RK_Toilets,		2,	100,	false},
	{SP_Management,		RK_Boardroom,	5,	100,	true},
	{SP_Agencies,		RK_Toilets,		2,	100,	false},
	{SP_OpenOffice,		RK_Toilets,		2,	100,	false},
	{SP_OpenOffice,		RK_Meeting,		3,	80,		true},
	{SP_Terminals,		RK_Toilets,		2,	100,	false},
	{SP_Terminals,		RK_Supervisor,	2,	100,	true},
	{SP_Exchange,		RK_Toilets,		2,	100,	false},
	{SP_Squat,			RK_Toilets,		2,	100,	false},
	{SP_Machines,		RK_Toilets,		2,	100,	false},
	{SP_Machines,		RK_Operators,	3,	100,	true},
	{SP_Machines,		RK_Tapes,		3,	100,	true},
	{SP_Machines,		RK_Printers,	3,	100,	true},
	{SP_Market,			RK_Toilets,		2,	100,	false},
	{SP_Market,			RK_Bins,		2,	100,	false},
	{SP_Market,			RK_Stockroom,	3,	100,	true},
	{SP_PoliceGround,	RK_ChargeRoom,	5,	100,	true},
	{SP_PoliceGround,	RK_Toilets,		2,	100,	false},
	{SP_PoliceGround,	RK_Cell,		2,	100,	true},
	{SP_PoliceGround,	RK_Cell,		2,	100,	true},
	{SP_PoliceGround,	RK_Cell,		2,	100,	true},
	{SP_PoliceGround,	RK_Cell,		2,	100,	true},
	{SP_PoliceGround,	RK_LockerRoom,	3,	100,	true},
	{SP_PoliceGround,	RK_Interview,	2,	100,	true},
	{SP_PoliceGround,	RK_Evidence,	3,	100,	true},
	{SP_Police,			RK_RadioRoom,	4,	100,	true},
	{SP_Police,			RK_Toilets,		2,	100,	false},
	{SP_Police,			RK_Interview,	2,	100,	true},
	{SP_Police,			RK_Canteen,		4,	60,		false},
	{SP_PrisonGround,	RK_Visiting,	4,	100,	true},
	{SP_PrisonGround,	RK_Toilets,		2,	100,	false},
	{SP_PrisonGround,	RK_LockerRoom,	3,	100,	true},
	{SP_PrisonGround,	RK_Canteen,		8,	100,	true},
	{SP_PrisonGround,	RK_Workshop,	6,	100,	true},
	{SP_PrisonGround,	RK_Office,		3,	100,	true},
	{SP_Prison,			RK_Toilets,		2,	100,	false},
	{SP_Hospital,		RK_Clinic,		6,	100,	true},
	{SP_Hospital,		RK_Toilets,		2,	100,	false},
	{SP_Hospital,		RK_Pharmacy,	3,	100,	true},
	{SP_Hospital,		RK_Scanner,		3,	100,	true},
	{SP_Hospital,		RK_Surgery,		3,	100,	true},
	{SP_Hospital,		RK_Surgery,		3,	100,	true},
	{SP_Hospital,		RK_Surgery,		3,	100,	true},
	{SP_Hospital,		RK_Canteen,		4,	80,		false},
	{SP_Wards,			RK_Theatre,		4,	100,	true},
	{SP_Wards,			RK_Toilets,		2,	100,	false},
	{SP_SchoolGround,	RK_Toilets,		2,	100,	false},
	{SP_SchoolGround,	RK_Nursery,		5,	80,		true},
	{SP_SchoolGround,	RK_Office,		3,	100,	true},
	{SP_SchoolGround,	RK_Canteen,		5,	90,		false},
	{SP_School,			RK_Toilets,		2,	100,	false},
	{SP_Factory,		RK_Foreman,		3,	100,	true},
	{SP_Factory,		RK_Toilets,		2,	100,	false},
	{SP_Factory,		RK_LockerRoom,	3,	100,	true},
	{SP_Factory,		RK_Canteen,		4,	70,		false},
	{SP_Assembly,		RK_Foreman,		3,	100,	true},
	{SP_Assembly,		RK_Toilets,		2,	100,	false},
	{SP_Assembly,		RK_PartsStore,	3,	100,	true},
	{SP_Workshop,		RK_PartsStore,	3,	100,	true},
	{SP_Workshop,		RK_Toilets,		2,	100,	false},
	{SP_Warehouse,		RK_Dispatch,	3,	100,	true},
	{SP_Warehouse,		RK_Toilets,		2,	100,	false},
	{SP_Warehouse,		RK_LockerRoom,	3,	60,		true},
	{SP_Depot,			RK_Dispatch,	3,	100,	true},
	{SP_Depot,			RK_Toilets,		2,	100,	false},
	{SP_Depot,			RK_PartsStore,	3,	100,	true},
	{SP_Depot,			RK_Canteen,		4,	80,		false},
	{SP_Power,			RK_ControlRoom,	4,	100,	true},
	{SP_Power,			RK_Toilets,		2,	100,	false},
	{SP_Power,			RK_Switchroom,	3,	100,	true},
	{SP_Pumps,			RK_ControlRoom,	3,	100,	true},
	{SP_Pumps,			RK_Toilets,		2,	100,	false},
};


//Each plan from SP_OfficeGround on.
static const SFirmStorey	gasFirmStoreys[] =
{
	{SP_OfficeGround,	HK_Firm,		RK_Office,		2,	3},
	{SP_Offices,		HK_Firm,		RK_Office,		2,	3},
	{SP_Management,		HK_Firm,		RK_Manager,		4,	5},
	{SP_Agencies,		HK_Agency,		RK_Agency,		3,	3},
	{SP_PoliceGround,	HK_Police,		RK_Office,		3,	4},
	{SP_Police,			HK_Police,		RK_Office,		3,	4},
	{SP_PrisonGround,	HK_Prison,		RK_PrisonCell,	2,	2},
	{SP_Prison,			HK_Prison,		RK_PrisonCell,	2,	2},
	{SP_Hospital,		HK_Hospital,	RK_Ward,		4,	6},
	{SP_Wards,			HK_Hospital,	RK_Ward,		4,	7},
	{SP_SchoolGround,	HK_School,		RK_Classroom,	4,	6},
	{SP_School,			HK_School,		RK_Classroom,	4,	6},
	{SP_OpenOffice,		HK_Firm,		RK_OpenOffice,	0,	0},
	{SP_Terminals,		HK_Firm,		RK_Terminals,	0,	0},
	{SP_Exchange,		HK_Exchange,	RK_Exchange,	0,	0},
	{SP_Squat,			HK_Squat,		RK_Squat,		0,	0},
	{SP_Machines,		HK_Bureau,		RK_Machines,	0,	0},
	{SP_Market,			HK_Shop,		RK_Market,		0,	0},
	{SP_Factory,		HK_Factory,		RK_FactoryFloor,	0,	0},
	{SP_Assembly,		HK_Factory,		RK_Assembly,	0,	0},
	{SP_Workshop,		HK_Workshop,	RK_Workshop,	0,	0},
	{SP_Warehouse,		HK_Warehouse,	RK_Warehouse,	0,	0},
	{SP_StoreFloor,		HK_Warehouse,	RK_Warehouse,	0,	0},
	{SP_Depot,			HK_Depot,		RK_Garage,		0,	0},
	{SP_Power,			HK_Station,		RK_Turbines,	0,	0},
	{SP_Pumps,			HK_Station,		RK_Pumps,		0,	0},
	{SP_Loft,			HK_None,		RK_PlantRoom,	0,	0},
};


static_assert(NUM_ROWS(gasFirmStoreys) == SP_Max - SP_OfficeGround, "Each plan from SP_OfficeGround on has a row");


#define OFFICE_ROOMS		NUM_ROWS(gasOfficeRooms)


//////////////////////////////////////////////////////////////////////////
//
// All of these outlive it.  The cells are the city's, row by row.
//
//////////////////////////////////////////////////////////////////////////
void CRoomPlanner::Init(CCityLayout* pcLayout, CArrayTemplate<SBuiltCell>* pasCells, CCityRooms* pcRooms, CBuildingCrossings* pcCrossings)
{
	mpcLayout = pcLayout;
	mpasCells = pasCells;
	mpcRooms = pcRooms;
	mpcCrossings = pcCrossings;
	masRooms.Init();
	muiCutOff = 0;
	memset(maiShops, 0, sizeof(maiShops));
	miStations = 0;
	miStackShops = 0;
	muiLot = 0;
	mpsLot = NULL;
	mpsBuilding = NULL;
	meDistrict = CD_Max;
	mpsUnit = NULL;
	miUnit = 0;
	miStorey = 0;
	mePlan = SP_Open;
	muiHouse = CITY_NONE;
	miHouseStorey = 0;
	miHouseStoreys = 0;
	mbHouseBath = false;
	muiFirm = CITY_NONE;
	memset(mauiCells, 0, sizeof(mauiCells));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CRoomPlanner::Kill(void)
{
	masRooms.Kill();
	mpcCrossings = NULL;
	mpcRooms = NULL;
	mpasCells = NULL;
	mpcLayout = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// How many rooms of all the lots planned can't be got to.
//
//////////////////////////////////////////////////////////////////////////
size CRoomPlanner::NumCutOff(void) const { return muiCutOff; }


//////////////////////////////////////////////////////////////////////////
//
// Every storey of a building, but for what's hardly one.
//
//////////////////////////////////////////////////////////////////////////
void CRoomPlanner::Plan(size uiLot, SLotBuilding* psBuilding)
{
	int32	iUnit;

	muiLot = uiLot;
	mpsLot = mpcLayout->GetLots()->Get(uiLot);
	mpsBuilding = psBuilding;
	if ((psBuilding->iUnits == 0) || ((psBuilding->eKind != BK_Shanty) && (psBuilding->eKind != BK_Stack) && (mpsLot->eUse != LU_Apartments) && (mpsLot->eUse != LU_Hotel) &&
		(mpsLot->eUse != LU_Offices) && (mpsLot->eUse != LU_DataHall) && (mpsLot->eUse != LU_Shops) && !IsWorks()))
	{
		return;
	}
	meDistrict = mpcLayout->GetDistrictOf(mpsLot);
	mcRandom.Init((uint32)(mpsLot->cRect.GetLeft() * 0x10003 + mpsLot->cRect.GetTop() * 977 + 11));
	mpcRooms->AddLot(uiLot);
	for (iUnit = 0; iUnit < psBuilding->iUnits; iUnit++)
	{
		PlanUnit(iUnit);
	}
	mcRandom.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EStoreyPlan CRoomPlanner::PickPlan(int32 iStorey)
{
	int32	iDormitories;

	if (mpsLot->eUse == LU_Shops)
	{
		if ((mpsBuilding->eKind == BK_Showroom) && ((iStorey == 0) || (mpsLot->eDealer == DL_Smart)))
		{
			return (iStorey == 0) ? SP_Shop : SP_Agencies;
		}
		if (((mpsBuilding->eKind == BK_Small) || (mpsBuilding->eKind == BK_Showroom)) && (iStorey > 0))
		{
			return SP_Flats;	//There may be no more there than the head of the stair.
		}
		if ((mpsBuilding->eKind == BK_ShopRow) || (mpsBuilding->eKind == BK_Small))
		{
			return (iStorey == 0) ? SP_Shop : (((iStorey == 1) && (GetChance(GetStairCorner(mpsUnit).x, GetStairCorner(mpsUnit).y, CH_HouseAgency) < 18)) ? SP_Agencies : SP_House);
		}
		if (iStorey == 0)
		{
			return (mpsBuilding->eKind == BK_MarketHall) ? SP_Market : SP_Arcade;
		}
		if ((iStorey == 1) && (mpsBuilding->eKind != BK_Grown))
		{
			return SP_Arcade;
		}
		return (GetChance(GetStairCorner(mpsUnit).x + iStorey, GetStairCorner(mpsUnit).y, CH_FlatsAgency) < 25) ? SP_Agencies : SP_Flats;
	}
	if ((mpsLot->eUse == LU_Offices) || (mpsLot->eUse == LU_DataHall))
	{
		return PickOfficePlan(iStorey);
	}
	if (IsWorks())
	{
		return PickWorksPlan(iStorey);
	}
	if (mpsBuilding->eKind == BK_Shanty)
	{
		return SP_Shanty;
	}
	if (mpsBuilding->eKind == BK_Stack)
	{
		return ((iStorey == 0) && IsStackShop()) ? SP_Shop : SP_Stack;
	}
	if ((mpsBuilding->eKind == BK_Capsules) && ((mpsLot->eUse == LU_Hotel) || (GetChance(mpsLot->cRect.GetLeft(), mpsLot->cRect.GetTop(), CH_CapsuleFlats) < 25)))
	{
		return SP_Pods;
	}
	if (mpsLot->eUse == LU_Hotel)
	{
		return SP_Hotel;
	}
	if (mpsBuilding->eKind == BK_HouseRow)
	{
		return SP_House;
	}
	iDormitories = ((meDistrict == CD_LightIndustry) || (meDistrict == CD_Industry)) ? DORMITORIES_BY_WORK : DORMITORIES;
	if ((mpsLot->iStoreys < PENTHOUSE_STOREYS) && (GetChance(mpsLot->cRect.GetLeft(), mpsLot->cRect.GetTop(), CH_Dormitory) < iDormitories))
	{
		return SP_Dormitory;
	}
	if ((iStorey == mpsUnit->iStoreys - 1) && ((mpsLot->iStoreys >= PENTHOUSE_STOREYS) || (mpsBuilding->eKind == BK_Terraces)))
	{
		return SP_Penthouses;
	}
	return SP_Flats;
}


//////////////////////////////////////////////////////////////////////////
//
// What each storey of an office building is.  Management has the top of a
// tall one, and here and there a floor has been empty long enough to be lived
// on.
//
//////////////////////////////////////////////////////////////////////////
EStoreyPlan CRoomPlanner::PickOfficePlan(int32 iStorey)
{
	int32	iChance;

	if (mpsLot->eUse == LU_DataHall)
	{
		return SP_Machines;
	}
	if (iStorey == 0)
	{
		return SP_OfficeGround;
	}
	if ((iStorey == mpsUnit->iStoreys - 1) && (mpsUnit->iStoreys >= 4))
	{
		return SP_Management;
	}
	if ((iStorey == 1) && (GetChance(mpsLot->cRect.GetLeft(), mpsLot->cRect.GetTop(), CH_FirstOffice) < 10))
	{
		return SP_Exchange;
	}
	iChance = GetChance(mpsLot->cRect.GetLeft() + iStorey, mpsLot->cRect.GetTop(), CH_OfficePlan);
	if (iChance < 7)
	{
		return SP_Squat;
	}
	return (iChance < 45) ? SP_OpenOffice : ((iChance < 65) ? SP_Terminals : SP_Offices);
}


//////////////////////////////////////////////////////////////////////////
//
// How many storeys its glass lift goes by: the outer cells of a tower's top may be a few lower than the rest.
//
//////////////////////////////////////////////////////////////////////////
int32 CRoomPlanner::GetGlassStoreys(void)
{
	SInt32Vec2	sLift;
	SInt32Vec2	sStep;
	int32		iStoreys;

	sLift = GetInLot(mpsUnit->sGlass);
	sStep = GetSideStep(mpsUnit->eGlassSide);
	iStoreys = 0;
	while ((iStoreys < mpsUnit->iStoreys) && IsBuilt(sLift.x, sLift.y, iStoreys) && IsBuilt(sLift.x + sStep.x, sLift.y + sStep.y, iStoreys))
	{
		iStoreys++;
	}
	return iStoreys;
}


//////////////////////////////////////////////////////////////////////////
//
// A house is all of its unit, or two storeys at a time of what's over a
// shop.
//
//////////////////////////////////////////////////////////////////////////
void CRoomPlanner::PlanUnit(int32 iUnit)
{
	SRoomCore	sCore;

	miUnit = iUnit;
	mpsUnit = &mpsBuilding->asUnits[iUnit];
	miHouseStorey = 0;
	miHouseStoreys = 0;
	muiHouse = CITY_NONE;
	if (mpsUnit->bCore)
	{
		sCore.sStair = mpsUnit->sStair;
		sCore.eStairSide = mpsUnit->eStairSide;
		sCore.bLift = mpsUnit->bLift;
		sCore.sLift = mpsUnit->sLift;
		sCore.eLiftSide = mpsUnit->eLiftSide;
		sCore.iStoreys = mpsUnit->iStoreys;
		sCore.bGlass = false;
		sCore.bGoods = mpsUnit->bLift && IsGoodsUse(mpcLayout->GetLots()->Get(muiLot)->eUse);
		sCore.uiGlass = (uint16)(mpsUnit->bGlass ? mpcRooms->NumCores() + 1 : CITY_NONE);
		mpcRooms->AddCore(muiLot, &sCore);
		if (mpsUnit->bGlass)
		{
			sCore.sLift = mpsUnit->sGlass;
			sCore.eLiftSide = mpsUnit->eGlassSide;
			sCore.iStoreys = GetGlassStoreys();
			sCore.bGlass = true;
			sCore.bGoods = false;
			sCore.uiGlass = CITY_NONE;
			mpcRooms->AddCore(muiLot, &sCore);
		}
	}
	for (miStorey = 0; miStorey < mpsUnit->iStoreys; miStorey++)
	{
		mePlan = PickPlan(miStorey);
		if (mePlan == SP_Open)
		{
			continue;
		}
		if (mePlan == SP_House)
		{
			miHouseStorey++;
			if (miHouseStorey >= miHouseStoreys)
			{
				miHouseStorey = 0;
				mbHouseBath = false;
				DropBareHouse();
				miHouseStoreys = (mpsLot->eUse == LU_Shops) ? Lesser(mpsUnit->iStoreys - miStorey, 2) : mpsUnit->iStoreys;
				muiHouse = AddHome((mpsLot->eUse == LU_Shops) ? HK_OverShop : HK_House, 0);
			}
		}
		PlanStorey();
	}
	DropBareHouse();
}


//////////////////////////////////////////////////////////////////////////
//
// One over a shop that has room for its landing and nothing else isn't anybody's.
//
//////////////////////////////////////////////////////////////////////////
void CRoomPlanner::DropBareHouse(void)
{
	if ((muiHouse != CITY_NONE) && (mpcRooms->GetHome(muiHouse)->uiRooms == 0))
	{
		mpcRooms->RemoveHome(muiHouse);
	}
	muiHouse = CITY_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CRoomPlanner::PlanStorey(void)
{
	muiFirm = CITY_NONE;
	masRooms.ReInit();
	LoadStorey();
	if (mePlan != SP_Shanty)
	{
		MakeWays();
	}
	if (mePlan != SP_Shop)
	{
		MakeShacks();
	}
	miWashrooms = Greater(CountCells(PC_Free) / BEDS_WASHROOM, BEDS_SHARED_LEAST);
	miCommons = Greater(CountCells(PC_Free) / BEDS_COMMON, BEDS_SHARED_LEAST);
	if (mePlan == SP_Shop)
	{
		PlanShop();
	}
	else if (mePlan == SP_Arcade)
	{
		CutShops();
	}
	else if (IsWideOpen())
	{
		CutBesideBig();
	}
	else if (IsOffices())
	{
		CutOffices();
	}
	else if (mePlan == SP_Stack)
	{
		CutStack();
	}
	if (!IsOffices() && !IsShops() && (mePlan != SP_Stack))
	{
		CutHomes();
	}
	KeepTogether();
	if (IsWideOpen())
	{
		FillRest();
	}
	GiveLeftOver();
	if (IsHouse())
	{
		NameHouseRooms();
	}
	else
	{
		MendHomes();
	}
	WriteRooms();
	WriteWalls();
	PutDoors();
	PutRoofDoors();
	LetOutToShacks();
}


//////////////////////////////////////////////////////////////////////////
//
// One after another along each strip, and what's everybody's in what's left of a building that isn't a house.
//
//////////////////////////////////////////////////////////////////////////
void CRoomPlanner::CutHomes(void)
{
	SPlanStrip	sStrip;
	ERoomKind	eStore;
	int32		iStores;

	while (FindNextStrip(&sStrip, IsHouse() ? HOUSE_STRIP_LEAST : STRIP_LEAST))
	{
		CutStrip(&sStrip);
	}
	for (iStores = 0; !IsHouse() && (iStores < 2) && FindStrip(&sStrip, 1, GetReach(), false) && (sStrip.iCells >= 2); iStores++)
	{
		eStore = ((miStorey == 0) && !HasRoom(RK_Bins)) ? RK_Bins : (((miStorey == 0) && !HasRoom(RK_Boiler)) ? RK_Boiler : RK_Store);
		FillRoom(&sStrip, 0, Lesser(sStrip.iLength, 4), 0, STRIP_LEAST, AddRoom(eStore, CITY_NONE));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Each part of what's round the stair is a home, or two if it's large enough: one by the foot of the flights and one by the head, so
// that both are beside the way.
//
//////////////////////////////////////////////////////////////////////////
void CRoomPlanner::CutStack(void)
{
	SInt32Vec2	sStair;
	uint16		uiRoom;
	int32		iCells;
	int32		iHalf;
	int32		iHalves;
	int32		iCount;
	int32		x;
	int32		y;
	int32		iX;
	int32		iY;
	bool		bAlongX;
	bool		bSecond;

	sStair = GetInLot(GetStairCorner(mpsUnit));
	bAlongX = IsStairAlongX(mpsUnit);
	for (y = 0; y < mpsLot->cRect.GetHeight(); y++)
	{
		for (x = 0; x < mpsLot->cRect.GetWidth(); x++)
		{
			iCells = (Get(x, y) == PC_Free) ? Flood(x, y, PC_Free, PLAN_ONE) : 0;
			if (iCells == 0)
			{
				continue;
			}
			iCount = 0;
			for (iY = 0; iY < mpsLot->cRect.GetHeight(); iY++)
			{
				for (iX = 0; iX < mpsLot->cRect.GetWidth(); iX++)
				{
					iCount += ((Get(iX, iY) == PLAN_ONE) && ((bAlongX ? iX - sStair.x : iY - sStair.y) > 0)) ? 1 : 0;
				}
			}
			iHalves = ((iCells >= STACK_TWO_LEAST) && (iCount >= STACK_HOME_LEAST) && (iCells - iCount >= STACK_HOME_LEAST)) ? 2 : 1;	//Each side of the stair has to be enough.
			for (iHalf = 0; (iHalf < iHalves) && (iCells >= STACK_HOME_LEAST); iHalf++)
			{
				uiRoom = AddRoom(RK_Shack, AddHome(HK_Shack, 0));
				iCount = 0;
				for (iY = 0; iY < mpsLot->cRect.GetHeight(); iY++)
				{
					for (iX = 0; iX < mpsLot->cRect.GetWidth(); iX++)
					{
						bSecond = (iHalves == 2) && ((bAlongX ? iX - sStair.x : iY - sStair.y) > 0);
						if ((Get(iX, iY) == PLAN_ONE) && (bSecond == (iHalf == 1)))
						{
							Set(iX, iY, uiRoom);
							iCount++;
						}
					}
				}
				mpcRooms->GetHome(masRooms.Get(uiRoom - PC_Room)->uiHome)->uiBeds = (uint8)Greater(Lesser(iCount / STACK_BED_CELLS, STACK_BEDS_MOST), 1);
			}
			ChangeAll(PLAN_ONE, PLAN_SEEN);
		}
	}
	ChangeAll(PLAN_SEEN, PC_Free);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CRoomPlanner::IsHouse(void) { return mePlan == SP_House; }


//////////////////////////////////////////////////////////////////////////
//
// A storey with firms on it, or that has had.
//
//////////////////////////////////////////////////////////////////////////
bool CRoomPlanner::IsOffices(void) { return mePlan >= SP_OfficeGround; }


//////////////////////////////////////////////////////////////////////////
//
// One big room round the stair, that no corridors go through.
//
//////////////////////////////////////////////////////////////////////////
bool CRoomPlanner::IsWideOpen(void) { return mePlan >= SP_OpenOffice; }


//////////////////////////////////////////////////////////////////////////
//
// How many game cells from a way its rooms may go back.
//
//////////////////////////////////////////////////////////////////////////
int32 CRoomPlanner::GetReach(void)
{
	if (IsOffices())
	{
		return IsWideOpen() ? REACH_BY_STAIR : REACH_OFFICES;
	}
	if (IsShops())
	{
		return REACH_SHOPS;
	}
	return IsHouse() ? REACH_HOUSE : (((mePlan == SP_Pods) || (mePlan == SP_Dormitory)) ? REACH_BEDS : REACH_FLATS);
}


//////////////////////////////////////////////////////////////////////////
//
// A game cell of the storey, by its place in the lot.
//
//////////////////////////////////////////////////////////////////////////
uint16 CRoomPlanner::Get(int32 x, int32 y)
{
	if ((x < 0) || (y < 0) || (x >= mpsLot->cRect.GetWidth()) || (y >= mpsLot->cRect.GetHeight()))
	{
		return PC_Outside;
	}
	return mauiCells[y * PLAN_SIDE + x];
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CRoomPlanner::Set(int32 x, int32 y, uint16 uiCell)
{
	mauiCells[y * PLAN_SIDE + x] = uiCell;
}


//////////////////////////////////////////////////////////////////////////
//
// NULL outside the lot.
//
//////////////////////////////////////////////////////////////////////////
SBuiltCell* CRoomPlanner::GetBuilt(int32 x, int32 y)
{
	if ((x < 0) || (y < 0) || (x >= mpsLot->cRect.GetWidth()) || (y >= mpsLot->cRect.GetHeight()))
	{
		return NULL;
	}
	return mpasCells->Get(mpcLayout->GetCellIndex(x + mpsLot->cRect.GetLeft(), y + mpsLot->cRect.GetTop()));
}


//////////////////////////////////////////////////////////////////////////
//
// A game cell of the city's by its place in the lot, and what's written of one
// in the lot, at the storey being planned.
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec2 CRoomPlanner::GetInLot(SInt32Vec2 sCell) { return SInt32Vec2(sCell.x - mpsLot->cRect.GetLeft(), sCell.y - mpsLot->cRect.GetTop()); }
SRoomCell* CRoomPlanner::GetRoomCell(int32 x, int32 y) { return mpcRooms->GetCell(x + mpsLot->cRect.GetLeft(), y + mpsLot->cRect.GetTop(), miStorey); }


//////////////////////////////////////////////////////////////////////////
//
// Whether the unit being planned has that storey there.
//
//////////////////////////////////////////////////////////////////////////
bool CRoomPlanner::IsBuilt(int32 x, int32 y, int32 iStorey)
{
	SBuiltCell*	psCell;

	psCell = GetBuilt(x, y);
	return (psCell != NULL) && (psCell->uiUnit == miUnit) && (iStorey >= psCell->uiLow) && (iStorey < psCell->uiStoreys);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether it's of the lot with nothing at the ground.
//
//////////////////////////////////////////////////////////////////////////
bool CRoomPlanner::IsOpenGround(int32 x, int32 y)
{
	SBuiltCell*	psCell;

	psCell = GetBuilt(x, y);
	return (psCell != NULL) && ((psCell->uiStoreys == 0) || (psCell->uiLow > 0));
}


//////////////////////////////////////////////////////////////////////////
//
// Whether what's outside the storey there is of the same lot and can be
// stood on: a lower part's roof, or open ground.
//
//////////////////////////////////////////////////////////////////////////
bool CRoomPlanner::IsRoof(int32 x, int32 y)
{
	SBuiltCell*	psCell;

	if (miStorey == 0)
	{
		return IsOpenGround(x, y);
	}
	psCell = GetBuilt(x, y);
	return (psCell != NULL) && (psCell->uiStoreys == miStorey) && (psCell->uiUnit == miUnit);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CRoomPlanner::LoadStorey(void)
{
	SInt32Vec2	sUp;
	SInt32Vec2	sStair;
	SInt32Vec2	sLift;
	int32		x;
	int32		y;

	for (y = 0; y < mpsLot->cRect.GetHeight(); y++)
	{
		for (x = 0; x < mpsLot->cRect.GetWidth(); x++)
		{
			Set(x, y, IsBuilt(x, y, miStorey) ? PC_Free : PC_Outside);
		}
	}
	if (mpsUnit->bCore)
	{
		sUp = GetSideStep(GetOppositeSide(mpsUnit->eStairSide));
		sStair = GetInLot(mpsUnit->sStair);
		Set(sStair.x, sStair.y, PC_Core);
		Set(sStair.x + sUp.x, sStair.y + sUp.y, PC_Core);
		if (mpsUnit->bLift)
		{
			sLift = GetInLot(mpsUnit->sLift);
			Set(sLift.x, sLift.y, PC_Core);
		}
		if (mpsUnit->bGlass)
		{
			sLift = GetInLot(mpsUnit->sGlass);
			Set(sLift.x, sLift.y, IsBuilt(sLift.x, sLift.y, miStorey) ? PC_Core : PC_Outside);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The ground storey's way starts at the front door if there's no stair.
// Round a stair it's what gets someone from the head of one flight to the
// foot of the next, by the lift, and in a stack no more than that.
//
//////////////////////////////////////////////////////////////////////////
void CRoomPlanner::MakeWays(void)
{
	SInt32Vec2	sCore;
	SInt32Vec2	sDoor;
	SInt32Vec2	sLanding;
	bool		bAlongX;
	int32		iMost;
	int32		iDeep;
	int32		iSide;
	int32		iAlong;
	int32		x;
	int32		y;

	bAlongX = IsStairAlongX(mpsUnit);
	iDeep = UNIT_CORE - ((mpsBuilding->eKind == BK_Stack) ? 1 : 0);
	if (mpsUnit->bCore)
	{
		sCore = GetInLot(GetStairCorner(mpsUnit));
		sCore.Init(sCore.x - 1, sCore.y - 1);
		for (y = bAlongX ? 1 : 0; y < (bAlongX ? iDeep : UNIT_CORE); y++)
		{
			for (x = bAlongX ? 0 : 1; x < (bAlongX ? UNIT_CORE : iDeep); x++)
			{
				MakeWay(SInt32Vec2(sCore.x + x, sCore.y + y));
			}
		}
	}
	if (mePlan == SP_Shop)
	{
		return;	//Everybody comes in through it.
	}
	if (miStorey == 0)
	{
		sDoor = GetFrontDoor();
		if (!mpsUnit->bCore)
		{
			MakeWay(sDoor);
		}
		Connect(sDoor);
		if (IsOffices() || IsShops())
		{
			MakeReception(sDoor);
		}
	}
	iMost = IsWideOpen() ? BESIDE_BIG : PLAN_SIDE;
	if (mpsUnit->bCore && !IsHouse() && (mePlan != SP_Squat) && (mePlan != SP_Stack))
	{
		if (bAlongX)
		{
			RunWay(SInt32Vec2(sCore.x - 1, sCore.y + UNIT_CORE - 1), SInt32Vec2(-1, 0), iMost);
			RunWay(SInt32Vec2(sCore.x + UNIT_CORE, sCore.y + UNIT_CORE - 1), SInt32Vec2(1, 0), iMost);
		}
		else
		{
			RunWay(SInt32Vec2(sCore.x + UNIT_CORE - 1, sCore.y - 1), SInt32Vec2(0, -1), iMost);
			RunWay(SInt32Vec2(sCore.x + UNIT_CORE - 1, sCore.y + UNIT_CORE), SInt32Vec2(0, 1), iMost);
		}
	}
	if (mpsUnit->bCore && mpsUnit->bGlass)
	{
		sLanding = GetSideStep(mpsUnit->eGlassSide);
		Connect(GetInLot(SInt32Vec2(mpsUnit->sGlass.x + sLanding.x, mpsUnit->sGlass.y + sLanding.y)));
	}
	for (iSide = 0; (miStorey == 0) && !IsHouse() && !IsWideOpen() && (iSide < CS_Max); iSide++)
	{
		if (mpsBuilding->aiBackDoors[iSide] >= 0)
		{
			iAlong = mpsBuilding->aiBackDoors[iSide] - GetStart(&mpsLot->cRect, !IsAlongX(iSide));
			Connect(GetInLot(GetCellInFrom(&mpsLot->cRect, (ECitySide)iSide, iAlong, 0)));
		}
	}
	if (!IsHouse() && !IsWideOpen())
	{
		MakeWaysOver();
	}
	while (!IsWideOpen() && (mePlan != SP_Stack) && AddWay(GetReach()))
	{
	}
}


//////////////////////////////////////////////////////////////////////////
//
// If it's nothing yet.
//
//////////////////////////////////////////////////////////////////////////
void CRoomPlanner::MakeWay(SInt32Vec2 sPlace)
{
	if (Get(sPlace.x, sPlace.y) == PC_Free)
	{
		Set(sPlace.x, sPlace.y, PC_Way);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// To where a walkway or a bridge goes over a road from this storey.
//
//////////////////////////////////////////////////////////////////////////
void CRoomPlanner::MakeWaysOver(void)
{
	SRoomCrossing*	psCrossing;
	size			ui;
	int32			iEnd;

	for (ui = 0; (mpcCrossings != NULL) && (ui < mpcCrossings->NumPicked()); ui++)
	{
		psCrossing = mpcCrossings->GetPicked(ui);
		for (iEnd = 0; (iEnd < 2) && (psCrossing->uiStorey == miStorey); iEnd++)
		{
			if (mpcLayout->GetCell(psCrossing->asEnds[iEnd].x, psCrossing->asEnds[iEnd].y)->uiLot == muiLot)
			{
				Connect(GetInLot(psCrossing->asEnds[iEnd]));
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The game cell the unit's front door is in the wall of, from the lot's
// north west.
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec2 CRoomPlanner::GetFrontDoor(void)
{
	SInt32Vec2	sStep;
	SInt32Vec2	sPlace;

	sStep = GetSideStep(GetOppositeSide(mpsLot->eFront));
	sPlace = GetInLot(GetLotPlace(mpsLot, mpsUnit->iDoorAlong, 0));
	while (IsOpenGround(sPlace.x, sPlace.y))
	{
		sPlace.Init(sPlace.x + sStep.x, sPlace.y + sStep.y);
	}
	return sPlace;
}


//////////////////////////////////////////////////////////////////////////
//
// The way is wide by the front door of an office building or an arcade.  Where there's no
// stair for it to lead to it goes on in, for rooms to be beside it.
//
//////////////////////////////////////////////////////////////////////////
void CRoomPlanner::MakeReception(SInt32Vec2 sDoor)
{
	SInt32Vec2	sIn;
	int32		iLong;
	int32		iAcross;
	int32		i;

	sIn = GetSideStep(GetOppositeSide(mpsLot->eFront));
	for (iAcross = 0; iAcross < RECEPTION_WIDE; iAcross++)
	{
		for (i = 0; i < RECEPTION_DEEP; i++)
		{
			MakeWay(SInt32Vec2(sDoor.x + sIn.x * i + abs(sIn.y) * (iAcross - 1), sDoor.y + sIn.y * i + abs(sIn.x) * (iAcross - 1)));
		}
	}
	iLong = Lesser(((sIn.x == 0) ? mpsLot->cRect.GetHeight() : mpsLot->cRect.GetWidth()) * 2 / 3, RECEPTION_DEEP + MACHINE_WAY);
	for (i = RECEPTION_DEEP; !mpsUnit->bCore && (i < iLong) && (Get(sDoor.x + sIn.x * i, sDoor.y + sIn.y * i) == PC_Free); i++)
	{
		Set(sDoor.x + sIn.x * i, sDoor.y + sIn.y * i, PC_Way);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Makes a way from a place to the nearest there is, with one corner at
// most if it can.  False if there's none to be got to.
//
//////////////////////////////////////////////////////////////////////////
bool CRoomPlanner::Connect(SInt32Vec2 sTo)
{
	int32	aiFrom[PLAN_SIDE * PLAN_SIDE];
	int32	aiNext[PLAN_SIDE * PLAN_SIDE];
	SInt32Vec2	sStep;
	int32	iNext;
	int32	iLast;
	int32	iPlace;
	int32	iSide;
	int32	iTurn;
	int32	iAt;
	int32	x;
	int32	y;

	if (Get(sTo.x, sTo.y) != PC_Free)
	{
		return Get(sTo.x, sTo.y) == PC_Way;
	}

	//From the place outwards, each cell going on in the direction it was got to from before it turns.
	memset(aiFrom, 0xff, sizeof(aiFrom));
	aiNext[0] = sTo.y * PLAN_SIDE + sTo.x;
	aiFrom[aiNext[0]] = aiNext[0];
	iLast = 1;
	for (iNext = 0; iNext < iLast; iNext++)
	{
		iAt = aiNext[iNext];
		x = iAt % PLAN_SIDE;
		y = iAt / PLAN_SIDE;
		if (Get(x, y) == PC_Way)
		{
			while (aiFrom[iAt] != iAt)
			{
				iAt = aiFrom[iAt];
				Set(iAt % PLAN_SIDE, iAt / PLAN_SIDE, PC_Way);
			}
			return true;
		}
		iTurn = 0;
		for (iSide = 0; iSide < CS_Max; iSide++)
		{
			sStep = GetSideStep((ECitySide)iSide);
			iTurn = (aiFrom[iAt] == iAt - sStep.y * PLAN_SIDE - sStep.x) ? iSide : iTurn;
		}
		for (iSide = 0; iSide < CS_Max; iSide++)
		{
			sStep = GetSideStep((ECitySide)((iTurn + iSide) & 3));
			iPlace = iAt + sStep.y * PLAN_SIDE + sStep.x;
			if (((Get(x + sStep.x, y + sStep.y) == PC_Free) || (Get(x + sStep.x, y + sStep.y) == PC_Way)) && (aiFrom[iPlace] == -1))
			{
				aiFrom[iPlace] = iAt;
				aiNext[iLast] = iPlace;
				iLast++;
			}
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Straight on as far as there's anything, but no more than iMost.
//
//////////////////////////////////////////////////////////////////////////
void CRoomPlanner::RunWay(SInt32Vec2 sFrom, SInt32Vec2 sStep, int32 iMost)
{
	int32	i;

	for (i = 0; (i < iMost) && (Get(sFrom.x, sFrom.y) == PC_Free); i++)
	{
		Set(sFrom.x, sFrom.y, PC_Way);
		sFrom.Init(sFrom.x + sStep.x, sFrom.y + sStep.y);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether there's a way straight in front of a place, any side of it.
//
//////////////////////////////////////////////////////////////////////////
bool CRoomPlanner::IsNearWay(int32 x, int32 y, int32 iReach)
{
	SInt32Vec2	sStep;
	int32		iSide;
	int32		i;

	for (iSide = 0; iSide < CS_Max; iSide++)
	{
		sStep = GetSideStep((ECitySide)iSide);
		for (i = 1; (i < iReach) && (Get(x + sStep.x * i, y + sStep.y * i) == PC_Free); i++)
		{
		}
		if (Get(x + sStep.x * i, y + sStep.y * i) == PC_Way)
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// How many places beside a new way's cell have no other near them.
//
//////////////////////////////////////////////////////////////////////////
int32 CRoomPlanner::CountNear(SInt32Vec2 sWay, SInt32Vec2 sStep, int32 iReach)
{
	SInt32Vec2	sSide;
	int32		iCount;
	int32		iSide;
	int32		i;

	iCount = 0;
	for (iSide = -1; iSide <= 1; iSide += 2)
	{
		sSide.Init(sStep.y * iSide, sStep.x * iSide);
		for (i = 1; (i <= iReach) && (Get(sWay.x + sSide.x * i, sWay.y + sSide.y * i) == PC_Free); i++)
		{
			iCount += IsNearWay(sWay.x + sSide.x * i, sWay.y + sSide.y * i, iReach) ? 0 : 1;
		}
	}
	return iCount;
}


//////////////////////////////////////////////////////////////////////////
//
// The straight way off those there are that's nearest to the most that has
// none near it, as far as it's any use.  False if none is worth it.
//
//////////////////////////////////////////////////////////////////////////
bool CRoomPlanner::AddWay(int32 iReach)
{
	SInt32Vec2	sStep;
	SInt32Vec2	sFrom;
	SInt32Vec2	sBest;
	SInt32Vec2	sBestStep;
	int32		iBest;
	int32		iBestLength;
	int32		iServed;
	int32		iNear;
	int32		iSide;
	int32		i;
	int32		x;
	int32		y;

	iBest = WAY_WORTH - 1;
	iBestLength = 0;
	sBest.Init(0, 0);
	sBestStep.Init(0, 0);
	for (y = 0; y < mpsLot->cRect.GetHeight(); y++)
	{
		for (x = 0; x < mpsLot->cRect.GetWidth(); x++)
		{
			for (iSide = 0; (iSide < CS_Max) && (Get(x, y) == PC_Way); iSide++)
			{
				sStep = GetSideStep((ECitySide)iSide);
				iServed = 0;
				for (i = 1; Get(x + sStep.x * i, y + sStep.y * i) == PC_Free; i++)
				{
					sFrom.Init(x + sStep.x * i, y + sStep.y * i);
					iNear = CountNear(sFrom, sStep, iReach);
					iServed += iNear;
					if ((iNear > 0) && (iServed - i > iBest))
					{
						iBest = iServed - i;
						iBestLength = i;
						sBest.Init(x, y);
						sBestStep = sStep;
					}
				}
			}
		}
	}
	for (i = 1; i <= iBestLength; i++)
	{
		Set(sBest.x + sBestStep.x * i, sBest.y + sBestStep.y * i, PC_Way);
	}
	return iBestLength > 0;
}


//////////////////////////////////////////////////////////////////////////
//
// Changes a place that's one thing, and all of the same that joins it, to
// another.  Returns how many there were, and whether any was beside a way.
//
//////////////////////////////////////////////////////////////////////////
int32 CRoomPlanner::Flood(int32 x, int32 y, uint16 uiFrom, uint16 uiTo, bool* pbBesideWay)
{
	int32		aiNext[PLAN_SIDE * PLAN_SIDE];
	SInt32Vec2	sStep;
	int32		iNext;
	int32		iLast;
	int32		iSide;
	bool		bWay;

	aiNext[0] = y * PLAN_SIDE + x;
	Set(x, y, uiTo);
	iLast = 1;
	bWay = false;
	for (iNext = 0; iNext < iLast; iNext++)
	{
		for (iSide = 0; iSide < CS_Max; iSide++)
		{
			sStep = GetSideStep((ECitySide)iSide);
			x = aiNext[iNext] % PLAN_SIDE + sStep.x;
			y = aiNext[iNext] / PLAN_SIDE + sStep.y;
			bWay = bWay || (Get(x, y) == PC_Way);
			if (Get(x, y) == uiFrom)
			{
				Set(x, y, uiTo);
				aiNext[iLast] = y * PLAN_SIDE + x;
				iLast++;
			}
		}
	}
	if (pbBesideWay != NULL)
	{
		*pbBesideWay = bWay;
	}
	return iLast;
}


//////////////////////////////////////////////////////////////////////////
//
// What no way inside gets to is a shack on the roof, with its door out onto
// that.  On the ground, or with nowhere for a door, it's a store, and so it is
// where nobody else goes out on the roof.
//
//////////////////////////////////////////////////////////////////////////
void CRoomPlanner::MakeShacks(void)
{
	SInt32Vec2	sPlace;
	ECitySide	eSide;
	uint16		uiRoom;
	int32		iCells;
	int32		x;
	int32		y;
	bool		bBesideWay;

	for (y = 0; y < mpsLot->cRect.GetHeight(); y++)
	{
		for (x = 0; x < mpsLot->cRect.GetWidth(); x++)
		{
			if (Get(x, y) == PC_Free)
			{
				iCells = Flood(x, y, PC_Free, PLAN_SEEN, &bBesideWay);
				if (!bBesideWay)
				{
					Flood(x, y, PLAN_SEEN, PLAN_ONE);
					if (((miStorey == 0) && (mePlan != SP_Shanty)) || IsOffices() || IsShops() || !FindRoofDoor(PLAN_ONE, &sPlace, &eSide))
					{
						uiRoom = AddRoom(RK_Store, CITY_NONE);
						masRooms.Get(uiRoom - PC_Room)->bReached = true;	//It's shut up.
					}
					else
					{
						uiRoom = AddRoom(RK_Shack, AddHome(HK_Shack, 1 + ((iCells > 4) ? 1 : 0)));
					}
					Flood(x, y, PLAN_ONE, uiRoom);
				}
			}
		}
	}
	ChangeAll(PLAN_SEEN, PC_Free);
}


//////////////////////////////////////////////////////////////////////////
//
// The next to cut rooms from: one beside the ways, or if there's no more of
// those one that's beside the stair for some of it.
//
//////////////////////////////////////////////////////////////////////////
bool CRoomPlanner::FindNextStrip(SPlanStrip* psDest, int32 iLeast) { return FindStrip(psDest, iLeast, GetReach(), false) || FindStrip(psDest, iLeast, GetReach(), true); }


//////////////////////////////////////////////////////////////////////////
//
// The strip with the most in it, beside a way and nowhere shallower than
// iLeast.  Its depth is no more than iMost, or half of what's between it
// and a way on the other side.  With bCore the stair may be some of what
// it's beside.  One narrower than a flat is only of use if it's to be
// shallow or a house's.  False if there's none.
//
//////////////////////////////////////////////////////////////////////////
bool CRoomPlanner::FindStrip(SPlanStrip* psDest, int32 iLeast, int32 iMost, bool bCore)
{
	SPlanStrip	sStrip;
	SInt32Vec2	sWay;
	int32		iSide;
	int32		iDepth;
	int32		iStart;
	int32		iRow;
	int32		iRows;
	int32		iLong;
	int32		iNarrowest;
	int32		i;
	uint16		uiFront;
	bool		bWay;

	psDest->iCells = 0;
	psDest->iLength = 0;
	iNarrowest = (IsHouse() || (iLeast < STRIP_LEAST)) ? 1 : FLAT_NARROWEST;
	for (iSide = 0; iSide < CS_Max; iSide++)
	{
		sStrip.sBack = GetSideStep((ECitySide)iSide);
		sStrip.sAlong.Init((sStrip.sBack.x == 0) ? 1 : 0, (sStrip.sBack.x == 0) ? 0 : 1);
		iRows = (sStrip.sBack.x == 0) ? mpsLot->cRect.GetHeight() : mpsLot->cRect.GetWidth();
		iLong = (sStrip.sBack.x == 0) ? mpsLot->cRect.GetWidth() : mpsLot->cRect.GetHeight();
		for (iRow = 0; iRow < iRows; iRow++)
		{
			sStrip.iLength = 0;
			sStrip.iCells = 0;
			iStart = 0;
			bWay = false;
			for (i = 0; i <= iLong; i++)
			{
				sWay.Init(sStrip.sAlong.x * i + sStrip.sAlong.y * iRow, sStrip.sAlong.y * i + sStrip.sAlong.x * iRow);
				iDepth = 0;
				uiFront = Get(sWay.x, sWay.y);
				if ((uiFront == PC_Way) || (bCore && (uiFront == PC_Core)))
				{
					while ((iDepth < 2 * iMost) && (Get(sWay.x + sStrip.sBack.x * (iDepth + 1), sWay.y + sStrip.sBack.y * (iDepth + 1)) == PC_Free))
					{
						iDepth++;
					}
					iDepth = (Get(sWay.x + sStrip.sBack.x * (iDepth + 1), sWay.y + sStrip.sBack.y * (iDepth + 1)) == PC_Way) ? (iDepth + 1) / 2 : iDepth;
					iDepth = Lesser(iDepth, iMost);
				}
				if (iDepth >= iLeast)
				{
					if (sStrip.iLength == 0)
					{
						iStart = i;
						sStrip.bWayFirst = uiFront == PC_Way;
						sStrip.bCore = false;
						bWay = false;
					}
					bWay = bWay || (uiFront == PC_Way);
					sStrip.bCore = sStrip.bCore || (uiFront == PC_Core);
					sStrip.aiDepths[sStrip.iLength] = iDepth;
					sStrip.iLength++;
					sStrip.iCells += iDepth;
				}
				else if (sStrip.iLength > 0)
				{
					if (bWay && (sStrip.iLength >= iNarrowest) && (sStrip.iCells > psDest->iCells))
					{
						sStrip.sFirst.Init(sStrip.sAlong.x * iStart + sStrip.sAlong.y * iRow, sStrip.sAlong.y * iStart + sStrip.sAlong.x * iRow);
						*psDest = sStrip;
					}
					sStrip.iLength = 0;
					sStrip.iCells = 0;
				}
			}
		}
	}
	return psDest->iCells > 0;
}


//////////////////////////////////////////////////////////////////////////
//
// How wide a room that's to be iWide is, along a strip from iFrom: all the way to
// its end if what's left after it would be too narrow, or if some of it is
// beside the stair.
//
//////////////////////////////////////////////////////////////////////////
int32 CRoomPlanner::FitWidth(const SPlanStrip* psStrip, int32 iFrom, int32 iWide, int32 iNarrowest)
{
	int32	iLeft;

	iLeft = psStrip->iLength - iFrom;
	return ((iLeft - iWide < iNarrowest) || psStrip->bCore) ? iLeft : iWide;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether there's only one game cell left along the strip.  It goes to the rooms
// beside it.
//
//////////////////////////////////////////////////////////////////////////
bool CRoomPlanner::LeaveNarrow(SPlanStrip* psStrip, int32 iFrom)
{
	if (psStrip->iLength - iFrom >= 2)
	{
		return false;
	}
	FillRoom(psStrip, iFrom, psStrip->iLength, 0, PLAN_SIDE, PLAN_LEFT_OVER);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CRoomPlanner::CutStrip(SPlanStrip* psStrip)
{
	switch (mePlan)
	{
	case SP_House:
		CutHouse(psStrip);
		break;
	case SP_Pods:
	case SP_Dormitory:
		CutBeds(psStrip);
		break;
	default:
		CutFlats(psStrip);
		break;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A room over some of the strip, from one place along it to before
// another, and from one back from the way to before another.
//
//////////////////////////////////////////////////////////////////////////
void CRoomPlanner::FillRoom(SPlanStrip* psStrip, int32 iFrom, int32 iTo, int32 iBack, int32 iBackTo, uint16 uiRoom)
{
	int32	i;
	int32	iIn;

	for (i = iFrom; i < iTo; i++)
	{
		for (iIn = iBack; iIn < Lesser(iBackTo, psStrip->aiDepths[i]); iIn++)
		{
			Set(psStrip->sFirst.x + psStrip->sAlong.x * i + psStrip->sBack.x * (iIn + 1), psStrip->sFirst.y + psStrip->sAlong.y * i + psStrip->sBack.y * (iIn + 1), uiRoom);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The most that some of the strip is deep.
//
//////////////////////////////////////////////////////////////////////////
int32 CRoomPlanner::GetDepth(SPlanStrip* psStrip, int32 iFrom, int32 iWide)
{
	int32	iDepth;
	int32	i;

	iDepth = 0;
	for (i = iFrom; i < Lesser(iFrom + iWide, psStrip->iLength); i++)
	{
		iDepth = Greater(iDepth, psStrip->aiDepths[i]);
	}
	return iDepth;
}


//////////////////////////////////////////////////////////////////////////
//
// Returns what its game cells are.
//
//////////////////////////////////////////////////////////////////////////
uint16 CRoomPlanner::AddRoom(ERoomKind eKind, uint16 uiHome)
{
	SPlanRoom*	psRoom;

	psRoom = masRooms.Add();
	psRoom->uiKind = (uint8)eKind;
	psRoom->uiHome = uiHome;
	psRoom->bReached = false;
	return (uint16)(PC_Room + masRooms.NumElements() - 1);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
uint16 CRoomPlanner::AddHome(EHomeKind eKind, int32 iBeds)
{
	SCityHome	sHome;

	memset(&sHome, 0, sizeof(SCityHome));
	sHome.uiLot = (uint16)muiLot;
	sHome.uiKind = (uint8)eKind;
	sHome.uiBeds = (uint8)iBeds;
	sHome.uiStorey = (uint8)miStorey;
	sHome.uiFirstRoom = CITY_NONE;
	return mpcRooms->AddHome(&sHome);
}


//////////////////////////////////////////////////////////////////////////
//
// What's next along a strip, that's no wider than iWide.
//
//////////////////////////////////////////////////////////////////////////
EHomeKind CRoomPlanner::PickFlat(int32 iWide, int32 iDeep, int32* piWide)
{
	int32	iStudios;
	int32	iShared;
	int32	iOpen;
	int32	iChance;

	iChance = mcRandom.Next(0, 99);
	*piWide = mcRandom.Next(FLAT_NARROWEST, 4);
	if (mePlan == SP_Hotel)
	{
		return HK_HotelRoom;
	}
	if (mePlan == SP_Penthouses)
	{
		if ((iWide < 5) || (iDeep < 4))
		{
			return HK_Studio;
		}
		*piWide = mcRandom.Next(6, 9);
		return HK_Penthouse;
	}

	//The rest are for families.
	iStudios = (meDistrict == CD_DenseHousing) ? 45 : ((meDistrict == CD_LightHousing) ? 30 : 55);
	iShared = iStudios + ((meDistrict == CD_LightHousing) ? 15 : 28);
	iOpen = iShared + ((meDistrict == CD_LightHousing) ? 13 : 2);
	if ((iChance >= iStudios) && (iChance < iShared) && (iWide >= 6) && (iDeep >= 5))
	{
		*piWide = mcRandom.Next(6, 8);
		return HK_SharedFlat;
	}
	if ((iChance >= iShared) && (iWide >= 5) && (iDeep >= 4))
	{
		*piWide = mcRandom.Next(5, 9);
		return (iChance < iOpen) ? HK_OpenPlan : HK_FamilyFlat;
	}
	return HK_Studio;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the storey has one of the kind so far.
//
//////////////////////////////////////////////////////////////////////////
bool CRoomPlanner::HasRoom(ERoomKind eKind)
{
	size	ui;

	for (ui = 0; ui < masRooms.NumElements(); ui++)
	{
		if (masRooms.Get(ui)->uiKind == eKind)
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// One flat after another, or a single one round the back of the stair.  The
// ground storey has the bins, the boiler and the caretaker first.
//
//////////////////////////////////////////////////////////////////////////
void CRoomPlanner::CutFlats(SPlanStrip* psStrip)
{
	EHomeKind	eKind;
	int32		iFrom;
	int32		iWide;

	if (psStrip->bCore)
	{
		CutFlat(psStrip, 0, psStrip->iLength, HK_Studio, psStrip->bWayFirst);
		return;
	}
	iFrom = 0;
	if ((miStorey == 0) && !HasRoom(RK_Bins) && (psStrip->iLength >= 10))
	{
		FillRoom(psStrip, 0, 2, 0, PLAN_SIDE, AddRoom(RK_Bins, CITY_NONE));
		FillRoom(psStrip, 2, 4, 0, PLAN_SIDE, AddRoom(RK_Boiler, CITY_NONE));
		CutFlat(psStrip, 4, 3, HK_Caretaker, false);
		iFrom = 7;
	}
	while (iFrom < psStrip->iLength)
	{
		eKind = PickFlat(psStrip->iLength - iFrom, GetDepth(psStrip, iFrom, 5), &iWide);
		iWide = FitWidth(psStrip, iFrom, iWide, FLAT_NARROWEST);
		CutFlat(psStrip, iFrom, iWide, eKind, mcRandom.Next(0, 1) == 0);
		iFrom += iWide;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A flat's rooms: from the way back, its bathroom and what it's come into,
// and then what has windows.  Its bathroom is at the end nearer the strip's
// start, or the other if it's turned.
//
//////////////////////////////////////////////////////////////////////////
void CRoomPlanner::CutFlat(SPlanStrip* psStrip, int32 iFrom, int32 iWide, EHomeKind eKind, bool bTurned)
{
	struct SFlatRoom
	{
		ERoomKind	eKind;
		int32		iFrom;		//Along the flat, and
		int32		iTo;
		int32		iBack;		//back from the way.
		int32		iBackTo;
	};

	SFlatRoom	asRooms[8];
	uint16		uiHome;
	int32		iRooms;
	int32		iDeep;
	int32		iFront;
	int32		iBath;
	int32		iBeds;
	int32		iBed;
	int32		i;

	iDeep = GetDepth(psStrip, iFrom, iWide);
	iRooms = 0;
	iBeds = 0;
	switch (eKind)
	{
	case HK_FamilyFlat:
		iFront = (iDeep >= 6) ? 3 : 2;
		iBath = (iWide >= 6) ? 2 : 1;
		iBed = (iWide >= 7) ? 2 : 0;	//Where the second bedroom ends.
		asRooms[iRooms++] = {RK_Hall, iBath, iBath + 1, 0, iFront};
		asRooms[iRooms++] = {RK_Living, iBed, iWide - ((iWide >= 8) ? 3 : 2), iFront, PLAN_SIDE};
		asRooms[iRooms++] = {RK_Kitchen, iBath + 1, iWide, 0, iFront};
		asRooms[iRooms++] = {RK_Bedroom, iWide - ((iWide >= 8) ? 3 : 2), iWide, iFront, PLAN_SIDE};
		if (iBed > 0)
		{
			asRooms[iRooms++] = {RK_Bedroom, 0, iBed, iFront, PLAN_SIDE};
		}
		asRooms[iRooms++] = {RK_Bathroom, 0, iBath, 0, iFront};
		iBeds = (iBed > 0) ? mcRandom.Next(3, 5) : mcRandom.Next(2, 3);
		break;

	case HK_SharedFlat:
		asRooms[iRooms++] = {RK_SharedKitchen, 0, iWide, 0, 3};
		for (iBed = 0; iBed + 1 < iWide; iBed += 2)
		{
			asRooms[iRooms++] = {RK_Bedroom, iBed, (iBed + 3 >= iWide) ? iWide : iBed + 2, 3, PLAN_SIDE};
			iBeds++;
		}
		asRooms[iRooms++] = {RK_Bathroom, 0, 2, 0, 2};
		break;

	case HK_OpenPlan:
	case HK_Penthouse:
		asRooms[iRooms++] = {RK_OpenPlan, 0, iWide, 0, PLAN_SIDE};
		if ((iWide >= 6) && (iDeep >= 5))
		{
			asRooms[iRooms++] = {RK_Bedroom, 0, (iWide >= 8) ? 3 : 2, 2, PLAN_SIDE};
		}
		asRooms[iRooms++] = {RK_Bathroom, 0, 2, 0, 2};
		iBeds = mcRandom.Next(1, (eKind == HK_Penthouse) ? 2 : 3);
		break;

	default:
		asRooms[iRooms++] = {RK_Studio, 0, iWide, 0, PLAN_SIDE};
		asRooms[iRooms++] = {RK_Bathroom, 0, (iDeep >= 4) ? 1 : 2, 0, (iDeep >= 4) ? 2 : 1};
		iBeds = (eKind == HK_Caretaker) ? 2 : (IsLikely(&mcRandom, STUDIOS_FOR_TWO) ? 2 : 1);
		break;
	}

	uiHome = AddHome(eKind, iBeds);
	for (i = 0; i < iRooms; i++)
	{
		FillRoom(psStrip, iFrom + (bTurned ? iWide - asRooms[i].iTo : asRooms[i].iFrom), iFrom + (bTurned ? iWide - asRooms[i].iFrom : asRooms[i].iTo), asRooms[i].iBack, asRooms[i].iBackTo, AddRoom(asRooms[i].eKind, uiHome));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Rooms of beds, each storey with washrooms and somewhere to sit first, as big as those who sleep there need.  A room of
// pods is a rectangle, so that they're in straight rows.
//
//////////////////////////////////////////////////////////////////////////
void CRoomPlanner::CutBeds(SPlanStrip* psStrip)
{
	ERoomKind	eKind;
	int32*		piWanted;	//Game cells of what isn't for sleeping in.
	int32		iFrom;
	int32		iWide;
	int32		iDepth;
	int32		iCells;

	for (iFrom = 0; iFrom < psStrip->iLength; iFrom += iWide)
	{
		//As far as it's all as deep, or FLAT_NARROWEST if that's further.
		iDepth = psStrip->aiDepths[iFrom];
		for (iWide = 1; (iFrom + iWide < psStrip->iLength) && (psStrip->bCore || (iWide < FLAT_NARROWEST) || (psStrip->aiDepths[iFrom + iWide] == iDepth)); iWide++)
		{
			iDepth = Lesser(iDepth, psStrip->aiDepths[iFrom + iWide]);
		}
		if (iWide < FLAT_NARROWEST)
		{
			return;		//What's left is found again if there's anything to be made of it.
		}

		piWanted = (miWashrooms > 0) ? &miWashrooms : ((miCommons > 0) ? &miCommons : NULL);
		eKind = (piWanted == &miWashrooms) ? RK_Washroom : ((piWanted == &miCommons) ? RK_Common : ((mePlan == SP_Pods) ? RK_Pods : RK_Bunks));
		if (!psStrip->bCore)
		{
			iCells = (piWanted != NULL) ? Greater((*piWanted + iDepth / 2) / iDepth, FLAT_NARROWEST) : BEDS_WIDE;
			iWide = (iWide - iCells >= ((piWanted != NULL) ? FLAT_NARROWEST : BEDS_WIDE)) ? iCells : iWide;
		}
		if (piWanted != NULL)
		{
			*piWanted -= iWide * iDepth;
			*piWanted = (*piWanted < BEDS_SHARED_LEAST) ? 0 : *piWanted;
		}
		FillRoom(psStrip, iFrom, iFrom + iWide, 0, (eKind == RK_Pods) ? iDepth : PLAN_SIDE, AddRoom(eKind, ((eKind == RK_Pods) || (eKind == RK_Bunks)) ? AddHome((eKind == RK_Pods) ? HK_Pods : HK_Dormitory, 0) : CITY_NONE));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A house's rooms are named once they're all there, but for its bathroom:
// that's by the way on the storey over its lowest, or on its only one, with
// the first room going round it.
//
//////////////////////////////////////////////////////////////////////////
void CRoomPlanner::CutHouse(SPlanStrip* psStrip)
{
	int32	iFrom;
	int32	iWide;
	int32	iLeft;

	for (iFrom = 0; iFrom < psStrip->iLength; iFrom += iWide)
	{
		iLeft = psStrip->iLength - iFrom;
		iWide = ((iLeft <= 3) || psStrip->bCore) ? iLeft : ((iLeft <= 6) ? iLeft - 2 : 3);
		FillRoom(psStrip, iFrom, iFrom + iWide, 0, PLAN_SIDE, AddRoom(RK_Bedroom, muiHouse));
		if (!mbHouseBath && (iWide >= 2) && ((miHouseStorey == 1) || (miHouseStoreys == 1)))
		{
			FillRoom(psStrip, iFrom + (psStrip->bWayFirst ? iWide - 1 : 0), iFrom + (psStrip->bWayFirst ? iWide : 1), 0, 2, AddRoom(RK_Bathroom, muiHouse));
			mbHouseBath = true;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether this building has a room that the storey's plan may have.
//
//////////////////////////////////////////////////////////////////////////
bool CRoomPlanner::IsOfficeRoom(const SOfficeRoom* psRoom)
{
	return (psRoom->uiPlan == mePlan) && (GetChance(mpsLot->cRect.GetLeft() + miStorey, mpsLot->cRect.GetTop() + miUnit, CH_OfficeRoom + psRoom->uiRoom) < psRoom->uiChance);
}


//////////////////////////////////////////////////////////////////////////
//
// The home that the storey's firm is, made when it has its first room.  A
// squat's a home indeed.
//
//////////////////////////////////////////////////////////////////////////
uint16 CRoomPlanner::GetFirm(void)
{
	EHomeKind	eKind;

	eKind = (EHomeKind)GetFirmStorey()->uiHome;
	if ((muiFirm == CITY_NONE) && (eKind != HK_None))
	{
		muiFirm = AddHome(eKind, 0);
	}
	return muiFirm;
}


//////////////////////////////////////////////////////////////////////////
//
// Small rooms against the corridor round the stair, wherever there's enough
// of it for the big one to be come into as well.
//
//////////////////////////////////////////////////////////////////////////
void CRoomPlanner::CutBesideBig(void)
{
	const SOfficeRoom*	psRoom;
	SPlanStrip			sStrip;
	size				ui;

	for (ui = 0; ui < OFFICE_ROOMS; ui++)
	{
		psRoom = &gasOfficeRooms[ui];
		if (IsOfficeRoom(psRoom) && FindStrip(&sStrip, HOUSE_STRIP_LEAST, GetReach(), false) && (sStrip.iLength >= psRoom->uiWide + BIG_ROOM_GAP))
		{
			FillRoom(&sStrip, 0, psRoom->uiWide, 0, PLAN_SIDE, AddRoom((ERoomKind)psRoom->uiRoom, psRoom->bFirm ? GetFirm() : (uint16)CITY_NONE));
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const SFirmStorey* CRoomPlanner::GetFirmStorey(void)
{
	size	ui;

	ui = 0;
	while (gasFirmStoreys[ui].uiPlan != mePlan)
	{
		ui++;
	}
	return &gasFirmStoreys[ui];
}


//////////////////////////////////////////////////////////////////////////
//
// What a storey that's nearly all one room has for it.
//
//////////////////////////////////////////////////////////////////////////
ERoomKind CRoomPlanner::GetBigRoom(void) { return (ERoomKind)GetFirmStorey()->uiRoom; }


//////////////////////////////////////////////////////////////////////////
//
// All that's left is the big one.
//
//////////////////////////////////////////////////////////////////////////
void CRoomPlanner::FillRest(void)
{
	int32	x;
	int32	y;

	for (y = 0; y < mpsLot->cRect.GetHeight(); y++)
	{
		for (x = 0; x < mpsLot->cRect.GetWidth(); x++)
		{
			if ((Get(x, y) == PC_Free) && (Flood(x, y, PC_Free, PLAN_SEEN) >= BIG_ROOM_LEAST))
			{
				Flood(x, y, PLAN_SEEN, AddRoom(GetBigRoom(), GetFirm()));
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// One after another along each strip: those the storey's to have, and then
// offices.  What's too narrow for one goes to those beside it.  In a prison what's too narrow for the next that it's to have is cells, as a
// canteen that has no room for a table is no use to anybody.
//
//////////////////////////////////////////////////////////////////////////
void CRoomPlanner::CutOffices(void)
{
	const SOfficeRoom*	psRoom;
	SPlanStrip			sStrip;
	size				uiNext;
	size				uiFirmRooms;
	int32				iFrom;
	int32				iWide;

	uiNext = 0;
	uiFirmRooms = 0;
	while (FindNextStrip(&sStrip, HOUSE_STRIP_LEAST))
	{
		if ((mePlan == SP_Offices) && (muiFirm != CITY_NONE) && (masRooms.NumElements() - uiFirmRooms >= FIRM_ROOMS))
		{
			muiFirm = CITY_NONE;	//The next room's another's.
			uiFirmRooms = masRooms.NumElements();
		}
		for (iFrom = 0; (iFrom < sStrip.iLength) && !LeaveNarrow(&sStrip, iFrom); iFrom += iWide)
		{
			while ((uiNext < OFFICE_ROOMS) && !IsOfficeRoom(&gasOfficeRooms[uiNext]))
			{
				uiNext++;
			}
			psRoom = (uiNext < OFFICE_ROOMS) ? &gasOfficeRooms[uiNext] : NULL;
			psRoom = ((psRoom != NULL) && (mePlan == SP_PrisonGround) && (sStrip.iLength - iFrom < psRoom->uiWide)) ? NULL : psRoom;
			iWide = (psRoom != NULL) ? psRoom->uiWide : mcRandom.Next(GetFirmStorey()->uiNarrowest, GetFirmStorey()->uiWidest);
			iWide = FitWidth(&sStrip, iFrom, iWide, 2);
			if (psRoom != NULL)
			{
				FillRoom(&sStrip, iFrom, iFrom + iWide, 0, PLAN_SIDE, AddRoom((ERoomKind)psRoom->uiRoom, psRoom->bFirm ? GetFirm() : (uint16)CITY_NONE));
				uiNext++;
			}
			else
			{
				CutOffice(&sStrip, iFrom, iWide);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Somebody's.  A manager's is behind a secretary's if there's depth for both.
//
//////////////////////////////////////////////////////////////////////////
void CRoomPlanner::CutOffice(SPlanStrip* psStrip, int32 iFrom, int32 iWide)
{
	if (mePlan != SP_Management)
	{
		muiFirm = (mePlan == SP_Agencies) ? (uint16)CITY_NONE : muiFirm;	//Each is a firm by itself.
		FillRoom(psStrip, iFrom, iFrom + iWide, 0, PLAN_SIDE, AddRoom(GetBigRoom(), GetFirm()));
		return;
	}
	if ((GetDepth(psStrip, iFrom, iWide) >= 4) && !psStrip->bCore)
	{
		FillRoom(psStrip, iFrom, iFrom + iWide, 0, 2, AddRoom(RK_Secretary, GetFirm()));
		FillRoom(psStrip, iFrom, iFrom + iWide, 2, PLAN_SIDE, AddRoom(RK_Manager, GetFirm()));
		return;
	}
	FillRoom(psStrip, iFrom, iFrom + iWide, 0, PLAN_SIDE, AddRoom(RK_Manager, GetFirm()));
}


//////////////////////////////////////////////////////////////////////////
//
// The largest on a house's lowest storey is its living room and the next
// its kitchen.
//
//////////////////////////////////////////////////////////////////////////
void CRoomPlanner::NameHouseRooms(void)
{
	size	auiOrder[PLAN_SIDE];
	int32	aiCells[PLAN_SIDE];
	size	uiRooms;
	size	uiSwap;
	size	ui;
	size	uj;
	int32	iBeds;

	uiRooms = 0;
	for (ui = 0; (ui < masRooms.NumElements()) && (ui < PLAN_SIDE); ui++)
	{
		aiCells[ui] = CountCells((uint16)(PC_Room + ui));
		if ((aiCells[ui] > 0) && (masRooms.Get(ui)->uiKind == RK_Bedroom))
		{
			auiOrder[uiRooms] = ui;
			for (uj = uiRooms; (uj > 0) && (aiCells[auiOrder[uj - 1]] < aiCells[auiOrder[uj]]); uj--)
			{
				uiSwap = auiOrder[uj];
				auiOrder[uj] = auiOrder[uj - 1];
				auiOrder[uj - 1] = uiSwap;
			}
			uiRooms++;
		}
	}

	if ((miHouseStorey == 0) && (uiRooms > 0))
	{
		masRooms.Get(auiOrder[0])->uiKind = (uint8)(((uiRooms == 1) || ((miHouseStoreys == 1) && (uiRooms == 2))) ? RK_Studio : (IsLikely(&mcRandom, 25) ? RK_OpenPlan : RK_Living));
		if (masRooms.Get(auiOrder[0])->uiKind == RK_Living)
		{
			masRooms.Get(auiOrder[1])->uiKind = RK_Kitchen;
		}
	}
	iBeds = 0;
	for (ui = 0; ui < uiRooms; ui++)
	{
		iBeds += ((masRooms.Get(auiOrder[ui])->uiKind == RK_Bedroom) || (masRooms.Get(auiOrder[ui])->uiKind == RK_Studio)) ? 1 : 0;
	}
	iBeds += mpcRooms->GetHome(muiHouse)->uiBeds + (((iBeds > 0) && (mpcRooms->GetHome(muiHouse)->uiBeds == 0)) ? 1 : 0);
	mpcRooms->GetHome(muiHouse)->uiBeds = (uint8)Lesser(iBeds, 6);
}


//////////////////////////////////////////////////////////////////////////
//
// A flat that there wasn't room for all of has its bed where it has its
// living room or its kitchen.
//
//////////////////////////////////////////////////////////////////////////
void CRoomPlanner::MendHomes(void)
{
	SPlanRoom*	psRoom;
	SPlanRoom*	psDay;
	size		uiFirst;
	size		uiEnd;
	size		ui;
	bool		bSleep;
	bool		bKitchen;

	for (uiFirst = 0; uiFirst < masRooms.NumElements(); uiFirst = uiEnd)
	{
		psDay = NULL;
		bSleep = false;
		bKitchen = false;
		uiEnd = uiFirst;
		for (ui = uiFirst; (ui < masRooms.NumElements()) && (masRooms.Get(ui)->uiHome == masRooms.Get(uiFirst)->uiHome); ui++)
		{
			psRoom = masRooms.Get(ui);
			uiEnd = ui + 1;
			if (CountCells((uint16)(PC_Room + ui)) == 0)
			{
				continue;
			}
			psDay = ((psRoom->uiKind == RK_Living) || (psRoom->uiKind == RK_SharedKitchen)) ? psRoom : psDay;
			bKitchen = bKitchen || (psRoom->uiKind == RK_Kitchen) || (psRoom->uiKind == RK_SharedKitchen);
			bSleep = bSleep || ((psRoom->uiKind != RK_Living) && (psRoom->uiKind != RK_Kitchen) && (psRoom->uiKind != RK_SharedKitchen) && (psRoom->uiKind != RK_Bathroom) && (psRoom->uiKind != RK_Hall));
		}
		if ((masRooms.Get(uiFirst)->uiHome != CITY_NONE) && (psDay != NULL) && (!bSleep || !bKitchen))
		{
			psDay->uiKind = RK_Studio;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int32 CRoomPlanner::CountCells(uint16 uiCell)
{
	int32	iCells;
	int32	x;
	int32	y;

	iCells = 0;
	for (y = 0; y < mpsLot->cRect.GetHeight(); y++)
	{
		for (x = 0; x < mpsLot->cRect.GetWidth(); x++)
		{
			iCells += (Get(x, y) == uiCell) ? 1 : 0;
		}
	}
	return iCells;
}


//////////////////////////////////////////////////////////////////////////
//
// A room that's in pieces, as the building's edge isn't straight, keeps the
// largest, and one that's too small for what it is goes.
//
//////////////////////////////////////////////////////////////////////////
void CRoomPlanner::KeepTogether(void)
{
	SInt32Vec2	sBest;
	uint16		uiCell;
	uint8		uiKind;
	int32		iCells;
	int32		iMost;
	int32		x;
	int32		y;

	for (uiCell = PC_Room; uiCell < PC_Room + masRooms.NumElements(); uiCell++)
	{
		//Each part of it's marked and the largest, or the first of those, is put back.
		iMost = 0;
		sBest.Init(0, 0);
		for (y = 0; y < mpsLot->cRect.GetHeight(); y++)
		{
			for (x = 0; x < mpsLot->cRect.GetWidth(); x++)
			{
				if (Get(x, y) == uiCell)
				{
					iCells = Flood(x, y, uiCell, PLAN_ONE);
					if (iCells > iMost)
					{
						iMost = iCells;
						sBest.Init(x, y);
					}
				}
			}
		}
		uiKind = masRooms.Get(uiCell - PC_Room)->uiKind;
		if (iMost >= (((uiKind == RK_Bedroom) || (uiKind == RK_Living)) ? 3 : 1))
		{
			Flood(sBest.x, sBest.y, PLAN_ONE, uiCell);
		}
		ChangeAll(PLAN_ONE, PC_Free);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// To whatever room has the most beside it, a layer at a time, or to a way if
// there's no room.  A room of pods only gets what nothing else is beside.
//
//////////////////////////////////////////////////////////////////////////
void CRoomPlanner::GiveLeftOver(void)
{
	uint16		auiGiven[PLAN_SIDE * PLAN_SIDE];
	SInt32Vec2	sStep;
	uint16		uiBeside;
	int32		iSide;
	int32		iOther;
	int32		iCount;
	int32		iBest;
	int32		x;
	int32		y;
	bool		bGiven;
	bool		bToPods;

	bToPods = false;
	for (;;)
	{
		bGiven = false;
		memset(auiGiven, 0, sizeof(auiGiven));
		for (y = 0; y < mpsLot->cRect.GetHeight(); y++)
		{
			for (x = 0; x < mpsLot->cRect.GetWidth(); x++)
			{
				iBest = 0;
				for (iSide = 0; (iSide < CS_Max) && ((Get(x, y) == PC_Free) || (Get(x, y) == PLAN_LEFT_OVER)); iSide++)
				{
					sStep = GetSideStep((ECitySide)iSide);
					uiBeside = Get(x + sStep.x, y + sStep.y);
					if ((uiBeside != PC_Way) && ((uiBeside < PC_Room) || (uiBeside >= PC_Room + masRooms.NumElements()) || (!bToPods && (masRooms.Get(uiBeside - PC_Room)->uiKind == RK_Pods))))
					{
						continue;
					}
					iCount = (uiBeside == PC_Way) ? 1 : 2;
					for (iOther = 0; (iOther < CS_Max) && (uiBeside != PC_Way); iOther++)
					{
						sStep = GetSideStep((ECitySide)iOther);
						iCount += (Get(x + sStep.x, y + sStep.y) == uiBeside) ? 2 : 0;
					}
					if (iCount > iBest)
					{
						iBest = iCount;
						auiGiven[y * PLAN_SIDE + x] = uiBeside;
						bGiven = true;
					}
				}
			}
		}
		for (y = 0; y < mpsLot->cRect.GetHeight(); y++)
		{
			for (x = 0; x < mpsLot->cRect.GetWidth(); x++)
			{
				if (auiGiven[y * PLAN_SIDE + x] != 0)
				{
					Set(x, y, auiGiven[y * PLAN_SIDE + x]);
				}
			}
		}
		if (!bGiven && bToPods)
		{
			return;
		}
		bToPods = !bGiven;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What a way that's everybody's is.
//
//////////////////////////////////////////////////////////////////////////
ERoomKind CRoomPlanner::GetWayKind(void)
{
	if (mePlan == SP_Arcade)
	{
		return RK_Passage;
	}
	if (miStorey > 0)
	{
		return RK_Corridor;
	}
	return (IsOffices() && !IsWorks() && (mePlan != SP_Market)) ? RK_Reception : RK_Lobby;
}


//////////////////////////////////////////////////////////////////////////
//
// How many a home is to have, now that a room of it's as large as it is.  Where many sleep it's by that.
//
//////////////////////////////////////////////////////////////////////////
static int32 CountBeds(const SCityRoom* psRoom, int32 iBeds)
{
	switch (psRoom->uiKind)
	{
	case RK_Squat:	return Greater(iBeds, Lesser(psRoom->uiCells / 8 + 2, 10));
	case RK_Pods:	return psRoom->uiCells;
	case RK_Bunks:	return psRoom->uiCells * 2 / 3;
	default:		return iBeds;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The way and the stair are rooms too, and a house's own if all of it is
// one home.  They're before the rest, so a home's rooms are together.
//
//////////////////////////////////////////////////////////////////////////
void CRoomPlanner::WriteRooms(void)
{
	SCityRoom	sRoom;
	SCityHome*	psHome;
	SRoomCell*	psCell;
	uint16		uiCell;
	uint16		uiRoom;
	int32		iLeft;
	int32		iTop;
	int32		iRight;
	int32		iBottom;
	int32		x;
	int32		y;
	bool		bOwn;

	bOwn = IsHouse() && (mpsLot->eUse != LU_Shops);
	for (uiCell = PC_Way; uiCell < PC_Room + masRooms.NumElements(); uiCell++)
	{
		memset(&sRoom, 0, sizeof(SCityRoom));
		iLeft = PLAN_SIDE;
		iTop = PLAN_SIDE;
		iRight = 0;
		iBottom = 0;
		uiRoom = (uint16)mpcRooms->NumRooms();
		for (y = 0; y < mpsLot->cRect.GetHeight(); y++)
		{
			for (x = 0; x < mpsLot->cRect.GetWidth(); x++)
			{
				if (Get(x, y) == uiCell)
				{
					psCell = GetRoomCell(x, y);
					psCell->uiRoom = uiRoom;
					sRoom.uiCells++;
					iLeft = Lesser(iLeft, x);
					iTop = Lesser(iTop, y);
					iRight = Greater(iRight, x + 1);
					iBottom = Greater(iBottom, y + 1);
				}
			}
		}
		if (sRoom.uiCells == 0)
		{
			continue;
		}

		sRoom.uiLot = (uint16)muiLot;
		sRoom.uiX = (uint16)(iLeft + mpsLot->cRect.GetLeft());
		sRoom.uiY = (uint16)(iTop + mpsLot->cRect.GetTop());
		sRoom.uiWidth = (uint8)(iRight - iLeft);
		sRoom.uiDepth = (uint8)(iBottom - iTop);
		sRoom.uiStorey = (uint8)miStorey;
		if (uiCell == PC_Way)
		{
			sRoom.uiKind = (uint8)(bOwn ? RK_Hall : GetWayKind());
			sRoom.uiHome = bOwn ? muiHouse : (uint16)CITY_NONE;
		}
		else if (uiCell == PC_Core)
		{
			sRoom.uiKind = RK_Core;
			sRoom.uiHome = bOwn ? muiHouse : (uint16)CITY_NONE;
		}
		else
		{
			sRoom.uiKind = masRooms.Get(uiCell - PC_Room)->uiKind;
			sRoom.uiHome = masRooms.Get(uiCell - PC_Room)->uiHome;
		}
		mpcRooms->AddRoom(&sRoom);
		if (sRoom.uiHome != CITY_NONE)
		{
			psHome = mpcRooms->GetHome(sRoom.uiHome);
			psHome->uiFirstRoom = (psHome->uiFirstRoom == CITY_NONE) ? uiRoom : psHome->uiFirstRoom;
			psHome->uiRooms = (uint8)(uiRoom - psHome->uiFirstRoom + 1);
			psHome->uiBeds = (uint8)CountBeds(&sRoom, psHome->uiBeds);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Wherever one room ends and another starts.
//
//////////////////////////////////////////////////////////////////////////
void CRoomPlanner::WriteWalls(void)
{
	static const ECitySide	aeSides[] = {CS_North, CS_West};
	SRoomCell*				psCell;
	SInt32Vec2				sStep;
	uint16					uiHere;
	uint16					uiThere;
	int32					i;
	int32					x;
	int32					y;

	for (y = 0; y < mpsLot->cRect.GetHeight(); y++)
	{
		for (x = 0; x < mpsLot->cRect.GetWidth(); x++)
		{
			uiHere = Get(x, y);
			for (i = 0; (i < 2) && (uiHere != PC_Outside); i++)
			{
				sStep = GetSideStep(aeSides[i]);
				uiThere = Get(x + sStep.x, y + sStep.y);
				if ((uiThere != PC_Outside) && (uiThere != uiHere) && ((uiThere >= PC_Room) || (uiHere >= PC_Room)))
				{
					psCell = GetRoomCell(x, y);
					psCell->uiWalls |= 1 << aeSides[i];
				}
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A home at a time, and what's everybody's a room at a time.
//
//////////////////////////////////////////////////////////////////////////
void CRoomPlanner::PutDoors(void)
{
	size	uiFirst;
	size	uiEnd;

	for (uiFirst = 0; uiFirst < masRooms.NumElements(); uiFirst = uiEnd)
	{
		uiEnd = uiFirst + 1;
		while ((uiEnd < masRooms.NumElements()) && (masRooms.Get(uiFirst)->uiHome != CITY_NONE) && (masRooms.Get(uiEnd)->uiHome == masRooms.Get(uiFirst)->uiHome))
		{
			uiEnd++;
		}
		if ((!masRooms.Get(uiFirst)->bReached || (uiEnd > uiFirst + 1)) && !ReachRooms(uiFirst, uiEnd))
		{
			muiCutOff++;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Doors for some rooms, so that all of them can be got to from the way: one
// from that, but in a house, a firm or a shop with its own building as many
// as are beside it, and then from room to room, through a bedroom only if there's nothing else.  False if any
// can't be.
//
//////////////////////////////////////////////////////////////////////////
bool CRoomPlanner::ReachRooms(size uiFirst, size uiEnd)
{
	size	ui;

	if (!ReachFromWay(uiFirst, uiEnd) && !IsHouse() && !IsShops())
	{
		ReachFromRoof(uiFirst, uiEnd);
	}
	while (ReachFromRooms(uiFirst, uiEnd))
	{
	}
	for (ui = uiFirst; ui < uiEnd; ui++)
	{
		if (!masRooms.Get(ui)->bReached && (CountCells((uint16)(PC_Room + ui)) > 0))
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// False if none of them's beside it.
//
//////////////////////////////////////////////////////////////////////////
bool CRoomPlanner::ReachFromWay(size uiFirst, size uiEnd)
{
	SPlanRoom*	psRoom;
	SInt32Vec2	sPlace;
	ECitySide	eSide;
	size		uiBest;
	size		ui;
	bool		bWay;

	bWay = false;
	do
	{
		//The last door found is always the best room's, as only a better one's is looked for.
		uiBest = SIZE_MAX;
		for (ui = uiFirst; ui < uiEnd; ui++)
		{
			psRoom = masRooms.Get(ui);
			if (!psRoom->bReached && ((uiBest == SIZE_MAX) || (gasRoomKinds[psRoom->uiKind].uiDoorway < gasRoomKinds[masRooms.Get(uiBest)->uiKind].uiDoorway)) && FindDoor(PC_Way, (uint16)(PC_Room + ui), &sPlace, &eSide))
			{
				uiBest = ui;
			}
		}
		if (uiBest == SIZE_MAX)
		{
			return bWay;
		}
		PutDoor(sPlace, eSide, true);
		masRooms.Get(uiBest)->bReached = true;
		bWay = true;
	}
	while (IsHouse() || IsOffices() || (mePlan == SP_Shop));
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The first of them that has a roof beside it.
//
//////////////////////////////////////////////////////////////////////////
void CRoomPlanner::ReachFromRoof(size uiFirst, size uiEnd)
{
	SInt32Vec2	sPlace;
	ECitySide	eSide;
	size		ui;

	for (ui = uiFirst; ui < uiEnd; ui++)
	{
		if (FindRoofDoor((uint16)(PC_Room + ui), &sPlace, &eSide))
		{
			PutRoofDoor(sPlace, eSide);
			masRooms.Get(ui)->bReached = true;
			return;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// One more, from the best to go through of those that have been got to.  False if there's none.
//
//////////////////////////////////////////////////////////////////////////
bool CRoomPlanner::ReachFromRooms(size uiFirst, size uiEnd)
{
	SPlanRoom*	psBest;
	SInt32Vec2	sPlace;
	ECitySide	eSide;
	size		uiFrom;
	size		ui;
	int32		iBest;
	int32		iCost;

	iBest = INT32_MAX;
	psBest = NULL;
	for (ui = uiFirst; ui < uiEnd; ui++)
	{
		for (uiFrom = uiFirst; (uiFrom < uiEnd) && !masRooms.Get(ui)->bReached; uiFrom++)
		{
			iCost = gasRoomKinds[masRooms.Get(uiFrom)->uiKind].uiDoorway;
			if (masRooms.Get(uiFrom)->bReached && (iCost < iBest) && FindDoor((uint16)(PC_Room + uiFrom), (uint16)(PC_Room + ui), &sPlace, &eSide))
			{
				iBest = iCost;
				psBest = masRooms.Get(ui);
			}
		}
	}
	if (psBest == NULL)
	{
		return false;
	}
	PutDoor(sPlace, eSide, IsOffices() || IsShops() || (psBest->uiKind == RK_Bathroom) || (psBest->uiKind == RK_Bedroom));
	psBest->bReached = true;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// A place where two rooms, or a room and the way, are side by side: one of
// them by chance.  False if they aren't.
//
//////////////////////////////////////////////////////////////////////////
bool CRoomPlanner::FindDoor(uint16 uiFrom, uint16 uiTo, SInt32Vec2* psPlace, ECitySide* peSide) { return FindSide(uiFrom, uiTo, false, psPlace, peSide); }


//////////////////////////////////////////////////////////////////////////
//
// A place where a room, or the way, has a roof or open ground outside it,
// on a side that's seen if there's any.
//
//////////////////////////////////////////////////////////////////////////
bool CRoomPlanner::FindRoofDoor(uint16 uiCell, SInt32Vec2* psPlace, ECitySide* peSide) { return FindSide(uiCell, PC_Outside, true, psPlace, peSide); }


//////////////////////////////////////////////////////////////////////////
//
// The side with the highest chance of all those that a room's game cells have
// with uiTo beyond them, or a roof if bRoof.  Where it is isn't touched if there's
// none.
//
//////////////////////////////////////////////////////////////////////////
bool CRoomPlanner::FindSide(uint16 uiFrom, uint16 uiTo, bool bRoof, SInt32Vec2* psPlace, ECitySide* peSide)
{
	SInt32Vec2	sBeside;
	int32		iMost;
	int32		iChance;
	int32		iSide;
	int32		x;
	int32		y;

	iMost = -1;
	for (y = 0; y < mpsLot->cRect.GetHeight(); y++)
	{
		for (x = 0; x < mpsLot->cRect.GetWidth(); x++)
		{
			for (iSide = 0; (iSide < CS_Max) && (Get(x, y) == uiFrom); iSide++)
			{
				sBeside = GetBeside(x, y, (ECitySide)iSide);
				if (bRoof ? !IsRoof(sBeside.x, sBeside.y) : (Get(sBeside.x, sBeside.y) != uiTo))
				{
					continue;
				}
				iChance = GetChance(x + mpsLot->cRect.GetLeft(), y + mpsLot->cRect.GetTop(), (bRoof ? CH_RoofDoor : CH_Door) + iSide + miStorey * 4);
				iChance += (bRoof && IsSeenSide(iSide)) ? 100 : 0;
				if (iChance > iMost)
				{
					iMost = iChance;
					psPlace->Init(x, y);
					*peSide = (ECitySide)iSide;
				}
			}
		}
	}
	return iMost >= 0;
}


//////////////////////////////////////////////////////////////////////////
//
// In the inside wall on a side of a place.  If not bDoor it's a way through with
// no door in it.
//
//////////////////////////////////////////////////////////////////////////
void CRoomPlanner::PutDoor(SInt32Vec2 sPlace, ECitySide eSide, bool bDoor) { mpcRooms->PutDoor(sPlace.x + mpsLot->cRect.GetLeft(), sPlace.y + mpsLot->cRect.GetTop(), miStorey, eSide, bDoor); }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CRoomPlanner::PutRoofDoor(SInt32Vec2 sPlace, ECitySide eSide) { GetRoomCell(sPlace.x, sPlace.y)->uiRoofDoors |= 1 << eSide; }


//////////////////////////////////////////////////////////////////////////
//
// The way has one if there's a roof beside it, and so has what's lived in
// by day and the big room of a storey that's nearly all one.  Shacks have had theirs.
//
//////////////////////////////////////////////////////////////////////////
void CRoomPlanner::PutRoofDoors(void)
{
	SPlanRoom*	psRoom;
	SInt32Vec2	sPlace;
	ECitySide	eSide;
	size		ui;

	if (miStorey == 0)
	{
		return;
	}
	if (FindRoofDoor(PC_Way, &sPlace, &eSide))
	{
		PutRoofDoor(sPlace, eSide);
	}
	for (ui = 0; ui < masRooms.NumElements(); ui++)
	{
		psRoom = masRooms.Get(ui);
		if (((IsWideOpen() && (psRoom->uiKind == GetBigRoom())) || (psRoom->uiKind == RK_Living) || (psRoom->uiKind == RK_OpenPlan) || (psRoom->uiKind == RK_Studio) || (psRoom->uiKind == RK_Common)) && FindRoofDoor((uint16)(PC_Room + ui), &sPlace, &eSide))
		{
			PutRoofDoor(sPlace, eSide);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Every roof that a shack's door is onto can be come out on from inside.  That's by a door of the way's if it's beside the
// roof, so that nobody has to go through anyone's home, and otherwise by a room's.
//
//////////////////////////////////////////////////////////////////////////
void CRoomPlanner::LetOutToShacks(void)
{
	SInt32Vec2	sPlace;
	SInt32Vec2	sRoof;
	ECitySide	eSide;
	size		uiRoom;
	size		ui;
	int32		x;
	int32		y;
	bool		bDoor;

	for (ui = 0; (miStorey > 0) && (ui < masRooms.NumElements()); ui++)
	{
		if ((masRooms.Get(ui)->uiKind != RK_Shack) || !FindRoofDoor((uint16)(PC_Room + ui), &sPlace, &eSide))
		{
			continue;
		}
		sRoof = GetBeside(sPlace.x, sPlace.y, eSide);
		for (y = 0; y < mpsLot->cRect.GetHeight(); y++)
		{
			for (x = 0; x < mpsLot->cRect.GetWidth(); x++)
			{
				if ((Get(x, y) == PC_Outside) && IsRoof(x, y))
				{
					Set(x, y, PLAN_ROOF);
				}
			}
		}
		Flood(sRoof.x, sRoof.y, PLAN_ROOF, PLAN_ONE);
		bDoor = !IsComeOutOn(PLAN_ONE, true) && FindSide(PC_Way, PLAN_ONE, false, &sPlace, &eSide);
		for (uiRoom = 0; !bDoor && !IsComeOutOn(PLAN_ONE, false) && (uiRoom < masRooms.NumElements()); uiRoom++)
		{
			bDoor = (masRooms.Get(uiRoom)->uiKind != RK_Shack) && FindSide((uint16)(PC_Room + uiRoom), PLAN_ONE, false, &sPlace, &eSide);
		}
		if (bDoor)
		{
			PutRoofDoor(sPlace, eSide);
		}
		ChangeAll(PLAN_ONE, PC_Outside);
		ChangeAll(PLAN_ROOF, PC_Outside);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the way has a door onto a roof that's marked, or if not bWay anything has but a shack.
//
//////////////////////////////////////////////////////////////////////////
bool CRoomPlanner::IsComeOutOn(uint16 uiRoof, bool bWay)
{
	SInt32Vec2	sBeside;
	uint16		uiCell;
	int32		iSide;
	int32		x;
	int32		y;

	for (y = 0; y < mpsLot->cRect.GetHeight(); y++)
	{
		for (x = 0; x < mpsLot->cRect.GetWidth(); x++)
		{
			uiCell = Get(x, y);
			if ((uiCell != PC_Way) && (bWay || (uiCell < PC_Room) || (uiCell >= PC_Room + masRooms.NumElements()) || (masRooms.Get(uiCell - PC_Room)->uiKind == RK_Shack)))
			{
				continue;
			}
			for (iSide = 0; iSide < CS_Max; iSide++)
			{
				sBeside = GetBeside(x, y, (ECitySide)iSide);
				if ((Get(sBeside.x, sBeside.y) == uiRoof) && (((GetRoomCell(x, y)->uiRoofDoors >> iSide) & 1) != 0))
				{
					return true;
				}
			}
		}
	}
	return false;
}

