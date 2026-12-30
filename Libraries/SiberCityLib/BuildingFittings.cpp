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
#include "BuildingCrossings.h"
#include "BuildingFittings.h"
#include "FootPaths.h"
#include "CityChance.h"
#include "LotPlans.h"
#include "PropBoxes.h"
#include "TableRows.h"


#define HEAD_ROOM			10	//Fine cells over the ground's bottom that anything hung is: a person and the ground.
#define AWNING_EACH			7	//Of 100 shops, how many have each kind of awning.
#define AWNING_UP			10	//How high in the ground storey.
#define DUCT_UP				11
#define CABLES_UP			14
#define POSTERS_UP			3
#define COOLER_UP			2
#define LOUVRES_UP			5
#define MACHINE_UP			1
#define LAMP_UP				10
#define CRADLE_HEIGHT		22	//With the ropes it hangs by.
#define CRADLE_STOREYS		4
#define CRADLE_CLEAR		2		//Storeys that it goes down at the least, if the wall's that high.
#define SCREEN_STOREYS		4	//The least a building with a screen has.
#define TUBE_UP				15	//A tube at the top of a storey.
#define NEON_UP				3
#define CORNICE_UP			14	//At the very top of a storey.
#define PIPE_RUN_UP			9
#define LAW_STAR_UP			3	//The law's star, in the storey over a police station's door.
#define DEALER_SIGN_UP		4	//A car in neon, in the storey over the windows.
#define ALLEY_EVERY			6	//Game cells between the places something may cross an alley.


//What's on the walls of each kind of district.
struct SDistrictWalls
{
	int32	iNeon;		//Of 100: how much of the most neon there could be there is.
	int32	iDead;		//Of 100: how many signs have gone out, more where nobody has the money to mend them.
	int32	iPosters;	//Of 100: how many cells of wall have a poster or something sprayed on, and twice that in an alley.
};


static const SDistrictWalls	gasDistrictWalls[CD_Max] =
{
	{100,	8,		4},		//CD_DenseCommerce
	{100,	6,		16},	//CD_LightCommerce
	{55,	18,		16},	//CD_DenseHousing
	{35,	26,		9},		//CD_LightHousing
	{22,	45,		16},	//CD_LightIndustry
	{8,		55,		9},		//CD_Industry
	{30,	40,		18},	//CD_Slum
};


