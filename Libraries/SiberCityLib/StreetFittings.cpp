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
#include "CityChance.h"
#include "FootPaths.h"
#include "GroundFittings.h"
#include "LineBuilder.h"
#include "LinePlanner.h"
#include "PropBoxes.h"
#include "ServiceParking.h"
#include "TableRows.h"
#include "StreetFittings.h"
#include "CityUnits.h"


#define PAVEMENT_EVERY		5		//Game cells from one place that may have something to the next.
#define PASSING_ROOM		3		//Fine cells someone needs to walk past.
#define STOP_TRIES			13		//Game cells either way from where a stop would best be.
#define BOOTH_FAR			5		//Game cells past a station's stairs that its ticket booth may be.
#define STREET_TRIES		8
#define DIG_LENGTH			4		//Game cells: a barrier at each end of two of trench.
#define STOP_SIGN_FAR		4		//Game cells past a stop that its sign may be.
#define DIG_TRIES			16
#define POLE_EVERY			7		//Game cells: a pole, and the wires to the next.
#define POLE_FIRST			2		//Where nothing's by the kerb in any street.


//How many places in a hundred have something.
static const int32	gaiPavementChances[CD_Max] = {58, 82, 68, 50, 54, 38, 60};
static const int32	gaiAlleyChances[CD_Max] = {18, 34, 38, 26, 38, 34, 30};

//How many streets in a hundred have wires along them.
static const int32	gaiWireChances[CD_Max] = {10, 60, 80, 80, 85, 50, 95};


static const SStreetFitting	gasPavementFittings[] =
{
	//										Core	Shops	Flats	Houses	Workshops	Works	Slum
	{PR_FoodStall,			FB_Either,	{2,		10,		6,		2,		2,			0,		10}},
	{PR_FishStall,			FB_Either,	{0,		10,		5,		2,		0,			0,		0}},
	{PR_PartsStall,			FB_Either,	{2,		10,		3,		0,		6,			2,		8}},
	{PR_TeaCart,			FB_Either,	{8,		10,		10,		6,		6,			4,		8}},
	{PR_NoodleBar,			FB_Either,	{2,		9,		7,		2,		4,			0,		6}},
	{PR_DumplingBar,		FB_Either,	{4,		10,		7,		0,		4,			2,		8}},
	{PR_Newsstand,			FB_Either,	{10,	10,		8,		4,		0,			0,		0}},
	{PR_TaxiPost,			FB_Kerb,		{8,		6,		2,		2,		0,			0,		0}},
	{PR_PhoneBooth,			FB_Kerb,		{8,		8,		10,		10,		4,			2,		0}},
	{PR_VendingMachine,		FB_Either,	{14,	22,		20,		8,		10,			4,		0}},
	{PR_CashMachine,		FB_Either,	{14,	8,		4,		2,		0,			0,		0}},
	{PR_ExchangeCabinet,	FB_Either,	{6,		8,		10,		8,		10,			6,		4}},
	{PR_JunctionBox,		FB_Wall,		{8,		8,		14,		16,		18,			20,		10}},
	{PR_JunctionBox,		FB_Kerb,		{4,		4,		6,		8,		10,			12,		10}},
	{PR_Bollards,			FB_Kerb,		{16,	6,		2,		0,		8,			14,		0}},
	{PR_CameraPole,			FB_Kerb,		{16,	4,		4,		0,		4,			12,		0}},
	{PR_Loudspeakers,		FB_Kerb,		{4,		6,		8,		4,		8,			14,		0}},
	{PR_BagPile,			FB_Kerb,		{0,		8,		12,		8,		8,			2,		18}},
	{PR_CrateStack,			FB_Wall,		{0,		6,		0,		0,		10,			8,		12}},
	{PR_StreetPlaneLush,	FB_Kerb,		{16,	10,		16,		20,		4,			2,		0}},	//Each as it does there.
	{PR_StreetGinkgoLush,	FB_Kerb,		{12,	8,		8,		8,		2,			0,		0}},
	{PR_StreetCherryLush,	FB_Kerb,		{8,		10,		6,		12,		0,			0,		0}},
	{PR_BoxShrubLush,		FB_Either,	{12,	8,		6,		8,		0,			0,		0}},
	{PR_PlanterEmpty,		FB_Either,	{2,		4,		6,		2,		6,			6,		0}},
	{PR_DeliveryCart,		FB_Either,	{2,		8,		2,		0,		8,			4,		6}},
	{PR_StreetFan,			FB_Wall,		{4,		6,		2,		0,		6,			6,		0}},
	{PR_RoadSign,			FB_Kerb,		{12,	12,		12,		12,		12,			14,		8}},
	{PR_NamePost,			FB_Kerb,		{8,		8,		8,		8,		6,			6,		4}},
	{PR_NeonTotem,			FB_Kerb,		{26,	26,		12,		2,		4,			2,		0}},
	{PR_SandwichBoard,		FB_Kerb,		{3,		10,		4,		1,		2,			0,		0}},
	{PR_MapStand,			FB_Kerb,		{16,	12,		8,		3,		0,			0,		0}},
	{PR_NewsTicker,			FB_Kerb,		{9,	5,		1,		0,		0,			0,		0}},
	{PR_BuskerKit,			FB_Wall,		{3,		6,		1,		0,		0,			0,		0}},
	{PR_BarrelTable,		FB_Either,	{0,		6,		4,		1,		4,			2,		6}},
	{PR_CafeUmbrella,		FB_Kerb,		{5,		9,		4,		2,		0,			0,		0}},
	{PR_MarketUmbrella,		FB_Either,	{0,		4,		2,		0,		0,			0,		4}},
	{PR_Cones,				FB_Kerb,		{2,		2,		4,		4,		6,			8,		4}},
};


