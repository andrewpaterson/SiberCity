/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela SiberCity

Codaphela SiberCity is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela SiberCity is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela SiberCity.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include "BaseLib/IntegerHelper.h"
#include "BuildingFittings.h"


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
	case PR_PipeRun:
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
// Where the glass is in one level of a cell's wall.
//
//////////////////////////////////////////////////////////////////////////
void CBuildingFittings::GetGlass(int32 x, int32 y, ECitySide eSide, int32 iLevel, SGlazing* psDest)
{
	SBuildingFeatures	sFeatures;

	psDest->Init();
	if ((iLevel < 0) || (iLevel >= mpcBuildings->GetStoreys(x, y) * LEVELS_IN_STOREY) || !mpcBuildings->GetFeatures(x, y, iLevel, &sFeatures) || (sFeatures.uiPart == BP_Lift) ||
		((sFeatures.uiWalls & (1 << eSide)) == 0) || ((sFeatures.uiBlank & (1 << eSide)) != 0))
	{
		return;
	}
	FindGlazing(psDest, sFeatures.uiStyle, (sFeatures.uiSide == eSide) ? (EWallOpening)sFeatures.uiOpening : WO_Window, (EWallFront)sFeatures.uiFront, (iLevel % LEVELS_IN_STOREY) != 0);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether any of it is straight in front of glass.
//
//////////////////////////////////////////////////////////////////////////
bool CBuildingFittings::IsOverGlass(int32 x, int32 y, ECitySide eSide, int32 iStorey, int32 iUp, int32 iShift, uint16 uiProp)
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
bool CBuildingFittings::CanBuildUp(int32 x, int32 y, ECitySide eSide, int32 iStorey, int32 iUp, uint16 uiProp)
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
void CBuildingFittings::BuildUp(int32 x, int32 y, ECitySide eSide, int32 iStorey, int32 iUp, uint16 uiProp)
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
bool CBuildingFittings::FindClearPlace(int32 x, int32 y, ECitySide eSide, int32 iStorey, int32 iUp, uint16 uiProp, SHangPlace* psDest)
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
bool CBuildingFittings::FindPlace(int32 x, int32 y, ECitySide eSide, int32 iStorey, int32 iUp, uint16 uiProp, SHangPlace* psDest)
{
	EOverGlass	eOver;

	psDest->iUp = iUp;
	psDest->iShift = 0;
	psDest->bSolid = false;
	if (!HasRoom(x, y, eSide, iStorey, iUp, 0, uiProp))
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
	return ((eOver == OG_Hides) || (gasBuildingStyles[mpcBuildings->GetStyle(x, y, iStorey)].eWindow != WS_Curtain)) && CanBuildUp(x, y, eSide, iStorey, iUp, uiProp);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CBuildingFittings::CanHang(int32 x, int32 y, ECitySide eSide, int32 iStorey, int32 iUp, uint16 uiProp)
{
	SHangPlace	sPlace;

	return FindPlace(x, y, eSide, iStorey, iUp, uiProp, &sPlace);
}

