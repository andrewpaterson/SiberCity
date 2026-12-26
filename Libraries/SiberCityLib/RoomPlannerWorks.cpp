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
#include "BaseLib/IntegerHelper.h"
#include "BuildingBuilder.h"
#include "RoomPlanner.h"


#define LOFT_MOST			30		//Game cells: a storey of fewer is only the head of the stair, or where the ducts are.
#define ENTRY_LEAST			40		//As few at the ground, and the building stands on columns.
#define WORKSHOP_MOST		170		//The most of a factory's ground storey that's one workshop.
#define DEPOT_LEAST			110		//The least of one that vehicles are kept in, and
#define DEPOT_CHANCE		30		//how many of 100 with as much are.
#define DRAWING_CHANCE		45		//Of a factory's upper storey being offices.
#define STATION_KINDS		3
#define ARCH_WORKSHOPS		50		//Of 100 arches.  The rest are shops.
#define ARCH_SHRINES		60
#define ARCH_GARAGES		74


//							What's behind.	Least.	Most.	Front.	Weight.	Toilets.
static const SShopKind	gsArchWorkshop = {RK_Workshop,	RK_PartsStore,	1,	400,	75,	1,	false};
static const SShopKind	gsArchShrine = {RK_Shrine,		RK_None,		1,	400,	100,	1,	false};
static const SShopKind	gsArchGarage = {RK_Garage,		RK_None,		1,	400,	100,	1,	false};


//////////////////////////////////////////////////////////////////////////
//
// Where things are made, kept and mended, and what the city runs itself.
//
//////////////////////////////////////////////////////////////////////////
bool CRoomPlanner::IsWorks(void)
{
	switch (mpsLot->eUse)
	{
	case LU_School:
	case LU_Clinic:
	case LU_Police:
	case LU_Factory:
	case LU_Warehouse:
	case LU_PowerStation:
	case LU_Arch:
		return true;
	default:
		return false;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// How many game cells of the unit there are on a storey.
//
//////////////////////////////////////////////////////////////////////////
int32 CRoomPlanner::CountStorey(int32 iStorey)
{
	SBuiltCell*	psCell;
	int32		iCells;
	int32		x;
	int32		y;

	iCells = 0;
	for (y = 0; y < mpsLot->cRect.GetHeight(); y++)
	{
		for (x = 0; x < mpsLot->cRect.GetWidth(); x++)
		{
			psCell = GetBuilt(x, y);
			iCells += ((psCell->uiUnit == miUnit) && (iStorey >= psCell->uiLow) && (iStorey < psCell->uiStoreys)) ? 1 : 0;
		}
	}
	return iCells;
}


//////////////////////////////////////////////////////////////////////////
//
// The stations take turns at being for power, water and data, so that there's
// each of them where there are three.  What stands on columns has only the way up at the ground, and what people come in
// for is on the storey over that.
//
//////////////////////////////////////////////////////////////////////////
EStoreyPlan CRoomPlanner::PickWorksPlan(int32 iStorey)
{
	static const EStoreyPlan	aeStations[STATION_KINDS] = {SP_Power, SP_Pumps, SP_Exchange};
	int32						iChance;
	int32						iCells;
	bool						bEntry;

	if (mpsLot->eUse == LU_Arch)
	{
		return SP_Shop;
	}
	iCells = CountStorey(iStorey);
	if ((iStorey > 0) && (iCells < LOFT_MOST))
	{
		return SP_Loft;
	}
	bEntry = (iStorey == 0) || ((iStorey == 1) && (CountStorey(0) < ENTRY_LEAST));
	iChance = GetChance(mpsLot->cRect.GetLeft(), mpsLot->cRect.GetTop(), 930);
	switch (mpsLot->eUse)
	{
	case LU_School:
		return bEntry ? SP_SchoolGround : SP_School;
	case LU_Clinic:
		return bEntry ? SP_Hospital : SP_Wards;
	case LU_Police:
		return bEntry ? SP_PoliceGround : SP_Police;
	case LU_PowerStation:
		miStations += (iStorey == 0) ? 1 : 0;
		return aeStations[(miStations - 1) % STATION_KINDS];
	case LU_Warehouse:
		return ((iStorey == 0) && (iCells >= DEPOT_LEAST) && (iChance < DEPOT_CHANCE)) ? SP_Depot : ((iStorey == 0) ? SP_Warehouse : SP_StoreFloor);
	default:
		break;
	}
	if (iStorey == 0)
	{
		return (iCells < WORKSHOP_MOST) ? SP_Workshop : SP_Factory;
	}
	return ((iStorey > 1) || (iChance < DRAWING_CHANCE)) ? SP_Offices : SP_Assembly;
}


//////////////////////////////////////////////////////////////////////////
//
// What an arch of the railway's is.  Those that aren't shops are here.
//
//////////////////////////////////////////////////////////////////////////
const SShopKind* CRoomPlanner::PickArch(int32 iCells)
{
	int32	iChance;

	iChance = GetChance(mpsLot->cRect.GetLeft(), mpsLot->cRect.GetTop(), 931);
	if (iChance < ARCH_WORKSHOPS)
	{
		return &gsArchWorkshop;
	}
	if (iChance < ARCH_GARAGES)
	{
		return (iChance < ARCH_SHRINES) ? &gsArchShrine : &gsArchGarage;
	}
	return PickShop(iCells);
}


//////////////////////////////////////////////////////////////////////////
//
// The home that's a unit's whose front room is that.
//
//////////////////////////////////////////////////////////////////////////
EHomeKind GetFrontHome(uint8 uiRoom)
{
	switch (uiRoom)
	{
	case RK_Workshop:	return HK_Workshop;
	case RK_Shrine:		return HK_Shrine;
	case RK_Garage:		return HK_Depot;
	default:			return HK_Shop;
	}
}
