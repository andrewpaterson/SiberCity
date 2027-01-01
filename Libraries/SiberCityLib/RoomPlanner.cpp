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
#include "CityChance.h"
#include "RoomPlanner.h"


#define DORMITORIES			12		//Of 100 low blocks of flats that are dormitories instead, and
#define DORMITORIES_BY_WORK	58		//of 100 of those among the works.
#define PENTHOUSE_STOREYS	8		//The least a building has for there to be any at its top.
#define SQUAT_BEDS_MOST		10		//However big it is.


//////////////////////////////////////////////////////////////////////////
//
// All of these outlive it.
//
//////////////////////////////////////////////////////////////////////////
void CRoomPlanner::Init(CCityLayout* pcLayout, CBuildingPlan* pcPlan, CCityRooms* pcRooms, CBuildingCrossings* pcCrossings)
{
	mpcLayout = pcLayout;
	mpcPlan = pcPlan;
	mpcRooms = pcRooms;
	mpcCrossings = pcCrossings;
	miStations = 0;
	mcStorey.Init(pcLayout, pcPlan, pcRooms);
	mcWays.Init(this);
	mcDoors.Init(this);
	mcHomes.Init(this);
	mcShops.Init(this);
	mcFirms.Init(this);
	mcDivider.Init(this);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CRoomPlanner::Kill(void)
{
	mcStorey.Kill();
	mpcCrossings = NULL;
	mpcRooms = NULL;
	mpcPlan = NULL;
	mpcLayout = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Every storey of a building, but for what's hardly one.
//
//////////////////////////////////////////////////////////////////////////
void CRoomPlanner::Plan(size uiLot)
{
	SLayoutLot*		psLot;
	SLotBuilding*	psBuilding;
	int32			iUnit;

	mcStorey.SetLot(uiLot);
	psLot = mcStorey.GetLot();
	psBuilding = mcStorey.GetBuilding();
	if ((psBuilding->iUnits == 0) || ((psBuilding->eKind != BK_Shanty) && (psBuilding->eKind != BK_Stack) && (psLot->eUse != LU_Apartments) && (psLot->eUse != LU_Hotel) &&
		(psLot->eUse != LU_Offices) && (psLot->eUse != LU_DataHall) && (psLot->eUse != LU_Shops) && !mcStorey.IsWorks()))
	{
		return;
	}
	mcRandom.Init((uint32)(psLot->cRect.GetLeft() * 0x10003 + psLot->cRect.GetTop() * 977 + 11));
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
	int32	iTop;

	iTop = mcStorey.GetUnit()->iStoreys - (mcStorey.GetUnit()->bRoofHead ? 2 : 1);
	if (iStorey > iTop)
	{
		return (mcStorey.GetBuilding()->eKind == BK_Stack) ? SP_Stack : SP_Flats;	//The head of the stair, and whoever's on the roof.
	}
	if (mcStorey.GetLot()->eUse == LU_Shops)
	{
		if ((mcStorey.GetBuilding()->eKind == BK_Showroom) && ((iStorey == 0) || (mcStorey.GetLot()->eDealer == DL_Smart)))
		{
			return (iStorey == 0) ? SP_Shop : SP_Agencies;
		}
		if (((mcStorey.GetBuilding()->eKind == BK_Small) || (mcStorey.GetBuilding()->eKind == BK_Showroom)) && (iStorey > 0))
		{
			return SP_Flats;	//There may be no more there than the head of the stair.
		}
		if ((mcStorey.GetBuilding()->eKind == BK_ShopRow) || (mcStorey.GetBuilding()->eKind == BK_Small))
		{
			return (iStorey == 0) ? SP_Shop : (((iStorey == 1) && (GetChance(GetStairCorner(mcStorey.GetUnit()).x, GetStairCorner(mcStorey.GetUnit()).y, CH_HouseAgency) < 18)) ? SP_Agencies : SP_House);
		}
		if (iStorey == 0)
		{
			return (mcStorey.GetBuilding()->eKind == BK_MarketHall) ? SP_Market : SP_Arcade;
		}
		if ((iStorey == 1) && (mcStorey.GetBuilding()->eKind != BK_Grown))
		{
			return SP_Arcade;
		}
		return (GetChance(GetStairCorner(mcStorey.GetUnit()).x + iStorey, GetStairCorner(mcStorey.GetUnit()).y, CH_FlatsAgency) < 25) ? SP_Agencies : SP_Flats;
	}
	if ((mcStorey.GetLot()->eUse == LU_Offices) || (mcStorey.GetLot()->eUse == LU_DataHall))
	{
		return PickOfficePlan(iStorey);
	}
	if (mcStorey.IsWorks())
	{
		return PickWorksPlan(iStorey);
	}
	if (mcStorey.GetBuilding()->eKind == BK_Shanty)
	{
		return SP_Shanty;
	}
	if (mcStorey.GetBuilding()->eKind == BK_Stack)
	{
		return ((iStorey == 0) && mcShops.IsStack()) ? SP_Shop : SP_Stack;
	}
	if ((mcStorey.GetBuilding()->eKind == BK_Capsules) && ((mcStorey.GetLot()->eUse == LU_Hotel) || (GetChance(mcStorey.GetLot()->cRect.GetLeft(), mcStorey.GetLot()->cRect.GetTop(), CH_CapsuleFlats) < 25)))
	{
		return SP_Pods;
	}
	if (mcStorey.GetLot()->eUse == LU_Hotel)
	{
		return SP_Hotel;
	}
	if (mcStorey.GetBuilding()->eKind == BK_HouseRow)
	{
		return SP_House;
	}
	iDormitories = ((mcStorey.GetDistrict() == CD_LightIndustry) || (mcStorey.GetDistrict() == CD_Industry)) ? DORMITORIES_BY_WORK : DORMITORIES;
	if ((mcStorey.GetLot()->iStoreys < PENTHOUSE_STOREYS) && (GetChance(mcStorey.GetLot()->cRect.GetLeft(), mcStorey.GetLot()->cRect.GetTop(), CH_Dormitory) < iDormitories))
	{
		return SP_Dormitory;
	}
	if ((iStorey == iTop) && ((mcStorey.GetLot()->iStoreys >= PENTHOUSE_STOREYS) || (mcStorey.GetBuilding()->eKind == BK_Terraces)))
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

	if (mcStorey.GetLot()->eUse == LU_DataHall)
	{
		return SP_Machines;
	}
	if (iStorey == 0)
	{
		return SP_OfficeGround;
	}
	if ((iStorey == mcStorey.GetUnit()->iStoreys - 1) && (mcStorey.GetUnit()->iStoreys >= 4))
	{
		return SP_Management;
	}
	if ((iStorey == 1) && (GetChance(mcStorey.GetLot()->cRect.GetLeft(), mcStorey.GetLot()->cRect.GetTop(), CH_FirstOffice) < 10))
	{
		return SP_Exchange;
	}
	iChance = GetChance(mcStorey.GetLot()->cRect.GetLeft() + iStorey, mcStorey.GetLot()->cRect.GetTop(), CH_OfficePlan);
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

	sLift = mcStorey.GetInLot(mcStorey.GetUnit()->sGlass);
	sStep = GetSideStep(mcStorey.GetUnit()->eGlassSide);
	iStoreys = 0;
	while ((iStoreys < mcStorey.GetUnit()->iStoreys) && mcStorey.IsBuilt(sLift.x, sLift.y, iStoreys) && mcStorey.IsBuilt(sLift.x + sStep.x, sLift.y + sStep.y, iStoreys))
	{
		iStoreys++;
	}
	return iStoreys;
}


//////////////////////////////////////////////////////////////////////////
//
// A core for each stair, with a lift if there's one left for it, one for each of the other lifts, and one for a glass lift.
//
//////////////////////////////////////////////////////////////////////////
void CRoomPlanner::AddCores(void)
{
	SBuildingUnit*	psUnit;
	SRoomCore		sCore;
	uint16			uiFirst;
	int32			iCores;
	int32			i;

	psUnit = mcStorey.GetUnit();
	uiFirst = (uint16)mpcRooms->NumCores();
	iCores = Greater(psUnit->iStairs, psUnit->iLifts) + (psUnit->bGlass ? 1 : 0);
	sCore.eStairSide = psUnit->eStairSide;
	sCore.uiLifts = (uint8)psUnit->iLifts;
	for (i = 0; i < iCores; i++)
	{
		sCore.bGlass = psUnit->bGlass && (i == iCores - 1);
		sCore.bShared = i >= psUnit->iStairs;
		sCore.sStair = GetStairFootOf(psUnit, sCore.bShared ? 0 : i);
		sCore.bLift = sCore.bGlass || (i < psUnit->iLifts);
		sCore.uiLift = (uint8)((i == 0) ? 0 : psUnit->iLifts - i);		//The second stair has the one that's nearest to it, which is the last.
		sCore.sLift = sCore.bGlass ? psUnit->sGlass : (sCore.bLift ? psUnit->asLifts[sCore.uiLift] : sCore.sStair);
		sCore.eLiftSide = sCore.bGlass ? psUnit->eGlassSide : psUnit->eLiftSide;
		sCore.iStoreys = sCore.bGlass ? GetGlassStoreys() : psUnit->iStoreys;
		sCore.bGoods = sCore.bLift && !sCore.bGlass && IsGoodsUse(mcStorey.GetLot()->eUse);
		sCore.uiNext = (uint16)(uiFirst + (i + 1) % iCores);
		mpcRooms->AddCore(mcStorey.GetLotNumber(), &sCore);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A house is all of its unit, or two storeys at a time of what's over a
// shop.
//
//////////////////////////////////////////////////////////////////////////
void CRoomPlanner::PlanUnit(int32 iUnit)
{
	SBuildingUnit*	psUnit;
	EStoreyPlan		ePlan;
	int32			iStorey;

	mcStorey.SetUnit(iUnit);
	mcHomes.StartUnit();
	psUnit = mcStorey.GetUnit();
	if (psUnit->bCore)
	{
		AddCores();
	}
	for (iStorey = 0; iStorey < psUnit->iStoreys; iStorey++)
	{
		ePlan = PickPlan(iStorey);
		if (ePlan == SP_Open)
		{
			continue;
		}
		mcStorey.Start(iStorey, ePlan);
		if (mcStorey.IsHouse())
		{
			mcHomes.StartHouse();
		}
		PlanStorey();
	}
	mcHomes.DropBareHouse();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CRoomPlanner::PlanStorey(void)
{
	mcFirms.StartStorey();
	mcStorey.Load();
	if (mcStorey.GetPlan() != SP_Shanty)
	{
		mcWays.Make();
	}
	if (mcStorey.GetPlan() != SP_Shop)
	{
		mcHomes.MakeShacks();
	}
	mcHomes.StartBeds();
	if (mcStorey.GetPlan() == SP_Shop)
	{
		mcShops.CutOne();
	}
	else if (mcStorey.GetPlan() == SP_Arcade)
	{
		mcShops.CutAll();
	}
	else if (mcStorey.IsWideOpen())
	{
		mcFirms.CutBesideBig();
	}
	else if (mcStorey.IsOffices())
	{
		mcFirms.Cut();
	}
	else if (mcStorey.GetPlan() == SP_Stack)
	{
		mcHomes.CutStack();
	}
	if (!mcStorey.IsOffices() && !mcStorey.IsShops() && (mcStorey.GetPlan() != SP_Stack))
	{
		mcHomes.Cut();
	}
	mcStorey.KeepTogether();
	if (mcStorey.IsWideOpen())
	{
		mcFirms.FillRest();
	}
	mcStorey.GiveLeftOver();
	if (mcStorey.IsHouse())
	{
		mcHomes.NameHouseRooms();
	}
	else
	{
		mcHomes.MendHomes();
	}
	mcDivider.Divide();
	WriteRooms();
	mcDoors.WriteWalls();
	mcDoors.PutAll();
	mcDoors.PutRoofDoors();
	mcDoors.LetOutToShacks();
}


//////////////////////////////////////////////////////////////////////////
//
// What a way that's everybody's is.
//
//////////////////////////////////////////////////////////////////////////
ERoomKind CRoomPlanner::GetWayKind(void)
{
	if (mcStorey.GetPlan() == SP_Arcade)
	{
		return RK_Passage;
	}
	if (mcStorey.GetNumber() > 0)
	{
		return RK_Corridor;
	}
	return (mcStorey.IsOffices() && !mcStorey.IsWorks() && (mcStorey.GetPlan() != SP_Market)) ? RK_Reception : RK_Lobby;
}


//////////////////////////////////////////////////////////////////////////
//
// How many a home is to have, now that a room of it's as large as it is.  Where many sleep it's by that, and a squat's by all of its
// rooms together.
//
//////////////////////////////////////////////////////////////////////////
static int32 CountBeds(const SCityRoom* psRoom, int32 iBeds)
{
	switch (psRoom->uiKind)
	{
	case RK_Squat:	return Lesser(iBeds + psRoom->uiCells / 8 + ((iBeds == 0) ? 2 : 0), SQUAT_BEDS_MOST);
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

	bOwn = mcStorey.IsHouse() && (mcStorey.GetLot()->eUse != LU_Shops);
	for (uiCell = PC_Way; uiCell < PC_Room + mcStorey.GetRooms()->NumElements(); uiCell++)
	{
		memset(&sRoom, 0, sizeof(SCityRoom));
		iLeft = PLAN_SIDE;
		iTop = PLAN_SIDE;
		iRight = 0;
		iBottom = 0;
		uiRoom = (uint16)mpcRooms->NumRooms();
		for (y = 0; y < mcStorey.GetLot()->cRect.GetHeight(); y++)
		{
			for (x = 0; x < mcStorey.GetLot()->cRect.GetWidth(); x++)
			{
				if (mcStorey.Get(x, y) == uiCell)
				{
					psCell = mcStorey.GetRoomCell(x, y);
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

		sRoom.uiLot = (uint16)mcStorey.GetLotNumber();
		sRoom.uiX = (uint16)(iLeft + mcStorey.GetLot()->cRect.GetLeft());
		sRoom.uiY = (uint16)(iTop + mcStorey.GetLot()->cRect.GetTop());
		sRoom.uiWidth = (uint8)(iRight - iLeft);
		sRoom.uiDepth = (uint8)(iBottom - iTop);
		sRoom.uiStorey = (uint8)mcStorey.GetNumber();
		if (uiCell == PC_Way)
		{
			sRoom.uiKind = (uint8)(bOwn ? RK_Hall : GetWayKind());
			sRoom.uiHome = bOwn ? mcHomes.GetHouse() : (uint16)CITY_NONE;
		}
		else if (uiCell == PC_Core)
		{
			sRoom.uiKind = RK_Core;
			sRoom.uiHome = bOwn ? mcHomes.GetHouse() : (uint16)CITY_NONE;
		}
		else
		{
			sRoom.uiKind = mcStorey.GetRooms()->Get(uiCell - PC_Room)->uiKind;
			sRoom.uiHome = mcStorey.GetRooms()->Get(uiCell - PC_Room)->uiHome;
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
// What its parts work with.
//
//////////////////////////////////////////////////////////////////////////
CCityLayout* CRoomPlanner::GetLayout(void) { return mpcLayout; }
CCityRooms* CRoomPlanner::GetCityRooms(void) { return mpcRooms; }
CBuildingCrossings* CRoomPlanner::GetCrossings(void) { return mpcCrossings; }
CRandom* CRoomPlanner::GetRandom(void) { return &mcRandom; }
CStoreyPlan* CRoomPlanner::GetStorey(void) { return &mcStorey; }
CStoreyWays* CRoomPlanner::GetWays(void) { return &mcWays; }
CStoreyDoors* CRoomPlanner::GetDoors(void) { return &mcDoors; }
CHomeCutter* CRoomPlanner::GetHomes(void) { return &mcHomes; }
CShopCutter* CRoomPlanner::GetShops(void) { return &mcShops; }
CFirmCutter* CRoomPlanner::GetFirms(void) { return &mcFirms; }


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
size CRoomPlanner::NumCutOff(void) const { return mcDoors.NumCutOff(); }