//////////////////////////////////////////////////////////////////////////
//
// All of these outlive it.  The ground has its heights and the shops their
// signs.
//
//////////////////////////////////////////////////////////////////////////
void CBuildingFittings::Init(CCityLayout* pcLayout, CBuildingBuilder* pcBuildings, CCityGrid* pcGrid, CCityRooms* pcRooms)
{
	mpcLayout = pcLayout;
	mpcBuildings = pcBuildings;
	mpcGrid = pcGrid;
	mcPlacer.Init(pcGrid);
	mpsLot = NULL;
	mpsBuilding = NULL;
	msCradle.Init(-1, -1);
	meCradle = CS_South;
	FindCrossings(pcRooms);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CBuildingFittings::Kill(void)
{
	masCrossed.Kill();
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
		msCradle.Init(-1, -1);
		if (mpsBuilding->eKind == BK_Stack)
		{
			FitStack();
			continue;
		}
		HangLawStar();
		HangDealerSigns();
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
				ShapeWall(x, y, CS_South);
				ShapeWall(x, y, CS_East);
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
	return GetChance(mpsLot->cRect.GetLeft(), mpsLot->cRect.GetTop(), iWhat);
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
// Whether it's a wall there at every storey over the ground's, if there are any.
//
//////////////////////////////////////////////////////////////////////////
bool CBuildingFittings::IsWallAbove(int32 x, int32 y, ECitySide eSide)
{
	int32	iStorey;

	for (iStorey = 1; iStorey < mpcBuildings->GetStoreys(x, y); iStorey++)
	{
		if (!IsWall(x, y, eSide, iStorey))
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CBuildingFittings::IsHome(void) { return IsLivedIn(mpsLot->eUse); }
bool CBuildingFittings::IsIndustry(void) { return (mpsLot->eUse == LU_Factory) || (mpsLot->eUse == LU_Warehouse) || (mpsLot->eUse == LU_PowerStation) || (mpsLot->eUse == LU_DataHall); }


//////////////////////////////////////////////////////////////////////////
//
// Of the lot's district.
//
//////////////////////////////////////////////////////////////////////////
const SDistrictWalls* CBuildingFittings::GetDistrictWalls(void) { return &gasDistrictWalls[mpcLayout->GetDistrictOf(mpsLot)]; }


//////////////////////////////////////////////////////////////////////////
//
// How likely this building is to have some neon, of 100: iMost where shops
// and hotels are thickest, less among homes, and nearly none in works.
//
//////////////////////////////////////////////////////////////////////////
int32 CBuildingFittings::GetNeonChance(int32 iMost)
{
	int32	iPart;

	iPart = GetDistrictWalls()->iNeon;
	switch (mpsLot->eUse)
	{
	case LU_Shops:
	case LU_Hotel:		iPart = Greater(iPart, 60);	break;
	case LU_Offices:	iPart = iPart * 8 / 10;		break;
	case LU_Apartments:	iPart = iPart * 5 / 10;		break;
	case LU_School:
	case LU_Clinic:
	case LU_Police:		iPart = 0;					break;
	default:			iPart = iPart * 3 / 10;		break;
	}
	return iMost * iPart / 100;
}


//////////////////////////////////////////////////////////////////////////
//
// A neon sign or tube in a colour of the street's: each street, all the way
// across the city, has three that it leans to, the first of them most.  Or
// it's one that has gone out.
//
//////////////////////////////////////////////////////////////////////////
uint16 CBuildingFittings::GetNeon(const SWallCell* psWall, ENeon eNeon, int32 iWhat) { return GetNeon(psWall->x, psWall->y, psWall->eSide, eNeon, iWhat); }


uint16 CBuildingFittings::GetNeon(int32 x, int32 y, ECitySide eSide, ENeon eNeon, int32 iWhat)
{
	static const uint8	aauiStreets[8][3] = {{0, 1, 2}, {1, 0, 5}, {2, 1, 0}, {4, 5, 0}, {1, 3, 2}, {0, 4, 2}, {5, 1, 4}, {3, 0, 1}};
	SInt32Vec2			sStep;
	SInt32Vec2			sPlace;
	SLayoutRoad*		psRoad;
	int32				iStreet;
	int32				iChance;
	int32				i;

	sStep = GetSideStep(eSide);
	sPlace.Init(x, y);
	iStreet = mpsLot->uiBlock;
	for (i = 1; i < 8; i++)
	{
		sPlace.Init(x + sStep.x * i, y + sStep.y * i);
		if (!mpcLayout->IsInside(sPlace.x, sPlace.y))
		{
			break;
		}
		if (mpcLayout->GetCell(sPlace.x, sPlace.y)->uiRoad != CITY_NONE)
		{
			psRoad = mpcLayout->GetRoads()->Get(mpcLayout->GetCell(sPlace.x, sPlace.y)->uiRoad);
			iStreet = psRoad->bAlongX ? psRoad->cRect.GetTop() * 2 : psRoad->cRect.GetLeft() * 2 + 1;
			break;
		}
	}
	iChance = GetLotChance(iWhat);
	if (GetChance(x, y, CH_DeadSign + eNeon) < GetDistrictWalls()->iDead)
	{
		switch (eNeon)
		{
		case NE_Bowl:
		case NE_Glass:		return PR_DeadBowl;
		case NE_Words:
		case NE_MoreWords:	return PR_DeadWords;
		case NE_Arrow:		return PR_DeadArrow;
		case NE_BladeWords:
		case NE_BladeBowl:	return PR_DeadBladeWords;
		case NE_BladeBars:
		case NE_BladeLong:	return PR_DeadBladeBars;
		default:			break;
		}
	}
	return (uint16)(PR_NeonBowlPink + eNeon * NEON_COLOURS + aauiStreets[GetChance(iStreet, 7, CH_NeonStreet) % 8][(iChance < 50) ? 0 : ((iChance < 82) ? 1 : 2)]);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether it goes down to the ground, and so may be lower than a head.
//
//////////////////////////////////////////////////////////////////////////
static bool IsAtFoot(uint16 uiProp)
{
	return ((uiProp >= PR_NeonDoorwayPink) && (uiProp < PR_NeonUprightPink)) || (uiProp == PR_ButtressFoot) || (uiProp == PR_WidePipeFoot) || (uiProp == PR_ShopRecess);
}


//////////////////////////////////////////////////////////////////////////
//
// Nothing hangs on a glass lift, or on either side of it where it would be in front of whoever's in there.
//
//////////////////////////////////////////////////////////////////////////
bool CBuildingFittings::IsByGlassLift(int32 x, int32 y)
{
	SBuildingUnit*	psUnit;

	psUnit = mpcBuildings->GetUnit(x, y);
	return psUnit->bGlass && (abs(x - psUnit->sGlass.x) + abs(y - psUnit->sGlass.y) <= 1);
}


//////////////////////////////////////////////////////////////////////////
//
// Nor on the building across from it, into a cell that's right beside one.
//
//////////////////////////////////////////////////////////////////////////
bool CBuildingFittings::IsBeforeGlassLift(SInt32Vec2 sCell)
{
	SInt32Vec2		sBeside;
	SBuildingUnit*	psUnit;
	int32			iSide;

	for (iSide = 0; iSide < CS_Max; iSide++)
	{
		sBeside = GetBeside(sCell.x, sCell.y, (ECitySide)iSide);
		if (mpcBuildings->GetStoreys(sBeside.x, sBeside.y) == 0)
		{
			continue;
		}
		psUnit = mpcBuildings->GetUnit(sBeside.x, sBeside.y);
		if (psUnit->bGlass && (psUnit->sGlass.x == sBeside.x) && (psUnit->sGlass.y == sBeside.y))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Nor below a cradle, down to where it stops over the ground storey, or it couldn't go down.
//
//////////////////////////////////////////////////////////////////////////
bool CBuildingFittings::IsUnderCradle(int32 x, int32 y, ECitySide eSide, int32 iStorey) { return (x == msCradle.x) && (y == msCradle.y) && (eSide == meCradle) && (iStorey > 0); }


//////////////////////////////////////////////////////////////////////////
//
// Whether there's nothing beside a wall yet, from a storey to its top.
//
//////////////////////////////////////////////////////////////////////////
bool CBuildingFittings::IsClearWall(int32 x, int32 y, ECitySide eSide, int32 iStorey)
{
	SInt32Vec2	sBeside;
	int32		iFine;
	int32		z;

	sBeside = GetBeside(x, y, eSide);
	for (z = mpcGrid->GetStoreyHeight(x, y, iStorey); z < mpcGrid->GetStoreyHeight(x, y, mpcBuildings->GetStoreys(x, y)); z++)
	{
		for (iFine = 0; iFine < PATTERN_SIZE * PATTERN_SIZE; iFine++)
		{
			if (mpcGrid->GetKind(sBeside.x * PATTERN_SIZE + iFine % PATTERN_SIZE, sBeside.y * PATTERN_SIZE + iFine / PATTERN_SIZE, z) != FK_Air)
			{
				return false;
			}
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether something can be on the outside of the cell's wall on that side, iUp from the bottom of
// the storey and iShift along from where it usually is, whether or not there's a window behind it.
//
//////////////////////////////////////////////////////////////////////////
bool CBuildingFittings::HasRoom(int32 x, int32 y, ECitySide eSide, int32 iStorey, int32 iUp, int32 iShift, uint16 uiProp)
{
	SInt32Vec2	sBeside;
	SInt32Vec2	sMiddle;
	SLayoutLot*	psOther;
	int32		iHeight;
	int32		iTop;

	sBeside = GetBeside(x, y, eSide);
	if (!mpcLayout->IsInside(sBeside.x, sBeside.y) || (mpcLayout->GetGround(sBeside.x, sBeside.y) <= CG_Street) || IsByGlassLift(x, y) || IsBeforeGlassLift(sBeside) || IsUnderCradle(x, y, eSide, iStorey))
	{
		return false;
	}
	if ((uiProp != PR_LawStar) && mpcBuildings->IsForStar(x, y, iStorey))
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
	iHeight = mpcGrid->GetStoreyHeight(x, y, iStorey) + iUp;
	if ((iHeight < mpcGrid->GetGroundHeight(sBeside.x, sBeside.y) + HEAD_ROOM) && (uiProp != PR_LoadingDock) && ((uiProp < PR_Posters) || (uiProp > PR_GraffitiTwo)) && !IsAtFoot(uiProp))
	{
		return false;
	}
	if ((uiProp >= PR_Posters) && (uiProp <= PR_GraffitiTwo) && (iHeight < mpcGrid->GetGroundHeight(sBeside.x, sBeside.y) + PROP_FOOT))
	{
		return false;
	}

	//Where a walkway comes in there's no wall to hang anything on.
	sMiddle.Init(x * PATTERN_SIZE + ((sBeside.x > x) ? PATTERN_SIZE - 1 : ((sBeside.x < x) ? 0 : PATTERN_SIZE / 2)), y * PATTERN_SIZE + ((sBeside.y > y) ? PATTERN_SIZE - 1 : ((sBeside.y < y) ? 0 : PATTERN_SIZE / 2)));
	if ((iStorey > 0) && (mpcGrid->GetPatternKind(sMiddle.x, sMiddle.y, mpcGrid->GetStoreyHeight(x, y, iStorey) + PATTERN_SIZE / 2) == FK_Air))
	{
		return false;
	}
	return !IsOnCrossing(sBeside.x, sBeside.y, iHeight, uiProp) && mcPlacer.CanPut(sBeside.x, sBeside.y, iHeight, uiProp, (uint8)GetOppositeSide(eSide), iShift);
}


//////////////////////////////////////////////////////////////////////////
//
// Every game cell between the ends of each that leads from one building to another.
//
//////////////////////////////////////////////////////////////////////////
void CBuildingFittings::FindCrossings(CCityRooms* pcRooms)
{
	SRoomCrossing*	psCrossing;
	SInt32Vec2		sCell;
	SInt32Vec3		sCrossed;
	size			ui;
	int32			i;

	masCrossed.Init();
	for (ui = 0; ui < pcRooms->NumCrossings(); ui++)
	{
		psCrossing = pcRooms->GetCrossing(ui);
		for (i = 1; i < GetCrossingWidth(psCrossing); i++)
		{
			sCell = GetCrossingCell(psCrossing, i);
			sCrossed.Init(sCell.x, sCell.y, GetCrossingFloor(mpcGrid, psCrossing, i));
			masCrossed.Add(&sCrossed);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether people who walk over from one building to another would walk through something that's put there.
//
//////////////////////////////////////////////////////////////////////////
bool CBuildingFittings::IsOnCrossing(int32 x, int32 y, int32 iHeight, uint16 uiProp)
{
	SInt32Vec3*	psCrossed;
	size		ui;

	for (ui = 0; ui < masCrossed.NumElements(); ui++)
	{
		psCrossed = masCrossed.Get(ui);
		if ((psCrossed->x == x) && (psCrossed->y == y) && (iHeight < psCrossed->z + PERSON_HEIGHT) && (iHeight + mpcGrid->GetPropTable()->Get(uiProp)->iHeight > psCrossed->z))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// False if it can't be there.
//
//////////////////////////////////////////////////////////////////////////
bool CBuildingFittings::Hang(int32 x, int32 y, ECitySide eSide, int32 iStorey, int32 iUp, uint16 uiProp)
{
	SInt32Vec2	sBeside;
	SHangPlace	sPlace;

	if (!FindPlace(x, y, eSide, iStorey, iUp, uiProp, &sPlace))
	{
		return false;
	}
	if (sPlace.bSolid)
	{
		BuildUp(x, y, eSide, iStorey, sPlace.iUp, uiProp);
	}
	sBeside = GetBeside(x, y, eSide);
	return mcPlacer.Put(sBeside.x, sBeside.y, mpcGrid->GetStoreyHeight(x, y, iStorey) + sPlace.iUp, uiProp, (uint8)GetOppositeSide(eSide), sPlace.iShift);
}


//////////////////////////////////////////////////////////////////////////
//
// One for every storey over the ground's, with uiFoot at the bottom if it isn't PR_Max.  All of them, or none and false.
//
//////////////////////////////////////////////////////////////////////////
bool CBuildingFittings::HangStoreys(int32 x, int32 y, ECitySide eSide, uint16 uiFoot, uint16 uiProp)
{
	int32	iStorey;

	if ((uiFoot != PR_Max) && !CanHang(x, y, eSide, 0, PROP_FOOT, uiFoot))
	{
		return false;
	}
	for (iStorey = 1; iStorey < mpcBuildings->GetStoreys(x, y); iStorey++)
	{
		if (!CanHang(x, y, eSide, iStorey, 0, uiProp))
		{
			return false;
		}
	}

	if (uiFoot != PR_Max)
	{
		Hang(x, y, eSide, 0, PROP_FOOT, uiFoot);
	}
	for (iStorey = 1; iStorey < mpcBuildings->GetStoreys(x, y); iStorey++)
	{
		Hang(x, y, eSide, iStorey, 0, uiProp);
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// On the storey over the wall's, and on the wall's own.
//
//////////////////////////////////////////////////////////////////////////
void CBuildingFittings::HangAbove(const SWallCell* psWall, int32 iUp, uint16 uiProp) { Hang(psWall->x, psWall->y, psWall->eSide, psWall->iStorey + 1, iUp, uiProp); }
bool CBuildingFittings::Hang(const SWallCell* psWall, int32 iUp, uint16 uiProp) { return Hang(psWall->x, psWall->y, psWall->eSide, psWall->iStorey, iUp, uiProp); }


//////////////////////////////////////////////////////////////////////////
//
// False if there isn't a wall there with open air outside.
//
//////////////////////////////////////////////////////////////////////////
bool CBuildingFittings::FindWall(int32 x, int32 y, ECitySide eSide, int32 iStorey, SWallCell* psDest)
{
	if (!IsWall(x, y, eSide, iStorey))
	{
		return false;
	}
	psDest->x = x;
	psDest->y = y;
	psDest->eSide = eSide;
	psDest->iStorey = iStorey;
	psDest->iAlong = GetAlong(&mpsLot->cRect, !IsAlongX(eSide), x, y);
	psDest->sBeside = GetBeside(x, y, eSide);
	psDest->eBeside = mpcLayout->GetGround(psDest->sBeside.x, psDest->sBeside.y);
	mpcBuildings->GetFeatures(x, y, iStorey * LEVELS_IN_STOREY, &psDest->sFeatures);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// What a storey of a cell's wall has, by what the building is.
//
//////////////////////////////////////////////////////////////////////////
void CBuildingFittings::FitWall(int32 x, int32 y, ECitySide eSide, int32 iStorey)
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
	else if (IsHome())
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
void CBuildingFittings::ShapeWall(int32 x, int32 y, ECitySide eSide)
{
	SWallCell	sWall;
	int32		iEvery;
	int32		iPipes;

	if (!FindWall(x, y, eSide, 0, &sWall) || (mpsBuilding->eKind == BK_Capsules) || (gasBuildingStyles[sWall.sFeatures.uiStyle].eWindow == WS_Curtain))
	{
		return;
	}
	iEvery = 3 + GetLotChance(CH_PiersEvery) % 3;
	if (GetLotChance(CH_Piers) < (IsIndustry() ? 45 : 24))
	{
		if (sWall.iAlong % iEvery == iEvery - 1)
		{
			StandAgainst(&sWall, PR_ButtressFoot, PR_WallButtress);
		}
		return;
	}
	iPipes = 6 + GetLotChance(CH_WidePipesEvery + eSide) % 5;
	if ((GetLotChance(CH_WidePipes + eSide) < (IsIndustry() ? 70 : 30)) && ((sWall.iAlong % iPipes == 1) || (IsIndustry() && (sWall.iAlong % iPipes == 2))))
	{
		StandAgainst(&sWall, PR_WidePipeFoot, (uint16)((((sWall.iAlong % iPipes) == 1) && (GetLotChance(CH_WidePipeKind) < 65)) ? PR_WidePipe : PR_WarmPipe));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// From the ground to the top of the wall, or not at all.
//
//////////////////////////////////////////////////////////////////////////
void CBuildingFittings::StandAgainst(const SWallCell* psWall, uint16 uiFoot, uint16 uiMore)
{
	if (((psWall->sFeatures.uiOpening != WO_Window) && (psWall->sFeatures.uiOpening != WO_Blank) && (psWall->sFeatures.uiSide == psWall->eSide)) || mpcBuildings->IsBeforeDoor(psWall->sBeside.x, psWall->sBeside.y) || ((psWall->eBeside == CG_Lot) && mpcBuildings->IsWay(psWall->sBeside.x, psWall->sBeside.y)) ||
		(mpcGrid->GetGroundHeight(psWall->x, psWall->y) != mpcGrid->GetGroundHeight(psWall->sBeside.x, psWall->sBeside.y)) || !IsDarkAt(psWall->x, psWall->y, 0) || !IsDarkAbove(psWall->x, psWall->y) || !IsWallAbove(psWall->x, psWall->y, psWall->eSide))
	{
		return;
	}
	HangStoreys(psWall->x, psWall->y, psWall->eSide, uiFoot, uiMore);
}


//////////////////////////////////////////////////////////////////////////
//
// Ledges along the bottom of some storeys and a cornice along the top one,
// where nothing else is in the way.  A works has pipes along instead.
//
//////////////////////////////////////////////////////////////////////////
void CBuildingFittings::EdgeWall(const SWallCell* psWall)
{
	int32	iEvery;

	if ((psWall->sFeatures.uiPart != BP_Storey) || (psWall->iStorey == 0))
	{
		return;
	}
	if ((psWall->iStorey == mpcBuildings->GetStoreys(psWall->x, psWall->y) - 1) && (GetLotChance(CH_TopEdge) < 46))
	{
		Hang(psWall, CORNICE_UP, PR_WallCornice);
	}
	if (IsIndustry() && (GetLotChance(CH_WorksLedge + psWall->eSide) < 50) && (psWall->iStorey == 1 + GetLotChance(CH_WorksLedgeStorey) % 2))
	{
		Hang(psWall, PIPE_RUN_UP, PR_PipeRun);
		return;
	}
	iEvery = 1 + GetLotChance(CH_LedgesEvery) % 4;
	if ((GetLotChance(CH_Ledges) < 55) && (psWall->iStorey % iEvery == iEvery - 1) && (gasBuildingStyles[psWall->sFeatures.uiStyle].eWindow != WS_Curtain))
	{
		Hang(psWall, 0, PR_WallLedge);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Tubes along the whole of a building's wall, over its ground storey or
// round its roof, one round its door, and signs higher up on its street
// sides: every so far along, a flat one or one that stands out.
//
//////////////////////////////////////////////////////////////////////////
void CBuildingFittings::LightWall(const SWallCell* psWall)
{
	SInt32Vec2	sPlace;
	int32		iAlong;
	int32		iChance;

	if (psWall->sFeatures.uiPart != BP_Storey)
	{
		return;
	}
	if ((psWall->iStorey == 0) && (GetLotChance(CH_FootTube) < GetNeonChance(50)) && (psWall->eBeside != CG_Lot))
	{
		Hang(psWall, TUBE_UP, GetNeon(psWall, NE_Tube, CH_FootTubeColour));
	}
	if ((psWall->iStorey > 0) && (psWall->iStorey == mpcBuildings->GetStoreys(psWall->x, psWall->y) - 1) && (GetLotChance(CH_TopTube) < GetNeonChance(36)))
	{
		Hang(psWall, TUBE_UP, GetNeon(psWall, NE_Tube, CH_TopTubeColour));
	}
	if ((psWall->iStorey == 0) && (psWall->sFeatures.uiOpening == WO_Door) && (psWall->sFeatures.uiSide == psWall->eSide) && (GetLotChance(CH_NeonDoorway) < GetNeonChance(46)) && (psWall->eBeside != CG_Lot))
	{
		Hang(psWall, PROP_FOOT, GetNeon(psWall, NE_Doorway, CH_NeonDoorwayColour));
	}

	//All the way up a corner where the two walls that are seen meet, from over what's on the ground's storey.
	if ((psWall->iStorey > 0) && (GetLotChance(CH_NeonCorner) < GetNeonChance(20)) && (psWall->eSide == CS_South) && IsWall(psWall->x, psWall->y, CS_East, psWall->iStorey) && (psWall->eBeside != CG_Lot))
	{
		Hang(psWall, 0, GetNeon(psWall, NE_Upright, CH_NeonCornerColour));
	}

	sPlace.Init(psWall->x, psWall->y);
	iAlong = GetAlongOf(sPlace, !IsAlongX(psWall->eSide));
	iChance = GetChance(iAlong / 5, psWall->iStorey * 64 + GetAlongOf(sPlace, IsAlongX(psWall->eSide)), CH_WallNeon);
	if ((psWall->iStorey > 0) && (psWall->iStorey < 5) && (iAlong % 5 == iChance % 5) && (iChance < GetNeonChance(38 - psWall->iStorey * 6)) && (psWall->eBeside != CG_Lot))
	{
		WetUnder(psWall);
		if ((iChance & 1) == 0)
		{
			Hang(psWall, NEON_UP, GetNeon(psWall, (ENeon)(NE_Bowl + GetChance(psWall->x, psWall->y, CH_FlatNeonKind) % NEON_FLAT), CH_FlatNeonColour + iAlong % 7));
		}
		else
		{
			Hang(psWall, 1, GetNeon(psWall, (ENeon)(NE_BladeWords + GetChance(psWall->x, psWall->y, CH_LongNeonKind) % (NEON_BLADES + NEON_LONG)), CH_LongNeonColour + iAlong % 7));
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A puddle for some of the lowest signs to shine in, that's walked through.
//
//////////////////////////////////////////////////////////////////////////
void CBuildingFittings::WetUnder(const SWallCell* psWall)
{
	int32		iChance;

	iChance = GetChance(psWall->x, psWall->y, CH_WetWall);
	if ((psWall->iStorey == 1) && (iChance < 60) && !mpcBuildings->IsBeforeDoor(psWall->sBeside.x, psWall->sBeside.y))
	{
		mcPlacer.Put(psWall->sBeside.x, psWall->sBeside.y, mpcGrid->GetGroundHeight(psWall->sBeside.x, psWall->sBeside.y) + PROP_FOOT, (uint16)((iChance < 25) ? PR_LongPuddle : ((iChance < 45) ? PR_Puddle : PR_OilyPuddle)), (uint8)(iChance & 3));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Balconies one over another, as far apart all along the wall, and coolers
// under some of the windows between them.
//
//////////////////////////////////////////////////////////////////////////
void CBuildingFittings::FitHomeWall(const SWallCell* psWall)
{
	int32	iEvery;
	int32	iChance;
	uint16	uiProp;

	iEvery = 2 + GetLotChance(CH_BalconyEvery) % 3;
	iChance = GetChance(psWall->x, psWall->y, CH_HomeWall + psWall->iStorey);
	if ((psWall->iAlong % iEvery == iEvery - 1) && (mpsBuilding->eKind != BK_Capsules) && (GetLotChance(CH_Balconies) < 80))
	{
		uiProp = PR_Balcony;
		uiProp = (iChance < 60) ? (uint16)PR_BalconyPlants : uiProp;
		uiProp = (iChance < 38) ? (uint16)PR_BalconyWashing : uiProp;
		uiProp = (iChance < 18) ? (uint16)PR_BalconyCooler : uiProp;
		Hang(psWall, 0, uiProp);
	}
	else if (iChance < 14)
	{
		Hang(psWall, COOLER_UP, PR_WallCooler);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What isn't homes has conduits from storey to storey, as far apart all along
// the wall, and between them coolers, louvres, and cabinets of electronics
// with nowhere to go inside: where it's dark, but not on a wall of glass.
//
//////////////////////////////////////////////////////////////////////////
void CBuildingFittings::FitWorkWall(const SWallCell* psWall)
{
	int32	iEvery;
	int32	iChance;
	int32	iMachines;

	if ((psWall->sFeatures.uiPart != BP_Storey) || (gasBuildingStyles[psWall->sFeatures.uiStyle].eWindow == WS_Curtain))
	{
		return;
	}
	iEvery = 7 + GetLotChance(CH_WorkWallEvery + psWall->eSide) % 6;
	if ((psWall->iAlong % iEvery == iEvery / 2) && (GetLotChance(CH_WorkWallThings + psWall->eSide) < 70) && IsDarkAbove(psWall->x, psWall->y))
	{
		Hang(psWall, 0, PR_WallRiser);
		return;
	}
	iChance = GetChance(psWall->x, psWall->y, CH_WorkWall + psWall->iStorey);
	if (IsLitFront(psWall->sFeatures.uiFront) || (psWall->sFeatures.uiFront >= WF_Panel))
	{
		if (iChance < 10)
		{
			Hang(psWall, COOLER_UP, PR_WallCooler);
		}
		return;
	}
	iMachines = ((mpsLot->eUse == LU_DataHall) || (mpsLot->eUse == LU_PowerStation)) ? 16 : 6;
	if (iChance < iMachines)
	{
		Hang(psWall, MACHINE_UP, PR_WallMachine);
	}
	else if (iChance < iMachines + 9)
	{
		Hang(psWall, LOUVRES_UP, PR_WallLouvres);
	}
	else if (iChance < iMachines + 16)
	{
		Hang(psWall, COOLER_UP, PR_WallCooler);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether every window of the cell in that storey is dark, with nothing in
// // its place.
//
//////////////////////////////////////////////////////////////////////////
bool CBuildingFittings::IsDarkAt(int32 x, int32 y, int32 iStorey)
{
	SBuildingFeatures	sFeatures;

	mpcBuildings->GetFeatures(x, y, iStorey * LEVELS_IN_STOREY, &sFeatures);
	return (sFeatures.uiFront == WF_Dark) || (sFeatures.uiFront == WF_Panel) || (sFeatures.uiFront == WF_Small) || (sFeatures.uiFront == WF_Pair);
}


//////////////////////////////////////////////////////////////////////////
//
// The same of every storey over the ground's.
//
//////////////////////////////////////////////////////////////////////////
bool CBuildingFittings::IsDarkAbove(int32 x, int32 y)
{
	int32	iStorey;

	for (iStorey = 1; iStorey < mpcBuildings->GetStoreys(x, y); iStorey++)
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
void CBuildingFittings::HangWallLamp(const SWallCell* psWall)
{

	if ((psWall->iAlong % 7 == 3) && (GetLotChance(CH_WallLamps + psWall->eSide) < 60) && IsDarkAt(psWall->x, psWall->y, 0) && ((psWall->eBeside == CG_Alley) || (psWall->eBeside == CG_Lot)))
	{
		Hang(psWall, LAMP_UP, PR_WallLamp);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// For whoever washes the windows, or was mending something, on ropes from
// the top of a high wall that has nothing hung on it.
//
//////////////////////////////////////////////////////////////////////////
void CBuildingFittings::HangCradle(void)
{
	ECitySide	eSide;

	if (IsIndustry() || (mpsLot->iStoreys < CRADLE_STOREYS) || (GetLotChance(CH_Cradle) >= 40))
	{
		return;
	}
	eSide = (GetLotChance(CH_CradleSide) < 50) ? CS_South : CS_East;
	if (!HangCradle(eSide))
	{
		HangCradle((eSide == CS_South) ? CS_East : CS_South);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The same on one of its sides, if there's a wall there for it.
//
//////////////////////////////////////////////////////////////////////////
bool CBuildingFittings::HangCradle(ECitySide eSide)
{
	int32	iStoreys;
	int32	iPlaces;
	int32	iPlace;
	int32	x;
	int32	y;

	iPlace = 1 + GetLotChance(CH_CradlePlace) % ((eSide == CS_South) ? mpsLot->cRect.GetWidth() : mpsLot->cRect.GetHeight());
	iPlaces = 0;
	for (y = mpsLot->cRect.GetTop(); y < mpsLot->cRect.GetBottom(); y++)
	{
		for (x = mpsLot->cRect.GetLeft(); x < mpsLot->cRect.GetRight(); x++)
		{
			iStoreys = mpcBuildings->GetStoreys(x, y);
			if ((iStoreys >= CRADLE_STOREYS) && IsWall(x, y, eSide, iStoreys - 1) && IsWall(x, y, eSide, iStoreys - 2) &&
				IsClearWall(x, y, eSide, Greater(1, iStoreys - 2 - CRADLE_CLEAR)))
			{
				iPlaces++;
				if ((iPlaces >= iPlace) && Hang(x, y, eSide, iStoreys - 2, 2 * STOREY_HEIGHT - CRADLE_HEIGHT, PR_WallCradle))
				{
					msCradle.Init(x, y);
					meCradle = eSide;
					return true;
				}
			}
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// An awning over all of a shop's windows, or none, and a sign that stands
// out over the pavement at one end.  Docks are at the doors of industry's.
//
//////////////////////////////////////////////////////////////////////////
void CBuildingFittings::FitShopFront(const SWallCell* psWall)
{
	static const uint16	auiAwnings[] = {PR_AwningCanvas, PR_AwningSteel, PR_AwningRound, PR_AwningLit, PR_AwningSlats, PR_AwningLit, PR_AwningCanvas, PR_AwningRound, PR_AwningSteel, PR_AwningStriped};
	SInt32Vec2			sNext;
	int32				iUnit;
	int32				iAwning;

	if ((psWall->sFeatures.uiPart != BP_Storey) || (psWall->sFeatures.uiSide != psWall->eSide))
	{
		return;
	}
	if ((psWall->sFeatures.uiOpening == WO_Shutter) && IsIndustry())
	{
		if (GetChance(psWall->x >> 1, psWall->y >> 1, CH_ShopFront) < 70)
		{
			Hang(psWall, 2, PR_LoadingDock);
		}
		return;
	}
	if (psWall->sFeatures.uiOpening != WO_Shop)
	{
		return;
	}

	//Some are set back behind a frame that stands out over the pavement.
	iUnit = mpcBuildings->GetUnitNumber(psWall->x, psWall->y);
	if ((GetLotChance(CH_ShopShutter + iUnit) < 22) && !mpcBuildings->IsBeforeDoor(psWall->sBeside.x, psWall->sBeside.y))
	{
		Hang(psWall, PROP_FOOT, PR_ShopRecess);
	}
	iAwning = GetLotChance(CH_Awning + iUnit);
	if (iAwning < (int32)NUM_ROWS(auiAwnings) * AWNING_EACH)
	{
		Hang(psWall, AWNING_UP, auiAwnings[iAwning / AWNING_EACH]);
	}

	//The end is where the next cell along isn't the same shop's.
	sNext = GetBeside(psWall->x, psWall->y, GetAlongSeen(psWall->eSide));
	if ((!mpcBuildings->IsBuilt(sNext.x, sNext.y, 0) || (mpcBuildings->GetUnit(sNext.x, sNext.y) != mpcBuildings->GetUnit(psWall->x, psWall->y))) && IsWall(psWall->x, psWall->y, psWall->eSide, 1) && (GetLotChance(CH_BladeSign + iUnit) < 70))
	{
		if (GetLotChance(CH_NeonBlade + iUnit) < 60)
		{
			HangAbove(psWall, 1, GetNeon(psWall, (ENeon)(NE_BladeWords + GetLotChance(CH_BladeSignKind + iUnit) % NEON_BLADES), CH_NeonBladeColour + iUnit));
		}
		else
		{
			HangAbove(psWall, 1, (uint16)(PR_BladeSign + GetLotChance(CH_BladeSignKind + iUnit) % PROP_BLADE_SIGNS));
		}
	}
	else if ((GetChance(psWall->x >> 2, psWall->y >> 2, CH_ShopNeon) < GetNeonChance(75)) && (((psWall->eSide == CS_South) ? psWall->x & 3 : psWall->y & 3) == 1))
	{
		HangAbove(psWall, NEON_UP, GetNeon(psWall, (ENeon)(NE_Bowl + GetChance(psWall->x >> 2, psWall->y >> 2, CH_ShopNeonKind) % NEON_FLAT), CH_ShopNeonColour + iUnit + (((psWall->x + psWall->y) >> 2) & 3)));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Posters, or something sprayed on, where nobody cleans it off: by dark
// windows and on shutters at street level, but not a shop that's open.
//
//////////////////////////////////////////////////////////////////////////
void CBuildingFittings::PasteWall(const SWallCell* psWall)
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
	iMost = GetDistrictWalls()->iPosters * ((psWall->eBeside == CG_Alley) ? 2 : 1);
	if ((psWall->eBeside == CG_Alley) && (GetChance(psWall->x, psWall->y, CH_NeonBanner) < GetNeonChance(16)))
	{
		HangAbove(psWall, 1 + GetChance(psWall->x, psWall->y, CH_NeonBannerUp) % 6, GetNeon(psWall, NE_Banner, CH_NeonBannerColour + ((psWall->x + psWall->y) & 3)));
	}
	iChance = GetChance(psWall->x, psWall->y, CH_Poster + psWall->eSide);
	if (iChance < iMost)
	{
		Hang(psWall, POSTERS_UP, (uint16)(PR_Posters + iChance % 4));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A duct along the whole of a wall of industry's, and cables along some of
// a wall of plates or sheets.
//
//////////////////////////////////////////////////////////////////////////
void CBuildingFittings::FitPipes(const SWallCell* psWall)
{

	if (IsIndustry() && (GetLotChance(CH_WorksPipes + psWall->eSide) < 65) && (psWall->iStorey == GetLotChance(CH_WorksPipesStorey + psWall->eSide) % 2))
	{
		if ((psWall->eBeside == CG_Lot) && (mpsBuilding->eOpening != WO_Shop))
		{
			Hang(psWall, DUCT_UP, PR_WallDuct);
		}
	}
	else if (((psWall->sFeatures.uiStyle == BS_RustedSheet) || (psWall->sFeatures.uiStyle == BS_RivetedPanels) || (psWall->sFeatures.uiStyle == BS_PatchedSheet) || (psWall->sFeatures.uiStyle == BS_ArmouredHall)) &&
		(GetChance(mpsLot->cRect.GetLeft() + psWall->iAlong / 6, mpsLot->cRect.GetTop(), CH_SheetPipes + psWall->eSide + psWall->iStorey * 4) < 40))
	{
		Hang(psWall, CABLES_UP, PR_WallCables);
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
// One down the side walls of what's higher than a storey, from its top to the one over the ground: at a place along the wall
// that's the same for every storey.  There's none if something's in its way there.  The lowest has a ladder under it that ends
// over the heads of those who walk by, if there's room for one.
//
//////////////////////////////////////////////////////////////////////////
void CBuildingFittings::HangFireEscape(ECitySide eSide)
{
	CArrayTemplate<SInt32Vec2>	asPlaces;
	SInt32Vec2					sPlace;
	int32						x;
	int32						y;

	if (((mpsLot->eFront == eSide) && (mpsBuilding->eKind != BK_Court)) || (GetLotChance(CH_FireEscape + eSide) >= 75) || (mpsBuilding->eKind == BK_Capsules) || (mpsBuilding->eKind == BK_MachineHall))
	{
		return;
	}

	asPlaces.Init();
	for (y = mpsLot->cRect.GetTop(); y < mpsLot->cRect.GetBottom(); y++)
	{
		for (x = mpsLot->cRect.GetLeft(); x < mpsLot->cRect.GetRight(); x++)
		{
			if ((mpcBuildings->GetStoreys(x, y) >= 2) && IsWallAbove(x, y, eSide))
			{
				sPlace.Init(x, y);
				asPlaces.Add(&sPlace);
			}
		}
	}
	if (!asPlaces.IsEmpty())
	{
		sPlace = *asPlaces.Get(asPlaces.NumElements() * (30 + GetLotChance(CH_FireEscapePlace) % 40) / 100);
		if (HangStoreys(sPlace.x, sPlace.y, eSide, PR_Max, PR_FireEscape))
		{
			Hang(sPlace.x, sPlace.y, eSide, 0, STOREY_HEIGHT - mpcGrid->GetPropTable()->Get(PR_DropLadder)->iHeight, PR_DropLadder);
		}
	}
	asPlaces.Kill();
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

	if ((mpsLot->eUse != LU_Hotel) && (mpsBuilding->eKind != BK_Corner) && (mpsBuilding->eKind != BK_MarketHall) && ((GetLotChance(CH_TallSign) >= 70) || ((mpsLot->eUse != LU_Offices) && (mpsLot->eUse != LU_Shops))))
	{
		return;
	}
	eSide = ((mpsLot->eFront == CS_East) || (mpsLot->eFront == CS_South)) ? mpsLot->eFront : ((GetLotChance(CH_TallSignSide) < 50) ? CS_East : CS_South);
	for (y = mpsLot->cRect.GetBottom() - 1; y >= mpsLot->cRect.GetTop(); y--)
	{
		for (x = mpsLot->cRect.GetRight() - 1; x >= mpsLot->cRect.GetLeft(); x--)
		{
			sNext = GetBeside(x, y, GetAlongSeen(eSide));
			if (IsWall(x, y, eSide, 1) && IsWall(x, y, eSide, 2) && !mpcBuildings->IsBuilt(sNext.x, sNext.y, 1) &&
				Hang(x, y, eSide, 1, 4, (GetLotChance(CH_TallSignNeon) < 65) ? GetNeon(x, y, eSide, (ENeon)(NE_BladeLong + GetLotChance(CH_TallSignKind) % NEON_LONG), CH_TallSignColour) : (uint16)(PR_TallSign + GetLotChance(CH_TallSignKind) % PROP_TALL_SIGNS)))
			{
				return;
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Over a police station's main door, on wall that's kept blank for it.
//
//////////////////////////////////////////////////////////////////////////
void CBuildingFittings::HangLawStar(void)
{
	SInt32Vec2	sPlace;

	if ((mpsLot->eUse == LU_Police) && IsSeenSide(mpsLot->eFront))
	{
		sPlace = mpcBuildings->GetWallPlace(mpsLot, mpsBuilding->asUnits[0].iDoorAlong);
		Hang(sPlace.x, sPlace.y, mpsLot->eFront, 1, LAW_STAR_UP, PR_LawStar);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A car in neon over a car dealer's windows, on each side that's seen.
//
//////////////////////////////////////////////////////////////////////////
void CBuildingFittings::HangDealerSigns(void)
{
	uint16	uiProp;

	if ((mpsBuilding->eKind == BK_Showroom) && (mpsLot->eDealer != DL_Scooters))
	{
		uiProp = (uint16)((mpsLot->eDealer == DL_Cheap) ? PR_NeonOldCar : PR_NeonCar);
		HangDealerSign(CS_South, uiProp);
		HangDealerSign(CS_East, uiProp);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// As near the middle of that side as there's a flat wall for both halves of it.  False if there's none.
//
//////////////////////////////////////////////////////////////////////////
bool CBuildingFittings::HangDealerSign(ECitySide eSide, uint16 uiProp)
{
	SInt32Vec2	sStep;
	SInt32Vec2	sBest;
	uint16		uiFirst;
	uint16		uiSecond;
	uint8		uiTurn;
	int32		iFar;
	int32		iBest;
	int32		x;
	int32		y;

	uiTurn = (uint8)GetOppositeSide(eSide);
	sStep.Init(IsAlongX(eSide) ? 0 : 1, IsAlongX(eSide) ? 1 : 0);
	uiFirst = GetThingPart(uiProp, uiTurn, 0, 0);
	uiSecond = GetThingPart(uiProp, uiTurn, sStep.x, sStep.y);
	iBest = INT32_MAX;
	sBest.Init(0, 0);
	for (y = mpsLot->cRect.GetTop(); y < mpsLot->cRect.GetBottom(); y++)
	{
		for (x = mpsLot->cRect.GetLeft(); x < mpsLot->cRect.GetRight(); x++)
		{
			iFar = IsAlongX(eSide) ? abs(y * 2 + 2 - mpsLot->cRect.GetTop() - mpsLot->cRect.GetBottom()) : abs(x * 2 + 2 - mpsLot->cRect.GetLeft() - mpsLot->cRect.GetRight());
			if ((iFar < iBest) && IsWall(x, y, eSide, 1) && IsWall(x + sStep.x, y + sStep.y, eSide, 1) && CanHang(x, y, eSide, 1, DEALER_SIGN_UP, uiFirst) && CanHang(x + sStep.x, y + sStep.y, eSide, 1, DEALER_SIGN_UP, uiSecond))
			{
				iBest = iFar;
				sBest.Init(x, y);
			}
		}
	}
	return (iBest != INT32_MAX) && Hang(sBest.x, sBest.y, eSide, 1, DEALER_SIGN_UP, uiFirst) && Hang(sBest.x + sStep.x, sBest.y + sStep.y, eSide, 1, DEALER_SIGN_UP, uiSecond);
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
	uint16		uiHere;
	uint16		uiThere;
	int32		iStorey;
	int32		iPass;
	int32		x;
	int32		y;

	if ((mpsLot->iStoreys < SCREEN_STOREYS) || ((mpsLot->iStoreys < 6) && (GetLotChance(CH_Screen) >= 55)) || (mpsBuilding->eKind == BK_Capsules) || (mpsLot->eUse == LU_School))
	{
		return;
	}
	uiProp = (uint16)(PR_BigScreen + GetLotChance(CH_ScreenShow) % SCREEN_SHOWS * 2);
	for (iPass = 0; iPass < 2; iPass++)
	{
		eSide = ((iPass == 0) == (GetLotChance(CH_ScreenSide) < 50)) ? CS_East : CS_South;
		for (y = mpsLot->cRect.GetTop() + 1; y < mpsLot->cRect.GetBottom(); y++)
		{
			for (x = mpsLot->cRect.GetLeft() + 1; x < mpsLot->cRect.GetRight(); x++)
			{
				//The half to the left, seen from outside, is this one's to the south and the next one's to the east.
				sNext = GetBeside(x, y, GetAlongSeen(eSide));
				iStorey = Lesser(mpcBuildings->GetStoreys(x, y), mpcBuildings->GetStoreys(sNext.x, sNext.y)) - 2;
				if ((iStorey > 0) && IsWall(x, y, eSide, iStorey) && IsWall(sNext.x, sNext.y, eSide, iStorey) && IsWall(x, y, eSide, iStorey + 1) && IsWall(sNext.x, sNext.y, eSide, iStorey + 1) &&
					(mpcLayout->GetCell(sNext.x, sNext.y)->uiLot == mpcLayout->GetCell(x, y)->uiLot))
				{
					uiHere = (uint16)(uiProp + ((eSide == CS_South) ? 0 : 1));
					uiThere = (uint16)(uiProp + ((eSide == CS_South) ? 1 : 0));
					if (CanHang(x, y, eSide, iStorey, 6, uiHere) && CanHang(sNext.x, sNext.y, eSide, iStorey, 6, uiThere))		//Never one without the other.
					{
						Hang(x, y, eSide, iStorey, 6, uiHere);
						Hang(sNext.x, sNext.y, eSide, iStorey, 6, uiThere);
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
	int32				iHalf;			//A chimney is two of them.
	int32				x;
	int32				y;

	if (!IsIndustry() || (mpsLot->eUse == LU_DataHall))
	{
		return;
	}
	iChimneys = (mpsLot->eUse == LU_PowerStation) ? 3 : ((mpsLot->eUse == LU_Factory) ? 1 + GetLotChance(CH_Chimneys) % 2 : 0);
	iHalf = mpcGrid->GetPropTable()->Get(PR_Chimney)->iHeight;
	iTanks = 1 + GetLotChance(CH_Tanks) % 3;
	for (y = mpsLot->cRect.GetTop(); y < mpsLot->cRect.GetBottom(); y++)
	{
		for (x = mpsLot->cRect.GetLeft(); x < mpsLot->cRect.GetRight(); x++)
		{
			iChance = GetChance(x, y, CH_WorksThing);
			if ((mpcBuildings->GetStoreys(x, y) > 0) && (iChimneys > 0) && (iChance < 8))
			{
				mpcBuildings->GetFeatures(x, y, mpcBuildings->GetStoreys(x, y) * LEVELS_IN_STOREY, &sFeatures);
				iHeight = mpcGrid->GetStoreyHeight(x, y, mpcBuildings->GetStoreys(x, y)) + 2;
				if ((sFeatures.uiWalls == 0) && (sFeatures.uiStyle != BS_WorksPanels) && !IsPitchedRoof(sFeatures.uiThing) && mcPlacer.CanPut(x, y, iHeight, PR_Chimney, CS_North) && mcPlacer.CanPut(x, y, iHeight + iHalf, PR_Chimney, CS_North))
				{
					mcPlacer.Put(x, y, iHeight, PR_Chimney, CS_North);
					mcPlacer.Put(x, y, iHeight + iHalf, PR_Chimney, CS_North);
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
// Cables and lamps over an alley, where nobody walks over it.
//
//////////////////////////////////////////////////////////////////////////
void CBuildingFittings::Cross(size uiRoad)
{
	SLayoutRoad*	psRoad;
	int32			iLength;
	int32			iAlong;
	int32			iChance;

	psRoad = mpcLayout->GetRoads()->Get(uiRoad);
	if (IsSlumAlley(psRoad))
	{
		CrossSlum(uiRoad);
		return;
	}
	iLength = GetLength(&psRoad->cRect, psRoad->bAlongX);
	for (iAlong = 2; (psRoad->eKind == CG_Alley) && (iAlong < iLength - 2); iAlong += ALLEY_EVERY)
	{
		iChance = GetChance((int32)uiRoad, iAlong, CH_OverRoad);
		if ((iChance >= 35) && (iChance < 90))
		{
			CrossAt(psRoad, iAlong, 1, 8, PR_CablesAcross);
			CrossAt(psRoad, iAlong + 1 + iChance % 3, 1, 2 + iChance % 4, (iChance < 72) ? PR_LampsAcross : PR_CablesAcross);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// From the building on one side of a road to the one on the other, if both
// have a wall there that high and nothing is between them.  uiFirst is what's
// in the first game cell of it, if that isn't PR_Max.  False if there's no
// room for all of it.
//
//////////////////////////////////////////////////////////////////////////
bool CBuildingFittings::CrossAt(SLayoutRoad* psRoad, int32 iAlong, int32 iStorey, int32 iUp, uint16 uiProp, uint16 uiFirst)
{
	SInt32Vec2	sPlace;
	uint16		uiCell;
	uint8		uiTurn;
	int32		iWidth;
	int32		iHeight;
	int32		iAcross;
	int32		iPass;

	iWidth = GetBreadth(&psRoad->cRect, psRoad->bAlongX);
	uiTurn = psRoad->bAlongX ? CS_East : CS_North;
	iHeight = 0;
	for (iPass = 0; iPass < 2; iPass++)
	{
		for (iAcross = -1; iAcross <= iWidth; iAcross++)
		{
			sPlace = GetCellAlong(&psRoad->cRect, psRoad->bAlongX, iAlong, iAcross);
			uiCell = ((iAcross == 0) && (uiFirst != PR_Max)) ? uiFirst : uiProp;
			if ((iAcross < 0) || (iAcross == iWidth))
			{
				if (!mpcBuildings->IsBuilt(sPlace.x, sPlace.y, iStorey))
				{
					return false;
				}
				iHeight = (iAcross < 0) ? mpcGrid->GetStoreyHeight(sPlace.x, sPlace.y, iStorey) + iUp : iHeight;
				if (Absolute(mpcGrid->GetStoreyHeight(sPlace.x, sPlace.y, iStorey) + iUp - iHeight) > 2)
				{
					return false;
				}
			}
			else if (iPass == 0)
			{
				if (IsOnCrossing(sPlace.x, sPlace.y, iHeight, uiCell) || !mcPlacer.CanPut(sPlace.x, sPlace.y, iHeight, uiCell, uiTurn))
				{
					return false;
				}
			}
			else
			{
				mcPlacer.Put(sPlace.x, sPlace.y, iHeight, uiCell, uiTurn);
			}
		}
	}
	return true;
}
