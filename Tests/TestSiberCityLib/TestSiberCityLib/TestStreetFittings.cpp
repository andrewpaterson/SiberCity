/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela TestSiberCityLib

Codaphela TestSiberCityLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela TestSiberCityLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela TestSiberCityLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include <string.h>
#include "BaseLib/Logger.h"
#include "BaseLib/StringHelper.h"
#include "SiberCityLib/CityMaker.h"
#include "SiberCityLib/CityTraffic.h"
#include "SiberCityLib/FootPaths.h"
#include "SiberCityLib/PropBoxes.h"
#include "SiberCityLib/StreetFittings.h"
#include "TestLib/Assert.h"
#include "TestCityHelpers.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestPickStreetFitting(void)
{
	static const SStreetFitting	asFittings[] =
	{
		{PR_Skip,		FB_Wall,	{2, 0, 1, 0, 0, 0}},
		{PR_Pallets,	FB_Wall,	{0, 0, 3, 0, 0, 0}},
		{PR_BagPile,	FB_Kerb,	{1, 0, 1, 5, 0, 0}},
	};

	AssertInt(PR_Skip, PickStreetFitting(asFittings, 3, CD_DenseCommerce, 0)->uiProp);
	AssertInt(PR_Skip, PickStreetFitting(asFittings, 3, CD_DenseCommerce, 1)->uiProp);
	AssertInt(PR_BagPile, PickStreetFitting(asFittings, 3, CD_DenseCommerce, 2)->uiProp);
	AssertInt(PR_Skip, PickStreetFitting(asFittings, 3, CD_DenseCommerce, 3)->uiProp);
	AssertInt(PR_Pallets, PickStreetFitting(asFittings, 3, CD_DenseHousing, 1)->uiProp);
	AssertInt(PR_Pallets, PickStreetFitting(asFittings, 3, CD_DenseHousing, 3)->uiProp);
	AssertInt(PR_BagPile, PickStreetFitting(asFittings, 3, CD_DenseHousing, 9)->uiProp);
	AssertInt(PR_BagPile, PickStreetFitting(asFittings, 3, CD_LightHousing, 4)->uiProp);
	AssertTrue(PickStreetFitting(asFittings, 3, CD_LightCommerce, 0) == NULL);
}


//////////////////////////////////////////////////////////////////////////
//
// What a street that's dug up has in it.
//
//////////////////////////////////////////////////////////////////////////
bool IsRoadWork(uint16 uiProp)
{
	return (uiProp == PR_RoadBarrier) || (uiProp == PR_CableTrench) || (uiProp == PR_LadderHole) || (uiProp == PR_TrestleLamp) || (uiProp == PR_Cones) || (uiProp == PR_CementMixer) ||
		(uiProp == PR_SitePump) || (uiProp == PR_CableDrum) || (uiProp == PR_LightMast);
}


