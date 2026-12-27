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
#include "GroundFittings.h"
#include "StreetFittings.h"


#define STREET_CHANCES		1200	//Added to what's asked of a place, so that no answer is the same as another's.
#define PAVEMENT_EVERY		5		//Game cells from one place that may have something to the next.
#define PASSING_ROOM		3		//Fine cells someone needs to walk past.
#define STOP_TRIES			13		//Game cells either way from where a stop would best be.
#define STOP_BUS_LONG		3
#define STREET_TRIES		8
#define DIG_LENGTH			4		//Game cells: a barrier at each end of two of trench.
#define DIG_TRIES			16
#define POLE_EVERY			7		//Game cells: a pole, and the wires to the next.
#define POLE_FIRST			2		//Where nothing's by the kerb in any street.


//How many places in a hundred have something.
static const int32	gaiPavementChances[CD_Max] = {58, 82, 68, 50, 54, 38};
static const int32	gaiAlleyChances[CD_Max] = {18, 34, 38, 26, 38, 34};

//How many streets in a hundred have wires along them.
static const int32	gaiWireChances[CD_Max] = {10, 60, 80, 80, 85, 50};


static const SStreetFitting	gasPavementFittings[] =
{
	//										Core	Shops	Flats	Houses	Workshops	Works
	{PR_FoodStall,			FB_Either,	{2,		10,		6,		2,		2,			0}},
	{PR_FishStall,			FB_Either,	{0,		10,		5,		2,		0,			0}},
	{PR_PartsStall,			FB_Either,	{2,		10,		3,		0,		6,			2}},
	{PR_TeaCart,			FB_Either,	{8,		10,		10,		6,		6,			4}},
	{PR_NoodleBar,			FB_Either,	{2,		9,		7,		2,		4,			0}},
	{PR_DumplingBar,		FB_Either,	{4,		10,		7,		0,		4,			2}},
	{PR_Newsstand,			FB_Either,	{10,	10,		8,		4,		0,			0}},
	{PR_TaxiPost,			FB_Kerb,		{8,		6,		2,		2,		0,			0}},
	{PR_PhoneBooth,			FB_Kerb,		{8,		8,		10,		10,		4,			2}},
	{PR_VendingMachine,		FB_Either,	{14,	22,		20,		8,		10,			4}},
	{PR_CashMachine,		FB_Either,	{14,	8,		4,		2,		0,			0}},
	{PR_ExchangeCabinet,	FB_Either,	{6,		8,		10,		8,		10,			6}},
	{PR_JunctionBox,		FB_Wall,		{8,		8,		14,		16,		18,			20}},
	{PR_JunctionBox,		FB_Kerb,		{4,		4,		6,		8,		10,			12}},
	{PR_Bollards,			FB_Kerb,		{16,	6,		2,		0,		8,			14}},
	{PR_CameraPole,			FB_Kerb,		{16,	4,		4,		0,		4,			12}},
	{PR_Loudspeakers,		FB_Kerb,		{4,		6,		8,		4,		8,			14}},
	{PR_BagPile,			FB_Kerb,		{0,		8,		12,		8,		8,			2}},
	{PR_Bicycles,			FB_Kerb,		{0,		6,		12,		12,		2,			0}},
	{PR_CrateStack,			FB_Wall,		{0,		6,		0,		0,		10,			8}},
	{PR_StreetPlaneLush,	FB_Kerb,		{16,	10,		16,		20,		4,			2}},	//Each as it does there.
	{PR_StreetGinkgoLush,	FB_Kerb,		{12,	8,		8,		8,		2,			0}},
	{PR_StreetCherryLush,	FB_Kerb,		{8,		10,		6,		12,		0,			0}},
	{PR_PlanterShrub,		FB_Either,	{12,	8,		6,		8,		0,			0}},
	{PR_PlanterEmpty,		FB_Either,	{2,		4,		6,		2,		6,			6}},
	{PR_Motorbike,			FB_Kerb,		{8,		12,		14,		12,		10,			6}},
	{PR_Moped,				FB_Kerb,		{6,		10,		12,		12,		4,			2}},
	{PR_CargoTrike,			FB_Kerb,		{0,		6,		4,		2,		6,			2}},
	{PR_DeliveryCart,		FB_Either,	{2,		8,		2,		0,		8,			4}},
	{PR_StreetFan,			FB_Wall,		{4,		6,		2,		0,		6,			6}},
	{PR_RoadSign,			FB_Kerb,		{12,	12,		12,		12,		12,			14}},
	{PR_NamePost,			FB_Kerb,		{8,		8,		8,		8,		6,			6}},
	{PR_NeonTotem,			FB_Kerb,		{16,	18,		8,		2,		4,			2}},
	{PR_SandwichBoard,		FB_Kerb,		{4,		14,		6,		2,		2,			0}},
	{PR_MapStand,			FB_Kerb,		{8,		6,		4,		2,		0,			0}},
	{PR_NewsTicker,			FB_Kerb,		{12,	8,		2,		0,		0,			0}},
	{PR_BuskerKit,			FB_Wall,		{4,		8,		2,		0,		0,			0}},
	{PR_BarrelTable,		FB_Either,	{0,		10,		6,		2,		4,			2}},
	{PR_Cones,				FB_Kerb,		{2,		2,		4,		4,		6,			8}},
	{PR_SubwayEntrance,		FB_Kerb,		{90,	60,		40,		12,		0,			10}},
	{PR_BasementSteps,		FB_Wall,		{6,		10,		10,		4,		6,			0}},
};


