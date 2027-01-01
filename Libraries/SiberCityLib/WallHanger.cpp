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
#include "BuildingCrossings.h"
#include "BuildingFittings.h"
#include "WallHanger.h"
#include "CityUnits.h"
#include "CityNumbers.h"
#include "CityFans.h"


#define ROOF_DOOR_CLEAR	11		//Fine cells from a storey's floor to over a door in it.
#define HEAD_ROOM		10		//Fine cells over the ground's bottom that anything hung is: a person and the ground.
#define GLASS_COVERED	12		//Of a fine cell's 30 pixels, more than which it's over a window.  Few windows begin where a fine cell does.
#define GLASS_LOWEST	6		//Fine cells down that something goes to be clear of one, and
#define GLASS_HIGHEST	14		//up: over the window, and past the floor over it.
#define POSTER_LOWEST	2


//What something does where there's a window.
enum EOverGlass
{
	OG_Stays,		//It goes with one, or it's stood on.
	OG_Moves,		//To the nearest clear wall.
	OG_Stoops,		//The same, but only lower, as it's put up by hand.
	OG_BuildsUp,	//The window behind it goes, unless the whole wall is glass.
	OG_Hides,		//The same, whatever the wall is.
};


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static EOverGlass GetOverGlass(uint16 uiProp)
{
	if (IsBigScreen(uiProp) || ((uiProp >= PR_TallSign) && (uiProp < PR_TallSign + PROP_TALL_SIGNS)) || ((uiProp >= PR_NeonBladeLongPink) && (uiProp < PR_NeonBannerPink)))
	{
		return OG_Hides;
	}
	if (((uiProp >= PR_NeonDoorwayPink) && (uiProp <= PR_NeonUprightAmber)) || IsSteps(uiProp))
	{
		return OG_Stays;
	}
	if (IsNeon(uiProp) && !IsCarSign(uiProp))
	{
		return OG_Moves;
	}
	switch (uiProp)
	{
	case PR_WallCooler:
	case PR_WallCables:
	case PR_WallLouvres:
	case PR_WallLamp:
	case PR_DeadBowl:
	case PR_DeadWords:
	case PR_DeadArrow:
	case PR_DeadBladeWords:
	case PR_SlumBarSign:
	case PR_PawnSign:
	case PR_MedicSign:		return OG_Moves;
	case PR_Posters:
	case PR_PostersTorn:
	case PR_GraffitiOne:
	case PR_GraffitiTwo:	return OG_Stoops;
	case PR_WallDuct:
	case PR_WallDuctEnd:
	case PR_PipeRun:
	case PR_PipeRunEnd:
	case PR_WallRiser:
	case PR_WallMachine:
	case PR_MeterTangle:
	case PR_WallButtress:
	case PR_ButtressFoot:
	case PR_WidePipe:
	case PR_WidePipeFoot:
	case PR_WarmPipe:
	case PR_DeadBladeBars:	return OG_BuildsUp;
	default:				break;
	}
	if (IsCarSign(uiProp))
	{
		return OG_Hides;
	}
	return ((uiProp >= PR_BladeSign) && (uiProp < PR_BladeSign + PROP_BLADE_SIGNS)) ? OG_Moves : OG_Stays;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether it goes down to the ground, and so may be lower than a head.
//
//////////////////////////////////////////////////////////////////////////
static bool IsAtFoot(uint16 uiProp)
{
	return ((uiProp >= PR_NeonDoorwayPink) && (uiProp < PR_NeonUprightPink)) || (uiProp == PR_ButtressFoot) || (uiProp == PR_WidePipeFoot) || (uiProp == PR_ShopRecess) || (uiProp == PR_FireEscapeFoot);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CWallHanger::Init(CBuildingFittings* pcFittings, CCityRooms* pcRooms)
{
	mpcFittings = pcFittings;
	mpcGrid = pcFittings->GetGrid();
	mpcPlan = pcFittings->GetPlan();
	mpcBuildings = pcFittings->GetBuildings();
	mpcLayout = pcFittings->GetLayout();
	masCrossed.Init();
	Start();
	FindCrossings(pcRooms);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CWallHanger::Kill(void)
{
	masCrossed.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Round the corner where the south wall of a game cell meets its east one, in the game cell that touches it only there.
//
//////////////////////////////////////////////////////////////////////////
bool CWallHanger::CanHangOutside(int32 x, int32 y, int32 iStorey, int32 iUp, uint16 uiProp)
{
	SInt32Vec2	sCorner;
	int32		iHeight;

	sCorner.Init(x + 1, y + 1);
	iHeight = mpcGrid->GetStoreyHeight(x, y, iStorey) + iUp;
	return IsWall(x, y, CS_South, iStorey) && IsWall(x, y, CS_East, iStorey) && IsOpenTo(sCorner) && !mpcPlan->IsBuilt(sCorner.x, sCorner.y, iStorey) && (iHeight >= mpcGrid->GetGroundHeight(sCorner.x, sCorner.y) + HEAD_ROOM) &&
		!IsOnCrossing(sCorner.x, sCorner.y, iHeight, uiProp) && mpcFittings->GetPlacer()->CanPut(sCorner.x, sCorner.y, iHeight, uiProp, CS_North);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CWallHanger::HangOutside(int32 x, int32 y, int32 iStorey, int32 iUp, uint16 uiProp)
{
	return CanHangOutside(x, y, iStorey, iUp, uiProp) && mpcFittings->GetPlacer()->Put(x + 1, y + 1, mpcGrid->GetStoreyHeight(x, y, iStorey) + iUp, uiProp, CS_North);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the cell's storey has a wall there with open air outside.
//
//////////////////////////////////////////////////////////////////////////
bool CWallHanger::IsWall(int32 x, int32 y, ECitySide eSide, int32 iStorey)
{
	SInt32Vec2	sBeside;

	sBeside = GetBeside(x, y, eSide);
	return mpcPlan->IsBuilt(x, y, iStorey) && mpcLayout->IsInside(sBeside.x, sBeside.y) && !mpcPlan->IsBuilt(sBeside.x, sBeside.y, iStorey);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether it's a wall there at every storey over the ground's, if there are any.
//
//////////////////////////////////////////////////////////////////////////
bool CWallHanger::IsWallAbove(int32 x, int32 y, ECitySide eSide)
{
	int32	iStorey;

	for (iStorey = 1; iStorey < mpcPlan->GetStoreys(x, y); iStorey++)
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
// Nothing hangs on a glass lift, or on either side of it where it would be in front of whoever's in there.
//
//////////////////////////////////////////////////////////////////////////
bool CWallHanger::IsByGlassLift(int32 x, int32 y)
{
	SBuildingUnit*	psUnit;

	psUnit = mpcPlan->GetUnit(x, y);
	return psUnit->bGlass && (abs(x - psUnit->sGlass.x) + abs(y - psUnit->sGlass.y) <= 1);
}


//////////////////////////////////////////////////////////////////////////
//
// Nor on the building across from it, into a cell that's right beside one.
//
//////////////////////////////////////////////////////////////////////////
bool CWallHanger::IsBeforeGlassLift(SInt32Vec2 sCell)
{
	SInt32Vec2		sBeside;
	SBuildingUnit*	psUnit;
	int32			iSide;

	for (iSide = 0; iSide < CS_Max; iSide++)
	{
		sBeside = GetBeside(sCell.x, sCell.y, (ECitySide)iSide);
		if (mpcPlan->GetStoreys(sBeside.x, sBeside.y) == 0)
		{
			continue;
		}
		psUnit = mpcPlan->GetUnit(sBeside.x, sBeside.y);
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
bool CWallHanger::IsUnderCradle(int32 x, int32 y, ECitySide eSide, int32 iStorey) { return (x == msCradle.x) && (y == msCradle.y) && (eSide == meCradle) && (iStorey > 0); }


//////////////////////////////////////////////////////////////////////////
//
// Whether there's nothing beside a wall yet, from a storey to its top.
//
//////////////////////////////////////////////////////////////////////////
bool CWallHanger::IsClearWall(int32 x, int32 y, ECitySide eSide, int32 iStorey)
{
	SInt32Vec2	sBeside;
	int32		iFine;
	int32		z;

	sBeside = GetBeside(x, y, eSide);
	for (z = mpcGrid->GetStoreyHeight(x, y, iStorey); z < mpcGrid->GetStoreyHeight(x, y, mpcPlan->GetStoreys(x, y)); z++)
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
// Whether what's hung may be over a game cell: no street, nobody else's building, and not before a lift of glass.
//
//////////////////////////////////////////////////////////////////////////
bool CWallHanger::IsOpenTo(SInt32Vec2 sCell)
{
	SLayoutLot*	psOther;

	if (!mpcLayout->IsInside(sCell.x, sCell.y) || (mpcLayout->GetGround(sCell.x, sCell.y) <= CG_Street) || IsBeforeGlassLift(sCell))
	{
		return false;
	}
	if (mpcLayout->GetGround(sCell.x, sCell.y) != CG_Lot)
	{
		return true;
	}
	psOther = mpcLayout->GetLots()->Get(mpcLayout->GetCell(sCell.x, sCell.y)->uiLot);
	return (psOther == mpcFittings->GetLot()) || (psOther->eUse == LU_Yard) || (psOther->eUse == LU_Park) || (psOther->eUse == LU_CarPark);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether something can be on the outside of the cell's wall on that side, iUp from the bottom of
// the storey and iShift along from where it usually is, whether or not there's a window behind it.
//
//////////////////////////////////////////////////////////////////////////
bool CWallHanger::HasRoom(int32 x, int32 y, ECitySide eSide, int32 iStorey, int32 iUp, int32 iShift, uint16 uiProp)
{
	SInt32Vec2	sBeside;
	SInt32Vec2	sMiddle;
	int32		iHeight;
	int32		iTop;

	sBeside = GetBeside(x, y, eSide);
	if (!IsOpenTo(sBeside) || IsByGlassLift(x, y) || IsUnderCradle(x, y, eSide, iStorey))
	{
		return false;
	}
	if ((uiProp != PR_LawStar) && mpcPlan->IsForStar(x, y, iStorey))
	{
		return false;
	}
	iTop = iStorey * STOREY_HEIGHT + iUp + mpcGrid->GetPropTable()->Get(uiProp)->iHeight;
	if (iTop > mpcPlan->GetStoreys(x, y) * STOREY_HEIGHT)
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
	return !IsOnCrossing(sBeside.x, sBeside.y, iHeight, uiProp) && mpcFittings->GetPlacer()->CanPut(sBeside.x, sBeside.y, iHeight, uiProp, (uint8)GetOppositeSide(eSide), iShift);
}


//////////////////////////////////////////////////////////////////////////
//
// Every game cell between the ends of each that leads from one building to another.
//
//////////////////////////////////////////////////////////////////////////
void CWallHanger::FindCrossings(CCityRooms* pcRooms)
{
	SRoomCrossing*	psCrossing;
	SInt32Vec2		sCell;
	SInt32Vec3		sCrossed;
	size			ui;
	int32			i;

	for (ui = 0; ui < pcRooms->NumCrossings(); ui++)
	{
		psCrossing = pcRooms->GetCrossing(ui);
		for (i = 1; i < GetCrossingWidth(psCrossing); i++)
		{
			sCell = GetCrossingCell(psCrossing, i);
			sCrossed.Init(sCell.x, sCell.y, GetCrossingFloor(mpcFittings->GetGrid(), psCrossing, i));
			masCrossed.Add(&sCrossed);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether people who walk over from one building to another would walk through something that's put there.
//
//////////////////////////////////////////////////////////////////////////
bool CWallHanger::IsOnCrossing(int32 x, int32 y, int32 iHeight, uint16 uiProp)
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
bool CWallHanger::Hang(int32 x, int32 y, ECitySide eSide, int32 iStorey, int32 iUp, uint16 uiProp)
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
	return mpcFittings->GetPlacer()->Put(sBeside.x, sBeside.y, mpcGrid->GetStoreyHeight(x, y, iStorey) + sPlace.iUp, uiProp, (uint8)GetOppositeSide(eSide), sPlace.iShift);
}


//////////////////////////////////////////////////////////////////////////
//
// One for every storey over the ground's, with uiFoot at the bottom if it isn't PR_Max.  All of them, or none and false: a foot is as high as
// what's left of the ground's storey over the pavement, so that it's never in the way of what's over it.
//
//////////////////////////////////////////////////////////////////////////
bool CWallHanger::HangStoreys(int32 x, int32 y, ECitySide eSide, uint16 uiFoot, uint16 uiProp)
{
	int32	iStorey;
	bool	bHung;

	if ((uiFoot != PR_Max) && !CanHang(x, y, eSide, 0, PROP_FOOT, uiFoot))
	{
		return false;
	}
	for (iStorey = 1; iStorey < mpcPlan->GetStoreys(x, y); iStorey++)
	{
		if (!CanHang(x, y, eSide, iStorey, 0, uiProp))
		{
			return false;
		}
	}

	bHung = (uiFoot == PR_Max) || Hang(x, y, eSide, 0, PROP_FOOT, uiFoot);
	for (iStorey = 1; bHung && (iStorey < mpcPlan->GetStoreys(x, y)); iStorey++)
	{
		bHung = Hang(x, y, eSide, iStorey, 0, uiProp);
	}
	return bHung;
}


//////////////////////////////////////////////////////////////////////////
//
// On the storey over the wall's, and on the wall's own.
//
//////////////////////////////////////////////////////////////////////////
void CWallHanger::HangAbove(const SWallCell* psWall, int32 iUp, uint16 uiProp) { Hang(psWall->x, psWall->y, psWall->eSide, psWall->iStorey + 1, iUp, uiProp); }
bool CWallHanger::Hang(const SWallCell* psWall, int32 iUp, uint16 uiProp) { return Hang(psWall->x, psWall->y, psWall->eSide, psWall->iStorey, iUp, uiProp); }


//////////////////////////////////////////////////////////////////////////
//
// Nothing's on a lot's walls yet, and then its cradle is.
//
//////////////////////////////////////////////////////////////////////////
void CWallHanger::Start(void)
{
	msCradle.Init(-1, -1);
	meCradle = CS_South;
}
void CWallHanger::SetCradle(int32 x, int32 y, ECitySide eSide)
{
	msCradle.Init(x, y);
	meCradle = eSide;
}


//////////////////////////////////////////////////////////////////////////
//
// Where the glass is in one level of a cell's wall.
//
//////////////////////////////////////////////////////////////////////////
void CWallHanger::GetGlass(int32 x, int32 y, ECitySide eSide, int32 iLevel, SGlazing* psDest)
{
	SBuildingFeatures	sFeatures;

	psDest->Init();
	if ((iLevel < 0) || (iLevel >= mpcPlan->GetStoreys(x, y) * LEVELS_IN_STOREY) || !mpcBuildings->GetFeatures(x, y, iLevel, &sFeatures) || (sFeatures.uiPart == BP_Lift) ||
		((sFeatures.uiWalls & (1 << eSide)) == 0) || ((sFeatures.uiBlank & (1 << eSide)) != 0))
	{
		return;
	}
	FindGlazing(psDest, sFeatures.uiStyle, (sFeatures.uiSide == eSide) ? (EWallOpening)sFeatures.uiOpening : WO_Window, (EWallFront)sFeatures.uiFront, (iLevel % LEVELS_IN_STOREY) != 0, (sFeatures.uiBandEnds & (1 << eSide)) != 0);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether any of it is straight in front of glass.
//
//////////////////////////////////////////////////////////////////////////
bool CWallHanger::IsOverGlass(int32 x, int32 y, ECitySide eSide, int32 iStorey, int32 iUp, int32 iShift, uint16 uiProp)
{
	const SPropShape*	psShape;
	SGlazing			sGlazing;
	uint8				uiTurn;
	int32				iLevel;
	int32				iWide;
	int32				iDeep;
	int32				iAcross;
	int32				iCovered;
	int32				iPixel;
	int32				iHigh;
	int32				i;
	int32				j;
	int32				z;
	bool				bThere;

	psShape = mpcGrid->GetPropTable()->Get(uiProp);
	uiTurn = (uint8)GetOppositeSide(eSide);
	iWide = IsAlongX(eSide) ? psShape->asSizes[uiTurn].y : psShape->asSizes[uiTurn].x;
	iDeep = IsAlongX(eSide) ? psShape->asSizes[uiTurn].x : psShape->asSizes[uiTurn].y;
	iLevel = -1;
	sGlazing.Init();
	for (z = 0; z < psShape->iHeight; z++)
	{
		iHigh = iStorey * STOREY_HEIGHT + iUp + z;
		if (iHigh / PATTERN_SIZE != iLevel)
		{
			iLevel = iHigh / PATTERN_SIZE;
			GetGlass(x, y, eSide, iLevel, &sGlazing);
		}
		for (i = 0; (i < iWide) && (sGlazing.uiBoxes != 0); i++)
		{
			bThere = false;
			for (j = 0; j < iDeep; j++)
			{
				bThere = bThere || (mpcGrid->GetPropTable()->GetKind(uiProp, uiTurn, IsAlongX(eSide) ? j : i, IsAlongX(eSide) ? i : j, z) != FK_Air);
			}
			iAcross = IsAlongX(eSide) ? (PATTERN_SIZE - 1 - psShape->asHomes[uiTurn].y - iShift - i) : (psShape->asHomes[uiTurn].x + iShift + i);
			iCovered = 0;
			for (iPixel = 0; iPixel < (GLASS_WIDTH / PATTERN_SIZE) * (GLASS_HEIGHT / STOREY_HEIGHT); iPixel++)
			{
				iCovered += sGlazing.IsGlass(iAcross * GLASS_WIDTH / PATTERN_SIZE + iPixel % (GLASS_WIDTH / PATTERN_SIZE), (PATTERN_SIZE - 1 - (iHigh - iLevel * PATTERN_SIZE)) * GLASS_HEIGHT / STOREY_HEIGHT + iPixel / (GLASS_WIDTH / PATTERN_SIZE)) ? 1 : 0;
			}
			if (bThere && (iCovered > GLASS_COVERED))
			{
				return true;
			}
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether every storey that it's on could have its window built up.
//
//////////////////////////////////////////////////////////////////////////
bool CWallHanger::CanBuildUp(int32 x, int32 y, ECitySide eSide, int32 iStorey, int32 iUp, uint16 uiProp)
{
	int32	iTop;
	int32	i;

	iTop = iStorey + (iUp + mpcGrid->GetPropTable()->Get(uiProp)->iHeight - 1) / STOREY_HEIGHT;
	for (i = iStorey; i <= iTop; i++)
	{
		if (!mpcBuildings->CanMakeSolid(x, y, eSide, i))
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CWallHanger::BuildUp(int32 x, int32 y, ECitySide eSide, int32 iStorey, int32 iUp, uint16 uiProp)
{
	int32	iTop;
	int32	i;

	iTop = iStorey + (iUp + mpcGrid->GetPropTable()->Get(uiProp)->iHeight - 1) / STOREY_HEIGHT;
	for (i = iStorey; i <= iTop; i++)
	{
		mpcBuildings->MakeSolid(x, y, eSide, i);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The nearest place in the game cell that's clear of any glass, and of whatever else is hung there.  Up is before down, as less is over a window than
// under it.
//
//////////////////////////////////////////////////////////////////////////
bool CWallHanger::FindClearPlace(int32 x, int32 y, ECitySide eSide, int32 iStorey, int32 iUp, uint16 uiProp, SHangPlace* psDest)
{
	const SPropShape*	psShape;
	uint8				uiTurn;
	int32				iHome;
	int32				iWide;
	int32				iLowest;
	int32				iHighest;
	int32				iFar;
	int32				iAcross;
	int32				iWay;
	int32				iTo;

	psShape = mpcGrid->GetPropTable()->Get(uiProp);
	uiTurn = (uint8)GetOppositeSide(eSide);
	iHome = IsAlongX(eSide) ? psShape->asHomes[uiTurn].y : psShape->asHomes[uiTurn].x;
	iWide = IsAlongX(eSide) ? psShape->asSizes[uiTurn].y : psShape->asSizes[uiTurn].x;
	iHighest = (GetOverGlass(uiProp) == OG_Stoops) ? 0 : GLASS_HIGHEST;
	iLowest = (GetOverGlass(uiProp) == OG_Stoops) ? -POSTER_LOWEST : -GLASS_LOWEST;
	iLowest = (iStorey == 0) ? Greater(iLowest, PROP_FOOT - iUp) : iLowest;
	psDest->bSolid = false;
	for (iFar = 0; iFar <= iHighest + PATTERN_SIZE; iFar++)
	{
		for (iAcross = 0; iAcross <= Lesser(iFar, PATTERN_SIZE); iAcross++)
		{
			for (iWay = 0; iWay < 4; iWay++)
			{
				iTo = ((iWay & 1) == 0) ? (iFar - iAcross) : (iAcross - iFar);
				psDest->iUp = iUp + iTo;
				psDest->iShift = ((iWay & 2) == 0) ? iAcross : -iAcross;
				if ((iTo <= iHighest) && (iTo >= iLowest) && (iHome + psDest->iShift >= 0) && (iHome + psDest->iShift + iWide <= PATTERN_SIZE) &&
					IsWall(x, y, eSide, (iStorey * STOREY_HEIGHT + psDest->iUp) / STOREY_HEIGHT) && IsWall(x, y, eSide, (iStorey * STOREY_HEIGHT + psDest->iUp + psShape->iHeight - 1) / STOREY_HEIGHT) &&
					!IsOverGlass(x, y, eSide, iStorey, psDest->iUp, psDest->iShift, uiProp) && HasRoom(x, y, eSide, iStorey, psDest->iUp, psDest->iShift, uiProp))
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
// Where it goes, if it would have room at iUp whatever the wall is.
//
//////////////////////////////////////////////////////////////////////////
bool CWallHanger::FindPlace(int32 x, int32 y, ECitySide eSide, int32 iStorey, int32 iUp, uint16 uiProp, SHangPlace* psDest)
{
	EOverGlass	eOver;

	psDest->iUp = iUp;
	psDest->iShift = 0;
	psDest->bSolid = false;
	if (IsShackStyle(mpcPlan->GetStyle(x, y, iStorey)) && (uiProp != PR_ShackLamps))
	{
		return false;		//What's hung on other buildings isn't what a shack's put up with.
	}
	if (!HasRoom(x, y, eSide, iStorey, iUp, 0, uiProp) || ((iUp < ROOF_DOOR_CLEAR) && mpcPlan->HasRoofDoor(x, y, eSide, iStorey)))
	{
		return false;
	}
	eOver = GetOverGlass(uiProp);
	if ((eOver == OG_Stays) || !IsOverGlass(x, y, eSide, iStorey, iUp, 0, uiProp))
	{
		return true;
	}
	if ((eOver == OG_Moves) || (eOver == OG_Stoops))
	{
		return FindClearPlace(x, y, eSide, iStorey, iUp, uiProp, psDest);
	}
	psDest->bSolid = true;
	return ((eOver == OG_Hides) || (gasBuildingStyles[mpcPlan->GetStyle(x, y, iStorey)].eWindow != WS_Curtain)) && CanBuildUp(x, y, eSide, iStorey, iUp, uiProp);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CWallHanger::CanHang(int32 x, int32 y, ECitySide eSide, int32 iStorey, int32 iUp, uint16 uiProp)
{
	SHangPlace	sPlace;

	return FindPlace(x, y, eSide, iStorey, iUp, uiProp, &sPlace);
}

