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
#include "CityNumbers.h"
#include "BuildingFittings.h"
#include "FanFittings.h"
#include "CityFans.h"


#define WORKS_FAN_EVERY		8		//Game cells of a works' outside wall to a fan.
#define FAN_LOWEST			5		//Of a storey's fine cells, where a fan in its wall is,
#define FAN_HIGHEST			12
#define FAN_CLEAR			2		//and how much is clear in front of it.


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CFanFittings::Init(CBuildingFittings* pcFittings)
{
	mpcFittings = pcFittings;
	mpcGrid = pcFittings->GetGrid();
	mpcPlan = pcFittings->GetPlan();
	mpcBuildings = pcFittings->GetBuildings();
}


//////////////////////////////////////////////////////////////////////////
//
// Every galley that hasn't a fan in its wall gets one, if it has a window of its own to put it in place of: one that's seen from the street if it can be.  How many
// did.
//
//////////////////////////////////////////////////////////////////////////
int32 CFanFittings::PutGalleyFans(CCityRooms* pcRooms)
{
	size	ui;
	int32	iPut;

	iPut = 0;
	for (ui = 0; ui < pcRooms->NumRooms(); ui++)
	{
		iPut += ((pcRooms->GetRoom(ui)->uiKind == RK_Galley) && PutIn(pcRooms, ui)) ? 1 : 0;
	}
	return iPut;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CFanFittings::PutIn(CCityRooms* pcRooms, size uiRoom)
{
	SBuildingFeatures	sFeatures;
	SCityRoom*			psRoom;
	SRoomCell*			psCell;
	SInt32Vec2			sBest;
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
			for (iSide = 0; iSide < CS_Max; iSide++)
			{
				if (((sFeatures.uiWalls & ~sFeatures.uiBlank & (1 << iSide)) == 0) || !CanHaveFan(&gasBuildingStyles[sFeatures.uiStyle]) || !mpcBuildings->CanMakeSolid(x, y, (ECitySide)iSide, psRoom->uiStorey))
				{
					continue;
				}
				if (sFeatures.uiFront == WF_Fan)
				{
					return false;
				}
				bSeen = IsSeenSide(iSide);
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
// The rooms of a works where something's made get fans all along their outside walls, and one at least if there's a wall that could have it.  How many were put.
//
//////////////////////////////////////////////////////////////////////////
int32 CFanFittings::PutWorksFans(CCityRooms* pcRooms)
{
	size	ui;
	uint8	uiKind;
	int32	iSide;
	int32	iIn;
	int32	iPut;

	iPut = 0;
	for (ui = 0; ui < pcRooms->NumRooms(); ui++)
	{
		uiKind = pcRooms->GetRoom(ui)->uiKind;
		if ((uiKind != RK_FactoryFloor) && (uiKind != RK_Assembly) && (uiKind != RK_Workshop))
		{
			continue;
		}
		iIn = 0;
		for (iSide = 0; iSide < CS_Max; iSide++)
		{
			iIn += PutAlong(pcRooms, ui, (ECitySide)iSide);
		}
		iPut += ((iIn == 0) && PutIn(pcRooms, ui)) ? 1 : iIn;
	}
	return iPut;
}


//////////////////////////////////////////////////////////////////////////
//
// The first is half as far from the end of the wall as they are from each other.  One that can't be where it should is at the next place that it can.
//
//////////////////////////////////////////////////////////////////////////
int32 CFanFittings::PutAlong(CCityRooms* pcRooms, size uiRoom, ECitySide eSide)
{
	SCityRoom*	psRoom;
	int32		iPut;
	int32		iSince;
	int32		iAcross;
	int32		iAlong;
	int32		iRows;
	int32		iCells;
	int32		x;
	int32		y;
	bool		bAlongX;
	bool		bWall;

	psRoom = pcRooms->GetRoom(uiRoom);
	bAlongX = (eSide == CS_North) || (eSide == CS_South);
	iRows = bAlongX ? psRoom->uiDepth : psRoom->uiWidth;
	iCells = bAlongX ? psRoom->uiWidth : psRoom->uiDepth;
	iPut = 0;
	iSince = WORKS_FAN_EVERY / 2;
	for (iAcross = 0; iAcross < iRows; iAcross++)
	{
		for (iAlong = 0; iAlong < iCells; iAlong++)
		{
			x = psRoom->uiX + (bAlongX ? iAlong : iAcross);
			y = psRoom->uiY + (bAlongX ? iAcross : iAlong);
			if (CanPut(pcRooms, uiRoom, x, y, eSide, &bWall) && (iSince >= WORKS_FAN_EVERY))
			{
				mpcBuildings->PutFan(x, y, psRoom->uiStorey);
				iPut++;
				iSince = 0;
			}
			iSince += bWall ? 1 : 0;
		}
	}
	return iPut;
}


//////////////////////////////////////////////////////////////////////////
//
// pbWall is whether the room has an outside wall there at all.  A corner's both of its walls would have one, so it has none.
//
//////////////////////////////////////////////////////////////////////////
bool CFanFittings::CanPut(CCityRooms* pcRooms, size uiRoom, int32 x, int32 y, ECitySide eSide, bool* pbWall)
{
	SBuildingFeatures	sFeatures;
	SRoomCell*			psCell;
	int32				iStorey;
	int32				iOpen;

	*pbWall = false;
	iStorey = pcRooms->GetRoom(uiRoom)->uiStorey;
	psCell = pcRooms->GetCell(x, y, iStorey);
	if ((psCell == NULL) || (psCell->uiRoom != uiRoom) || !mpcBuildings->GetFeatures(x, y, iStorey * LEVELS_IN_STOREY, &sFeatures))
	{
		return false;
	}
	iOpen = sFeatures.uiWalls & ~sFeatures.uiBlank;
	*pbWall = (iOpen & (1 << eSide)) != 0;
	return (iOpen == (1 << eSide)) && CanHaveFan(&gasBuildingStyles[sFeatures.uiStyle]) && mpcBuildings->CanMakeSolid(x, y, eSide, iStorey) && !IsHidden(x, y, eSide, iStorey);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether something's against the outside of the wall where a fan would be.
//
//////////////////////////////////////////////////////////////////////////
bool CFanFittings::IsHidden(int32 x, int32 y, ECitySide eSide, int32 iStorey)
{
	SInt32Vec2	sBeside;
	SInt32Vec2	sFine;
	int32		iHeight;
	int32		iAlong;
	int32		iOut;
	int32		iIn;
	int32		z;

	sBeside = GetBeside(x, y, eSide);
	iHeight = mpcGrid->GetStoreyHeight(x, y, iStorey);
	for (z = iHeight + FAN_LOWEST; z < iHeight + FAN_HIGHEST; z++)
	{
		for (iAlong = 1; iAlong < PATTERN_SIZE - 1; iAlong++)
		{
			for (iOut = 0; iOut < FAN_CLEAR; iOut++)
			{
				iIn = !IsSeenSide(eSide) ? PATTERN_SIZE - 1 - iOut : iOut;
				sFine.Init(IsAlongX(eSide) ? iIn : iAlong, IsAlongX(eSide) ? iAlong : iIn);
				if (mpcGrid->GetKind(sBeside.x * PATTERN_SIZE + sFine.x, sBeside.y * PATTERN_SIZE + sFine.y, z) != FK_Air)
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
// Those that have none have nothing but an extractor to clear their smoke, so there's a vent for it on the roof.  How many were put: there may be one near
// enough already.
//
//////////////////////////////////////////////////////////////////////////
int32 CFanFittings::PutGalleyVents(CCityRooms* pcRooms)
{
	SInt32Vec2	sDuct;
	SInt32Vec2	sVent;
	size		ui;
	int32		iPut;

	iPut = 0;
	for (ui = 0; ui < pcRooms->NumRooms(); ui++)
	{
		if ((pcRooms->GetRoom(ui)->uiKind == RK_Galley) && !HasIn(pcRooms, ui) && FindDuct(mpcFittings->GetGrid(), pcRooms, (uint16)ui, &sDuct) && !FindVent(mpcFittings->GetGrid(), pcRooms, (uint16)ui, sDuct, &sVent))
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
bool CFanFittings::HasIn(CCityRooms* pcRooms, size uiRoom)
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
bool CFanFittings::PutVentFor(CCityRooms* pcRooms, uint16 uiRoom, SInt32Vec2 sDuct, bool bFlat)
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
				if ((abs(x - sDuct.x) + abs(y - sDuct.y) != iFar) || !mpcFittings->GetLayout()->IsInside(x, y) || (pcRooms->GetLotAt(x, y) != psRoom->uiLot))
				{
					continue;
				}
				if ((mpcPlan->GetStoreys(x, y) > psRoom->uiStorey) && PutVentAt(x, y, bFlat))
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
bool CFanFittings::PutVentAt(int32 x, int32 y, bool bFlat)
{
	int32	iHeight;
	int32	iUp;

	if (!IsClearRoof(x, y, bFlat))
	{
		return false;
	}
	iHeight = mpcGrid->GetStoreyHeight(x, y, mpcPlan->GetStoreys(x, y));
	if (!bFlat)
	{
		for (iUp = STOREY_HEIGHT; (iUp >= 0) && mpcFittings->GetPlacer()->CanPut(x, y, iHeight + iUp + mpcGrid->GetPropTable()->Get(PR_RoofVent)->iHomeHeight, PR_RoofVent, CS_North); iUp--)
		{
		}
		iHeight += iUp + 1;
	}
	return mpcFittings->GetPlacer()->PutThing(x, y, iHeight + PROP_FOOT, PR_RoofVent, CS_North);
}


//////////////////////////////////////////////////////////////////////////
//
// With nothing on it, and flat or not.
//
//////////////////////////////////////////////////////////////////////////
bool CFanFittings::IsClearRoof(int32 x, int32 y, bool bFlat)
{
	SBuildingFeatures	sFeatures;
	SCityProp*			psProp;
	size				uiProps;
	int32				iLevel;

	iLevel = mpcPlan->GetStoreys(x, y) * LEVELS_IN_STOREY;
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

