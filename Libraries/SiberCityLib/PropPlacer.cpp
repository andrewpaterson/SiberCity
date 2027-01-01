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
#include "PropBoxes.h"
#include "PropPlacer.h"
#include "CitySides.h"


//////////////////////////////////////////////////////////////////////////
//
// The grid outlives it.
//
//////////////////////////////////////////////////////////////////////////
void CPropPlacer::Init(CCityGrid* pcGrid) { mpcGrid = pcGrid; }
void CPropPlacer::Kill(void) { mpcGrid = NULL; }


//////////////////////////////////////////////////////////////////////////
//
// Whether there's room for a prop in the game cell where it usually is,
// with its lowest at a height of the city's, or iShift fine cells along
// whatever it has its back to: to the east, or to the south.
//
//////////////////////////////////////////////////////////////////////////
bool CPropPlacer::CanPut(int32 x, int32 y, int32 iHeight, uint16 uiProp, uint8 uiTurn, int32 iShift)
{
	SInt32Vec3	sPlace;
	int32		iLevel;

	return FindPlace(x, y, iHeight, uiProp, uiTurn, iShift, &sPlace, &iLevel);
}


//////////////////////////////////////////////////////////////////////////
//
// False if there isn't.
//
//////////////////////////////////////////////////////////////////////////
bool CPropPlacer::Put(int32 x, int32 y, int32 iHeight, uint16 uiProp, uint8 uiTurn, int32 iShift)
{
	SInt32Vec3	sPlace;
	int32		iLevel;

	if (!FindPlace(x, y, iHeight, uiProp, uiTurn, iShift, &sPlace, &iLevel))
	{
		return false;
	}
	mpcGrid->AddProp(x, y, iLevel, sPlace, uiProp, uiTurn);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// What sticks out from the edge of a roof: along one side of a game cell of it, or round a corner, in the game cell that only touches it there.
// False if there's no room for it.
//
//////////////////////////////////////////////////////////////////////////
bool CPropPlacer::PutPastWall(int32 x, int32 y, ECitySide eSide, int32 iHeight, uint16 uiProp)
{
	SInt32Vec2	sBeside;

	sBeside = GetBeside(x, y, eSide);
	return mpcGrid->IsInside(sBeside.x, sBeside.y) && Put(sBeside.x, sBeside.y, iHeight, uiProp, (uint8)GetOppositeSide(eSide));
}
bool CPropPlacer::PutPastCorner(int32 x, int32 y, ECitySide eSide, int32 iHeight, uint16 uiProp)
{
	SInt32Vec2	sBeside;

	sBeside = GetBeside(x, y, eSide);
	sBeside = GetBeside(sBeside.x, sBeside.y, GetSideAfter(eSide));
	return mpcGrid->IsInside(sBeside.x, sBeside.y) && Put(sBeside.x, sBeside.y, iHeight, uiProp, (uint8)GetOppositeSide(GetSideAfter(eSide)));
}


//////////////////////////////////////////////////////////////////////////
//
// All of what may be more than a game cell.
//
//////////////////////////////////////////////////////////////////////////
bool CPropPlacer::CanPutThing(int32 x, int32 y, int32 iStandsOn, uint16 uiProp, uint8 uiTurn)
{
	SInt32Vec2	sSize;
	uint16		uiPart;
	int32		i;

	sSize = GetThingSize(uiProp, uiTurn);
	for (i = 0; i < sSize.x * sSize.y; i++)
	{
		uiPart = GetThingPart(uiProp, uiTurn, i % sSize.x, i / sSize.x);
		if (!CanPut(x + i % sSize.x, y + i / sSize.x, GetPartHeight(uiPart, iStandsOn), uiPart, uiTurn))
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// All of something that may stand on more than one game cell, x and y
// being its north west one and iStandsOn the height of the top of what it
// stands on or hangs over: not of its own lowest fine cell, as Put's
// iHeight is.  False if there isn't room for all of it.
//
//////////////////////////////////////////////////////////////////////////
bool CPropPlacer::PutThing(int32 x, int32 y, int32 iStandsOn, uint16 uiProp, uint8 uiTurn)
{
	SInt32Vec2	sSize;
	uint16		uiPart;
	int32		i;

	if (!CanPutThing(x, y, iStandsOn, uiProp, uiTurn))
	{
		return false;
	}
	sSize = GetThingSize(uiProp, uiTurn);
	for (i = 0; i < sSize.x * sSize.y; i++)
	{
		uiPart = GetThingPart(uiProp, uiTurn, i % sSize.x, i / sSize.x);
		Put(x + i % sSize.x, y + i / sSize.x, GetPartHeight(uiPart, iStandsOn), uiPart, uiTurn);
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// On the ground of its game cell, or so far over it.
//
//////////////////////////////////////////////////////////////////////////
bool CPropPlacer::CanPutOnGround(int32 x, int32 y, uint16 uiProp, uint8 uiTurn) { return CanPut(x, y, mpcGrid->GetGroundHeight(x, y) + PROP_FOOT, uiProp, uiTurn); }
bool CPropPlacer::PutOnGround(int32 x, int32 y, uint16 uiProp, uint8 uiTurn, int32 iUp) { return PutThing(x, y, mpcGrid->GetGroundHeight(x, y) + PROP_FOOT + iUp, uiProp, uiTurn); }


//////////////////////////////////////////////////////////////////////////
//
// False if there isn't room for both the plant and what it stands in.  A planter's or a flower bed's earth is at its top.  A square of earth
// is level with the ground, and has no fine cells in its middle, where the trunk is.
//
//////////////////////////////////////////////////////////////////////////
bool CPropPlacer::PutPlanted(int32 x, int32 y, uint16 uiProp, uint8 uiTurn)
{
	uint16	uiHolder;
	int32	iTop;

	uiHolder = GetPlantHolder(uiProp);
	if (uiHolder == PR_Max)
	{
		return PutOnGround(x, y, uiProp, uiTurn);
	}
	iTop = mpcGrid->GetGroundHeight(x, y) + PROP_FOOT + ((uiHolder != PR_TreePit) ? mpcGrid->GetPropTable()->Get(uiHolder)->iHeight : 0);
	return CanPut(x, y, GetPartHeight(uiProp, iTop), uiProp, uiTurn) && PutOnGround(x, y, uiHolder, uiTurn) && PutThing(x, y, iTop, uiProp, uiTurn);
}


//////////////////////////////////////////////////////////////////////////
//
// The height that a thing's part is put at: its lowest fine cell's, on
// something whose top is at iStandsOn.
//
//////////////////////////////////////////////////////////////////////////
int32 CPropPlacer::GetPartHeight(uint16 uiPart, int32 iStandsOn)
{
	return iStandsOn + mpcGrid->GetPropTable()->Get(uiPart)->iHomeHeight - PROP_FOOT;
}


//////////////////////////////////////////////////////////////////////////
//
// How far the ground's slope lifts a prop that's where it usually is in the
// game cell, in fine cells.
//
//////////////////////////////////////////////////////////////////////////
int32 CPropPlacer::GetRise(int32 x, int32 y, uint16 uiProp, uint8 uiTurn)
{
	const SPropShape*	psShape;

	psShape = mpcGrid->GetPropTable()->Get(uiProp);
	return GetRiseUnder(mpcGrid->GetSlope(x, y), psShape->asHomes[uiTurn], psShape->asSizes[uiTurn]);
}


//////////////////////////////////////////////////////////////////////////
//
// The level it's in, and where in that its corner is.  False if there
// isn't room for it there.
//
//////////////////////////////////////////////////////////////////////////
bool CPropPlacer::FindPlace(int32 x, int32 y, int32 iHeight, uint16 uiProp, uint8 uiTurn, int32 iShift, SInt32Vec3* psPlace, int32* piLevel)
{
	const SPropShape*	psShape;
	SInt32Vec2			sHome;
	int32				iUp;

	psShape = mpcGrid->GetPropTable()->Get(uiProp);
	sHome = psShape->asHomes[uiTurn];
	if (IsAlongX((ECitySide)uiTurn))
	{
		sHome.y += iShift;
	}
	else
	{
		sHome.x += iShift;
	}
	psPlace->Init(x * PATTERN_SIZE + sHome.x, y * PATTERN_SIZE + sHome.y, iHeight);
	iUp = iHeight - mpcGrid->GetBase(x, y) - GetRiseUnder(mpcGrid->GetSlope(x, y), sHome, psShape->asSizes[uiTurn]);
	if ((iUp < 0) || ((iUp >> PATTERN_SHIFT) + PROP_LEVELS >= CITY_LEVELS_MAX) || !HasRoom(x, y, *psPlace, uiProp, uiTurn))
	{
		return false;
	}
	psPlace->Init(sHome.x, sHome.y, iUp & (PATTERN_SIZE - 1));
	*piLevel = iUp >> PATTERN_SHIFT;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether none of its fine cells is in the city or in another prop.
//
//////////////////////////////////////////////////////////////////////////
bool CPropPlacer::HasRoom(int32 x, int32 y, SInt32Vec3 sPlace, uint16 uiProp, uint8 uiTurn)
{
	const SPropShape*	psShape;
	const SPropShape*	psOther;
	SCityProp*			psProp;
	SInt32Vec3			sOther;
	size				uiProps;
	uint8				uiOtherTurn;
	bool				bNear;
	int32				i;
	int32				j;
	int32				z;

	psShape = mpcGrid->GetPropTable()->Get(uiProp);
	bNear = false;
	for (uiProps = mpcGrid->GetProps(x, y, &psProp); uiProps > 0; uiProps--)
	{
		psOther = mpcGrid->GetPropTable()->Get(psProp->uiProp);
		uiOtherTurn = GetPropTurn(psProp);
		sOther = mpcGrid->GetPropPlace(x, y, psProp);
		bNear = bNear || ((sPlace.x < sOther.x + psOther->asSizes[uiOtherTurn].x) && (sOther.x < sPlace.x + psShape->asSizes[uiTurn].x) &&
			(sPlace.y < sOther.y + psOther->asSizes[uiOtherTurn].y) && (sOther.y < sPlace.y + psShape->asSizes[uiTurn].y) &&
			(sPlace.z < sOther.z + psOther->iHeight) && (sOther.z < sPlace.z + psShape->iHeight));
		psProp++;
	}

	for (z = 0; z < psShape->iHeight; z++)
	{
		for (j = 0; j < psShape->asSizes[uiTurn].y; j++)
		{
			for (i = 0; i < psShape->asSizes[uiTurn].x; i++)
			{
				if ((mpcGrid->GetPropTable()->GetKind(uiProp, uiTurn, i, j, z) != FK_Air) &&
					((mpcGrid->GetPatternKind(sPlace.x + i, sPlace.y + j, sPlace.z + z) != FK_Air) || (bNear && (mpcGrid->GetPropKind(sPlace.x + i, sPlace.y + j, sPlace.z + z) != FK_Air))))
				{
					return false;
				}
			}
		}
	}
	return true;
}

