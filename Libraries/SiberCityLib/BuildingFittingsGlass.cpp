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
#include "AreaChanges.h"
#include "BuildingFittings.h"
#include "CityChance.h"
#include "CityFans.h"
#include "PanePictures.h"
#include "WindowOpening.h"


#define GLASS_COVERED	12		//Of a fine cell's 30 pixels, more than which it's over a window.  Few windows begin where a fine cell does.
#define GLASS_LOWEST	6		//Fine cells down that something goes to be clear of one, and
#define GLASS_HIGHEST	14		//up: over the window, and past the floor over it.
#define POSTER_LOWEST	2
#define BARS_BY_ESCAPE	60		//Of 100 windows that a fire escape goes past, how many have bars,
#define BARS_HIGH		3		//how many that nothing goes past do,
#define BARS_SHOP		35		//and shops' fronts,
#define BARS_RICH_SHOP	85		//where there's more to steal.


//Of 100 windows at the ground, how many have burglar bars in each kind of district.
static const int32	gaiGroundBars[CD_Max] = {25, 45, 60, 50, 45, 25, 45};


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


//////////////////////////////////////////////////////////////////////////
//
// Whether it has burglar bars.  A cell always does.
//
//////////////////////////////////////////////////////////////////////////
bool CBuildingFittings::IsBarred(const SCityWindow* psWindow, uint8 uiRoomKind)
{
	int32	iBars;

	if ((uiRoomKind == RK_Cell) || (uiRoomKind == RK_PrisonCell))
	{
		return true;
	}
	switch (psWindow->uiGlazing)
	{
	case GZ_Shop:
		iBars = ((uiRoomKind == RK_PawnShop) || (uiRoomKind == RK_Pharmacy) || (uiRoomKind == RK_Bank)) ? BARS_RICH_SHOP : BARS_SHOP;
		break;
	case GZ_Office:
		return false;		//It's all glass.
	default:
		iBars = BARS_HIGH;
		iBars = ((psWindow->uiFlags & WINDOW_BY_ESCAPE) != 0) ? BARS_BY_ESCAPE : iBars;
		iBars = ((psWindow->uiFlags & WINDOW_LOW) != 0) ? gaiGroundBars[mpcLayout->GetDistrictOf(mpsLot)] : iBars;
		break;
	}
	return GetChance(psWindow->uiX, psWindow->uiY, CH_WindowBars + psWindow->uiStorey * CS_Max + psWindow->uiSide) < iBars;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CBuildingFittings::IsByFireEscape(int32 x, int32 y, ECitySide eSide, int32 iStorey)
{
	SCityProp*	psProp;
	SInt32Vec2	sBeside;
	size		uiProps;
	int32		iHeight;

	sBeside = GetBeside(x, y, eSide);
	if (!mpcLayout->IsInside(sBeside.x, sBeside.y))
	{
		return false;
	}
	iHeight = mpcGrid->GetBase(x, y) + (mpcGrid->GetGroundLevel(x, y) + iStorey * LEVELS_IN_STOREY) * PATTERN_SIZE;
	for (uiProps = mpcGrid->GetProps(sBeside.x, sBeside.y, &psProp); uiProps > 0; uiProps--)
	{
		if ((psProp->uiProp == PR_FireEscape) && ((psProp->uiPlace >> PROP_TURN_SHIFT) == GetOppositeSide(eSide)) && (abs(mpcGrid->GetPropPlace(sBeside.x, sBeside.y, psProp).z - iHeight) < STOREY_HEIGHT / 2))
		{
			return true;
		}
		psProp++;
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Nothing's added for a wall that has none.
//
//////////////////////////////////////////////////////////////////////////
void CBuildingFittings::AddWindow(CCityWindows* pcDest, uint16 uiRoom, uint8 uiRoomKind, SInt32Vec3 sPlace, ECitySide eSide)
{
	SGlazing		sGlazing;
	SWindowOpening	sOpening;
	SCityWindow		sWindow;

	GetGlass(sPlace.x, sPlace.y, eSide, sPlace.z * LEVELS_IN_STOREY + 1, &sGlazing);
	if (sGlazing.uiBoxes == 0)
	{
		GetGlass(sPlace.x, sPlace.y, eSide, sPlace.z * LEVELS_IN_STOREY, &sGlazing);
	}
	if (sGlazing.uiBoxes == 0)
	{
		return;
	}
	sWindow.uiX = (uint16)sPlace.x;
	sWindow.uiY = (uint16)sPlace.y;
	sWindow.uiRoom = uiRoom;
	sWindow.uiStorey = (uint8)sPlace.z;
	sWindow.uiSide = (uint8)eSide;
	sWindow.uiGlazing = (uint8)sGlazing.eGlazing;
	sWindow.uiPad = 0;
	FindOpening(&sOpening, &sGlazing, GetSidePanes(GetPanesNumber(sWindow.uiX, sWindow.uiY, (uint16)(sPlace.z * LEVELS_IN_STOREY)), eSide));
	sWindow.uiOpens = (uint8)(((uiRoomKind == RK_Cell) || (uiRoomKind == RK_PrisonCell)) ? WN_Shut : sOpening.eOpens);
	if (sWindow.uiOpens == WN_Shut)
	{
		sOpening.Init();
	}
	sWindow.sOpen = sOpening.GetOpen();
	sWindow.uiFlags = (uint8)((IsByFireEscape(sPlace.x, sPlace.y, eSide, sPlace.z) ? WINDOW_BY_ESCAPE : 0) | ((sPlace.z == 0) ? WINDOW_LOW : 0));
	sWindow.uiFlags |= IsBarred(&sWindow, uiRoomKind) ? WINDOW_BARRED : 0;
	pcDest->Add(&sWindow);
}


//////////////////////////////////////////////////////////////////////////
//
// Every galley that hasn't a fan in its wall gets one, if it has a window of its own to put it in place of: one that's seen from the street if it can be.  How many
// did.
//
//////////////////////////////////////////////////////////////////////////
int32 CBuildingFittings::PutGalleyFans(CCityRooms* pcRooms)
{
	size	ui;
	int32	iPut;

	iPut = 0;
	for (ui = 0; ui < pcRooms->NumRooms(); ui++)
	{
		iPut += ((pcRooms->GetRoom(ui)->uiKind == RK_Galley) && PutFanIn(pcRooms, ui)) ? 1 : 0;
	}
	return iPut;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CBuildingFittings::PutFanIn(CCityRooms* pcRooms, size uiRoom)
{
	SBuildingFeatures	sFeatures;
	SCityRoom*			psRoom;
	SRoomCell*			psCell;
	SInt32Vec2			sBest;
	EWindowShape		eShape;
	int32				iSide;
	int32				x;
	int32				y;
	bool				bSeen;
	bool				bBestSeen;

	psRoom = pcRooms->GetRoom(uiRoom);
	sBest.Init(-1, -1);
	bBestSeen = false;
	for (y = psRoom->uiY; y < psRoom->uiY + psRoom->uiDepth; y++)
	{
		for (x = psRoom->uiX; x < psRoom->uiX + psRoom->uiWidth; x++)
		{
			psCell = pcRooms->GetCell(x, y, psRoom->uiStorey);
			if ((psCell == NULL) || (psCell->uiRoom != uiRoom) || !mpcBuildings->GetFeatures(x, y, psRoom->uiStorey * LEVELS_IN_STOREY, &sFeatures))
			{
				continue;
			}
			eShape = gasBuildingStyles[sFeatures.uiStyle].eWindow;
			for (iSide = 0; iSide < CS_Max; iSide++)
			{
				if (((sFeatures.uiWalls & ~sFeatures.uiBlank & (1 << iSide)) == 0) || (eShape == WS_Curtain) || (eShape == WS_None) || !mpcBuildings->CanMakeSolid(x, y, (ECitySide)iSide, psRoom->uiStorey))
				{
					continue;
				}
				if (sFeatures.uiFront == WF_Fan)
				{
					return false;
				}
				bSeen = !IsFarSide((ECitySide)iSide);
				if ((sBest.x < 0) || (bSeen && !bBestSeen))
				{
					sBest.Init(x, y);
					bBestSeen = bSeen;
				}
			}
		}
	}
	if (sBest.x < 0)
	{
		return false;
	}
	mpcBuildings->PutFan(sBest.x, sBest.y, psRoom->uiStorey);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Those that have none have nothing but an extractor to clear their smoke, so there's a vent for it on the roof.  How many were put: there may be one near
// enough already.
//
//////////////////////////////////////////////////////////////////////////
int32 CBuildingFittings::PutGalleyVents(CCityRooms* pcRooms)
{
	SInt32Vec2	sDuct;
	SInt32Vec2	sVent;
	size		ui;
	int32		iPut;

	iPut = 0;
	for (ui = 0; ui < pcRooms->NumRooms(); ui++)
	{
		if ((pcRooms->GetRoom(ui)->uiKind == RK_Galley) && !HasFanIn(pcRooms, ui) && FindDuct(mpcGrid, pcRooms, (uint16)ui, &sDuct) && !FindVent(mpcGrid, pcRooms, (uint16)ui, sDuct, &sVent))
		{
			iPut += (PutVentFor(pcRooms, (uint16)ui, sDuct, true) || PutVentFor(pcRooms, (uint16)ui, sDuct, false)) ? 1 : 0;
		}
	}
	return iPut;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CBuildingFittings::HasFanIn(CCityRooms* pcRooms, size uiRoom)
{
	SBuildingFeatures	sFeatures;
	SCityRoom*			psRoom;
	SRoomCell*			psCell;
	int32				x;
	int32				y;

	psRoom = pcRooms->GetRoom(uiRoom);
	for (y = psRoom->uiY; y < psRoom->uiY + psRoom->uiDepth; y++)
	{
		for (x = psRoom->uiX; x < psRoom->uiX + psRoom->uiWidth; x++)
		{
			psCell = pcRooms->GetCell(x, y, psRoom->uiStorey);
			if ((psCell != NULL) && (psCell->uiRoom == uiRoom) && mpcBuildings->GetFeatures(x, y, psRoom->uiStorey * LEVELS_IN_STOREY, &sFeatures) && (sFeatures.uiFront == WF_Fan) && ((sFeatures.uiWalls & ~sFeatures.uiBlank) != 0))
			{
				return true;
			}
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// As nearly over the extractor as there's a clear piece of roof for it, that's flat or that isn't.
//
//////////////////////////////////////////////////////////////////////////
bool CBuildingFittings::PutVentFor(CCityRooms* pcRooms, uint16 uiRoom, SInt32Vec2 sDuct, bool bFlat)
{
	SCityRoom*	psRoom;
	int32		iFar;
	int32		x;
	int32		y;

	psRoom = pcRooms->GetRoom(uiRoom);
	for (iFar = 0; iFar <= 2 * DUCT_FAR; iFar++)
	{
		for (y = sDuct.y - DUCT_FAR; y <= sDuct.y + DUCT_FAR; y++)
		{
			for (x = sDuct.x - DUCT_FAR; x <= sDuct.x + DUCT_FAR; x++)
			{
				if ((abs(x - sDuct.x) + abs(y - sDuct.y) != iFar) || !mpcLayout->IsInside(x, y) || (pcRooms->GetLotAt(x, y) != psRoom->uiLot))
				{
					continue;
				}
				if ((mpcBuildings->GetStoreys(x, y) > psRoom->uiStorey) && PutVentAt(x, y, bFlat))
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
// On a roof that isn't flat it's let down from over it until something stops it, as there may be room under that as well.
//
//////////////////////////////////////////////////////////////////////////
bool CBuildingFittings::PutVentAt(int32 x, int32 y, bool bFlat)
{
	int32	iHeight;
	int32	iUp;

	if (!IsClearRoof(x, y, bFlat))
	{
		return false;
	}
	iHeight = mpcGrid->GetStoreyHeight(x, y, mpcBuildings->GetStoreys(x, y));
	if (!bFlat)
	{
		for (iUp = STOREY_HEIGHT; (iUp >= 0) && mcPlacer.CanPut(x, y, iHeight + iUp + mpcGrid->GetPropTable()->Get(PR_RoofVent)->iHomeHeight, PR_RoofVent, CS_North); iUp--)
		{
		}
		iHeight += iUp + 1;
	}
	return mcPlacer.PutThing(x, y, iHeight + PROP_FOOT, PR_RoofVent, CS_North);
}


//////////////////////////////////////////////////////////////////////////
//
// With nothing on it, and flat or not.
//
//////////////////////////////////////////////////////////////////////////
bool CBuildingFittings::IsClearRoof(int32 x, int32 y, bool bFlat)
{
	SBuildingFeatures	sFeatures;
	SCityProp*			psProp;
	size				uiProps;
	int32				iLevel;

	iLevel = mpcBuildings->GetStoreys(x, y) * LEVELS_IN_STOREY;
	if (!mpcBuildings->GetFeatures(x, y, iLevel, &sFeatures) || (sFeatures.uiPart != BP_Roof))
	{
		return false;
	}
	if (bFlat ? ((sFeatures.uiThing != RT_None) || (sFeatures.uiStyle == BS_WorksPanels)) : ((sFeatures.uiThing != RT_None) && (sFeatures.uiThing < RT_SawLow)))
	{
		return false;
	}
	for (uiProps = mpcGrid->GetProps(x, y, &psProp); uiProps > 0; uiProps--, psProp++)
	{
		if (psProp->uiLevel - mpcGrid->GetGroundLevel(x, y) >= iLevel)
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Every room's, on every side of it.
//
//////////////////////////////////////////////////////////////////////////
void CBuildingFittings::FindWindows(CCityRooms* pcRooms, CCityWindows* pcDest)
{
	SRoomCell*	psCell;
	size		ui;
	int32		iSide;
	int32		iStorey;
	int32		x;
	int32		y;

	for (ui = 0; ui < pcRooms->NumLots(); ui++)
	{
		if (!pcRooms->IsDivided(ui))
		{
			continue;
		}
		mpsLot = mpcLayout->GetLots()->Get(ui);
		mpsBuilding = mpcBuildings->GetBuilding(ui);
		for (y = mpsLot->cRect.GetTop(); y < mpsLot->cRect.GetBottom(); y++)
		{
			for (x = mpsLot->cRect.GetLeft(); x < mpsLot->cRect.GetRight(); x++)
			{
				for (iStorey = 0; iStorey < mpcBuildings->GetStoreys(x, y); iStorey++)
				{
					psCell = pcRooms->GetCell(x, y, iStorey);
					for (iSide = 0; (iSide < CS_Max) && (psCell != NULL) && (psCell->uiRoom != CITY_NONE); iSide++)
					{
						AddWindow(pcDest, psCell->uiRoom, pcRooms->GetRoom(psCell->uiRoom)->uiKind, SInt32Vec3(x, y, iStorey), (ECitySide)iSide);
					}
				}
			}
		}
	}
	pcDest->Finish(pcRooms->NumRooms());
}

