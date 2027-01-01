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
#include <stdlib.h>
#include "TableRows.h"
#include "FootPaths.h"
#include "FootRoom.h"
#include "ParkingPlaces.h"
#include "CityUnits.h"


#define DECK_HIGHEST		8			//Fine cells over the water's bottom that the top of a foot bridge is at most.
#define STRAIGHT_CLEAR		20			//WALK_UNITS to each side of a straight way that have to be clear, so that it cuts no corner.
#define STRAIGHT_STRETCH	16			//Half fine cells of a straight way that are looked at together where nothing's in the way: a game cell's length.
#define SURFACE_VARIES		INT32_MIN
#define ROOM_ROWS			4			//Of game cells, that one thread looks for room in at a time.


//////////////////////////////////////////////////////////////////////////
//
// The bits of mauiStand for the fine cells of a game cell from one to another, both of them within it.
//
//////////////////////////////////////////////////////////////////////////
static uint64 GetStandBits(int32 iLeft, int32 iNear, int32 iRight, int32 iFar)
{
	uint64	uiRow;
	uint64	uiBits;
	int32	y;

	uiRow = (((uint64)1 << (iRight - iLeft + 1)) - 1) << iLeft;
	uiBits = 0;
	for (y = iNear; y <= iFar; y++)
	{
		uiBits |= uiRow << (y * PATTERN_SIZE);
	}
	return uiBits;
}