static const SStreetFitting	gasAlleyFittings[] =
{
	//										Core	Shops	Flats	Houses	Workshops	Works
	{PR_Skip,				FB_Wall,		{24,	20,		16,		14,		20,			22}},
	{PR_CrateStack,			FB_Wall,		{12,	22,		6,		2,		18,			18}},
	{PR_Pallets,			FB_Wall,		{6,		12,		2,		2,		18,			20}},
	{PR_Bicycles,			FB_Wall,		{0,		6,		16,		22,		2,			0}},
	{PR_TarpShelter,		FB_Wall,		{4,		10,		18,		6,		10,			4}},
	{PR_BagPile,			FB_Wall,		{16,	18,		20,		20,		10,			6}},
	{PR_JunctionBox,		FB_Wall,		{16,	6,		8,		14,		8,			14}},
	{PR_ExchangeCabinet,	FB_Either,	{14,	6,		6,		8,		6,			10}},
	{PR_VendingMachine,		FB_Either,	{6,		8,		8,		0,		2,			0}},
	{PR_TyreStack,			FB_Wall,		{0,		0,		4,		4,		12,			6}},
	{PR_Shrine,				FB_Either,	{0,		4,		8,		8,		0,			0}},
	{PR_BasementSteps,		FB_Wall,		{8,		14,		12,		6,		8,			4}},
	{PR_AlleyMattress,		FB_Wall,		{4,		8,		12,		6,		8,			4}},
	{PR_ShoppingTrolley,	FB_Wall,		{2,		8,		10,		6,		4,			2}},
	{PR_Motorbike,			FB_Wall,		{2,		6,		10,		8,		8,			4}},
	{PR_DeliveryCart,		FB_Wall,		{4,		10,		2,		0,		8,			6}},
	{PR_BarrelTable,		FB_Wall,		{0,		8,		6,		2,		4,			2}},
	{PR_CableDrum,			FB_Wall,		{4,		2,		2,		2,		10,			14}},
	{PR_StreetFan,			FB_Wall,		{6,		6,		4,		0,		6,			6}},
	{PR_GasCylinders,		FB_Wall,		{2,		4,		2,		2,		10,			12}},
	{PR_NeonTotem,			FB_Either,	{4,		8,		4,		0,		0,			0}},
};