static const SStreetFitting	gasAlleyFittings[] =
{
	//										Core	Shops	Flats	Houses	Workshops	Works	Slum
	{PR_Skip,				FB_Wall,		{24,	20,		16,		14,		20,			22,		0}},
	{PR_CrateStack,			FB_Wall,		{12,	22,		6,		2,		18,			18,		14}},
	{PR_Pallets,			FB_Wall,		{6,		12,		2,		2,		18,			20,		14}},
	{PR_TarpShelter,		FB_Wall,		{4,		10,		18,		6,		10,			4,		14}},
	{PR_BagPile,			FB_Wall,		{16,	18,		20,		20,		10,			6,		20}},
	{PR_JunctionBox,		FB_Wall,		{16,	6,		8,		14,		8,			14,		12}},
	{PR_ExchangeCabinet,	FB_Either,	{14,	6,		6,		8,		6,			10,		0}},
	{PR_VendingMachine,		FB_Either,	{6,		8,		8,		0,		2,			0,		0}},
	{PR_TyreStack,			FB_Wall,		{0,		0,		4,		4,		12,			6,		10}},
	{PR_Shrine,				FB_Either,	{0,		4,		8,		8,		0,			0,		6}},
	{PR_AlleyMattress,		FB_Wall,		{4,		8,		12,		6,		8,			4,		6}},
	{PR_ShoppingTrolley,	FB_Wall,		{2,		8,		10,		6,		4,			2,		8}},
	{PR_DeliveryCart,		FB_Wall,		{4,		10,		2,		0,		8,			6,		0}},
	{PR_BarrelTable,		FB_Wall,		{0,		8,		6,		2,		4,			2,		12}},
	{PR_CableDrum,			FB_Wall,		{4,		2,		2,		2,		10,			14,		10}},
	{PR_StreetFan,			FB_Wall,		{6,		6,		4,		0,		6,			6,		4}},
	{PR_GasCylinders,		FB_Wall,		{2,		4,		2,		2,		10,			12,		12}},
	{PR_NeonTotem,			FB_Either,	{8,		12,		8,		0,		0,			0,		0}},
};


static_assert((CH_PavementPick + STREET_TRIES <= CH_PavementPickLow) && (CH_PavementPickLow + STREET_TRIES <= CH_PavementDesign), "Two of the tries for a pavement would be by the same chance.");


