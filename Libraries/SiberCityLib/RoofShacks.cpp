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
#include "BaseLib/ArrayTemplate.h"
#include "BaseLib/IntegerHelper.h"
#include "CityChance.h"
#include "LotPlans.h"
#include "PropGroups.h"
#include "TableRows.h"
#include "RoofShacks.h"


#define ROOF_SHACK_HIGHEST	7	//The most storeys that a building has whose stair is taken up to its roof.  Higher ones have a penthouse.


//Of 100 buildings by what they're used for, how many have one.
static const int32	gaiRoofShacks[LU_Max] =
{
	0,	0,	0,		//Vacant, park, car park,
	0,	0,	0,	22,	34,		//offices, data hall, hotel, shops, apartments,
	0,	0,	0,		//school, clinic, police,
	0,	0,	0,		//factory, warehouse, power station,
	0,	14,			//yard, stack,
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CRoofShacks::Init(CCityLayout* pcLayout, CBuildingPlan* pcPlan)
{
	mpcLayout = pcLayout;
	mpcPlan = pcPlan;
	mpsLot = NULL;
	mpsBuilding = NULL;
	miUnit = 0;
	miRoof = 0;
	mbHead = false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CRoofShacks::Kill(void)
{
	mpsBuilding = NULL;
	mpsLot = NULL;
	mpcPlan = NULL;
	mpcLayout = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Once every building is as high as it will be, and before any storey is divided.
//
//////////////////////////////////////////////////////////////////////////
void CRoofShacks::AddAll(void)
{
	size	uiLot;

	for (uiLot = 0; uiLot < mpcPlan->NumBuildings(); uiLot++)
	{
		mpsLot = mpcLayout->GetLots()->Get(uiLot);
		if (GetChance(mpsLot->cRect.GetLeft(), mpsLot->cRect.GetTop(), CH_RoofShack) < gaiRoofShacks[mpsLot->eUse])
		{
			AddTo(uiLot);
		}
		AddHeadsTo(uiLot);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// On a roof that's beside a storey of flats if there's one, as anybody may come out onto that already.  A shop's are over offices
// or other shops as often as not, and a stair's head is the only way onto theirs.  A house's roof is over one home, and what has its street behind
// it is kept low.
//
//////////////////////////////////////////////////////////////////////////
void CRoofShacks::AddTo(size uiLot)
{
	SBuildingUnit*	psUnit;

	mpsBuilding = mpcPlan->GetBuilding(uiLot);
	if ((mpsBuilding->eKind == BK_HouseRow) || (mpsBuilding->eKind == BK_ShopRow) || (mpsBuilding->eKind == BK_Showroom))
	{
		return;
	}
	for (miUnit = 0; miUnit < mpsBuilding->iUnits; miUnit++)
	{
		psUnit = &mpsBuilding->asUnits[miUnit];
		if (!psUnit->bCore)
		{
			continue;
		}
		mbHead = false;
		for (miRoof = psUnit->iStoreys - 1; (miRoof > 0) && (mpsLot->eUse != LU_Shops); miRoof--)
		{
			if (Add())
			{
				return;
			}
		}
		mbHead = true;
		miRoof = psUnit->iStoreys;
		if ((miRoof > 1) && (miRoof <= ROOF_SHACK_HIGHEST) && IsSeenSide(mpsLot->eFront) && !psUnit->bGlass && Add())
		{
			return;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A roof that CPropGroups will want a garden on gets the stair's head, as a shack's would, so that those who live under it can come out and tend it.
// It does wherever nobody lives too, as on offices, but what has its street behind it is kept low.  A garden on a roof that can have none, as it's too
// high or has a glass lift, isn't put at all unless there's a door onto it already.
//
//////////////////////////////////////////////////////////////////////////
void CRoofShacks::AddHeadsTo(size uiLot)
{
	CArrayTemplate<SInt32Vec2>	asGardens;
	SBuildingUnit*				psUnit;
	SInt32Vec2					sCell;
	size						ui;

	mpsBuilding = mpcPlan->GetBuilding(uiLot);
	if ((mpsBuilding->eKind == BK_HouseRow) || (mpsBuilding->eKind == BK_ShopRow) || (mpsBuilding->eKind == BK_Showroom))
	{
		return;
	}
	asGardens.Init();
	FindRoofGardens(mpsLot, &asGardens);
	for (ui = 0; ui < asGardens.NumElements(); ui++)
	{
		sCell = *asGardens.Get(ui);
		miUnit = (mpcLayout->IsInside(sCell.x, sCell.y) && (mpcLayout->GetLotAt(sCell.x, sCell.y) == mpsLot)) ? mpcPlan->GetUnitNumber(sCell.x, sCell.y) : -1;
		if ((miUnit < 0) || (miUnit >= mpsBuilding->iUnits))
		{
			continue;
		}
		psUnit = &mpsBuilding->asUnits[miUnit];
		miRoof = psUnit->iStoreys;
		mbHead = true;
		if (psUnit->bCore && !psUnit->bRoofHead && !psUnit->bGlass && (miRoof > 1) && (miRoof <= (IsSeenSide(mpsLot->eFront) ? ROOF_SHACK_HIGHEST : LOW_STOREYS_FRONT)) && IsRoof(sCell.x, sCell.y) && !IsHead(sCell.x, sCell.y))
		{
			RaiseHead();
			psUnit->bRoofGarden = true;
		}
	}
	asGardens.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The unit's stair goes up through its roof.
//
//////////////////////////////////////////////////////////////////////////
void CRoofShacks::RaiseHead(void)
{
	int32	x;
	int32	y;

	for (y = mpsLot->cRect.GetTop(); y < mpsLot->cRect.GetBottom(); y++)
	{
		for (x = mpsLot->cRect.GetLeft(); x < mpsLot->cRect.GetRight(); x++)
		{
			if (IsHead(x, y))
			{
				Raise(x, y);
			}
		}
	}
	mpsBuilding->asUnits[miUnit].iStoreys++;
	mpsBuilding->asUnits[miUnit].bRoofHead = true;
	mpsLot->iStoreys = Greater(mpsLot->iStoreys, mpsBuilding->asUnits[miUnit].iStoreys);
}


//////////////////////////////////////////////////////////////////////////
//
// False if there's nowhere on this roof for one.
//
//////////////////////////////////////////////////////////////////////////
bool CRoofShacks::Add(void)
{
	static const SInt32Vec2	asSizes[] = {SInt32Vec2(3, 2), SInt32Vec2(2, 3), SInt32Vec2(2, 2)};
	static const uint8		auiStyles[] = {BS_ShackSheet, BS_RustedShack};
	SInt32Vec2				sBest;
	uint8					uiStyle;
	int32					iBest;
	int32					iChance;
	int32					iSize;
	int32					x;
	int32					y;

	iBest = -1;
	sBest.Init(0, 0);
	for (iSize = 0; (iSize < (int32)NUM_ROWS(asSizes)) && (iBest < 0); iSize++)
	{
		for (y = mpsLot->cRect.GetTop(); y <= mpsLot->cRect.GetBottom() - asSizes[iSize].y; y++)
		{
			for (x = mpsLot->cRect.GetLeft(); x <= mpsLot->cRect.GetRight() - asSizes[iSize].x; x++)
			{
				iChance = GetChance(x, y, CH_RoofShackPlace);
				if ((iChance > iBest) && IsRoomFor(SInt32Vec2(x, y), asSizes[iSize]) && IsComeOutOn(SInt32Vec2(x, y), asSizes[iSize]))
				{
					iBest = iChance;
					sBest.Init(x, y);
				}
			}
		}
	}
	iSize--;
	if (iBest < 0)
	{
		return false;
	}

	uiStyle = auiStyles[GetChance(sBest.x, sBest.y, CH_RoofShackStyle) % NUM_ROWS(auiStyles)];
	for (y = sBest.y; y < sBest.y + asSizes[iSize].y; y++)
	{
		for (x = sBest.x; x < sBest.x + asSizes[iSize].x; x++)
		{
			Raise(x, y);
			mpcPlan->GetCell(x, y)->uiShack = (uint8)(uiStyle + 1);
		}
	}
	if (mbHead)
	{
		RaiseHead();
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CRoofShacks::IsRoof(int32 x, int32 y)
{
	return mpcLayout->IsInside(x, y) && (mpcLayout->GetLotAt(x, y) == mpsLot) && (mpcPlan->GetStoreys(x, y) == miRoof) && (mpcPlan->GetUnitNumber(x, y) == miUnit);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the stair's own way goes up through the roof there: what gets somebody from its head to the lift and out (CStoreyWays::Make), and a
// landing behind it, as a stair has no outside walls.
//
//////////////////////////////////////////////////////////////////////////
bool CRoofShacks::IsHead(int32 x, int32 y)
{
	SBuildingUnit*	psUnit;
	SInt32Vec2		sIn;
	int32			iDeep;
	bool			bAlongX;

	psUnit = &mpsBuilding->asUnits[miUnit];
	bAlongX = IsStairAlongX(psUnit);
	iDeep = UNIT_CORE - ((mpsBuilding->eKind == BK_Stack) ? 1 : 0);
	sIn.Init(x + 1 - GetStairCorner(psUnit).x, y + 1 - GetStairCorner(psUnit).y);
	if (!bAlongX)
	{
		sIn.Init(sIn.y, sIn.x);
	}
	return mbHead && (sIn.x >= 0) && (sIn.x < psUnit->iCoreLong) && (sIn.y >= 0) && (sIn.y < iDeep);
}


//////////////////////////////////////////////////////////////////////////
//
// It has roof all round it, so that nobody's window's blocked and its walls aren't the building's, but for a stack, which has hardly
// any.  Its own walls are only as high as itself there too.
//
//////////////////////////////////////////////////////////////////////////
bool CRoofShacks::IsRoomFor(SInt32Vec2 sShack, SInt32Vec2 sSize)
{
	int32	iRound;
	int32	x;
	int32	y;
	bool	bOn;

	iRound = (mpsBuilding->eKind == BK_Stack) ? 0 : 1;
	for (y = sShack.y - iRound; y < sShack.y + sSize.y + iRound; y++)
	{
		for (x = sShack.x - iRound; x < sShack.x + sSize.x + iRound; x++)
		{
			bOn = (x >= sShack.x) && (x < sShack.x + sSize.x) && (y >= sShack.y) && (y < sShack.y + sSize.y);
			if (!IsRoof(x, y) || IsHead(x, y) || (bOn && (mpcPlan->GetCell(x, y)->uiStyle == BS_WorksPanels)))
			{
				return false;
			}
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether what's round it goes on over the roof to a wall of the storey inside, or to the stair's head.
//
//////////////////////////////////////////////////////////////////////////
bool CRoofShacks::IsComeOutOn(SInt32Vec2 sShack, SInt32Vec2 sSize)
{
	CArrayTemplate<SInt32Vec2>	asRoof;
	SInt32Vec2					sBeside;
	SInt32Vec2					sCell;
	size						uiNext;
	int32						iSide;
	int32						i;
	bool						bIn;
	bool						bFound;

	bFound = false;
	asRoof.Init();
	for (i = 0; i < sSize.x * sSize.y; i++)
	{
		sCell.Init(sShack.x + i % sSize.x, sShack.y + i / sSize.x);
		asRoof.Add(&sCell);
	}
	for (uiNext = 0; (uiNext < asRoof.NumElements()) && !bFound; uiNext++)
	{
		sCell = *asRoof.Get(uiNext);
		for (iSide = 0; iSide < CS_Max; iSide++)
		{
			sBeside = GetBeside(sCell.x, sCell.y, (ECitySide)iSide);
			bIn = mbHead ? IsHead(sBeside.x, sBeside.y) : ((mpcLayout->GetLotAt(sBeside.x, sBeside.y) == mpsLot) && (mpcPlan->GetUnitNumber(sBeside.x, sBeside.y) == miUnit) && mpcPlan->IsBuilt(sBeside.x, sBeside.y, miRoof));
			bFound = bFound || (bIn && (uiNext >= (size)(sSize.x * sSize.y)));
			if (!bIn && IsRoof(sBeside.x, sBeside.y) && (asRoof.Find(&sBeside) == ARRAY_ELEMENT_NOT_FOUND))
			{
				asRoof.Add(&sBeside);
			}
		}
	}
	asRoof.Kill();
	return bFound;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CRoofShacks::Raise(int32 x, int32 y) { mpcPlan->GetCell(x, y)->uiStoreys++; }