//////////////////////////////////////////////////////////////////////////
//
// Something always has clear ground beside it for whoever's walking by,
// nothing is at a crossing, and only a street's kerb is dug up.
//
//////////////////////////////////////////////////////////////////////////
void TestStreetsFitted(void)
{
	CCity		cCity;
	CFootPaths	cPaths;
	SCityProp*	psProp;
	SInt32Vec2	sStep;
	size		uiProps;
	uint8		uiTurn;
	ECityGround	eGround;
	bool		bWay;
	int32		aiProps[PR_Max];
	int32		iPavement;
	int32		iAlley;
	int32		iBlocked;
	int32		iAway;
	int32		iCrossing;
	int32		iStray;
	int32		iEnds;
	int32		iScooters;
	size		uiPlace;
	int32		i;
	int32		x;
	int32		y;

	cCity.Init();
	MakeCity(&cCity, 3, 256, 192);
	InitTestPaths(&cPaths, &cCity);
	memset(aiProps, 0, sizeof(aiProps));
	iPavement = 0;
	iAlley = 0;
	iBlocked = 0;
	iAway = 0;
	iCrossing = 0;
	iStray = 0;
	for (y = 0; y < 192; y++)
	{
		for (x = 0; x < 256; x++)
		{
			eGround = cCity.GetLayout()->GetGround(x, y);
			if (((eGround == CG_Pavement) || (eGround == CG_Alley)) && !cPaths.IsWalkable(x, y))
			{
				bWay = false;
				for (i = 0; i < CS_Max; i++)
				{
					sStep = GetSideStep((ECitySide)i);
					bWay = bWay || ((cCity.GetLayout()->GetGround(x + sStep.x, y + sStep.y) == eGround) && cPaths.IsWalkable(x + sStep.x, y + sStep.y));
				}
				iBlocked += bWay ? 0 : 1;
			}
			for (uiProps = cCity.GetGrid()->GetProps(x, y, &psProp); uiProps > 0; uiProps--, psProp++)
			{
				if (!IsBoxed(psProp->uiProp) || IsHung(psProp->uiProp) || (psProp->uiProp == PR_LampsAcross) || IsWire(psProp->uiProp))
				{
					aiProps[psProp->uiProp]++;
					continue;
				}
				uiTurn = psProp->uiPlace >> PROP_TURN_SHIFT;
				aiProps[psProp->uiProp]++;
				iPavement += (eGround == CG_Pavement) ? 1 : 0;
				iAlley += (eGround == CG_Alley) ? 1 : 0;
				if ((eGround != CG_Lot) && ((psProp->uiProp == PR_FoodStall) || (psProp->uiProp == PR_FishStall) || (psProp->uiProp == PR_PartsStall) || (psProp->uiProp == PR_DumplingBar) || (psProp->uiProp == PR_TeaCart) || (psProp->uiProp == PR_NoodleBar) || (psProp->uiProp == PR_VendingMachine) || (psProp->uiProp == PR_Shrine)))
				{
					iAway += ((uiTurn == CS_North) || (uiTurn == CS_West)) ? 0 : 1;
				}
				iCrossing += ((cCity.GetLayout()->GetCell(x, y)->uiMarks & LAYOUT_CROSSING) != 0) ? 1 : 0;
				if ((eGround == CG_Arterial) || (eGround == CG_Street))
				{
					if (cCity.GetGrid()->GetPropPlace(x, y, psProp).z < cCity.GetGrid()->GetGroundHeight(x, y) + 2 * PATTERN_SIZE)	//And not on a bridge over it.
					{
						iStray += ((eGround == CG_Street) && IsRoadWork(psProp->uiProp)) ? 0 : 1;
					}
				}
			}
		}
	}
	iScooters = 0;
	for (uiPlace = 0; uiPlace < cCity.GetGrid()->GetParking()->NumElements(); uiPlace++)
	{
		iScooters += (cCity.GetGrid()->GetParking()->Get(uiPlace)->uiKeptFor == VK_Scooter) ? 1 : 0;
	}
	gcLogger.Info2("The streets have ", IntToString(aiProps[PR_CableTrench]), " trenches and ", IntToString(aiProps[PR_LadderHole]), " holes dug in them, and ", IntToString(iScooters), " of their ", IntToString((int32)cCity.GetGrid()->GetParking()->NumElements()), " places to park are for scooters", NULL);
	AssertInt(0, iBlocked);
	AssertInt(0, iAway);
	AssertInt(0, iCrossing);
	AssertInt(0, iStray);
	AssertTrue(iPavement > 100);
	AssertTrue(iAlley > 30);
	AssertTrue(aiProps[PR_CableTrench] > 0);
	AssertTrue(aiProps[PR_RoadBarrier] > 0);
	AssertTrue(aiProps[PR_LadderHole] > 0);
	AssertInt(aiProps[PR_FoodStall], aiProps[PR_FoodStall + 1]);
	AssertInt(aiProps[PR_Substation], aiProps[PR_Substation + 3]);

	//Wires go all the way from a pole to the next, and each line of poles has two ends.
	AssertTrue(aiProps[PR_StreetWires] > 10);
	for (i = 1; i < 6; i++)
	{
		AssertInt(aiProps[PR_StreetWires], aiProps[PR_StreetWires + i]);
	}
	iEnds = aiProps[PR_WirePoleFirst] + aiProps[PR_WirePoleLast];
	AssertInt(0, iEnds % 2);
	AssertInt(aiProps[PR_StreetWires] + iEnds / 2, aiProps[PR_WirePole] + iEnds);

	//A fence goes all the way round.
	AssertTrue(aiProps[PR_WireFenceGate] > 0);
	AssertInt(aiProps[PR_WireFenceGate] * 4, aiProps[PR_WireFenceCorner]);
	AssertInt(aiProps[PR_WireFenceGate] * 7, aiProps[PR_WireFence]);
	cPaths.Kill();
	cCity.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestStreetFittings(void)
{
	BeginTests();

	TestPickStreetFitting();
	TestStreetsFitted();

	TestStatistics();
}