//////////////////////////////////////////////////////////////////////////
//
// All of these outlive it.  The ground has its heights and the buildings are up.
//
//////////////////////////////////////////////////////////////////////////
void CStreetFittings::Init(CCityLayout* pcLayout, CStreetBuilder* pcStreets, CBuildingBuilder* pcBuildings, CBusLines* pcBuses, CCityGrid* pcGrid, CCityTrees* pcTrees)
{
	mpcLayout = pcLayout;
	mpcStreets = pcStreets;
	mpcBuildings = pcBuildings;
	mpcPlan = pcBuildings->GetPlan();
	mpcBuses = pcBuses;
	mpcGrid = pcGrid;
	mpcTrees = pcTrees;
	mcPlacer.Init(pcGrid);
	mauiBays.Init();
	mauiBays.AddNum((size)pcLayout->GetWidth() * pcLayout->GetDepth());
	mauiBays.Zero();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CStreetFittings::Kill(void)
{
	mauiBays.Kill();
	mcPlacer.Kill();
	mpcTrees = NULL;
	mpcGrid = NULL;
	mpcBuses = NULL;
	mpcPlan = NULL;
	mpcBuildings = NULL;
	mpcStreets = NULL;
	mpcLayout = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// iChance may be anything from 0 up.  NULL if there's nothing for there.
//
//////////////////////////////////////////////////////////////////////////
const SStreetFitting* PickStreetFitting(const SStreetFitting* pasFittings, size uiFittings, ECityDistrict eDistrict, int32 iChance)
{
	size	ui;

	ui = PickWeighted(&pasFittings->aiWeights[eDistrict], sizeof(SStreetFitting), uiFittings, iChance);
	return (ui < uiFittings) ? &pasFittings[ui] : NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CStreetFittings::FitAll(COpenGround* pcOpen, CArrayTemplate<SParkingPlace>* pasBays)
{
	size	ui;
	int32	x;
	int32	y;

	for (ui = 0; ui < mpcLayout->GetRoads()->NumElements(); ui++)
	{
		if (mpcLayout->GetRoads()->Get(ui)->eKind == CG_Street)
		{
			DigUp(ui);
			StringWires(ui);
		}
	}
	PutScooterBays(pasBays);
	for (y = 0; y < mpcLayout->GetDepth(); y++)
	{
		for (x = 0; x < mpcLayout->GetWidth(); x++)
		{
			if (mpcLayout->GetGround(x, y) == CG_Pavement)
			{
				FitPavement(x, y, pcOpen);
			}
			else if (mpcLayout->GetGround(x, y) == CG_Alley)
			{
				FitAlley(x, y);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Beside the roads that buses go along, with a shelter wherever there's room for one.  Nothing's parked yet.
//
//////////////////////////////////////////////////////////////////////////
void CStreetFittings::PutStops(void)
{
	SInt32Vec2	sMiddle;
	size		uiRun;
	int32		i;

	for (uiRun = 0; uiRun < mpcBuses->NumRuns(); uiRun++)
	{
		for (i = 0; i < mpcBuses->NumStopsWanted(uiRun); i++)
		{
			sMiddle = mpcBuses->GetStopAlong(uiRun, i);
			if (!PutStopNear(uiRun, sMiddle, true))
			{
				PutStopNear(uiRun, sMiddle, false);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// And the station's sign.  By each platform's stairs, once what hangs on walls is up: a fire escape's ladder comes down where one might be.
//
//////////////////////////////////////////////////////////////////////////
void CStreetFittings::PutTicketBooths(void)
{
	size	ui;
	int32	i;

	for (ui = 0; ui < mpcLayout->GetStations()->NumElements(); ui++)
	{
		for (i = 0; i < 2; i++)
		{
			PutByPlatform(mpcLayout->GetStations()->Get(ui), i, PR_TicketBooth);
			PutByPlatform(mpcLayout->GetStations()->Get(ui), i, PR_StationNeon);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A ticket booth or a sign past the foot of a platform's stairs, in the half of the lane that they aren't in, so that there's a way by.  Its counter's
// to whoever comes to them from there, which is a side that's seen.  There's none where the lane has no room.
//
//////////////////////////////////////////////////////////////////////////
void CStreetFittings::PutByPlatform(SLayoutStation* psStation, int32 iSide, uint16 uiProp)
{
	SInt32Vec2	sCell;
	SInt32Vec2	sBeside;
	SInt32Vec2	sBefore;
	bool		bAlongX;
	int32		iWidth;
	int32		iAlong;

	bAlongX = mpcLayout->GetLines()->Get(psStation->uiLine)->bAlongX;
	iWidth = gasLineKinds[LK_Railway].iWidth;
	for (iAlong = PLATFORM_LENGTH + STATION_STAIRS + 1; iAlong <= PLATFORM_LENGTH + STATION_STAIRS + BOOTH_FAR; iAlong++)
	{
		sCell = GetCellAlong(&psStation->cRect, bAlongX, iAlong, (iSide == 0) ? 0 : iWidth - 1);
		sBeside = GetCellAlong(&psStation->cRect, bAlongX, iAlong, (iSide == 0) ? 1 : iWidth - 2);
		sBefore = GetCellAlong(&psStation->cRect, bAlongX, iAlong + 1, (iSide == 0) ? 0 : iWidth - 1);
		if (IsBoothPlace(sCell.x, sCell.y, uiProp) && IsWayPast(sBeside.x, sBeside.y) && IsWayPast(sBefore.x, sBefore.y) && !IsByDoor(sCell.x, sCell.y) &&
			mcPlacer.PutOnGround(sCell.x, sCell.y, uiProp, (uint8)GetSideOn(bAlongX, true)))
		{
			return;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Nothing's there that's lower than it is high.
//
//////////////////////////////////////////////////////////////////////////
bool CStreetFittings::IsBoothPlace(int32 x, int32 y, uint16 uiProp)
{
	SCityProp*	psProp;
	size		uiProps;

	if (!IsWayPast(x, y) || IsBeforeStairs(x, y) || mpcBuses->IsAtStop(SInt32Vec2(x, y)) || IsBeforeServiceVehicle(mpcLayout, mpcGrid, x, y))
	{
		return false;
	}
	for (uiProps = mpcGrid->GetProps(x, y, &psProp); uiProps > 0; uiProps--)
	{
		if (mpcGrid->GetPropPlace(x, y, psProp).z < mpcGrid->GetGroundHeight(x, y) + PROP_FOOT + mpcGrid->GetPropTable()->Get(uiProp)->iHeight)
		{
			return false;
		}
		psProp++;
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// On level ground that people walk on, with nothing in the middle of it that they'd bump into.
//
//////////////////////////////////////////////////////////////////////////
bool CStreetFittings::IsWayPast(int32 x, int32 y)
{
	int32	iX;
	int32	iY;

	if (!mpcLayout->IsInside(x, y) || ((mpcLayout->GetGround(x, y) != CG_Alley) && (mpcLayout->GetGround(x, y) != CG_Pavement)) || (mpcGrid->GetSlope(x, y) != SLOPE_FLAT))
	{
		return false;
	}
	for (iY = PASSING_ROOM - 1; iY < PATTERN_SIZE - PASSING_ROOM + 1; iY++)
	{
		for (iX = PASSING_ROOM - 1; iX < PATTERN_SIZE - PASSING_ROOM + 1; iX++)
		{
			if (mpcGrid->HasSolid(x * PATTERN_SIZE + iX, y * PATTERN_SIZE + iY, mpcGrid->GetGroundHeight(x, y) + PROP_FOOT + 1, PERSON_HEIGHT - 1))
			{
				return false;
			}
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether there's a way into a building on any side of it.
//
//////////////////////////////////////////////////////////////////////////
bool CStreetFittings::IsByDoor(int32 x, int32 y)
{
	SBuildingFeatures	sFeatures;
	SInt32Vec2			sBeside;
	int32				iSide;

	for (iSide = 0; iSide < CS_Max; iSide++)
	{
		sBeside = GetBeside(x, y, (ECitySide)iSide);
		if (!mpcLayout->IsInside(sBeside.x, sBeside.y) || (mpcLayout->GetGround(sBeside.x, sBeside.y) != CG_Lot))
		{
			continue;
		}
		if (!mpcPlan->IsBuilt(sBeside.x, sBeside.y, 0))
		{
			if (mpcPlan->IsWay(sBeside.x, sBeside.y))
			{
				return true;
			}
			continue;
		}
		mpcBuildings->GetFeatures(sBeside.x, sBeside.y, 0, &sFeatures);
		if ((sFeatures.uiSide == GetOppositeSide((ECitySide)iSide)) && (IsDoorOpening(sFeatures.uiOpening) || (sFeatures.uiOpening == WO_Shutter)))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// By the kerb on the left of a road, as near as can be to a place in the middle of it.
//
//////////////////////////////////////////////////////////////////////////
bool CStreetFittings::PutStopNear(size uiRun, SInt32Vec2 sMiddle, bool bShelter)
{
	SInt32Vec2	sStep;
	SInt32Vec2	sLeft;
	SInt32Vec2	sCell;
	ECitySide	eSide;
	int32		iAlong;
	int32		i;

	eSide = (ECitySide)mpcBuses->GetRun(uiRun)->uiSide;
	sStep = GetSideStep(eSide);
	sLeft = GetSideStep(GetSideBefore(eSide));
	for (i = 0; i <= 2 * STOP_TRIES; i++)
	{
		iAlong = ((i % 2 == 0) ? 1 : -1) * ((i + 1) / 2);
		sCell.Init(sMiddle.x + iAlong * sStep.x, sMiddle.y + iAlong * sStep.y);
		while (mpcLayout->IsInside(sCell.x, sCell.y) && (mpcLayout->GetGround(sCell.x, sCell.y) <= CG_Street))
		{
			sCell.Init(sCell.x + sLeft.x, sCell.y + sLeft.y);
		}
		if (CanStopAt(sCell, eSide) && (!bShelter || PutShelter(sCell, eSide)))
		{
			mpcBuses->AddStop(uiRun, sCell);
			PutStopSign(sCell, eSide);
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a bus that goes that way can stand with its front door at a game cell of the pavement, clear of crossings,
// and people can get on and off.
//
//////////////////////////////////////////////////////////////////////////
bool CStreetFittings::CanStopAt(SInt32Vec2 sCell, ECitySide eSide)
{
	SStreetFeatures	sFeatures;
	SInt32Vec2		sStep;
	SInt32Vec2		sKerb;
	SInt32Vec2		sRoad;
	ECitySide		eKerb;
	int32			i;

	eKerb = GetSideAfter(eSide);
	sStep = GetSideStep(eSide);
	sKerb = GetSideStep(eKerb);
	for (i = -STOP_AHEAD; i <= STOP_BUS_LONG; i++)
	{
		sRoad.Init(sCell.x - i * sStep.x + sKerb.x, sCell.y - i * sStep.y + sKerb.y);
		if (!IsEmpty(sRoad.x, sRoad.y) || (mpcLayout->GetGround(sRoad.x, sRoad.y) > CG_Street))
		{
			return false;
		}
		mpcStreets->GetFeatures(sRoad.x, sRoad.y, &sFeatures);
		if (sFeatures.uiLine == SL_Crossing)
		{
			return false;
		}
		if (i <= 0)
		{
			mpcStreets->GetFeatures(sCell.x - i * sStep.x, sCell.y - i * sStep.y, &sFeatures);
			if (!IsEmpty(sCell.x - i * sStep.x, sCell.y - i * sStep.y) || (sFeatures.uiGround != CG_Pavement) || (sFeatures.uiKerbs != (1 << eKerb)) || (sFeatures.uiCorners != 0))
			{
				return false;
			}
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// By the kerb, a little way past where the bus's front door is.
//
//////////////////////////////////////////////////////////////////////////
void CStreetFittings::PutStopSign(SInt32Vec2 sCell, ECitySide eSide)
{
	SInt32Vec2	sStep;
	int32		i;

	sStep = GetSideStep(eSide);
	for (i = STOP_AHEAD + 1; i <= STOP_AHEAD + STOP_SIGN_FAR; i++)
	{
		if (PutOnPavement(sCell.x + i * sStep.x, sCell.y + i * sStep.y, GetSideAfter(eSide), PR_BusStopNeon))
		{
			return;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Behind where people get on, whichever way about lets its front be seen if there's room for it so.
//
//////////////////////////////////////////////////////////////////////////
bool CStreetFittings::PutShelter(SInt32Vec2 sCell, ECitySide eSide)
{
	SInt32Vec2		sStep;
	SInt32Vec2		sLeft;
	SInt32Vec2		sPlace;
	ECitySide		eKerb;
	int32			iInland;
	int32			iPass;
	int32			iBack;
	uint16			uiProp;
	bool			bWall;

	uiProp = GetPropDesign(PR_BusShelter, GetChance(mpcLayout->GetCell(sCell.x, sCell.y)->uiRoad, 0, CH_ShelterDesign));
	eKerb = GetSideAfter(eSide);
	sStep = GetSideStep(eSide);
	sLeft = GetSideStep(GetOppositeSide(eKerb));
	iInland = mpcStreets->GetPavementDepth(sCell.x, sCell.y, eKerb);
	for (iPass = 0; iPass < 2; iPass++)
	{
		//Its place is its north west game cell's, and it's two long.
		bWall = (iPass == 0) == IsSeenSide(eKerb);
		iBack = ((sStep.x > 0) || (sStep.y > 0)) ? 2 : 1;
		sPlace.Init(sCell.x - iBack * sStep.x + (bWall ? iInland * sLeft.x : 0), sCell.y - iBack * sStep.y + (bWall ? iInland * sLeft.y : 0));
		if (PutOnPavement(sPlace.x, sPlace.y, bWall ? GetOppositeSide(eKerb) : eKerb, uiProp))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// By a kerb, or on a wide pavement by the wall at the back of it.  What
// doesn't fit where it's tried is given up for another.
//
//////////////////////////////////////////////////////////////////////////
void CStreetFittings::FitPavement(int32 x, int32 y, COpenGround* pcOpen)
{
	const SStreetFitting*	psFitting;
	SInt32Vec2				sStep;
	ECityDistrict			eDistrict;
	ECitySide				eKerb;
	int32					iAlong;
	int32					iInland;
	uint16					uiProp;
	int32					iDesign;
	int32					iFiner;
	bool					bWall;
	int32					i;

	eKerb = GetOnlyKerb(x, y);
	if (eKerb == CS_Max)
	{
		return;
	}
	iAlong = !IsAlongX(eKerb) ? x : y;
	if ((iAlong + GetChance(iAlong / PAVEMENT_EVERY, x + y - iAlong, CH_PavementPlace) % 3) % PAVEMENT_EVERY != 0)
	{
		return;
	}

	sStep = GetSideStep(GetOppositeSide(eKerb));
	iInland = mpcStreets->GetPavementDepth(x, y, eKerb);
	eDistrict = mpcStreets->GetDistrictBehind(x, y, eKerb);
	if (GetChance(x, y, CH_Pavement) >= gaiPavementChances[eDistrict])
	{
		return;
	}
	for (i = 0; i < STREET_TRIES; i++)
	{
		psFitting = PickStreetFitting(gasPavementFittings, NUM_ROWS(gasPavementFittings), eDistrict, GetChance(x, y, CH_PavementPick + i) * 100 + GetChance(x, y, CH_PavementPickLow + i));
		if (psFitting == NULL)
		{
			return;
		}
		iDesign = GetChance(x, y, CH_PavementDesign);
		iFiner = iDesign * 100 + GetChance(x, y, CH_PlaceStreetTree);
		uiProp = GetPropDesign(GetStreetTree(mpcTrees->PickStreet(psFitting->uiProp, (uint32)iFiner), pcOpen->GetHealth(x, y)), iDesign);
		bWall = (psFitting->eBack == FB_Wall) || ((psFitting->eBack == FB_Either) && IsSeenSide(eKerb));
		if (bWall ? PutOnPavement(x + iInland * sStep.x, y + iInland * sStep.y, GetOppositeSide(eKerb), uiProp) : PutOnPavement(x, y, eKerb, uiProp))
		{
			return;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// With its back to that side, and to the next cell along too if it's that
// long.  False if there's no room, or none is left to walk by.
//
//////////////////////////////////////////////////////////////////////////
bool CStreetFittings::PutOnPavement(int32 x, int32 y, ECitySide eBack, uint16 uiProp)
{
	SStreetFeatures	sFeatures;
	SInt32Vec2		sSize;
	SInt32Vec2		sBack;
	SInt32Vec2		sDeep;
	uint16			uiHolder;
	int32			iDeep;
	int32			iX;
	int32			iY;

	sSize = GetThingSize(uiProp, (uint8)eBack);
	sBack = GetSideStep(eBack);
	sDeep = mpcGrid->GetPropTable()->Get(uiProp)->asSizes[eBack];
	iDeep = (sBack.x != 0) ? sDeep.x : sDeep.y;
	uiHolder = GetPlantHolder(uiProp);
	if (uiHolder != PR_Max)
	{
		sDeep = mpcGrid->GetPropTable()->Get(uiHolder)->asSizes[eBack];
		iDeep = Greater(iDeep, (sBack.x != 0) ? sDeep.x : sDeep.y);
	}
	for (iY = y; iY < y + sSize.y; iY++)
	{
		for (iX = x; iX < x + sSize.x; iX++)
		{
			mpcStreets->GetFeatures(iX, iY, &sFeatures);
			if (!IsFree(iX, iY) || (sFeatures.uiGround != CG_Pavement) || (sFeatures.uiDropped != 0) || (sFeatures.uiCorners != 0) || (mpcGrid->GetGroundHeight(iX, iY) != mpcGrid->GetGroundHeight(x, y)))
			{
				return false;
			}
			if ((mpcLayout->GetGround(iX + sBack.x, iY + sBack.y) == CG_Lot) && !IsPlainWall(iX + sBack.x, iY + sBack.y, GetOppositeSide(eBack)))
			{
				return false;
			}
			if ((iDeep > PATTERN_SIZE - PASSING_ROOM) && (!IsFree(iX - sBack.x, iY - sBack.y) || (mpcLayout->GetGround(iX - sBack.x, iY - sBack.y) != CG_Pavement)))
			{
				return false;
			}
		}
	}
	return mcPlacer.PutPlanted(x, y, uiProp, (uint8)eBack);
}


//////////////////////////////////////////////////////////////////////////
//
// On level ground with nothing on it, whatever wires are over it, and where no bus stops and nobody comes down from a train.
//
//////////////////////////////////////////////////////////////////////////
bool CStreetFittings::IsFree(int32 x, int32 y)
{
	return mpcLayout->IsInside(x, y) && (mpcGrid->GetSlope(x, y) == SLOPE_FLAT) && IsEmpty(x, y) && !IsBeforeStairs(x, y) && !mpcBuildings->IsByGate(x, y);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether it's next to the stairs of a station.
//
//////////////////////////////////////////////////////////////////////////
bool CStreetFittings::IsBeforeStairs(int32 x, int32 y)
{
	SInt32Vec2	sBeside;
	int32		iSide;

	for (iSide = 0; iSide < CS_Max; iSide++)
	{
		sBeside = GetBeside(x, y, (ECitySide)iSide);
		if (IsStationStairs(mpcLayout, sBeside.x, sBeside.y))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Nothing's on it, whatever its slope.
//
//////////////////////////////////////////////////////////////////////////
bool CStreetFittings::IsEmpty(int32 x, int32 y)
{
	SCityProp*	psProp;
	size		uiProps;

	if (!mpcLayout->IsInside(x, y) || mpcBuses->IsAtStop(SInt32Vec2(x, y)) || IsInBay(x, y) || IsBeforeServiceVehicle(mpcLayout, mpcGrid, x, y))
	{
		return false;
	}
	for (uiProps = mpcGrid->GetProps(x, y, &psProp); uiProps > 0; uiProps--)
	{
		if (!IsWire(psProp->uiProp))
		{
			return false;
		}
		psProp++;
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the cell of a lot has no way in on that side and no shop's window.
//
//////////////////////////////////////////////////////////////////////////
bool CStreetFittings::IsPlainWall(int32 x, int32 y, ECitySide eSide)
{
	SBuildingFeatures	sFeatures;

	if (!mpcPlan->IsBuilt(x, y, 0))
	{
		return !mpcPlan->IsWay(x, y);
	}
	mpcBuildings->GetFeatures(x, y, 0, &sFeatures);
	return (sFeatures.uiOpening == WO_Window) || (sFeatures.uiSide != eSide);
}


//////////////////////////////////////////////////////////////////////////
//
// Against its walls, one side at a time.  There's nothing across from it,
// straight or aslant, so the alley can still be walked along.
//
//////////////////////////////////////////////////////////////////////////
void CStreetFittings::FitAlley(int32 x, int32 y)
{
	const SStreetFitting*	psFitting;
	SStreetFeatures			sFeatures;
	SInt32Vec2				sStep;
	ECityDistrict			eDistrict;
	ECitySide				eWall;

	mpcStreets->GetFeatures(x, y, &sFeatures);
	eWall = GetOppositeSide((ECitySide)sFeatures.uiLineSide);
	sStep = GetSideStep(eWall);
	if ((sFeatures.uiGround != CG_Alley) || (mpcLayout->GetGround(x + sStep.x, y + sStep.y) != CG_Lot) || (mpcLayout->GetGround(x - sStep.x, y - sStep.y) != CG_Alley))
	{
		return;
	}
	eDistrict = mpcLayout->GetDistrictAt(x + sStep.x, y + sStep.y, CD_LightHousing);
	if ((GetChance(x, y, CH_Alley) >= gaiAlleyChances[eDistrict]) || !IsFree(x, y) || !IsFree(x - sStep.x, y - sStep.y) ||
		!IsFree(x - sStep.x + sStep.y, y - sStep.y + sStep.x) || !IsFree(x - sStep.x - sStep.y, y - sStep.y - sStep.x) || !IsPlainWall(x + sStep.x, y + sStep.y, GetOppositeSide(eWall)))
	{
		return;
	}
	psFitting = PickStreetFitting(gasAlleyFittings, NUM_ROWS(gasAlleyFittings), eDistrict, GetChance(x, y, CH_AlleyPick) * 100 + GetChance(x, y, CH_AlleyPickLow));
	if ((psFitting != NULL) && ((psFitting->eBack != FB_Either) || !IsSeenSide(eWall)))
	{
		mcPlacer.PutOnGround(x, y, GetPropDesign(psFitting->uiProp, GetChance(x, y, CH_AlleyDesign)), (uint8)eWall);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Along one side of a street, more often the one that's seen, wherever a pole
// and the next and all that's between them have room.
//
//////////////////////////////////////////////////////////////////////////
void CStreetFittings::StringWires(size uiRoad)
{
	SLayoutRoad*	psRoad;
	SInt32Vec2		sPlace;
	ECitySide		eKerb;
	int32			iLength;
	int32			iAcross;
	int32			iAlong;
	int32			iPass;
	bool			bFar;

	psRoad = mpcLayout->GetRoads()->Get(uiRoad);
	bFar = GetChance((int32)uiRoad, 0, CH_WiresFar) < 75;
	iLength = GetLength(&psRoad->cRect, psRoad->bAlongX);
	iAcross = bFar ? 0 : gasRoadKinds[psRoad->eKind].iWidth - 1;
	eKerb = GetSideOver(psRoad->bAlongX, bFar);

	//The lots beside the middle of it say what kind of street it is.
	sPlace = GetCellAlong(&psRoad->cRect, psRoad->bAlongX, iLength / 2, iAcross);
	if (GetChance((int32)uiRoad, 0, CH_Wires) >= gaiWireChances[mpcLayout->GetDistrictAt(sPlace.x - GetSideStep(eKerb).x, sPlace.y - GetSideStep(eKerb).y, CD_LightHousing)])
	{
		return;
	}
	for (iPass = 0; iPass < 2; iPass++)
	{
		for (iAlong = 0; iAlong < iLength; iAlong++)
		{
			sPlace = GetCellAlong(&psRoad->cRect, psRoad->bAlongX, iAlong, iAcross);
			if (((psRoad->bAlongX ? sPlace.x : sPlace.y) + eKerb * 5) % POLE_EVERY != POLE_FIRST)
			{
				continue;
			}
			if (iPass == 1)
			{
				PutPole(sPlace.x, sPlace.y, eKerb);
			}
			else if (iAlong < iLength - POLE_EVERY)
			{
				StringAt(sPlace.x, sPlace.y, eKerb);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// From where there's to be a pole to where the next is, if both can be there
// and the ground is level all the way.
//
//////////////////////////////////////////////////////////////////////////
void CStreetFittings::StringAt(int32 x, int32 y, ECitySide eKerb)
{
	SStreetFeatures	sFeatures;
	SInt32Vec2		sStep;
	int32			iHeight;
	int32			i;

	sStep = GetSideAlong(eKerb);
	iHeight = mpcGrid->GetGroundHeight(x, y) + PROP_FOOT;
	for (i = 0; i <= POLE_EVERY; i++)
	{
		if ((mpcLayout->GetGround(x + i * sStep.x, y + i * sStep.y) != CG_Pavement) || ((mpcLayout->GetCell(x + i * sStep.x, y + i * sStep.y)->uiMarks & LAYOUT_CROSSING) != 0) ||
			(mpcGrid->GetSlope(x + i * sStep.x, y + i * sStep.y) != SLOPE_FLAT) || (mpcGrid->GetGroundHeight(x + i * sStep.x, y + i * sStep.y) != iHeight - PROP_FOOT))
		{
			return;
		}
		if (i % POLE_EVERY == 0)
		{
			mpcStreets->GetFeatures(x + i * sStep.x, y + i * sStep.y, &sFeatures);
			if ((sFeatures.uiKerbs != (1 << eKerb)) || (sFeatures.uiDropped != 0) || (sFeatures.uiCorners != 0) || mpcBuses->IsAtStop(SInt32Vec2(x + i * sStep.x, y + i * sStep.y)) ||
				IsBeforeServiceVehicle(mpcLayout, mpcGrid, x + i * sStep.x, y + i * sStep.y) ||
				!mcPlacer.CanPut(x + i * sStep.x, y + i * sStep.y, iHeight, PR_WirePole, (uint8)eKerb))
			{
				return;
			}
		}
	}
	mcPlacer.PutThing(x + sStep.x, y + sStep.y, iHeight, PR_StreetWires, (uint8)eKerb);
}


//////////////////////////////////////////////////////////////////////////
//
// Where there are wires, on one side of it or both.
//
//////////////////////////////////////////////////////////////////////////
void CStreetFittings::PutPole(int32 x, int32 y, ECitySide eKerb)
{
	SInt32Vec2	sStep;
	uint16		uiProp;
	bool		bBefore;
	bool		bAfter;

	sStep = GetSideAlong(eKerb);
	bBefore = HasWire(x - sStep.x, y - sStep.y);
	bAfter = HasWire(x + sStep.x, y + sStep.y);
	if (!bBefore && !bAfter)
	{
		return;
	}
	uiProp = PR_WirePole;
	if (!bBefore || !bAfter)
	{
		//Turned half round, its wires go the other way.
		uiProp = (bAfter == ((eKerb == CS_North) || (eKerb == CS_East))) ? PR_WirePoleFirst : PR_WirePoleLast;
	}
	mcPlacer.Put(x, y, mpcGrid->GetGroundHeight(x, y) + PROP_FOOT, uiProp, (uint8)eKerb);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CStreetFittings::HasWire(int32 x, int32 y)
{
	SCityProp*	psProp;
	size		uiProps;

	psProp = NULL;
	for (uiProps = mpcLayout->IsInside(x, y) ? mpcGrid->GetProps(x, y, &psProp) : 0; uiProps > 0; uiProps--)
	{
		if (IsWire(psProp->uiProp))
		{
			return true;
		}
		psProp++;
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Now and then a hole beside a kerb, where vehicles would have parked.
//
//////////////////////////////////////////////////////////////////////////
void CStreetFittings::DigUp(size uiRoad)
{
	SLayoutRoad*	psRoad;
	ECitySide		eKerb;
	int32			iLength;
	int32			i;

	psRoad = mpcLayout->GetRoads()->Get(uiRoad);
	iLength = GetLength(&psRoad->cRect, psRoad->bAlongX) - DIG_LENGTH;
	if ((iLength <= 0) || (GetChance((int32)uiRoad, 0, CH_DugUp) >= 60))
	{
		return;
	}
	for (i = 0; i < DIG_TRIES; i++)
	{
		eKerb = (GetChance((int32)uiRoad, i, CH_DugUpSide) < 50) ? GetSideOver(psRoad->bAlongX, false) : GetSideOver(psRoad->bAlongX, true);
		if (DigAt(psRoad, (GetChance((int32)uiRoad, i, CH_DugUpPlace) * 100 + GetChance((int32)uiRoad, i, CH_DugUpPlaceLow)) % iLength, eKerb))
		{
			return;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CStreetFittings::DigAt(SLayoutRoad* psRoad, int32 iAlong, ECitySide eKerb)
{
	static const uint16	aauiWorks[][DIG_LENGTH] =
	{
		{PR_RoadBarrier,	PR_CableTrench,		PR_CableTrench,		PR_RoadBarrier},
		{PR_RoadBarrier,	PR_LadderHole,		PR_TrestleLamp,		PR_Cones},
		{PR_Cones,			PR_CementMixer,		PR_CableTrench,		PR_RoadBarrier},
		{PR_RoadBarrier,	PR_LadderHole,		PR_SitePump,		PR_RoadBarrier},
		{PR_Cones,			PR_CableDrum,		PR_CableTrench,		PR_RoadBarrier},
		{PR_RoadBarrier,	PR_CableTrench,		PR_LightMast,		PR_Cones},
	};
	const uint16*		puiWorks;
	SInt32Vec2			asPlaces[DIG_LENGTH];
	uint8				uiTurn;
	int32				iAcross;
	int32				iFirst;
	int32				i;

	iFirst = gasRoadKinds[psRoad->eKind].iPavement;
	iAcross = !IsSeenSide(eKerb) ? iFirst : gasRoadKinds[psRoad->eKind].iWidth - 1 - iFirst;
	for (i = 0; i < DIG_LENGTH; i++)
	{
		asPlaces[i] = GetCellAlong(&psRoad->cRect, psRoad->bAlongX, iAlong + i, iAcross);
		if (!mpcStreets->IsParking(asPlaces[i].x, asPlaces[i].y, eKerb) || !IsFree(asPlaces[i].x, asPlaces[i].y) || (mpcGrid->GetGroundHeight(asPlaces[i].x, asPlaces[i].y) != mpcGrid->GetGroundHeight(asPlaces[0].x, asPlaces[0].y)))
		{
			return false;
		}
	}
	uiTurn = GetSideOn(psRoad->bAlongX, true);
	puiWorks = aauiWorks[GetChance(asPlaces[0].x, asPlaces[0].y, CH_DugUpWorks) % NUM_ROWS(aauiWorks)];
	for (i = 0; i < DIG_LENGTH; i++)
	{
		mcPlacer.Put(asPlaces[i].x, asPlaces[i].y, mpcGrid->GetGroundHeight(asPlaces[i].x, asPlaces[i].y) + ROAD_SURFACE_Z + 1, puiWorks[i], uiTurn);
	}
	return true;
}

