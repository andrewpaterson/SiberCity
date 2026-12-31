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
#include "BuildingFittings.h"
#include "WallFittings.h"
#include "CityChance.h"
#include "TableRows.h"


#define AWNING_EACH			7	//Of 100 shops, how many have each kind of awning.
#define AWNING_UP			10	//How high in the ground storey.
#define DUCT_UP				11
#define CABLES_UP			14
#define POSTERS_UP			3
#define COOLER_UP			2
#define LOUVRES_UP			5
#define MACHINE_UP			1
#define LAMP_UP				10
#define TUBE_UP				15	//A tube at the top of a storey.
#define NEON_UP				3
#define CORNICE_UP			14	//At the very top of a storey.
#define PIPE_RUN_UP			9


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CWallFittings::Init(CBuildingFittings* pcFittings)
{
	mpcFittings = pcFittings;
	mpcGrid = pcFittings->GetGrid();
	mpcPlan = pcFittings->GetPlan();
	mpcHanger = pcFittings->GetHanger();
}


//////////////////////////////////////////////////////////////////////////
//
// False if there isn't a wall there with open air outside.
//
//////////////////////////////////////////////////////////////////////////
bool CWallFittings::FindWall(int32 x, int32 y, ECitySide eSide, int32 iStorey, SWallCell* psDest)
{
	if (!mpcHanger->IsWall(x, y, eSide, iStorey))
	{
		return false;
	}
	psDest->x = x;
	psDest->y = y;
	psDest->eSide = eSide;
	psDest->iStorey = iStorey;
	psDest->iAlong = GetAlong(&mpcFittings->GetLot()->cRect, !IsAlongX(eSide), x, y);
	psDest->sBeside = GetBeside(x, y, eSide);
	psDest->eBeside = mpcFittings->GetLayout()->GetGround(psDest->sBeside.x, psDest->sBeside.y);
	mpcFittings->GetBuildings()->GetFeatures(x, y, iStorey * LEVELS_IN_STOREY, &psDest->sFeatures);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// What a storey of a cell's wall has, by what the building is.
//
//////////////////////////////////////////////////////////////////////////
void CWallFittings::FitWall(int32 x, int32 y, ECitySide eSide, int32 iStorey)
{
	SWallCell	sWall;

	if (!FindWall(x, y, eSide, iStorey, &sWall))
	{
		return;
	}
	if (iStorey == 0)
	{
		FitShopFront(&sWall);
		PasteWall(&sWall);
		HangWallLamp(&sWall);
	}
	else if (mpcFittings->IsHome())
	{
		FitHomeWall(&sWall);
	}
	else
	{
		FitWorkWall(&sWall);
	}
	LightWall(&sWall);
	FitPipes(&sWall);
	EdgeWall(&sWall);
}


//////////////////////////////////////////////////////////////////////////
//
// What a whole wall has that goes down to the ground: buttresses with as
// many game cells between them all along it, or one or two pipes as thick
// as a person up it.  What's largest is already hung, and they go up it
// before the rest, but not over a window that's lit.
//
//////////////////////////////////////////////////////////////////////////
void CWallFittings::ShapeWall(int32 x, int32 y, ECitySide eSide)
{
	SWallCell	sWall;
	int32		iEvery;
	int32		iPipes;

	if (!FindWall(x, y, eSide, 0, &sWall) || (mpcFittings->GetBuilding()->eKind == BK_Capsules) || (gasBuildingStyles[sWall.sFeatures.uiStyle].eWindow == WS_Curtain))
	{
		return;
	}
	iEvery = 3 + mpcFittings->GetLotChance(CH_PiersEvery) % 3;
	if (mpcFittings->GetLotChance(CH_Piers) < (mpcFittings->IsIndustry() ? 45 : 24))
	{
		if (sWall.iAlong % iEvery == iEvery - 1)
		{
			StandAgainst(&sWall, PR_ButtressFoot, PR_WallButtress);
		}
		return;
	}
	iPipes = 6 + mpcFittings->GetLotChance(CH_WidePipesEvery + eSide) % 5;
	if ((mpcFittings->GetLotChance(CH_WidePipes + eSide) < (mpcFittings->IsIndustry() ? 70 : 30)) && ((sWall.iAlong % iPipes == 1) || (mpcFittings->IsIndustry() && (sWall.iAlong % iPipes == 2))))
	{
		StandAgainst(&sWall, PR_WidePipeFoot, (uint16)((((sWall.iAlong % iPipes) == 1) && (mpcFittings->GetLotChance(CH_WidePipeKind) < 65)) ? PR_WidePipe : PR_WarmPipe));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// From the ground to the top of the wall, or not at all.
//
//////////////////////////////////////////////////////////////////////////
void CWallFittings::StandAgainst(const SWallCell* psWall, uint16 uiFoot, uint16 uiMore)
{
	if (((psWall->sFeatures.uiOpening != WO_Window) && (psWall->sFeatures.uiOpening != WO_Blank) && (psWall->sFeatures.uiSide == psWall->eSide)) || mpcPlan->IsBeforeDoor(psWall->sBeside.x, psWall->sBeside.y) || ((psWall->eBeside == CG_Lot) && mpcPlan->IsWay(psWall->sBeside.x, psWall->sBeside.y)) ||
		(mpcGrid->GetGroundHeight(psWall->x, psWall->y) != mpcGrid->GetGroundHeight(psWall->sBeside.x, psWall->sBeside.y)) || !IsDarkAt(psWall->x, psWall->y, 0) || !IsDarkAbove(psWall->x, psWall->y) || !mpcHanger->IsWallAbove(psWall->x, psWall->y, psWall->eSide))
	{
		return;
	}
	mpcHanger->HangStoreys(psWall->x, psWall->y, psWall->eSide, uiFoot, uiMore);
}


//////////////////////////////////////////////////////////////////////////
//
// Ledges along the bottom of some storeys and a cornice along the top one,
// where nothing else is in the way.  A works has pipes along instead.
//
//////////////////////////////////////////////////////////////////////////
void CWallFittings::EdgeWall(const SWallCell* psWall)
{
	int32	iEvery;

	if ((psWall->sFeatures.uiPart != BP_Storey) || (psWall->iStorey == 0))
	{
		return;
	}
	if ((psWall->iStorey == mpcPlan->GetStoreys(psWall->x, psWall->y) - 1) && (mpcFittings->GetLotChance(CH_TopEdge) < 46))
	{
		mpcHanger->Hang(psWall, CORNICE_UP, PR_WallCornice);
	}
	if (mpcFittings->IsIndustry() && (mpcFittings->GetLotChance(CH_WorksLedge + psWall->eSide) < 50) && (psWall->iStorey == 1 + mpcFittings->GetLotChance(CH_WorksLedgeStorey) % 2))
	{
		mpcHanger->Hang(psWall, PIPE_RUN_UP, PR_PipeRun);
		return;
	}
	iEvery = 1 + mpcFittings->GetLotChance(CH_LedgesEvery) % 4;
	if ((mpcFittings->GetLotChance(CH_Ledges) < 55) && (psWall->iStorey % iEvery == iEvery - 1) && (gasBuildingStyles[psWall->sFeatures.uiStyle].eWindow != WS_Curtain))
	{
		mpcHanger->Hang(psWall, 0, PR_WallLedge);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Tubes along the whole of a building's wall, over its ground storey or
// round its roof, one round its door, and signs higher up on its street
// sides: every so far along, a flat one or one that stands out.
//
//////////////////////////////////////////////////////////////////////////
void CWallFittings::LightWall(const SWallCell* psWall)
{
	SInt32Vec2	sPlace;
	int32		iAlong;
	int32		iChance;

	if (psWall->sFeatures.uiPart != BP_Storey)
	{
		return;
	}
	if ((psWall->iStorey == 0) && (mpcFittings->GetLotChance(CH_FootTube) < mpcFittings->GetNeonChance(50)) && (psWall->eBeside != CG_Lot))
	{
		mpcHanger->Hang(psWall, TUBE_UP, mpcFittings->GetNeon(psWall, NE_Tube, CH_FootTubeColour));
	}
	if ((psWall->iStorey > 0) && (psWall->iStorey == mpcPlan->GetStoreys(psWall->x, psWall->y) - 1) && (mpcFittings->GetLotChance(CH_TopTube) < mpcFittings->GetNeonChance(36)))
	{
		mpcHanger->Hang(psWall, TUBE_UP, mpcFittings->GetNeon(psWall, NE_Tube, CH_TopTubeColour));
	}
	if ((psWall->iStorey == 0) && IsDoorOpening(psWall->sFeatures.uiOpening) && ((psWall->sFeatures.uiOpening != WO_DoubleDoor) || (mpcFittings->GetLot()->eUse == LU_Shops)) && (psWall->sFeatures.uiSide == psWall->eSide) && (mpcFittings->GetLotChance(CH_NeonDoorway) < mpcFittings->GetNeonChance(46)) && (psWall->eBeside != CG_Lot))
	{
		mpcHanger->Hang(psWall, PROP_FOOT, mpcFittings->GetNeon(psWall, NE_Doorway, CH_NeonDoorwayColour));
	}

	//All the way up a corner where the two walls that are seen meet, from over what's on the ground's storey.
	if ((psWall->iStorey > 0) && (mpcFittings->GetLotChance(CH_NeonCorner) < mpcFittings->GetNeonChance(20)) && (psWall->eSide == CS_South) && mpcHanger->IsWall(psWall->x, psWall->y, CS_East, psWall->iStorey) && (psWall->eBeside != CG_Lot))
	{
		mpcHanger->Hang(psWall, 0, mpcFittings->GetNeon(psWall, NE_Upright, CH_NeonCornerColour));
	}

	sPlace.Init(psWall->x, psWall->y);
	iAlong = GetAlongOf(sPlace, !IsAlongX(psWall->eSide));
	iChance = GetChance(iAlong / 5, psWall->iStorey * 64 + GetAlongOf(sPlace, IsAlongX(psWall->eSide)), CH_WallNeon);
	if ((psWall->iStorey > 0) && (psWall->iStorey < 5) && (iAlong % 5 == iChance % 5) && (iChance < mpcFittings->GetNeonChance(38 - psWall->iStorey * 6)) && (psWall->eBeside != CG_Lot))
	{
		WetUnder(psWall);
		if ((iChance & 1) == 0)
		{
			mpcHanger->Hang(psWall, NEON_UP, mpcFittings->GetNeon(psWall, (ENeon)(NE_Bowl + GetChance(psWall->x, psWall->y, CH_FlatNeonKind) % NEON_FLAT), CH_FlatNeonColour + iAlong % 7));
		}
		else
		{
			mpcHanger->Hang(psWall, 1, mpcFittings->GetNeon(psWall, (ENeon)(NE_BladeWords + GetChance(psWall->x, psWall->y, CH_LongNeonKind) % (NEON_BLADES + NEON_LONG)), CH_LongNeonColour + iAlong % 7));
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A puddle for some of the lowest signs to shine in, that's walked through.
//
//////////////////////////////////////////////////////////////////////////
void CWallFittings::WetUnder(const SWallCell* psWall)
{
	int32		iChance;

	iChance = GetChance(psWall->x, psWall->y, CH_WetWall);
	if ((psWall->iStorey == 1) && (iChance < 60) && !mpcPlan->IsBeforeDoor(psWall->sBeside.x, psWall->sBeside.y))
	{
		mpcFittings->GetPlacer()->Put(psWall->sBeside.x, psWall->sBeside.y, mpcGrid->GetGroundHeight(psWall->sBeside.x, psWall->sBeside.y) + PROP_FOOT, (uint16)((iChance < 25) ? PR_LongPuddle : ((iChance < 45) ? PR_Puddle : PR_OilyPuddle)), (uint8)(iChance & 3));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Balconies one over another, as far apart all along the wall, and coolers
// under some of the windows between them.
//
//////////////////////////////////////////////////////////////////////////
void CWallFittings::FitHomeWall(const SWallCell* psWall)
{
	int32	iEvery;
	int32	iChance;
	uint16	uiProp;

	iEvery = 2 + mpcFittings->GetLotChance(CH_BalconyEvery) % 3;
	iChance = GetChance(psWall->x, psWall->y, CH_HomeWall + psWall->iStorey);
	if ((psWall->iAlong % iEvery == iEvery - 1) && (mpcFittings->GetBuilding()->eKind != BK_Capsules) && (mpcFittings->GetLotChance(CH_Balconies) < 80))
	{
		uiProp = PR_Balcony;
		uiProp = (iChance < 60) ? (uint16)PR_BalconyPlants : uiProp;
		uiProp = (iChance < 38) ? (uint16)PR_BalconyWashing : uiProp;
		uiProp = (iChance < 18) ? (uint16)PR_BalconyCooler : uiProp;
		mpcHanger->Hang(psWall, 0, uiProp);
	}
	else if (iChance < 14)
	{
		mpcHanger->Hang(psWall, COOLER_UP, PR_WallCooler);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What isn't homes has conduits from storey to storey, as far apart all along
// the wall, and between them coolers, louvres, and cabinets of electronics
// with nowhere to go inside: where it's dark, but not on a wall of glass.
//
//////////////////////////////////////////////////////////////////////////
void CWallFittings::FitWorkWall(const SWallCell* psWall)
{
	int32	iEvery;
	int32	iChance;
	int32	iMachines;

	if ((psWall->sFeatures.uiPart != BP_Storey) || (gasBuildingStyles[psWall->sFeatures.uiStyle].eWindow == WS_Curtain))
	{
		return;
	}
	iEvery = 7 + mpcFittings->GetLotChance(CH_WorkWallEvery + psWall->eSide) % 6;
	if ((psWall->iAlong % iEvery == iEvery / 2) && (mpcFittings->GetLotChance(CH_WorkWallThings + psWall->eSide) < 70) && IsDarkAbove(psWall->x, psWall->y))
	{
		mpcHanger->Hang(psWall, 0, PR_WallRiser);
		return;
	}
	iChance = GetChance(psWall->x, psWall->y, CH_WorkWall + psWall->iStorey);
	if (IsLitFront(psWall->sFeatures.uiFront) || (psWall->sFeatures.uiFront >= WF_Panel))
	{
		if (iChance < 10)
		{
			mpcHanger->Hang(psWall, COOLER_UP, PR_WallCooler);
		}
		return;
	}
	iMachines = ((mpcFittings->GetLot()->eUse == LU_DataHall) || (mpcFittings->GetLot()->eUse == LU_PowerStation)) ? 16 : 6;
	if (iChance < iMachines)
	{
		mpcHanger->Hang(psWall, MACHINE_UP, PR_WallMachine);
	}
	else if (iChance < iMachines + 9)
	{
		mpcHanger->Hang(psWall, LOUVRES_UP, PR_WallLouvres);
	}
	else if (iChance < iMachines + 16)
	{
		mpcHanger->Hang(psWall, COOLER_UP, PR_WallCooler);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether every window of the cell in that storey is dark, with nothing in
// // its place.
//
//////////////////////////////////////////////////////////////////////////
bool CWallFittings::IsDarkAt(int32 x, int32 y, int32 iStorey)
{
	SBuildingFeatures	sFeatures;

	mpcFittings->GetBuildings()->GetFeatures(x, y, iStorey * LEVELS_IN_STOREY, &sFeatures);
	return (sFeatures.uiFront == WF_Dark) || (sFeatures.uiFront == WF_Panel) || (sFeatures.uiFront == WF_Small) || (sFeatures.uiFront == WF_Pair);
}


//////////////////////////////////////////////////////////////////////////
//
// The same of every storey over the ground's.
//
//////////////////////////////////////////////////////////////////////////
bool CWallFittings::IsDarkAbove(int32 x, int32 y)
{
	int32	iStorey;

	for (iStorey = 1; iStorey < mpcPlan->GetStoreys(x, y); iStorey++)
	{
		if (!IsDarkAt(x, y, iStorey))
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
void CWallFittings::HangWallLamp(const SWallCell* psWall)
{

	if ((psWall->iAlong % 7 == 3) && (mpcFittings->GetLotChance(CH_WallLamps + psWall->eSide) < 60) && IsDarkAt(psWall->x, psWall->y, 0) && ((psWall->eBeside == CG_Alley) || (psWall->eBeside == CG_Lot)))
	{
		mpcHanger->Hang(psWall, LAMP_UP, PR_WallLamp);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// An awning over all of a shop's windows, or none, and a sign that stands
// out over the pavement at one end.  Docks are at the doors of industry's.
//
//////////////////////////////////////////////////////////////////////////
void CWallFittings::FitShopFront(const SWallCell* psWall)
{
	static const uint16	auiAwnings[] = {PR_AwningCanvas, PR_AwningSteel, PR_AwningRound, PR_AwningLit, PR_AwningSlats, PR_AwningLit, PR_AwningCanvas, PR_AwningRound, PR_AwningSteel, PR_AwningStriped};
	SInt32Vec2			sNext;
	int32				iUnit;
	int32				iAwning;

	if ((psWall->sFeatures.uiPart != BP_Storey) || (psWall->sFeatures.uiSide != psWall->eSide))
	{
		return;
	}
	if ((psWall->sFeatures.uiOpening == WO_Shutter) && mpcFittings->IsIndustry())
	{
		if (GetChance(psWall->x >> 1, psWall->y >> 1, CH_ShopFront) < 70)
		{
			mpcHanger->Hang(psWall, 2, PR_LoadingDock);
		}
		return;
	}
	if (psWall->sFeatures.uiOpening != WO_Shop)
	{
		return;
	}

	//Some are set back behind a frame that stands out over the pavement.
	iUnit = mpcPlan->GetUnitNumber(psWall->x, psWall->y);
	if ((mpcFittings->GetLotChance(CH_ShopShutter + iUnit) < 22) && !mpcPlan->IsBeforeDoor(psWall->sBeside.x, psWall->sBeside.y))
	{
		mpcHanger->Hang(psWall, PROP_FOOT, PR_ShopRecess);
	}
	iAwning = mpcFittings->GetLotChance(CH_Awning + iUnit);
	if (iAwning < (int32)NUM_ROWS(auiAwnings) * AWNING_EACH)
	{
		mpcHanger->Hang(psWall, AWNING_UP, auiAwnings[iAwning / AWNING_EACH]);
	}

	//The end is where the next cell along isn't the same shop's.
	sNext = GetBeside(psWall->x, psWall->y, GetAlongSeen(psWall->eSide));
	if ((!mpcPlan->IsBuilt(sNext.x, sNext.y, 0) || (mpcPlan->GetUnit(sNext.x, sNext.y) != mpcPlan->GetUnit(psWall->x, psWall->y))) && mpcHanger->IsWall(psWall->x, psWall->y, psWall->eSide, 1) && (mpcFittings->GetLotChance(CH_BladeSign + iUnit) < 70))
	{
		if (mpcFittings->GetLotChance(CH_NeonBlade + iUnit) < 60)
		{
			mpcHanger->HangAbove(psWall, 1, mpcFittings->GetNeon(psWall, (ENeon)(NE_BladeWords + mpcFittings->GetLotChance(CH_BladeSignKind + iUnit) % NEON_BLADES), CH_NeonBladeColour + iUnit));
		}
		else
		{
			mpcHanger->HangAbove(psWall, 1, (uint16)(PR_BladeSign + mpcFittings->GetLotChance(CH_BladeSignKind + iUnit) % PROP_BLADE_SIGNS));
		}
	}
	else if ((GetChance(psWall->x >> 2, psWall->y >> 2, CH_ShopNeon) < mpcFittings->GetNeonChance(75)) && (((psWall->eSide == CS_South) ? psWall->x & 3 : psWall->y & 3) == 1))
	{
		mpcHanger->HangAbove(psWall, NEON_UP, mpcFittings->GetNeon(psWall, (ENeon)(NE_Bowl + GetChance(psWall->x >> 2, psWall->y >> 2, CH_ShopNeonKind) % NEON_FLAT), CH_ShopNeonColour + iUnit + (((psWall->x + psWall->y) >> 2) & 3)));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Posters, or something sprayed on, where nobody cleans it off: by dark
// windows and on shutters at street level, but not a shop that's open.
//
//////////////////////////////////////////////////////////////////////////
void CWallFittings::PasteWall(const SWallCell* psWall)
{
	int32	iChance;
	int32	iMost;

	if ((psWall->sFeatures.uiSide == psWall->eSide) && (IsDoorOpening(psWall->sFeatures.uiOpening) || ((psWall->sFeatures.uiOpening == WO_Shop) && (psWall->sFeatures.uiFront != WF_Fan))))
	{
		return;
	}
	if (((psWall->sFeatures.uiSide != psWall->eSide) || (psWall->sFeatures.uiOpening == WO_Window)) && IsLitFront(psWall->sFeatures.uiFront))
	{
		return;
	}
	iMost = mpcFittings->GetDistrictWalls()->iPosters * ((psWall->eBeside == CG_Alley) ? 2 : 1);
	if ((psWall->eBeside == CG_Alley) && (GetChance(psWall->x, psWall->y, CH_NeonBanner) < mpcFittings->GetNeonChance(16)))
	{
		mpcHanger->HangAbove(psWall, 1 + GetChance(psWall->x, psWall->y, CH_NeonBannerUp) % 6, mpcFittings->GetNeon(psWall, NE_Banner, CH_NeonBannerColour + ((psWall->x + psWall->y) & 3)));
	}
	iChance = GetChance(psWall->x, psWall->y, CH_Poster + psWall->eSide);
	if (iChance < iMost)
	{
		mpcHanger->Hang(psWall, POSTERS_UP, (uint16)(PR_Posters + iChance % 4));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A duct along the whole of a wall of industry's, and cables along some of
// a wall of plates or sheets.
//
//////////////////////////////////////////////////////////////////////////
void CWallFittings::FitPipes(const SWallCell* psWall)
{

	if (mpcFittings->IsIndustry() && (mpcFittings->GetLotChance(CH_WorksPipes + psWall->eSide) < 65) && (psWall->iStorey == mpcFittings->GetLotChance(CH_WorksPipesStorey + psWall->eSide) % 2))
	{
		if ((psWall->eBeside == CG_Lot) && (mpcFittings->GetBuilding()->eOpening != WO_Shop))
		{
			mpcHanger->Hang(psWall, DUCT_UP, PR_WallDuct);
		}
	}
	else if (((psWall->sFeatures.uiStyle == BS_RustedSheet) || (psWall->sFeatures.uiStyle == BS_RivetedPanels) || (psWall->sFeatures.uiStyle == BS_PatchedSheet) || (psWall->sFeatures.uiStyle == BS_ArmouredHall)) &&
		(GetChance(mpcFittings->GetLot()->cRect.GetLeft() + psWall->iAlong / 6, mpcFittings->GetLot()->cRect.GetTop(), CH_SheetPipes + psWall->eSide + psWall->iStorey * 4) < 40))
	{
		mpcHanger->Hang(psWall, CABLES_UP, PR_WallCables);
	}
}

