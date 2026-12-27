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
#include "ProceduralLib/CreatureNeeds.h"
#include "ProceduralLib/PersonTasks.h"
#include "BuildingBuilder.h"
#include "OutdoorSpots.h"


#define THING_REACH		3		//Fine cells before it that someone can use it from.


static const SOutdoorKind	gasOutdoorKinds[] =
{
//	 Prop					Faces	Use			Task					Need		Amount	Places	Apart	Out
	{PR_ParkBench,			true,	SU_Sit,		PTA_SitOutside,			CN_Fun,		45,		2,		6,		8},
	{PR_StreetBench,		false,	SU_Sit,		PTA_SitOutside,			CN_Fun,		45,		2,		6,		8},
	{PR_VendingMachine,		false,	SU_Stand,	PTA_EatFromMachine,		CN_Hunger,	110,	1,		0,		0},
};


//////////////////////////////////////////////////////////////////////////
//
// Both outlive it.
//
//////////////////////////////////////////////////////////////////////////
void COutdoorSpots::Init(CCityGrid* pcGrid, CFootPaths* pcPaths)
{
	mpcGrid = pcGrid;
	mpcPaths = pcPaths;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void COutdoorSpots::Kill(void)
{
	mpcGrid = NULL;
	mpcPaths = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Adds those of each such thing on the ground that can be walked up to, and isn't in a room.
//
//////////////////////////////////////////////////////////////////////////
void COutdoorSpots::Find(CArrayTemplate<SRoomSpot>* pasDest)
{
	SCityProp*	psProp;
	SInt32Vec3	sCorner;
	size		uiProps;
	size		ui;
	int32		x;
	int32		y;

	for (y = 0; y < mpcGrid->GetDepth(); y++)
	{
		for (x = 0; x < mpcGrid->GetWidth(); x++)
		{
			for (uiProps = mpcGrid->GetProps(x, y, &psProp); uiProps > 0; uiProps--)
			{
				for (ui = 0; ui < sizeof(gasOutdoorKinds) / sizeof(SOutdoorKind); ui++)
				{
					sCorner = mpcGrid->GetPropPlace(x, y, psProp);
					if ((gasOutdoorKinds[ui].uiProp == GetPlainProp(psProp->uiProp)) && (sCorner.z < mpcGrid->GetGroundHeight(x, y) + PATTERN_SIZE))
					{
						AddThing(pasDest, &gasOutdoorKinds[ui], (uint8)(psProp->uiPlace >> PROP_TURN_SHIFT), sCorner);
					}
				}
				psProp++;
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Its places are side by side, each with somewhere of its own before it.  One whose way's blocked is left out.
//
//////////////////////////////////////////////////////////////////////////
void COutdoorSpots::AddThing(CArrayTemplate<SRoomSpot>* pasDest, const SOutdoorKind* psKind, uint8 uiTurn, SInt32Vec3 sCorner)
{
	SRoomSpot	sSpot;
	SInt32Vec3	sNear;
	SInt32Vec2	sStand;
	SInt32Vec2	sSize;
	ECitySide	eBack;
	int32		iDeep;
	int32		iAlong;
	int32		i;

	sSize = mpcGrid->GetPropTable()->Get(psKind->uiProp)->asSizes[uiTurn];
	eBack = psKind->bFacesTurn ? GetOppositeSide((ECitySide)uiTurn) : (ECitySide)uiTurn;
	iDeep = ((uiTurn == CS_North) || (uiTurn == CS_South)) ? sSize.y : sSize.x;
	sSpot.uiOffer = ITEM_NONE;
	sSpot.uiRoom = CITY_NONE;
	sSpot.uiProp = psKind->uiProp;
	sSpot.uiTask = psKind->uiTask;
	sSpot.uiNeed = psKind->uiNeed;
	sSpot.uiAmount = psKind->uiAmount;
	sSpot.uiAt = AT_Here;
	sSpot.uiUse = psKind->uiUse;
	sSpot.uiFacing = (uint8)eBack;
	sSpot.uiBodyFacing = (uint8)GetOppositeSide(eBack);
	sSpot.uiRole = 0;
	for (i = 0; i < psKind->uiPlaces; i++)
	{
		iAlong = (i * 2 + 1 - (int32)psKind->uiPlaces) * (int32)psKind->uiApart;
		sNear = GetOnThing(sCorner, sSize, (uint8)eBack, iAlong, iDeep * 4 + 2, 0);
		if (FindStand(SInt32Vec2(sNear.x / WALK_UNITS, sNear.y / WALK_UNITS), GetOppositeSide(eBack), &sStand))
		{
			sSpot.uiPlace = (uint8)i;
			sSpot.sPlace = MakeCityPlace(sStand, 0);
			if (psKind->uiUse == SU_Sit)
			{
				sSpot.sBody = GetOnThing(sCorner, sSize, (uint8)eBack, iAlong, psKind->uiOut, 0);
			}
			else
			{
				sSpot.sBody.Init(sStand.x * WALK_UNITS + WALK_UNITS / 2, sStand.y * WALK_UNITS + WALK_UNITS / 2, mpcPaths->GetSurface(sStand.x, sStand.y));
			}
			pasDest->Add(&sSpot);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The nearest to it on the way out from a thing.  False if there's none within reach.
//
//////////////////////////////////////////////////////////////////////////
bool COutdoorSpots::FindStand(SInt32Vec2 sNear, ECitySide eSide, SInt32Vec2* psDest)
{
	SInt32Vec2	sStep;
	int32		i;

	sStep = GetSideStep(eSide);
	for (i = 0; i <= THING_REACH; i++)
	{
		psDest->Init(sNear.x + sStep.x * i, sNear.y + sStep.y * i);
		if (mpcPaths->CanStand(*psDest))
		{
			return true;
		}
	}
	return false;
}

