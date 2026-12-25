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
#include "BuildingFittings.h"


#define STOREY_HEIGHT		(PATTERN_SIZE * LEVELS_IN_STOREY)
#define HEAD_ROOM			10	//Fine cells over the ground's bottom that anything hung is: a person and the ground.
#define AWNING_UP			10	//How high in the ground storey.
#define DUCT_UP				11
#define CABLES_UP			14
#define POSTERS_UP		3
#define COOLER_UP			2
#define LOUVRES_UP			5
#define MACHINE_UP			1
#define LAMP_UP				10
#define CRADLE_HEIGHT		22	//With the ropes it hangs by.
#define CRADLE_STOREYS		3
#define SCREEN_STOREYS		4	//The least a building with a screen has.
#define LOT_FITTINGS		900	//Added to what's asked of a lot, so that no answer is the same as the builder's.
#define ALLEY_EVERY			6	//Game cells between the places something may cross an alley.
#define STREET_ENDS			8	//How near to the end of a street nothing crosses it.


//////////////////////////////////////////////////////////////////////////
//
// All of these outlive it.  The ground has its heights and the shops their
// signs.
//
//////////////////////////////////////////////////////////////////////////
void CBuildingFittings::Init(CCityLayout* pcLayout, CBuildingBuilder* pcBuildings, CCityGrid* pcGrid)
{
	mpcLayout = pcLayout;
	mpcBuildings = pcBuildings;
	mpcGrid = pcGrid;
	mcPlacer.Init(pcGrid);
	mpsLot = NULL;
	mpsBuilding = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CBuildingFittings::Kill(void)
{
	mpsBuilding = NULL;
	mpsLot = NULL;
	mcPlacer.Kill();
	mpcGrid = NULL;
	mpcBuildings = NULL;
	mpcLayout = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The largest things first, as whatever comes after goes where there's
// still room.
//
//////////////////////////////////////////////////////////////////////////
void CBuildingFittings::HangAll(void)
{
	size	ui;
	int32	iStorey;
	int32	x;
	int32	y;

	for (ui = 0; ui < mpcLayout->GetLots()->NumElements(); ui++)
	{
		mpsLot = mpcLayout->GetLots()->Get(ui);
		mpsBuilding = mpcBuildings->GetBuilding(ui);
		if (mpsBuilding->iUnits == 0)
		{
			continue;
		}
		HangScreen();
		HangTallSign();
		HangFireEscape(CS_South);
		HangFireEscape(CS_East);
		HangCradle();
		HangGalleries();
		PutWorks();
		for (y = mpsLot->cRect.GetTop(); y < mpsLot->cRect.GetBottom(); y++)
		{
			for (x = mpsLot->cRect.GetLeft(); x < mpsLot->cRect.GetRight(); x++)
			{
				for (iStorey = 0; iStorey < mpcBuildings->GetStoreys(x, y); iStorey++)
				{
					FitWall(x, y, CS_South, iStorey);
					FitWall(x, y, CS_East, iStorey);
				}
			}
		}
	}

	for (ui = 0; ui < mpcLayout->GetRoads()->NumElements(); ui++)
	{
		Cross(ui);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int32 CBuildingFittings::GetLotChance(int32 iWhat)
{
	return GetChance(mpsLot->cRect.GetLeft(), mpsLot->cRect.GetTop(), LOT_FITTINGS + iWhat);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec2 CBuildingFittings::GetBeside(int32 x, int32 y, ECitySide eSide)
{
	SInt32Vec2	sBeside;

	sBeside = GetSideStep(eSide);
	sBeside.Init(x + sBeside.x, y + sBeside.y);
	return sBeside;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the cell's storey has a wall there with open air outside.
//
//////////////////////////////////////////////////////////////////////////
bool CBuildingFittings::IsWall(int32 x, int32 y, ECitySide eSide, int32 iStorey)
{
	SInt32Vec2	sBeside;

	sBeside = GetBeside(x, y, eSide);
	return mpcBuildings->IsBuilt(x, y, iStorey) && mpcLayout->IsInside(sBeside.x, sBeside.y) && !mpcBuildings->IsBuilt(sBeside.x, sBeside.y, iStorey);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CBuildingFittings::IsHome(void) { return (mpsLot->eUse == LU_Apartments) || (mpsLot->eUse == LU_Hotel); }
bool CBuildingFittings::IsIndustry(void) { return (mpsLot->eUse == LU_Factory) || (mpsLot->eUse == LU_Warehouse) || (mpsLot->eUse == LU_PowerStation) || (mpsLot->eUse == LU_DataHall); }


//////////////////////////////////////////////////////////////////////////
//
// On the outside of the cell's wall on that side, iUp from the bottom of
// the storey.  False if it can't be there.
//
//////////////////////////////////////////////////////////////////////////
bool CBuildingFittings::Hang(int32 x, int32 y, ECitySide eSide, int32 iStorey, int32 iUp, uint16 uiProp)
{
	SInt32Vec2	sBeside;
	SLayoutLot*	psOther;
	int32		iHeight;
	int32		iTop;

	sBeside = GetBeside(x, y, eSide);
	if (!mpcLayout->IsInside(sBeside.x, sBeside.y) || (mpcLayout->GetGround(sBeside.x, sBeside.y) <= CG_Street))
	{
		return false;
	}
	if (mpcLayout->GetGround(sBeside.x, sBeside.y) == CG_Lot)
	{
		psOther = mpcLayout->GetLots()->Get(mpcLayout->GetCell(sBeside.x, sBeside.y)->uiLot);
		if ((psOther != mpsLot) && (psOther->eUse != LU_Yard) && (psOther->eUse != LU_Park) && (psOther->eUse != LU_CarPark))
		{
			return false;
		}
	}

	iTop = iStorey * STOREY_HEIGHT + iUp + mpcGrid->GetPropTable()->Get(uiProp)->iHeight;
	if (iTop > mpcBuildings->GetStoreys(x, y) * STOREY_HEIGHT)
	{
		return false;
	}
	iHeight = mpcGrid->GetGroundHeight(x, y) + iStorey * STOREY_HEIGHT + iUp;
	if ((iHeight < mpcGrid->GetGroundHeight(sBeside.x, sBeside.y) + HEAD_ROOM) && (uiProp != PR_LoadingDock) && ((uiProp < PR_Posters) || (uiProp > PR_GraffitiTwo)))
	{
		return false;
	}
	return mcPlacer.Put(sBeside.x, sBeside.y, iHeight, uiProp, (uint8)GetOppositeSide(eSide));
}


//////////////////////////////////////////////////////////////////////////
//
// What a storey of a cell's wall has, by what the building is.
//
//////////////////////////////////////////////////////////////////////////
void CBuildingFittings::FitWall(int32 x, int32 y, ECitySide eSide, int32 iStorey)
{
	int32	iAlong;

	if (!IsWall(x, y, eSide, iStorey))
	{
		return;
	}
	iAlong = (eSide == CS_South) ? x - mpsLot->cRect.GetLeft() : y - mpsLot->cRect.GetTop();
	if (iStorey == 0)
	{
		FitShopFront(x, y, eSide);
		PasteWall(x, y, eSide);
		HangWallLamp(x, y, eSide, iAlong);
	}
	else if (IsHome())
	{
		FitHomeWall(x, y, eSide, iStorey, iAlong);
	}
	else
	{
		FitWorkWall(x, y, eSide, iStorey, iAlong);
	}
	FitPipes(x, y, eSide, iStorey, iAlong);
}


//////////////////////////////////////////////////////////////////////////
//
// Balconies one over another, as far apart all along the wall, and coolers
// under some of the windows between them.
//
//////////////////////////////////////////////////////////////////////////
void CBuildingFittings::FitHomeWall(int32 x, int32 y, ECitySide eSide, int32 iStorey, int32 iAlong)
{
	int32	iEvery;
	int32	iChance;
	uint16	uiProp;

	iEvery = 2 + GetLotChance(1) % 3;
	iChance = GetChance(x, y, LOT_FITTINGS + 10 + iStorey);
	if ((iAlong % iEvery == iEvery - 1) && (mpsBuilding->eKind != BK_Capsules) && (GetLotChance(2) < 80))
	{
		uiProp = PR_Balcony;
		uiProp = (iChance < 60) ? PR_BalconyPlants : uiProp;
		uiProp = (iChance < 38) ? PR_BalconyWashing : uiProp;
		uiProp = (iChance < 18) ? PR_BalconyCooler : uiProp;
		Hang(x, y, eSide, iStorey, 0, uiProp);
	}
	else if (iChance < 14)
	{
		Hang(x, y, eSide, iStorey, COOLER_UP, PR_WallCooler);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What isn't homes has conduits from storey to storey, as far apart all along
// the wall, and between them coolers, louvres, and cabinets of electronics
// with nowhere to go inside: over dark windows, but not a wall of glass.
//
//////////////////////////////////////////////////////////////////////////
void CBuildingFittings::FitWorkWall(int32 x, int32 y, ECitySide eSide, int32 iStorey, int32 iAlong)
{
	SBuildingFeatures	sFeatures;
	int32				iEvery;
	int32				iChance;
	int32				iMachines;

	mpcBuildings->GetFeatures(x, y, iStorey * LEVELS_IN_STOREY, &sFeatures);
	if ((sFeatures.uiPart != BP_Storey) || (gasBuildingStyles[sFeatures.uiStyle].eWindow == WS_Curtain))
	{
		return;
	}
	iEvery = 7 + GetLotChance(170 + eSide) % 6;
	if ((iAlong % iEvery == iEvery / 2) && (GetLotChance(172 + eSide) < 70) && IsDark(x, y, 1))
	{
		Hang(x, y, eSide, iStorey, 0, PR_WallRiser);
		return;
	}
	iChance = GetChance(x, y, LOT_FITTINGS + 180 + iStorey);
	if ((sFeatures.uiFront == WF_Lit) || (sFeatures.uiFront == WF_Blind))
	{
		if (iChance < 10)
		{
			Hang(x, y, eSide, iStorey, COOLER_UP, PR_WallCooler);
		}
		return;
	}
	iMachines = ((mpsLot->eUse == LU_DataHall) || (mpsLot->eUse == LU_PowerStation)) ? 16 : 6;
	if (iChance < iMachines)
	{
		Hang(x, y, eSide, iStorey, MACHINE_UP, PR_WallMachine);
	}
	else if (iChance < iMachines + 9)
	{
		Hang(x, y, eSide, iStorey, LOUVRES_UP, PR_WallLouvres);
	}
	else if (iChance < iMachines + 16)
	{
		Hang(x, y, eSide, iStorey, COOLER_UP, PR_WallCooler);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether every window of the cell from that storey up is dark, with nothing
// in its place.  The ground storey is asked about by itself.
//
//////////////////////////////////////////////////////////////////////////
bool CBuildingFittings::IsDark(int32 x, int32 y, int32 iStorey)
{
	SBuildingFeatures	sFeatures;
	int32				iLast;

	iLast = (iStorey == 0) ? 0 : mpcBuildings->GetStoreys(x, y) - 1;
	for (; iStorey <= iLast; iStorey++)
	{
		mpcBuildings->GetFeatures(x, y, iStorey * LEVELS_IN_STOREY, &sFeatures);
		if (sFeatures.uiFront != WF_Dark)
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Over an alley or a yard, as far apart all along the wall.
//
//////////////////////////////////////////////////////////////////////////
void CBuildingFittings::HangWallLamp(int32 x, int32 y, ECitySide eSide, int32 iAlong)
{
	SInt32Vec2	sBeside;

	sBeside = GetBeside(x, y, eSide);
	if ((iAlong % 7 == 3) && (GetLotChance(174 + eSide) < 60) && IsDark(x, y, 0) && ((mpcLayout->GetGround(sBeside.x, sBeside.y) == CG_Alley) || (mpcLayout->GetGround(sBeside.x, sBeside.y) == CG_Lot)))
	{
		Hang(x, y, eSide, 0, LAMP_UP, PR_WallLamp);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// For whoever washes the windows, or was mending something, on ropes from
// the top of a high wall.
//
//////////////////////////////////////////////////////////////////////////
void CBuildingFittings::HangCradle(void)
{
	ECitySide	eSide;
	int32		iStoreys;
	int32		iPlaces;
	int32		iPlace;
	int32		x;
	int32		y;

	if (IsHome() || IsIndustry() || (mpsLot->iStoreys < CRADLE_STOREYS) || (GetLotChance(176) >= 40))
	{
		return;
	}
	eSide = (GetLotChance(177) < 50) ? CS_South : CS_East;
	iPlace = 1 + GetLotChance(178) % ((eSide == CS_South) ? mpsLot->cRect.GetWidth() : mpsLot->cRect.GetHeight());
	iPlaces = 0;
	for (y = mpsLot->cRect.GetTop(); y < mpsLot->cRect.GetBottom(); y++)
	{
		for (x = mpsLot->cRect.GetLeft(); x < mpsLot->cRect.GetRight(); x++)
		{
			iStoreys = mpcBuildings->GetStoreys(x, y);
			if ((iStoreys >= CRADLE_STOREYS) && IsWall(x, y, eSide, iStoreys - 1) && IsWall(x, y, eSide, iStoreys - 2))
			{
				iPlaces++;
				if ((iPlaces >= iPlace) && Hang(x, y, eSide, iStoreys - 2, 2 * STOREY_HEIGHT - CRADLE_HEIGHT, PR_WallCradle))
				{
					return;
				}
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// An awning over all of a shop's windows, or none, and a sign that stands
// out over the pavement at one end.  Docks are at the doors of industry's.
//
//////////////////////////////////////////////////////////////////////////
void CBuildingFittings::FitShopFront(int32 x, int32 y, ECitySide eSide)
{
	static const uint16	auiAwnings[] = {PR_AwningCanvas, PR_AwningSteel, PR_AwningRound, PR_AwningLit, PR_AwningSlats, PR_AwningLit, PR_AwningCanvas, PR_AwningRound, PR_AwningSteel, PR_AwningStriped};
	SBuildingFeatures	sFeatures;
	SInt32Vec2			sNext;
	int32				iUnit;
	int32				iAwning;

	mpcBuildings->GetFeatures(x, y, 0, &sFeatures);
	if ((sFeatures.uiPart != BP_Storey) || (sFeatures.uiSide != eSide))
	{
		return;
	}
	if ((sFeatures.uiOpening == WO_Shutter) && IsIndustry())
	{
		if (GetChance(x >> 1, y >> 1, LOT_FITTINGS + 30) < 70)
		{
			Hang(x, y, eSide, 0, 2, PR_LoadingDock);
		}
		return;
	}
	if (sFeatures.uiOpening != WO_Shop)
	{
		return;
	}

	iUnit = (int32)(mpcBuildings->GetUnit(x, y) - mpsBuilding->asUnits);
	iAwning = GetLotChance(40 + iUnit);
	if (iAwning < (int32)sizeof(auiAwnings) / (int32)sizeof(uint16) * 7)
	{
		Hang(x, y, eSide, 0, AWNING_UP, auiAwnings[iAwning / 7]);
	}

	//The end is where the next cell along isn't the same shop's.
	sNext = GetBeside(x, y, (eSide == CS_South) ? CS_East : CS_South);
	if ((!mpcBuildings->IsBuilt(sNext.x, sNext.y, 0) || (mpcBuildings->GetUnit(sNext.x, sNext.y) != mpcBuildings->GetUnit(x, y))) && IsWall(x, y, eSide, 1) && (GetLotChance(50 + iUnit) < 70))
	{
		Hang(x, y, eSide, 1, 1, (uint16)(PR_BladeSign + GetLotChance(60 + iUnit) % PROP_BLADE_SIGNS));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Posters, or something sprayed on, where nobody cleans it off: over dark
// windows and shutters at street level, but not a shop that's open.
//
//////////////////////////////////////////////////////////////////////////
void CBuildingFittings::PasteWall(int32 x, int32 y, ECitySide eSide)
{
	static const int32	aiChances[CD_Max] = {4, 16, 16, 9, 16, 9};
	SBuildingFeatures	sFeatures;
	SInt32Vec2			sBeside;
	int32				iChance;
	int32				iMost;

	mpcBuildings->GetFeatures(x, y, 0, &sFeatures);
	if ((sFeatures.uiSide == eSide) && ((sFeatures.uiOpening == WO_Door) || ((sFeatures.uiOpening == WO_Shop) && (sFeatures.uiFront != WF_Fan))))
	{
		return;
	}
	if (((sFeatures.uiSide != eSide) || (sFeatures.uiOpening == WO_Window)) && ((sFeatures.uiFront == WF_Lit) || (sFeatures.uiFront == WF_Blind)))
	{
		return;
	}
	sBeside = GetBeside(x, y, eSide);
	iMost = aiChances[mpcLayout->GetBlocks()->Get(mpsLot->uiBlock)->eDistrict] * ((mpcLayout->GetGround(sBeside.x, sBeside.y) == CG_Alley) ? 2 : 1);
	iChance = GetChance(x, y, LOT_FITTINGS + 150 + eSide);
	if (iChance < iMost)
	{
		Hang(x, y, eSide, 0, POSTERS_UP, (uint16)(PR_Posters + iChance % 4));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A duct along the whole of a wall of industry's, and cables along some of
// a wall of plates or sheets.
//
//////////////////////////////////////////////////////////////////////////
void CBuildingFittings::FitPipes(int32 x, int32 y, ECitySide eSide, int32 iStorey, int32 iAlong)
{
	SBuildingFeatures	sFeatures;
	SInt32Vec2			sBeside;

	mpcBuildings->GetFeatures(x, y, iStorey * LEVELS_IN_STOREY, &sFeatures);
	if (IsIndustry() && (GetLotChance(70 + eSide) < 65) && (iStorey == GetLotChance(75 + eSide) % 2))
	{
		sBeside = GetBeside(x, y, eSide);
		if ((mpcLayout->GetGround(sBeside.x, sBeside.y) == CG_Lot) && (mpsBuilding->eOpening != WO_Shop))
		{
			Hang(x, y, eSide, iStorey, DUCT_UP, PR_WallDuct);
		}
	}
	else if (((sFeatures.uiStyle == BS_RustedSheet) || (sFeatures.uiStyle == BS_RivetedPanels) || (sFeatures.uiStyle == BS_PatchedSheet) || (sFeatures.uiStyle == BS_ArmouredHall)) &&
		(GetChance(mpsLot->cRect.GetLeft() + iAlong / 6, mpsLot->cRect.GetTop(), LOT_FITTINGS + 80 + eSide + iStorey * 4) < 40))
	{
		Hang(x, y, eSide, iStorey, CABLES_UP, PR_WallCables);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Along every storey over the ground of the walls round a court.
//
//////////////////////////////////////////////////////////////////////////
void CBuildingFittings::HangGalleries(void)
{
	SInt32Vec2	sBeside;
	ECitySide	eSide;
	int32		iStorey;
	int32		iPass;
	int32		x;
	int32		y;

	if (mpsBuilding->eKind != BK_Court)
	{
		return;
	}

	//Where two walls meet it goes round the corner.
	for (iPass = 0; iPass < 3; iPass++)
	{
		eSide = (iPass == 2) ? CS_East : CS_South;
		for (y = mpsLot->cRect.GetTop(); y < mpsLot->cRect.GetBottom(); y++)
		{
			for (x = mpsLot->cRect.GetLeft(); x < mpsLot->cRect.GetRight(); x++)
			{
				sBeside = GetBeside(x, y, eSide);
				if (!mpcLayout->IsInside(sBeside.x, sBeside.y) || (mpcLayout->GetCell(sBeside.x, sBeside.y)->uiLot != mpcLayout->GetCell(x, y)->uiLot))
				{
					continue;
				}
				for (iStorey = 1; iStorey < mpcBuildings->GetStoreys(x, y); iStorey++)
				{
					if (IsWall(x, y, eSide, iStorey) && ((iPass > 0) || (mpcBuildings->IsBuilt(sBeside.x - 1, sBeside.y, iStorey) && (mpcLayout->GetCell(sBeside.x - 1, sBeside.y)->uiLot == mpcLayout->GetCell(x, y)->uiLot))))
					{
						Hang(x, y, eSide, iStorey, 0, (iPass == 0) ? PR_GalleryCorner : PR_Gallery);
					}
				}
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// One down the side walls of what's higher than a storey, from its top to
// the one over the ground: at a place along the wall that's the same for
// every storey.
//
//////////////////////////////////////////////////////////////////////////
void CBuildingFittings::HangFireEscape(ECitySide eSide)
{
	int32	iPlaces;
	int32	iPass;
	int32	iPlace;
	int32	iStorey;
	int32	x;
	int32	y;

	if (((mpsLot->eFront == eSide) && (mpsBuilding->eKind != BK_Court)) || (GetLotChance(90 + eSide) >= 75) || (mpsBuilding->eKind == BK_Capsules) || (mpsBuilding->eKind == BK_MachineHall))
	{
		return;
	}

	iPlaces = 0;
	iPlace = 0;
	for (iPass = 0; iPass < 2; iPass++)
	{
		for (y = mpsLot->cRect.GetTop(); y < mpsLot->cRect.GetBottom(); y++)
		{
			for (x = mpsLot->cRect.GetLeft(); x < mpsLot->cRect.GetRight(); x++)
			{
				for (iStorey = 1; (iStorey < mpcBuildings->GetStoreys(x, y)) && IsWall(x, y, eSide, iStorey); iStorey++)
				{
				}
				if ((mpcBuildings->GetStoreys(x, y) < 2) || (iStorey < mpcBuildings->GetStoreys(x, y)))
				{
					continue;
				}
				if (iPass == 0)
				{
					iPlaces++;
				}
				else if (iPlace == iPlaces * (30 + GetLotChance(95) % 40) / 100)
				{
					for (iStorey = mpcBuildings->GetStoreys(x, y) - 1; iStorey > 0; iStorey--)
					{
						Hang(x, y, eSide, iStorey, 0, PR_FireEscape);
					}
					return;
				}
				else
				{
					iPlace++;
				}
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A sign higher than a storey at the end of the front: a hotel's, a corner
// building's, a market's, and a few others'.
//
//////////////////////////////////////////////////////////////////////////
void CBuildingFittings::HangTallSign(void)
{
	SInt32Vec2	sNext;
	ECitySide	eSide;
	int32		x;
	int32		y;

	if ((mpsLot->eUse != LU_Hotel) && (mpsBuilding->eKind != BK_Corner) && (mpsBuilding->eKind != BK_MarketHall) && ((GetLotChance(100) >= 45) || ((mpsLot->eUse != LU_Offices) && (mpsLot->eUse != LU_Shops))))
	{
		return;
	}
	eSide = ((mpsLot->eFront == CS_East) || (mpsLot->eFront == CS_South)) ? mpsLot->eFront : ((GetLotChance(101) < 50) ? CS_East : CS_South);
	for (y = mpsLot->cRect.GetBottom() - 1; y >= mpsLot->cRect.GetTop(); y--)
	{
		for (x = mpsLot->cRect.GetRight() - 1; x >= mpsLot->cRect.GetLeft(); x--)
		{
			sNext = GetBeside(x, y, (eSide == CS_South) ? CS_East : CS_South);
			if (IsWall(x, y, eSide, 1) && IsWall(x, y, eSide, 2) && !mpcBuildings->IsBuilt(sNext.x, sNext.y, 1) && Hang(x, y, eSide, 1, 4, (uint16)(PR_TallSign + GetLotChance(102) % PROP_TALL_SIGNS)))
			{
				return;
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Two halves side by side, high on a wall that's flat for all of it.
//
//////////////////////////////////////////////////////////////////////////
void CBuildingFittings::HangScreen(void)
{
	SInt32Vec2	sNext;
	ECitySide	eSide;
	uint16		uiProp;
	int32		iStorey;
	int32		iPass;
	int32		x;
	int32		y;

	if ((mpsLot->iStoreys < SCREEN_STOREYS) || ((mpsLot->iStoreys < 6) && (GetLotChance(110) >= 55)) || (mpsBuilding->eKind == BK_Capsules) || (mpsLot->eUse == LU_School))
	{
		return;
	}
	uiProp = (uint16)(PR_BigScreen + GetLotChance(111) % SCREEN_SHOWS * 2);
	for (iPass = 0; iPass < 2; iPass++)
	{
		eSide = ((iPass == 0) == (GetLotChance(112) < 50)) ? CS_East : CS_South;
		for (y = mpsLot->cRect.GetTop() + 1; y < mpsLot->cRect.GetBottom(); y++)
		{
			for (x = mpsLot->cRect.GetLeft() + 1; x < mpsLot->cRect.GetRight(); x++)
			{
				//The half to the left, seen from outside, is this one's to the south and the next one's to the east.
				sNext = GetBeside(x, y, (eSide == CS_South) ? CS_East : CS_South);
				iStorey = Lesser(mpcBuildings->GetStoreys(x, y), mpcBuildings->GetStoreys(sNext.x, sNext.y)) - 2;
				if ((iStorey > 0) && IsWall(x, y, eSide, iStorey) && IsWall(sNext.x, sNext.y, eSide, iStorey) && IsWall(x, y, eSide, iStorey + 1) && IsWall(sNext.x, sNext.y, eSide, iStorey + 1) &&
					(mpcLayout->GetCell(sNext.x, sNext.y)->uiLot == mpcLayout->GetCell(x, y)->uiLot))
				{
					if (Hang(x, y, eSide, iStorey, 6, (uint16)(uiProp + ((eSide == CS_South) ? 0 : 1))) && Hang(sNext.x, sNext.y, eSide, iStorey, 6, (uint16)(uiProp + ((eSide == CS_South) ? 1 : 0))))
					{
						return;
					}
				}
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Industry's chimneys on its roofs, and tanks on its open ground.
//
//////////////////////////////////////////////////////////////////////////
void CBuildingFittings::PutWorks(void)
{
	SBuildingFeatures	sFeatures;
	int32				iChimneys;
	int32				iTanks;
	int32				iChance;
	int32				iHeight;
	int32				x;
	int32				y;

	if (!IsIndustry() || (mpsLot->eUse == LU_DataHall))
	{
		return;
	}
	iChimneys = (mpsLot->eUse == LU_PowerStation) ? 3 : ((mpsLot->eUse == LU_Factory) ? 1 + GetLotChance(120) % 2 : 0);
	iTanks = 1 + GetLotChance(121) % 3;
	for (y = mpsLot->cRect.GetTop(); y < mpsLot->cRect.GetBottom(); y++)
	{
		for (x = mpsLot->cRect.GetLeft(); x < mpsLot->cRect.GetRight(); x++)
		{
			iChance = GetChance(x, y, LOT_FITTINGS + 122);
			if ((mpcBuildings->GetStoreys(x, y) > 0) && (iChimneys > 0) && (iChance < 8))
			{
				mpcBuildings->GetFeatures(x, y, mpcBuildings->GetStoreys(x, y) * LEVELS_IN_STOREY, &sFeatures);
				iHeight = mpcGrid->GetGroundHeight(x, y) + mpcBuildings->GetStoreys(x, y) * STOREY_HEIGHT + 2;
				if ((sFeatures.uiWalls == 0) && (sFeatures.uiStyle != BS_WorksPanels) && mcPlacer.Put(x, y, iHeight, PR_Chimney, CS_North))
				{
					mcPlacer.Put(x, y, iHeight + mpcGrid->GetPropTable()->Get(PR_Chimney)->iHeight, PR_Chimney, CS_North);
					iChimneys--;
				}
			}
			else if ((mpcBuildings->GetStoreys(x, y) == 0) && (iTanks > 0) && (iChance < 12) && !mpcBuildings->IsWay(x, y))
			{
				iTanks -= mcPlacer.Put(x, y, mpcGrid->GetGroundHeight(x, y) + 2, PR_Tank, CS_North) ? 1 : 0;
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Cables over an alley, walkways fewer, and now and then a bridge that's
// closed in, over an alley or a street.
//
//////////////////////////////////////////////////////////////////////////
void CBuildingFittings::Cross(size uiRoad)
{
	SLayoutRoad*	psRoad;
	int32			iLength;
	int32			iAlong;
	int32			iChance;

	psRoad = mpcLayout->GetRoads()->Get(uiRoad);
	iLength = psRoad->bAlongX ? psRoad->cRect.GetWidth() : psRoad->cRect.GetHeight();
	if (psRoad->eKind == CG_Alley)
	{
		for (iAlong = 2; iAlong < iLength - 2; iAlong += ALLEY_EVERY)
		{
			iChance = GetChance((int32)uiRoad, iAlong, LOT_FITTINGS + 130);
			if ((iChance < 12) && CrossAt(psRoad, iAlong, 2, 0, PR_CoveredBridge))
			{
				continue;
			}
			if (iChance < 45)
			{
				CrossAt(psRoad, iAlong, 1, 0, PR_Walkway);
			}
			else if (iChance < 90)
			{
				CrossAt(psRoad, iAlong, 1, 8, PR_CablesAcross);
				CrossAt(psRoad, iAlong + 1 + iChance % 3, 1, 2 + iChance % 4, (iChance < 72) ? PR_LampsAcross : PR_CablesAcross);
			}
		}
	}
	else if (psRoad->eKind == CG_Street)
	{
		for (iAlong = STREET_ENDS; iAlong < iLength - STREET_ENDS; iAlong++)
		{
			if ((GetChance((int32)uiRoad, iAlong, LOT_FITTINGS + 140) < 4) && CrossAt(psRoad, iAlong, 1, 0, PR_CoveredBridge))
			{
				return;
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// From the building on one side of a road to the one on the other, if both
// have a wall there that high and nothing is between them.
//
//////////////////////////////////////////////////////////////////////////
bool CBuildingFittings::CrossAt(SLayoutRoad* psRoad, int32 iAlong, int32 iStorey, int32 iUp, uint16 uiProp)
{
	SInt32Vec2	sPlace;
	uint8		uiTurn;
	int32		iWidth;
	int32		iHeight;
	int32		iAcross;
	int32		iPass;

	iWidth = psRoad->bAlongX ? psRoad->cRect.GetHeight() : psRoad->cRect.GetWidth();
	uiTurn = psRoad->bAlongX ? CS_East : CS_North;
	iHeight = 0;
	for (iPass = 0; iPass < 2; iPass++)
	{
		for (iAcross = -1; iAcross <= iWidth; iAcross++)
		{
			sPlace.Init(psRoad->cRect.GetLeft() + (psRoad->bAlongX ? iAlong : iAcross), psRoad->cRect.GetTop() + (psRoad->bAlongX ? iAcross : iAlong));
			if ((iAcross < 0) || (iAcross == iWidth))
			{
				if (!mpcBuildings->IsBuilt(sPlace.x, sPlace.y, iStorey))
				{
					return false;
				}
				iHeight = (iAcross < 0) ? mpcGrid->GetGroundHeight(sPlace.x, sPlace.y) + iStorey * STOREY_HEIGHT + iUp : iHeight;
				if (Absolute(mpcGrid->GetGroundHeight(sPlace.x, sPlace.y) + iStorey * STOREY_HEIGHT + iUp - iHeight) > 2)
				{
					return false;
				}
			}
			else if (iPass == 0)
			{
				if (!mcPlacer.CanPut(sPlace.x, sPlace.y, iHeight, uiProp, uiTurn))
				{
					return false;
				}
			}
			else
			{
				mcPlacer.Put(sPlace.x, sPlace.y, iHeight, uiProp, uiTurn);
			}
		}
	}
	return true;
}
