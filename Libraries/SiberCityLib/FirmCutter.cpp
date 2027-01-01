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
#include "CityChance.h"
#include "TableRows.h"
#include "RoomPlanner.h"
#include "FirmCutter.h"
#include "RoomDivider.h"


#define BIG_ROOM_GAP		2		//Game cells of the corridor that are left for the big room to be come into by.
#define BIG_ROOM_LEAST		6		//Less than this that's by itself goes to the rooms beside it.
#define FIRM_ROOMS			6		//One with this many has a storey's next strip taken by another.
#define OFFICE_ROOMS		NUM_ROWS(gasOfficeRooms)
#define ROOM_NARROWEST		3		//Game cells along the corridor that a room's made narrower to, for it to be no bigger than its kind may be.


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


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CFirmCutter::Init(CRoomPlanner* pcPlanner)
{
	mpcPlanner = pcPlanner;
	mpcStorey = pcPlanner->GetStorey();
	muiFirm = CITY_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether this building has a room that the storey's plan may have.
//
//////////////////////////////////////////////////////////////////////////
bool CFirmCutter::IsOfficeRoom(const SOfficeRoom* psRoom)
{
	return (psRoom->uiPlan == mpcStorey->GetPlan()) && (GetChance(mpcStorey->GetLot()->cRect.GetLeft() + mpcStorey->GetNumber(), mpcStorey->GetLot()->cRect.GetTop() + mpcStorey->GetUnitNumber(), CH_OfficeRoom + psRoom->uiRoom) < psRoom->uiChance);
}


//////////////////////////////////////////////////////////////////////////
//
// The home that the storey's firm is, made when it has its first room.  A
// squat's a home indeed.
//
//////////////////////////////////////////////////////////////////////////
uint16 CFirmCutter::GetFirm(void)
{
	EHomeKind	eKind;

	eKind = (EHomeKind)GetFirmStorey()->uiHome;
	if ((muiFirm == CITY_NONE) && (eKind != HK_None))
	{
		muiFirm = mpcStorey->AddHome(eKind, 0);
	}
	return muiFirm;
}


//////////////////////////////////////////////////////////////////////////
//
// How wide one of a storey's rooms is along a strip from iFrom: what it's to be, or narrower where the strip is so deep that it would be
// bigger than a room of its kind may be.
//
//////////////////////////////////////////////////////////////////////////
int32 CFirmCutter::GetWidth(const SOfficeRoom* psRoom, SPlanStrip* psStrip, int32 iFrom)
{
	int32	iWide;
	int32	iMost;

	iWide = psRoom->uiWide;
	iMost = GetRoomMost(psRoom->uiRoom);
	while ((iMost != 0) && (iWide > ROOM_NARROWEST) && (iWide * mpcStorey->GetDepth(psStrip, iFrom, iWide) > iMost))
	{
		iWide--;
	}
	return iWide;
}


//////////////////////////////////////////////////////////////////////////
//
// Small rooms against the corridor round the stair, wherever there's enough
// of it for the big one to be come into as well.
//
//////////////////////////////////////////////////////////////////////////
void CFirmCutter::CutBesideBig(void)
{
	const SOfficeRoom*	psRoom;
	SPlanStrip			sStrip;
	size				ui;

	for (ui = 0; ui < OFFICE_ROOMS; ui++)
	{
		psRoom = &gasOfficeRooms[ui];
		if (IsOfficeRoom(psRoom) && mpcStorey->FindStrip(&sStrip, HOUSE_STRIP_LEAST, mpcStorey->GetReach(), false) && (sStrip.iLength >= psRoom->uiWide + BIG_ROOM_GAP))
		{
			mpcStorey->FillRoom(&sStrip, 0, GetWidth(psRoom, &sStrip, 0), 0, PLAN_SIDE, mpcStorey->AddRoom((ERoomKind)psRoom->uiRoom, psRoom->bFirm ? GetFirm() : (uint16)CITY_NONE));
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const SFirmStorey* CFirmCutter::GetFirmStorey(void)
{
	size	ui;

	ui = 0;
	while (gasFirmStoreys[ui].uiPlan != mpcStorey->GetPlan())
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
ERoomKind CFirmCutter::GetBigRoom(void) { return (ERoomKind)GetFirmStorey()->uiRoom; }


//////////////////////////////////////////////////////////////////////////
//
// All that's left is the big one.
//
//////////////////////////////////////////////////////////////////////////
void CFirmCutter::FillRest(void)
{
	int32	x;
	int32	y;

	for (y = 0; y < mpcStorey->GetLot()->cRect.GetHeight(); y++)
	{
		for (x = 0; x < mpcStorey->GetLot()->cRect.GetWidth(); x++)
		{
			if ((mpcStorey->Get(x, y) == PC_Free) && (mpcStorey->Flood(x, y, PC_Free, PLAN_SEEN) >= BIG_ROOM_LEAST))
			{
				mpcStorey->Flood(x, y, PLAN_SEEN, mpcStorey->AddRoom(GetBigRoom(), GetFirm()));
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
void CFirmCutter::Cut(void)
{
	const SOfficeRoom*	psRoom;
	SPlanStrip			sStrip;
	size				uiNext;
	size				uiFirmRooms;
	int32				iFrom;
	int32				iWide;

	uiNext = 0;
	uiFirmRooms = 0;
	while (mpcStorey->FindNextStrip(&sStrip, HOUSE_STRIP_LEAST))
	{
		if ((mpcStorey->GetPlan() == SP_Offices) && (muiFirm != CITY_NONE) && (mpcStorey->GetRooms()->NumElements() - uiFirmRooms >= FIRM_ROOMS))
		{
			muiFirm = CITY_NONE;	//The next room's another's.
			uiFirmRooms = mpcStorey->GetRooms()->NumElements();
		}
		for (iFrom = 0; (iFrom < sStrip.iLength) && !mpcStorey->LeaveNarrow(&sStrip, iFrom); iFrom += iWide)
		{
			while ((uiNext < OFFICE_ROOMS) && !IsOfficeRoom(&gasOfficeRooms[uiNext]))
			{
				uiNext++;
			}
			psRoom = (uiNext < OFFICE_ROOMS) ? &gasOfficeRooms[uiNext] : NULL;
			psRoom = ((psRoom != NULL) && (mpcStorey->GetPlan() == SP_PrisonGround) && (sStrip.iLength - iFrom < psRoom->uiWide)) ? NULL : psRoom;
			iWide = (psRoom != NULL) ? GetWidth(psRoom, &sStrip, iFrom) : mpcPlanner->GetRandom()->Next(GetFirmStorey()->uiNarrowest, GetFirmStorey()->uiWidest);
			iWide = mpcStorey->FitWidth(&sStrip, iFrom, iWide, 2);
			if (psRoom != NULL)
			{
				mpcStorey->FillRoom(&sStrip, iFrom, iFrom + iWide, 0, PLAN_SIDE, mpcStorey->AddRoom((ERoomKind)psRoom->uiRoom, psRoom->bFirm ? GetFirm() : (uint16)CITY_NONE));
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
void CFirmCutter::CutOffice(SPlanStrip* psStrip, int32 iFrom, int32 iWide)
{
	if (mpcStorey->GetPlan() != SP_Management)
	{
		muiFirm = (mpcStorey->GetPlan() == SP_Agencies) ? (uint16)CITY_NONE : muiFirm;	//Each is a firm by itself.
		mpcStorey->FillRoom(psStrip, iFrom, iFrom + iWide, 0, PLAN_SIDE, mpcStorey->AddRoom(GetBigRoom(), GetFirm()));
		return;
	}
	if ((mpcStorey->GetDepth(psStrip, iFrom, iWide) >= 4) && !psStrip->bCore)
	{
		mpcStorey->FillRoom(psStrip, iFrom, iFrom + iWide, 0, 2, mpcStorey->AddRoom(RK_Secretary, GetFirm()));
		mpcStorey->FillRoom(psStrip, iFrom, iFrom + iWide, 2, PLAN_SIDE, mpcStorey->AddRoom(RK_Manager, GetFirm()));
		return;
	}
	mpcStorey->FillRoom(psStrip, iFrom, iFrom + iWide, 0, PLAN_SIDE, mpcStorey->AddRoom(RK_Manager, GetFirm()));
}


//////////////////////////////////////////////////////////////////////////
//
// No firm has any of a storey yet.
//
//////////////////////////////////////////////////////////////////////////
void CFirmCutter::StartStorey(void) { muiFirm = CITY_NONE; }