//////////////////////////////////////////////////////////////////////////
//
// All of these outlive it.  The ground has its heights and the buildings are up.
//
//////////////////////////////////////////////////////////////////////////
void CStreetFittings::Init(CCityLayout* pcLayout, CStreetBuilder* pcStreets, CBuildingBuilder* pcBuildings, CBusLines* pcBuses, CCityGrid* pcGrid)
{
	mpcLayout = pcLayout;
	mpcStreets = pcStreets;
	mpcBuildings = pcBuildings;
	mpcBuses = pcBuses;
	mpcGrid = pcGrid;
	mcPlacer.Init(pcGrid);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CStreetFittings::Kill(void)
{
	mcPlacer.Kill();
	mpcGrid = NULL;
	mpcBuses = NULL;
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
	int32	iAll;

	iAll = 0;
	for (ui = 0; ui < uiFittings; ui++)
	{
		iAll += pasFittings[ui].aiWeights[eDistrict];
	}
	if (iAll == 0)
	{
		return NULL;
	}
	iChance %= iAll;
	for (ui = 0; iChance >= pasFittings[ui].aiWeights[eDistrict]; ui++)
	{
		iChance -= pasFittings[ui].aiWeights[eDistrict];
	}
	return &pasFittings[ui];
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CStreetFittings::FitAll(COpenGround* pcOpen)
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
	sLeft = GetSideStep((ECitySide)((eSide + 3) & 3));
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

	eKerb = (ECitySide)((eSide + 1) & 3);
	sStep = GetSideStep(eSide);
	sKerb = GetSideStep(eKerb);
	for (i = -1; i <= STOP_BUS_LONG; i++)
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
// Behind where people get on, whichever way about lets its front be seen if there's room for it so.
//
//////////////////////////////////////////////////////////////////////////
bool CStreetFittings::PutShelter(SInt32Vec2 sCell, ECitySide eSide)
{
	SStreetFitting	sShelter = {PR_BusShelter, FB_Either, {1, 1, 1, 1, 1, 1}};
	SInt32Vec2		sStep;
	SInt32Vec2		sLeft;
	SInt32Vec2		sPlace;
	ECitySide		eKerb;
	int32			iInland;
	int32			iPass;
	int32			iBack;
	bool			bWall;

	sShelter.uiProp = GetPropDesign(PR_BusShelter, GetChance(mpcLayout->GetCell(sCell.x, sCell.y)->uiRoad, 0, STREET_CHANCES + 50));
	eKerb = (ECitySide)((eSide + 1) & 3);
	sStep = GetSideStep(eSide);
	sLeft = GetSideStep(GetOppositeSide(eKerb));
	for (iInland = 0; mpcLayout->GetGround(sCell.x + (iInland + 1) * sLeft.x, sCell.y + (iInland + 1) * sLeft.y) == CG_Pavement; iInland++);
	for (iPass = 0; iPass < 2; iPass++)
	{
		//Its place is its north west game cell's, and it's two long.
		bWall = (iPass == 0) != IsFaceSeen(eKerb);
		iBack = ((sStep.x > 0) || (sStep.y > 0)) ? 2 : 1;
		sPlace.Init(sCell.x - iBack * sStep.x + (bWall ? iInland * sLeft.x : 0), sCell.y - iBack * sStep.y + (bWall ? iInland * sLeft.y : 0));
		if (PutOnPavement(sPlace.x, sPlace.y, bWall ? GetOppositeSide(eKerb) : eKerb, &sShelter))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// The district of a lot, light housing if it's no lot.
//
//////////////////////////////////////////////////////////////////////////
ECityDistrict CStreetFittings::GetDistrict(int32 x, int32 y)
{
	SLayoutCell*	psCell;

	psCell = mpcLayout->GetCell(x, y);
	if ((psCell == NULL) || (psCell->uiDistrict == CITY_NONE))
	{
		return CD_LightHousing;
	}
	return mpcLayout->GetDistricts()->Get(psCell->uiDistrict)->eKind;
}


//////////////////////////////////////////////////////////////////////////
//
// By a kerb, or on a wide pavement by the wall at the back of it.  What
// doesn't fit where it's tried is given up for another.
//
//////////////////////////////////////////////////////////////////////////
void CStreetFittings::FitPavement(int32 x, int32 y, COpenGround* pcOpen)
{
	SStreetFitting			sFitting;
	SStreetFeatures			sFeatures;
	SInt32Vec2				sStep;
	ECityDistrict			eDistrict;
	ECitySide				eKerb;
	int32					iAlong;
	int32					iInland;
	bool					bWall;
	int32					i;

	mpcStreets->GetFeatures(x, y, &sFeatures);
	for (i = 0; (i < CS_Max) && (sFeatures.uiKerbs != (1 << i)); i++);
	if (i == CS_Max)
	{
		return;
	}
	eKerb = (ECitySide)i;
	iAlong = ((eKerb == CS_North) || (eKerb == CS_South)) ? x : y;
	if ((iAlong + GetChance(iAlong / PAVEMENT_EVERY, x + y - iAlong, STREET_CHANCES) % 3) % PAVEMENT_EVERY != 0)
	{
		return;
	}

	sStep = GetSideStep(GetOppositeSide(eKerb));
	for (iInland = 0; mpcLayout->GetGround(x + (iInland + 1) * sStep.x, y + (iInland + 1) * sStep.y) == CG_Pavement; iInland++);
	eDistrict = GetDistrict(x + (iInland + 1) * sStep.x, y + (iInland + 1) * sStep.y);
	if (GetChance(x, y, STREET_CHANCES + 1) >= gaiPavementChances[eDistrict])
	{
		return;
	}
	for (i = 0; i < STREET_TRIES; i++)
	{
		sFitting = *PickStreetFitting(gasPavementFittings, sizeof(gasPavementFittings) / sizeof(SStreetFitting), eDistrict, GetChance(x, y, STREET_CHANCES + 2 + i) * 100 + GetChance(x, y, STREET_CHANCES + 10 + i));
		sFitting.uiProp = GetPropDesign(GetStreetTree(sFitting.uiProp, pcOpen->GetHealth(x, y)), GetChance(x, y, STREET_CHANCES + 20));
		bWall = (sFitting.eBack == FB_Wall) || ((sFitting.eBack == FB_Either) && !IsFaceSeen(eKerb));
		if (bWall ? PutOnPavement(x + iInland * sStep.x, y + iInland * sStep.y, GetOppositeSide(eKerb), &sFitting) : PutOnPavement(x, y, eKerb, &sFitting))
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
bool CStreetFittings::PutOnPavement(int32 x, int32 y, ECitySide eBack, const SStreetFitting* psFitting)
{
	SStreetFeatures	sFeatures;
	SInt32Vec2		sSize;
	SInt32Vec2		sBack;
	SInt32Vec2		sDeep;
	int32			iDeep;
	int32			i;

	sSize = GetThingSize(psFitting->uiProp, (uint8)eBack);
	sBack = GetSideStep(eBack);
	sDeep = mpcGrid->GetPropTable()->Get(psFitting->uiProp)->asSizes[eBack];
	iDeep = (sBack.x != 0) ? sDeep.x : sDeep.y;
	for (i = 0; i < sSize.x * sSize.y; i++)
	{
		mpcStreets->GetFeatures(x + i % sSize.x, y + i / sSize.x, &sFeatures);
		if (!IsFree(x + i % sSize.x, y + i / sSize.x) || (sFeatures.uiGround != CG_Pavement) || (sFeatures.uiDropped != 0) || (sFeatures.uiCorners != 0) || (mpcGrid->GetGroundHeight(x + i % sSize.x, y + i / sSize.x) != mpcGrid->GetGroundHeight(x, y)))
		{
			return false;
		}
		if ((mpcLayout->GetGround(x + i % sSize.x + sBack.x, y + i / sSize.x + sBack.y) == CG_Lot) && !IsPlainWall(x + i % sSize.x + sBack.x, y + i / sSize.x + sBack.y, GetOppositeSide(eBack)))
		{
			return false;
		}
		if ((iDeep > PATTERN_SIZE - PASSING_ROOM) && (!IsFree(x + i % sSize.x - sBack.x, y + i / sSize.x - sBack.y) || (mpcLayout->GetGround(x + i % sSize.x - sBack.x, y + i / sSize.x - sBack.y) != CG_Pavement)))
		{
			return false;
		}
	}
	return mcPlacer.PutThing(x, y, mpcGrid->GetGroundHeight(x, y) + PROP_FOOT, psFitting->uiProp, (uint8)eBack);
}


//////////////////////////////////////////////////////////////////////////
//
// On level ground with nothing on it, whatever wires are over it, and no bus stops there.
//
//////////////////////////////////////////////////////////////////////////
bool CStreetFittings::IsFree(int32 x, int32 y)
{
	return mpcLayout->IsInside(x, y) && (mpcGrid->GetSlope(x, y) == SLOPE_FLAT) && IsEmpty(x, y);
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

	if (!mpcLayout->IsInside(x, y) || mpcBuses->IsAtStop(SInt32Vec2(x, y)))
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
//
//
//////////////////////////////////////////////////////////////////////////
bool CStreetFittings::IsFaceSeen(ECitySide eBack) { return (eBack == CS_North) || (eBack == CS_West); }


//////////////////////////////////////////////////////////////////////////
//
// Whether the cell of a lot has no way in on that side and no shop's window.
//
//////////////////////////////////////////////////////////////////////////
bool CStreetFittings::IsPlainWall(int32 x, int32 y, ECitySide eSide)
{
	SBuildingFeatures	sFeatures;

	if (!mpcBuildings->IsBuilt(x, y, 0))
	{
		return !mpcBuildings->IsWay(x, y);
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
	eDistrict = GetDistrict(x + sStep.x, y + sStep.y);
	if ((GetChance(x, y, STREET_CHANCES + 30) >= gaiAlleyChances[eDistrict]) || !IsFree(x, y) || !IsFree(x - sStep.x, y - sStep.y) ||
		!IsFree(x - sStep.x + sStep.y, y - sStep.y + sStep.x) || !IsFree(x - sStep.x - sStep.y, y - sStep.y - sStep.x) || !IsPlainWall(x + sStep.x, y + sStep.y, GetOppositeSide(eWall)))
	{
		return;
	}
	psFitting = PickStreetFitting(gasAlleyFittings, sizeof(gasAlleyFittings) / sizeof(SStreetFitting), eDistrict, GetChance(x, y, STREET_CHANCES + 31) * 100 + GetChance(x, y, STREET_CHANCES + 32));
	if ((psFitting->eBack != FB_Either) || IsFaceSeen(eWall))
	{
		mcPlacer.PutThing(x, y, mpcGrid->GetGroundHeight(x, y) + PROP_FOOT, GetPropDesign(psFitting->uiProp, GetChance(x, y, STREET_CHANCES + 33)), (uint8)eWall);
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
	bFar = GetChance((int32)uiRoad, 0, STREET_CHANCES + 50) < 75;
	iLength = psRoad->bAlongX ? psRoad->cRect.GetWidth() : psRoad->cRect.GetHeight();
	iAcross = bFar ? 0 : gasRoadKinds[psRoad->eKind].iWidth - 1;
	eKerb = psRoad->bAlongX ? (bFar ? CS_South : CS_North) : (bFar ? CS_East : CS_West);

	//The lots beside the middle of it say what kind of street it is.
	sPlace.Init(psRoad->cRect.GetLeft() + (psRoad->bAlongX ? iLength / 2 : iAcross), psRoad->cRect.GetTop() + (psRoad->bAlongX ? iAcross : iLength / 2));
	if (GetChance((int32)uiRoad, 0, STREET_CHANCES + 51) >= gaiWireChances[GetDistrict(sPlace.x - GetSideStep(eKerb).x, sPlace.y - GetSideStep(eKerb).y)])
	{
		return;
	}
	for (iPass = 0; iPass < 2; iPass++)
	{
		for (iAlong = 0; iAlong < iLength; iAlong++)
		{
			sPlace.Init(psRoad->cRect.GetLeft() + (psRoad->bAlongX ? iAlong : iAcross), psRoad->cRect.GetTop() + (psRoad->bAlongX ? iAcross : iAlong));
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
bool CStreetFittings::StringAt(int32 x, int32 y, ECitySide eKerb)
{
	SStreetFeatures	sFeatures;
	SInt32Vec2		sStep;
	int32			iHeight;
	int32			i;

	sStep = GetSideStep(((eKerb == CS_North) || (eKerb == CS_South)) ? CS_East : CS_South);
	iHeight = mpcGrid->GetGroundHeight(x, y) + PROP_FOOT;
	for (i = 0; i <= POLE_EVERY; i++)
	{
		if ((mpcLayout->GetGround(x + i * sStep.x, y + i * sStep.y) != CG_Pavement) || ((mpcLayout->GetCell(x + i * sStep.x, y + i * sStep.y)->uiMarks & LAYOUT_CROSSING) != 0) ||
			(mpcGrid->GetSlope(x + i * sStep.x, y + i * sStep.y) != SLOPE_FLAT) || (mpcGrid->GetGroundHeight(x + i * sStep.x, y + i * sStep.y) != iHeight - PROP_FOOT))
		{
			return false;
		}
		if (i % POLE_EVERY == 0)
		{
			mpcStreets->GetFeatures(x + i * sStep.x, y + i * sStep.y, &sFeatures);
			if ((sFeatures.uiKerbs != (1 << eKerb)) || (sFeatures.uiDropped != 0) || (sFeatures.uiCorners != 0) || mpcBuses->IsAtStop(SInt32Vec2(x + i * sStep.x, y + i * sStep.y)) ||
				!mcPlacer.CanPut(x + i * sStep.x, y + i * sStep.y, iHeight, PR_WirePole, (uint8)eKerb))
			{
				return false;
			}
		}
	}
	return mcPlacer.PutThing(x + sStep.x, y + sStep.y, iHeight, PR_StreetWires, (uint8)eKerb);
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

	sStep = GetSideStep(((eKerb == CS_North) || (eKerb == CS_South)) ? CS_East : CS_South);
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
	iLength = (psRoad->bAlongX ? psRoad->cRect.GetWidth() : psRoad->cRect.GetHeight()) - DIG_LENGTH;
	if ((iLength <= 0) || (GetChance((int32)uiRoad, 0, STREET_CHANCES + 40) >= 60))
	{
		return;
	}
	for (i = 0; i < DIG_TRIES; i++)
	{
		eKerb = (GetChance((int32)uiRoad, i, STREET_CHANCES + 41) < 50) ? (psRoad->bAlongX ? CS_North : CS_West) : (psRoad->bAlongX ? CS_South : CS_East);
		if (DigAt(psRoad, (GetChance((int32)uiRoad, i, STREET_CHANCES + 42) * 100 + GetChance((int32)uiRoad, i, STREET_CHANCES + 43)) % iLength, eKerb))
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
	iAcross = ((eKerb == CS_North) || (eKerb == CS_West)) ? iFirst : gasRoadKinds[psRoad->eKind].iWidth - 1 - iFirst;
	for (i = 0; i < DIG_LENGTH; i++)
	{
		asPlaces[i].Init(psRoad->cRect.GetLeft() + (psRoad->bAlongX ? iAlong + i : iAcross), psRoad->cRect.GetTop() + (psRoad->bAlongX ? iAcross : iAlong + i));
		if (!mpcStreets->IsParking(asPlaces[i].x, asPlaces[i].y, eKerb) || !IsFree(asPlaces[i].x, asPlaces[i].y) || (mpcGrid->GetGroundHeight(asPlaces[i].x, asPlaces[i].y) != mpcGrid->GetGroundHeight(asPlaces[0].x, asPlaces[0].y)))
		{
			return false;
		}
	}
	uiTurn = psRoad->bAlongX ? CS_West : CS_North;
	puiWorks = aauiWorks[GetChance(asPlaces[0].x, asPlaces[0].y, STREET_CHANCES + 44) % (sizeof(aauiWorks) / sizeof(aauiWorks[0]))];
	for (i = 0; i < DIG_LENGTH; i++)
	{
		mcPlacer.Put(asPlaces[i].x, asPlaces[i].y, mpcGrid->GetGroundHeight(asPlaces[i].x, asPlaces[i].y) + ROAD_SURFACE_Z + 1, puiWorks[i], uiTurn);
	}
	return true;
}