//////////////////////////////////////////////////////////////////////////
//
// How far a straight way has got after iStep of its iSteps, in WALK_UNITS from the city's corner.
//
//////////////////////////////////////////////////////////////////////////
static SInt32Vec2 GetAlongStraight(SInt32Vec2 sFrom, SInt32Vec2 sTo, int32 iStep, int32 iSteps)
{
	return SInt32Vec2(sFrom.x * WALK_UNITS + WALK_UNITS / 2 + (sTo.x - sFrom.x) * WALK_UNITS * iStep / iSteps, sFrom.y * WALK_UNITS + WALK_UNITS / 2 + (sTo.y - sFrom.y) * WALK_UNITS * iStep / iSteps);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether any of a layer of a pattern's fine cells is of that kind.
//
//////////////////////////////////////////////////////////////////////////
static bool HasKind(const SFinePattern* psPattern, uint16 uiKind, int32 z)
{
	int32	i;

	for (i = 0; i < PATTERN_SIZE * PATTERN_SIZE; i++)
	{
		if (psPattern->auiKinds[GetFineIndex(i % PATTERN_SIZE, i / PATTERN_SIZE, z)] == uiKind)
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CFootRoom::Init(CFootPaths* pcPaths)
{
	mpcPaths = pcPaths;
	mauiRoad.Init();
	mauiKept.Init();
	mauiStand.Init();
	mauiBays.Init();
	masLayers.Init();
	maiHigh.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CFootRoom::Kill(void)
{
	maiHigh.Kill();
	masLayers.Kill();
	mauiBays.Kill();
	mauiStand.Kill();
	mauiKept.Kill();
	mauiRoad.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Where vehicles drive and nobody's meant to walk: not a crossing, nor where two roads meet.
//
//////////////////////////////////////////////////////////////////////////
bool CFootRoom::IsRoad(int32 x, int32 y) { return mpcPaths->GetLayout()->IsInside(x, y) && (*mauiRoad.Get(mpcPaths->GetLayout()->GetCellIndex(x, y)) != 0); }
void CFootRoom::FindRoads(void)
{
	CCityLayout*	pcLayout;
	SLayoutCell*	psCell;
	uint8			uiRoad;
	int32			x;
	int32			y;

	pcLayout = mpcPaths->GetLayout();
	mauiRoad.ReInit();
	mauiRoad.Resize((size)pcLayout->GetWidth() * pcLayout->GetDepth());
	for (y = 0; y < pcLayout->GetDepth(); y++)
	{
		for (x = 0; x < pcLayout->GetWidth(); x++)
		{
			psCell = pcLayout->GetCell(x, y);
			uiRoad = (((psCell->uiGround == CG_Street) || (psCell->uiGround == CG_Arterial)) && ((psCell->uiMarks & LAYOUT_CROSSING) == 0) && ((psCell->uiMarks & (LAYOUT_ALONG_X | LAYOUT_ALONG_Y)) != (LAYOUT_ALONG_X | LAYOUT_ALONG_Y))) ? 1 : 0;
			*mauiRoad.Get(pcLayout->GetCellIndex(x, y)) = uiRoad;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether nothing's parked there.
//
//////////////////////////////////////////////////////////////////////////
bool CFootRoom::CanStandInRoad(SInt32Vec2 sFine) { return IsRoad(sFine.x >> PATTERN_SHIFT, sFine.y >> PATTERN_SHIFT) && HasRoom(sFine.x, sFine.y); }


//////////////////////////////////////////////////////////////////////////
//
// The yard of a prison and what else is round it.  Nobody walks there from the street but by its door, as in a building.
//
//////////////////////////////////////////////////////////////////////////
bool CFootRoom::CanStandInPrison(SInt32Vec2 sFine)
{
	SLayoutLot*	psLot;

	psLot = mpcPaths->GetLayout()->GetLotAt(sFine.x >> PATTERN_SHIFT, sFine.y >> PATTERN_SHIFT);
	return (psLot != NULL) && (psLot->eUse == LU_Prison) && (mpcPaths->GetGrid()->GetLevels(sFine.x >> PATTERN_SHIFT, sFine.y >> PATTERN_SHIFT) <= mpcPaths->GetGrid()->GetGroundLevel(sFine.x >> PATTERN_SHIFT, sFine.y >> PATTERN_SHIFT) + 1) && HasRoom(sFine.x, sFine.y);
}


//////////////////////////////////////////////////////////////////////////
//
// How high someone's feet are at a fine cell of the ground, in
// WALK_UNITS: on a pavement or a road.
//
//////////////////////////////////////////////////////////////////////////
int32 CFootRoom::GetSurface(int32 iFineX, int32 iFineY)
{
	int32	iHigh;

	iHigh = FindHigh(iFineX >> PATTERN_SHIFT, iFineY >> PATTERN_SHIFT);
	return (iHigh != SURFACE_VARIES) ? iHigh : FindSurface(iFineX, iFineY);
}


//////////////////////////////////////////////////////////////////////////
//
// A whole game cell's, or SURFACE_VARIES, as it also is where nobody walks.
//
//////////////////////////////////////////////////////////////////////////
int32 CFootRoom::FindHigh(int32 x, int32 y) { return (mpcPaths->GetLayout()->IsInside(x, y) && (*mauiKept.Get(mpcPaths->GetIndex(x, y)) != 0)) ? *maiHigh.Get(mpcPaths->GetIndex(x, y)) : SURFACE_VARIES; }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CFootRoom::FindLayers(void)
{
	const SFinePattern*	psPattern;
	SSolidLayers*		psLayers;
	size				uiSolid;
	size				ui;
	int32				z;
	int32				i;

	masLayers.ReInit();
	masLayers.AddNum(mpcPaths->GetGrid()->GetPatterns()->NumPatterns());
	for (ui = 0; ui < masLayers.NumElements(); ui++)
	{
		psPattern = mpcPaths->GetGrid()->GetPatterns()->Get((uint16)ui);
		psLayers = masLayers.Get(ui);
		psLayers->uiAny = 0;
		psLayers->uiAll = 0;
		for (z = 0; z < PATTERN_SIZE; z++)
		{
			uiSolid = 0;
			for (i = 0; i < PATTERN_SIZE * PATTERN_SIZE; i++)
			{
				uiSolid += IsFineKindSolid(psPattern->auiKinds[GetFineIndex(i % PATTERN_SIZE, i / PATTERN_SIZE, z)]) ? 1 : 0;
			}
			uiSolid -= HasKind(psPattern, FK_DroppedKerb, z) ? 1 : 0;		//It slopes, so it's not as high all over.
			psLayers->uiAny |= (uint8)((uiSolid > 0) ? 1 << z : 0);
			psLayers->uiAll |= (uint8)((uiSolid == PATTERN_SIZE * PATTERN_SIZE) ? 1 << z : 0);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether all of a game cell's as solid as the rest of it at a height, and
// if so whether that's solid.  False too where it takes more than a glance:
// on a slope or what leans, underground and among props.
//
//////////////////////////////////////////////////////////////////////////
bool CFootRoom::IsLayerEven(int32 x, int32 y, int32 iFineZ, bool* pbSolid)
{
	SSolidLayers*	psLayers;
	STurnedPattern	sPattern;
	int32			iUp;

	iUp = iFineZ - mpcPaths->GetGrid()->GetBase(x, y);
	if (!mpcPaths->GetGrid()->IsInside(x, y) || (mpcPaths->GetGrid()->GetSlope(x, y) != SLOPE_FLAT) || (iUp < 0) || mpcPaths->GetGrid()->HasProps(x, y))
	{
		return false;
	}
	sPattern = mpcPaths->GetGrid()->GetPattern(x, y, iUp >> PATTERN_SHIFT);
	if (mpcPaths->GetGrid()->GetPictureSlope(x, y, sPattern) != SLOPE_FLAT)
	{
		return false;
	}
	psLayers = masLayers.Get(sPattern.uiPattern);
	iUp &= PATTERN_SIZE - 1;
	*pbSolid = ((psLayers->uiAll >> iUp) & 1) != 0;
	return *pbSolid || (((psLayers->uiAny >> iUp) & 1) == 0);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether nothing's solid in iHigh fine cells of a game cell from iFineZ up, as far as a glance goes.
//
//////////////////////////////////////////////////////////////////////////
bool CFootRoom::IsAir(int32 x, int32 y, int32 iFineZ, int32 iHigh)
{
	int32	z;
	bool	bSolid;

	for (z = iFineZ; z < iFineZ + iHigh; z++)
	{
		if (!IsLayerEven(x, y, z, &bSolid) || bSolid)
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// What's kept of each game cell of a row that people walk or vehicles drive
// on, before any do: how high it is, and where in it there's room for
// someone.
//
//////////////////////////////////////////////////////////////////////////
void CFootRoom::FindRow(int32 y)
{
	uint64	uiStand;
	int32	iHigh;
	int32	x;
	int32	i;
	bool	bSolid;

	static_assert(PATTERN_SIZE * PATTERN_SIZE <= 64, "There's a bit for each fine cell of a game cell.");
	for (x = 0; x < mpcPaths->GetSize()->x; x++)
	{
		if (!mpcPaths->IsWalkable(x, y) && !IsRoad(x, y))
		{
			continue;
		}
		iHigh = FindSurface(x * PATTERN_SIZE, y * PATTERN_SIZE);
		for (i = IsLayerEven(x, y, mpcPaths->GetGrid()->GetGroundHeight(x, y) + 1, &bSolid) ? PATTERN_SIZE * PATTERN_SIZE : 1; (iHigh != SURFACE_VARIES) && (i < PATTERN_SIZE * PATTERN_SIZE); i++)
		{
			iHigh = (FindSurface(x * PATTERN_SIZE + i % PATTERN_SIZE, y * PATTERN_SIZE + i / PATTERN_SIZE) == iHigh) ? iHigh : SURFACE_VARIES;
		}
		uiStand = 0;
		if (iHigh != SURFACE_VARIES)
		{
			uiStand = FindOnLevel(x, y, iHigh);
		}
		else
		{
			for (i = 0; i < PATTERN_SIZE * PATTERN_SIZE; i++)
			{
				uiStand |= IsClear(x * PATTERN_SIZE + i % PATTERN_SIZE, y * PATTERN_SIZE + i / PATTERN_SIZE) ? (uint64)1 << i : (uint64)0;
			}
		}
		*maiHigh.Get(mpcPaths->GetIndex(x, y)) = iHigh;
		*mauiStand.Get(mpcPaths->GetIndex(x, y)) = uiStand;
		*mauiKept.Get(mpcPaths->GetIndex(x, y)) = 1;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What IsClear gives for each fine cell of a game cell that's as high all over.  Each column is only looked at once, although
// up to five places are beside it, and not at all where nothing stands.
//
//////////////////////////////////////////////////////////////////////////
uint64 CFootRoom::FindOnLevel(int32 x, int32 y, int32 iHigh)
{
	bool	abSolid[(PATTERN_SIZE + 2) * (PATTERN_SIZE + 2)];	//With the columns beside the game cell.
	bool	abAny[3][3];										//Whether anything may be solid in it, and in those beside it.
	uint64	uiStand;
	int32	iFeet;
	int32	iAt;
	int32	iAcross;
	int32	i;
	int32	j;

	iFeet = (iHigh + WALK_UNITS / 2) / WALK_UNITS;
	for (i = 0; i < 9; i++)
	{
		abAny[i / 3][i % 3] = ((i & 1) != 0 || (i == 4)) && !IsAir(x + i % 3 - 1, y + i / 3 - 1, iFeet + 1, PERSON_HEIGHT - 1);	//Nobody's corners touch anything.
	}
	iAcross = PATTERN_SIZE + 2;
	for (j = 0; j < iAcross; j++)
	{
		for (i = 0; i < iAcross; i++)
		{
			abSolid[j * iAcross + i] = IsInBay(x * PATTERN_SIZE + i - 1, y * PATTERN_SIZE + j - 1) || (abAny[(j + PATTERN_SIZE - 1) / PATTERN_SIZE][(i + PATTERN_SIZE - 1) / PATTERN_SIZE] && mpcPaths->GetGrid()->HasSolid(x * PATTERN_SIZE + i - 1, y * PATTERN_SIZE + j - 1, iFeet + 1, PERSON_HEIGHT - 1));
		}
	}
	uiStand = 0;
	for (i = 0; i < PATTERN_SIZE * PATTERN_SIZE; i++)
	{
		iAt = (i / PATTERN_SIZE + 1) * iAcross + i % PATTERN_SIZE + 1;
		if (!abSolid[iAt] && !abSolid[iAt - 1] && !abSolid[iAt + 1] && !abSolid[iAt - iAcross] && !abSolid[iAt + iAcross])
		{
			uiStand |= (uint64)1 << i;
		}
	}
	return uiStand;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CFootRoom::ShareRows(void* pvRoom, size uiFrom, size uiEnd)
{
	size	ui;

	for (ui = uiFrom; ui < uiEnd; ui++)
	{
		((CFootRoom*)pvRoom)->FindRow((int32)ui);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What's there now, and not what's known of it.  Where a bank has steps up it, it's the top of them.
//
//////////////////////////////////////////////////////////////////////////
int32 CFootRoom::FindSurface(int32 iFineX, int32 iFineY)
{
	int32	x;
	int32	y;
	int32	z;
	int32	iMask;
	int32	iRise;
	int32	iDown;
	int32	iSteps;
	uint16	uiKind;

	x = iFineX >> PATTERN_SHIFT;
	y = iFineY >> PATTERN_SHIFT;
	iMask = PATTERN_SIZE - 1;
	iDown = 0;
	z = mpcPaths->GetGrid()->GetGroundHeight(x, y) + 1;
	iRise = GetGroundRise(mpcPaths->GetGrid()->GetSlope(x, y), (uint8)((iFineX & iMask) * 2 + 1), (uint8)((iFineY & iMask) * 2 + 1));
	uiKind = mpcPaths->GetGrid()->GetKind(iFineX, iFineY, z + GetWholeRise(iRise));
	if (uiKind == FK_Water)
	{
		return (z + FindDeck(iFineX, iFineY)) * WALK_UNITS;
	}
	z += IsFineKindSolid(uiKind) ? 1 : 0;
	mpcPaths->GetStepsUp(x, y, &iSteps);
	for (; (iSteps > 0) && IsFineKindSolid(mpcPaths->GetGrid()->GetKind(iFineX, iFineY, z)); iSteps--)
	{
		z++;
	}
	if (uiKind == FK_DroppedKerb)
	{
		iDown = WALK_UNITS - mpcPaths->GetGrid()->GetRamp(iFineX, iFineY, WALK_UNITS);
	}
	return z * WALK_UNITS + iRise * WALK_UNITS / GROUND_RISE_PARTS - iDown;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CFootRoom::IsWater(int32 iFineX, int32 iFineY)
{
	return mpcPaths->GetGrid()->GetKind(iFineX, iFineY, mpcPaths->GetGrid()->GetGroundHeight(iFineX >> PATTERN_SHIFT, iFineY >> PATTERN_SHIFT) + 1) == FK_Water;
}


//////////////////////////////////////////////////////////////////////////
//
// How many fine cells over the bottom of a pond's water the top of a foot bridge is.  0 if there's none over it there.
//
//////////////////////////////////////////////////////////////////////////
int32 CFootRoom::FindDeck(int32 iFineX, int32 iFineY)
{
	int32	iWater;
	int32	z;

	iWater = mpcPaths->GetGrid()->GetGroundHeight(iFineX >> PATTERN_SHIFT, iFineY >> PATTERN_SHIFT) + 1;
	for (z = DECK_HIGHEST; z > 0; z--)
	{
		if (mpcPaths->GetGrid()->GetKind(iFineX, iFineY, iWater + z - 1) == FK_CatwalkGrating)
		{
			return z;
		}
	}
	return 0;
}


//////////////////////////////////////////////////////////////////////////
//
// Where scooters stand on the pavements.  They're walked round whether there's one there or not.
//
//////////////////////////////////////////////////////////////////////////
void CFootRoom::FindBays(void)
{
	SParkingPlace*	psPlace;
	size			ui;

	mauiBays.AddNum((size)mpcPaths->GetSize()->x * mpcPaths->GetSize()->y);
	for (ui = 0; ui < mauiBays.NumElements(); ui++)
	{
		*mauiBays.Get(ui) = CS_Max;
	}
	for (ui = 0; ui < mpcPaths->GetGrid()->GetParking()->NumElements(); ui++)
	{
		psPlace = mpcPaths->GetGrid()->GetParking()->Get(ui);
		if (IsInScooterBay(mpcPaths->GetLayout(), psPlace))
		{
			*mauiBays.Get(mpcPaths->GetIndex(psPlace->uiX, psPlace->uiY)) = (uint8)GetSideAfter(psPlace->uiFacing);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CFootRoom::IsInBay(int32 iFineX, int32 iFineY)
{
	int32	x;
	int32	y;

	if (!mpcPaths->GetLayout()->IsInside(iFineX >> PATTERN_SHIFT, iFineY >> PATTERN_SHIFT))
	{
		return false;
	}
	x = iFineX & (PATTERN_SIZE - 1);
	y = iFineY & (PATTERN_SIZE - 1);
	switch (*mauiBays.Get(mpcPaths->GetIndex(iFineX >> PATTERN_SHIFT, iFineY >> PATTERN_SHIFT)))
	{
	case CS_North:	return y < SCOOTER_BAY_DEEP;
	case CS_East:	return x >= PATTERN_SIZE - SCOOTER_BAY_DEEP;
	case CS_South:	return y >= PATTERN_SIZE - SCOOTER_BAY_DEEP;
	case CS_West:	return x < SCOOTER_BAY_DEEP;
	default:		return false;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether someone can stand there: nothing solid is where they'd be, nor
// at any side of it.
//
//////////////////////////////////////////////////////////////////////////
bool CFootRoom::IsClear(int32 iFineX, int32 iFineY)
{
	static const int32	aaiPlaces[][2] = {{0, 0}, {1, 0}, {-1, 0}, {0, 1}, {0, -1}};
	size				ui;
	int32				iFeet;

	if (IsWater(iFineX, iFineY) && (FindDeck(iFineX, iFineY) == 0))
	{
		return false;
	}
	iFeet = (FindSurface(iFineX, iFineY) + WALK_UNITS / 2) / WALK_UNITS;
	for (ui = 0; ui < NUM_ROWS(aaiPlaces); ui++)
	{
		//A kerb or a slope beside them is no higher than a step.
		if (IsInBay(iFineX + aaiPlaces[ui][0], iFineY + aaiPlaces[ui][1]) || mpcPaths->GetGrid()->HasSolid(iFineX + aaiPlaces[ui][0], iFineY + aaiPlaces[ui][1], iFeet + 1, PERSON_HEIGHT - 1))
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The same as was found when the city was made, as nothing moves what's there.
//
//////////////////////////////////////////////////////////////////////////
bool CFootRoom::HasRoom(int32 iFineX, int32 iFineY)
{
	int32	x;
	int32	y;

	x = iFineX >> PATTERN_SHIFT;
	y = iFineY >> PATTERN_SHIFT;
	if (!mpcPaths->GetLayout()->IsInside(x, y) || (*mauiKept.Get(mpcPaths->GetIndex(x, y)) == 0))
	{
		return IsClear(iFineX, iFineY);
	}
	return ((*mauiStand.Get(mpcPaths->GetIndex(x, y)) >> ((iFineY & (PATTERN_SIZE - 1)) * PATTERN_SIZE + (iFineX & (PATTERN_SIZE - 1)))) & 1) != 0;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether there's anywhere in a game cell for someone to be.
//
//////////////////////////////////////////////////////////////////////////
bool CFootRoom::HasSpot(int32 x, int32 y)
{
	int32		i;

	if (!mpcPaths->GetGrid()->HasProps(x, y) && (*mauiBays.Get(mpcPaths->GetIndex(x, y)) == CS_Max))
	{
		return true;
	}
	for (i = 0; i < PATTERN_SIZE * PATTERN_SIZE; i++)
	{
		if (IsClear(x * PATTERN_SIZE + i % PATTERN_SIZE, y * PATTERN_SIZE + i / PATTERN_SIZE))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Where someone passing through a game cell steps, in WALK_UNITS: the
// middle of the fine cell they keep to, or the nearest to it that nothing
// is in the way of.
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec3 CFootRoom::GetSpot(SInt32Vec2 sCell, SInt32Vec2 sKeep)
{
	SInt32Vec3	sSpot;
	SInt32Vec2	sBest;
	int32		iBest;
	int32		iFar;
	int32		x;
	int32		y;

	//Hardly anywhere is anything in the way.
	sBest = sKeep;
	iBest = HasRoom(sCell.x * PATTERN_SIZE + sKeep.x, sCell.y * PATTERN_SIZE + sKeep.y) ? 0 : INT32_MAX;
	for (y = 0; (iBest > 0) && (y < PATTERN_SIZE); y++)
	{
		for (x = 0; x < PATTERN_SIZE; x++)
		{
			iFar = (x - sKeep.x) * (x - sKeep.x) + (y - sKeep.y) * (y - sKeep.y);
			if ((iFar < iBest) && HasRoom(sCell.x * PATTERN_SIZE + x, sCell.y * PATTERN_SIZE + y))
			{
				sBest.Init(x, y);
				iBest = iFar;
			}
		}
	}
	x = sCell.x * PATTERN_SIZE + sBest.x;
	y = sCell.y * PATTERN_SIZE + sBest.y;
	sSpot.Init(x * WALK_UNITS + WALK_UNITS / 2, y * WALK_UNITS + WALK_UNITS / 2, GetSurface(x, y));
	return sSpot;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether there's room for somebody at a fine cell of the streets.
//
//////////////////////////////////////////////////////////////////////////
bool CFootRoom::CanStand(SInt32Vec2 sFine) { return mpcPaths->IsWalkable(sFine.x >> PATTERN_SHIFT, sFine.y >> PATTERN_SHIFT) && HasRoom(sFine.x, sFine.y); }


//////////////////////////////////////////////////////////////////////////
//
// Whether there's room, and it's all iHigh, in every fine cell from one to another.  A game cell's are looked at together.  If it's
// false there may still be room on a straight way between them.
//
//////////////////////////////////////////////////////////////////////////
bool CFootRoom::IsOpen(SInt32Vec2 sFrom, SInt32Vec2 sTo, int32 iHigh)
{
	uint64	uiBits;
	size	ui;
	int32	iLast;
	int32	x;
	int32	y;

	iLast = PATTERN_SIZE - 1;
	for (y = sFrom.y >> PATTERN_SHIFT; y <= (sTo.y >> PATTERN_SHIFT); y++)
	{
		for (x = sFrom.x >> PATTERN_SHIFT; x <= (sTo.x >> PATTERN_SHIFT); x++)
		{
			if (!mpcPaths->IsWalkable(x, y))
			{
				return false;
			}
			ui = mpcPaths->GetIndex(x, y);
			uiBits = GetStandBits(Greater(sFrom.x - x * PATTERN_SIZE, 0), Greater(sFrom.y - y * PATTERN_SIZE, 0), Lesser(sTo.x - x * PATTERN_SIZE, iLast), Lesser(sTo.y - y * PATTERN_SIZE, iLast));
			if ((*mauiKept.Get(ui) == 0) || (*maiHigh.Get(ui) != iHigh) || ((*mauiStand.Get(ui) & uiBits) != uiBits))
			{
				return false;
			}
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The same of a stretch of a straight way, as wide as has to be clear, between two places on it in WALK_UNITS.
//
//////////////////////////////////////////////////////////////////////////
bool CFootRoom::IsStretchOpen(SInt32Vec2 sOne, SInt32Vec2 sOther, bool bAcross, int32 iHigh)
{
	SInt32Vec2	sFrom;
	SInt32Vec2	sTo;
	int32		x;
	int32		y;

	x = bAcross ? 0 : STRAIGHT_CLEAR;
	y = bAcross ? STRAIGHT_CLEAR : 0;
	sFrom.Init((Lesser(sOne.x, sOther.x) - x) / WALK_UNITS, (Lesser(sOne.y, sOther.y) - y) / WALK_UNITS);
	sTo.Init((Greater(sOne.x, sOther.x) + x) / WALK_UNITS, (Greater(sOne.y, sOther.y) + y) / WALK_UNITS);
	return IsOpen(sFrom, sTo, iHigh);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether someone can walk straight from one fine cell to another, over ground that's as high all the way.  Only the stretches that
// aren't open are looked at a fine cell at a time.
//
//////////////////////////////////////////////////////////////////////////
bool CFootRoom::IsStraight(SInt32Vec2 sFrom, SInt32Vec2 sTo)
{
	SInt32Vec2	asLast[2];
	SInt32Vec2	sAt;
	SInt32Vec2	sFine;
	int32		iHigh;
	int32		iSteps;
	int32		iEnd;
	int32		iSide;
	int32		i;
	bool		bAcross;

	iHigh = GetSurface(sFrom.x, sFrom.y);
	asLast[0].Init(-1, -1);
	asLast[1].Init(-1, -1);
	bAcross = abs(sTo.x - sFrom.x) >= abs(sTo.y - sFrom.y);
	iSteps = GetLongerWay(sTo, sFrom) * 2;
	iEnd = 0;
	for (i = 1; i <= iSteps; i++)
	{
		if (i > iEnd)
		{
			iEnd = Lesser(i + STRAIGHT_STRETCH - 1, iSteps);
			if (IsStretchOpen(GetAlongStraight(sFrom, sTo, i, iSteps), GetAlongStraight(sFrom, sTo, iEnd, iSteps), bAcross, iHigh))
			{
				i = iEnd;
				continue;
			}
		}
		sAt = GetAlongStraight(sFrom, sTo, i, iSteps);
		for (iSide = -STRAIGHT_CLEAR; iSide <= STRAIGHT_CLEAR; iSide += 2 * STRAIGHT_CLEAR)
		{
			sFine.Init((sAt.x + (bAcross ? 0 : iSide)) / WALK_UNITS, (sAt.y + (bAcross ? iSide : 0)) / WALK_UNITS);
			if ((sFine.x == asLast[(iSide < 0) ? 0 : 1].x) && (sFine.y == asLast[(iSide < 0) ? 0 : 1].y))
			{
				continue;
			}
			if (!CanStand(sFine) || (GetSurface(sFine.x, sFine.y) != iHigh))
			{
				return false;
			}
			asLast[(iSide < 0) ? 0 : 1] = sFine;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Before it's known where can be walked: a scooter's bay takes some of the room.
//
//////////////////////////////////////////////////////////////////////////
void CFootRoom::Make(void)
{
	mauiKept.AddNum((size)mpcPaths->GetSize()->x * mpcPaths->GetSize()->y);
	mauiKept.Zero();
	mauiStand.AddNum(mauiKept.NumElements());
	maiHigh.AddNum(mauiKept.NumElements());
	FindRoads();
	FindBays();
}


//////////////////////////////////////////////////////////////////////////
//
// And once that is.
//
//////////////////////////////////////////////////////////////////////////
void CFootRoom::Fill(CCityThreads* pcThreads)
{
	FindLayers();
	if (pcThreads != NULL)
	{
		pcThreads->Share(ShareRows, this, (size)mpcPaths->GetSize()->y, ROOM_ROWS);
	}
	else
	{
		ShareRows(this, 0, (size)mpcPaths->GetSize()->y);
	}
	masLayers.ReInit();
}

