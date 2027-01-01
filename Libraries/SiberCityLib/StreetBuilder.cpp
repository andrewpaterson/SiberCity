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
#include <string.h>
#include "CityChance.h"
#include "CityTraffic.h"
#include "LineBuilder.h"
#include "ParkingPlaces.h"
#include "ServiceParking.h"
#include "TableRows.h"
#include "StreetBuilder.h"


#define STREET_DRAIN_EVERY		16
#define STREET_MANHOLE_EVERY	37
#define STREET_RUBBISH_EVERY	11
#define STREET_VENT_EVERY		29
#define PARKING_EVERY			3	//A vehicle's two game cells and some room.
#define HELP_EVERY				24	//Game cells along a street from one place that's kept for whoever's called to help to the next.
#define SCOOTERS_IN_GAPS		90	//Of 100 places that no car can stand in, how many two scooters can, side by side.  More of them stand on the pavement by the others (ScooterBays.cpp).
#define PARKING_LEAST			65	//Of 100 such places on the street with the fewest that a vehicle can stand in, and up to 70 more on others.
#define WAY_IN_WIDE				4	//Game cells of the kerb before a car park or a service's yard, in the middle.
#define SERVICE_CHANCE			65		//Of what's at the kerb beside a police station or a hospital being theirs.  It always is in front.


#define KP_Quiet	1		//Behind which pavements: the homes' and industry's,
#define KP_Busy		2		//the commerce's,
#define KP_ForSale	4		//and a shop's that sells what stands there.
#define KP_Others	(KP_Quiet | KP_Busy)
#define KP_All		(KP_Others | KP_ForSale)


//What stands by a kerb, and where along it: the first that has a place there is what does.
static const struct
{
	uint8	uiThing;	//EStreetThing.
	uint8	uiWhere;	//KP_...
	int32	iEvery;		//Game cells, of 1.75 m.
	int32	iAt;		//How far into those.
}
gasKerbThings[] =
{
	{ST_Lamp,		KP_All,		14,	0},
	{ST_Bin,		KP_Others,	28,	5},
	{ST_Hydrant,	KP_All,		56,	19},
	{ST_Terminal,	KP_Busy,	56,	36},
	{ST_Bench,		KP_Quiet,	28,	8},
	{ST_Meter,		KP_Busy,	7,	3},
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void MakeCarriageway(SStreetFeatures* psFeatures, SFinePattern* psGround)
{
	ECitySide	eSide;
	int32		iSide;

	FillPattern(psGround, 0, 0, ROAD_SURFACE_Z, PATTERN_SIZE, PATTERN_SIZE, ROAD_SURFACE_Z + 1, FK_Asphalt);

	eSide = (ECitySide)psFeatures->uiLineSide;
	switch (psFeatures->uiLine)
	{
	case SL_Centre:
		FillSide(psGround, eSide, 0, PATTERN_SIZE, 0, 1, ROAD_SURFACE_Z, ROAD_SURFACE_Z + 1, FK_YellowRoadLine);
		break;
	case SL_Dashes:
		FillSide(psGround, eSide, 0, 4, 0, 1, ROAD_SURFACE_Z, ROAD_SURFACE_Z + 1, FK_PaintedRoadLine);
		break;
	case SL_Crossing:
		FillSide(psGround, eSide, 0, PATTERN_SIZE, 1, 3, ROAD_SURFACE_Z, ROAD_SURFACE_Z + 1, FK_CrossingStripe);
		FillSide(psGround, eSide, 0, PATTERN_SIZE, 5, 7, ROAD_SURFACE_Z, ROAD_SURFACE_Z + 1, FK_CrossingStripe);
		break;
	}

	for (iSide = 0; iSide < CS_Max; iSide++)
	{
		if ((psFeatures->uiKerbs & ~psFeatures->uiDropped & (1 << iSide)) != 0)
		{
			FillSide(psGround, (ECitySide)iSide, 0, PATTERN_SIZE, 0, 1, ROAD_SURFACE_Z, ROAD_SURFACE_Z + 1, FK_Gutter);
		}
	}

	if (psFeatures->uiThing == ST_Manhole)
	{
		FillPattern(psGround, 3, 3, ROAD_SURFACE_Z, 6, 6, ROAD_SURFACE_Z + 1, FK_ManholeCover);
	}
	else if (psFeatures->uiThing == ST_Drain)
	{
		FillSide(psGround, (ECitySide)psFeatures->uiThingSide, 2, 5, 0, 1, ROAD_SURFACE_Z, ROAD_SURFACE_Z + 1, FK_DrainGrate);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Cobbles, falling to a gutter down the middle, which is the alley's side
// of the line.
//
//////////////////////////////////////////////////////////////////////////
void MakeAlley(SStreetFeatures* psFeatures, SFinePattern* psGround)
{
	FillPattern(psGround, 0, 0, 0, PATTERN_SIZE, PATTERN_SIZE, PAVEMENT_SURFACE_Z, FK_Asphalt);
	FillPattern(psGround, 0, 0, PAVEMENT_SURFACE_Z, PATTERN_SIZE, PATTERN_SIZE, PAVEMENT_SURFACE_Z + 1, FK_Cobble);
	FillSide(psGround, (ECitySide)psFeatures->uiLineSide, 0, PATTERN_SIZE, 0, 1, PAVEMENT_SURFACE_Z, PAVEMENT_SURFACE_Z + 1, FK_AlleyGutter);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void MakePavement(SStreetFeatures* psFeatures, SFinePattern* psGround)
{
	ECitySide	eSide;
	int32		iSide;
	int32		iMask;

	FillPattern(psGround, 0, 0, 0, PATTERN_SIZE, PATTERN_SIZE, PAVEMENT_SURFACE_Z, FK_Concrete);
	FillPattern(psGround, 0, 0, PAVEMENT_SURFACE_Z, PATTERN_SIZE, PATTERN_SIZE, PAVEMENT_SURFACE_Z + 1, (psFeatures->uiDrive != 0) ? FK_Concrete : FK_PavingSlab);

	for (iSide = 0; iSide < CS_Max; iSide++)
	{
		if ((psFeatures->uiCrossings & (1 << iSide)) != 0)
		{
			FillSide(psGround, (ECitySide)iSide, 0, PATTERN_SIZE, KERB_RAMP, KERB_RAMP + 2, PAVEMENT_SURFACE_Z, PAVEMENT_SURFACE_Z + 1, FK_TactilePaving);
		}
	}
	for (iSide = 0; iSide < CS_Max; iSide++)
	{
		iMask = 1 << iSide;
		eSide = (ECitySide)iSide;
		if ((psFeatures->uiKerbs & psFeatures->uiDropped & iMask) != 0)
		{
			FillSide(psGround, eSide, 0, PATTERN_SIZE, 0, KERB_RAMP, PAVEMENT_SURFACE_Z, PAVEMENT_SURFACE_Z + 1, FK_DroppedKerb);
		}
	}
	for (iSide = 0; iSide < CS_Max; iSide++)
	{
		iMask = 1 << iSide;
		eSide = (ECitySide)iSide;
		if ((psFeatures->uiKerbs & ~psFeatures->uiDropped & iMask) != 0)
		{
			FillSide(psGround, eSide, 0, PATTERN_SIZE, 0, 1, PAVEMENT_SURFACE_Z, PAVEMENT_SURFACE_Z + 1, FK_ConcreteKerb);
		}
		if ((psFeatures->uiCorners & iMask) != 0)
		{
			FillSide(psGround, eSide, 0, 1, 0, 1, PAVEMENT_SURFACE_Z, PAVEMENT_SURFACE_Z + 1, FK_ConcreteKerb);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether that side of a game cell of the pavement has a kerb that's dropped for vehicles to come over, and not only for people to cross.
//
//////////////////////////////////////////////////////////////////////////
bool IsWayIn(CCityGrid* pcGrid, SInt32Vec2 sCell, ECitySide eKerb)
{
	const SFinePattern*	psPattern;
	STurnedPattern		sPattern;
	SInt32Vec2			sKerb;
	SInt32Vec2			sIn;

	sPattern = pcGrid->GetPattern(sCell.x, sCell.y, pcGrid->GetGroundLevel(sCell.x, sCell.y));
	psPattern = pcGrid->GetPatterns()->Get(sPattern.uiPattern);
	GetSidePlace(eKerb, PATTERN_SIZE / 2, 0, &sKerb.x, &sKerb.y);
	GetSidePlace(eKerb, PATTERN_SIZE / 2, KERB_RAMP, &sIn.x, &sIn.y);
	return (GetTurnedKind(psPattern, sPattern.uiTurn, sKerb.x, sKerb.y, PAVEMENT_SURFACE_Z) == FK_DroppedKerb) && (GetTurnedKind(psPattern, sPattern.uiTurn, sIn.x, sIn.y, PAVEMENT_SURFACE_Z) != FK_TactilePaving);
}


//////////////////////////////////////////////////////////////////////////
//
// The pattern of a cell with these features, but for what stands on it.
//
//////////////////////////////////////////////////////////////////////////
void MakeStreetPattern(SStreetFeatures* psFeatures, SFinePattern* psPattern)
{
	ClearPattern(psPattern);
	switch (psFeatures->uiGround)
	{
	case CG_Arterial:
	case CG_Street:
		MakeCarriageway(psFeatures, psPattern);
		break;
	case CG_Alley:
		MakeAlley(psFeatures, psPattern);
		break;
	case CG_Pavement:
		MakePavement(psFeatures, psPattern);
		break;
	default:
		FillPattern(psPattern, 0, 0, 0, PATTERN_SIZE, PATTERN_SIZE, PAVEMENT_SURFACE_Z + 1, FK_Earth);
		break;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The prop a thing is, by the side it's turned to.  False if it's in the
// ground's pattern, or there is none.
//
//////////////////////////////////////////////////////////////////////////
bool GetStreetProp(SStreetFeatures* psFeatures, uint16* puiProp, uint8* puiTurn)
{
	*puiTurn = psFeatures->uiThingSide;
	switch (psFeatures->uiThing)
	{
	case ST_Lamp:			*puiProp = PR_LampPost;			return true;
	case ST_TrafficLight:	*puiProp = PR_TrafficLight;		return true;
	case ST_Bin:			*puiProp = PR_Bin;				return true;
	case ST_Hydrant:		*puiProp = PR_Hydrant;			return true;
	case ST_Meter:			*puiProp = PR_ParkingMeter;		return true;
	case ST_Terminal:		*puiProp = PR_PublicTerminal;	return true;
	case ST_Bench:			*puiProp = PR_StreetBench;		return true;
	case ST_Rubbish:		*puiProp = PR_AlleyRubbish;		break;
	case ST_SteamVent:		*puiProp = PR_SteamVent;		break;
	default:				return false;
	}

	//In an alley it's against the wall, across from the gutter.
	*puiTurn = GetOppositeSide(psFeatures->uiLineSide);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CStreetBuilder::Init(CCityLayout* pcLayout, CCityGrid* pcGrid)
{
	mpcLayout = pcLayout;
	mpcGrid = pcGrid;
	mpcBuses = NULL;
	mcMade.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CStreetBuilder::Kill(void)
{
	mcMade.Kill();
	mpcBuses = NULL;
	mpcGrid = NULL;
	mpcLayout = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CStreetBuilder::Build(void)
{
	SStreetFeatures		sFeatures;
	STurnedPattern		sMade;
	uint16				uiProp;
	uint8				uiTurn;
	int32				x;
	int32				y;

	for (y = 0; y < mpcLayout->GetDepth(); y++)
	{
		for (x = 0; x < mpcLayout->GetWidth(); x++)
		{
			GetFeatures(x, y, &sFeatures);
			sMade = GetMade(&sFeatures);
			mpcGrid->SetColumn(x, y, &sMade, 1);
			if (GetStreetProp(&sFeatures, &uiProp, &uiTurn))
			{
				mpcGrid->PutProp(x, y, 0, GetPropDesign(uiProp, GetChance(mpcLayout->GetCell(x, y)->uiRoad, uiProp, CH_StreetDesign)), uiTurn);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The same pattern for the same features.
//
//////////////////////////////////////////////////////////////////////////
STurnedPattern CStreetBuilder::GetMade(SStreetFeatures* psFeatures)
{
	SFinePattern	sPattern;
	STurnedPattern*	psMade;
	bool			bAdded;

	psMade = mcMade.FindOrAdd(psFeatures, &bAdded);
	if (bAdded)
	{
		MakeStreetPattern(psFeatures, &sPattern);
		*psMade = mpcGrid->GetPatterns()->Add(&sPattern);
	}
	return *psMade;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CStreetBuilder::GetFeatures(int32 x, int32 y, SStreetFeatures* psDest)
{
	memset(psDest, 0, sizeof(SStreetFeatures));
	psDest->uiGround = (uint8)mpcLayout->GetGround(x, y);
	switch (psDest->uiGround)
	{
	case CG_Arterial:
	case CG_Street:
		GetCarriagewayFeatures(x, y, psDest);
		break;
	case CG_Alley:
		GetAlleyFeatures(x, y, psDest);
		break;
	case CG_Pavement:
		GetPavementFeatures(x, y, psDest);
		break;
	}
	if (mpcLayout->IsInside(x, y) && (psDest->uiGround != CG_Lot) && (((mpcLayout->GetCell(x, y)->uiMarks & LAYOUT_LINE) != 0) || IsStationStairs(mpcLayout, x, y)))
	{
		psDest->uiThing = ST_None;	//It's a bridge, there's one over it or stairs come down there.
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether it's the carriageway of a road with kerbs: an alley's isn't.
//
//////////////////////////////////////////////////////////////////////////
bool CStreetBuilder::IsRoadway(int32 x, int32 y)
{
	return mpcLayout->GetGround(x, y) <= CG_Street;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the kerb on that side of a game cell of the pavement, with a road past it, comes down to that: where people cross, and where an
// alley or a way in comes out.
//
//////////////////////////////////////////////////////////////////////////
bool CStreetBuilder::IsDropped(int32 x, int32 y, ECitySide eKerb)
{
	SInt32Vec2	sStep;

	sStep = GetSideStep(eKerb);
	return ((mpcLayout->GetCell(x + sStep.x, y + sStep.y)->uiMarks & LAYOUT_CROSSING) != 0) || IsAlleyBehind(x, y, eKerb) || IsWayInBehind(x, y, eKerb);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a vehicle may stand in this cell of a street, by its kerb on that
// side: not by a crossing, an alley's mouth or a hydrant, not on a slope, and not before a scooter shop, which has those it sells there.
//
//////////////////////////////////////////////////////////////////////////
bool CStreetBuilder::IsParking(int32 x, int32 y, ECitySide eKerb)
{
	SStreetFeatures	sFeatures;
	SLayoutLot*		psLot;
	SInt32Vec2		sStep;

	if ((mpcLayout->GetGround(x, y) != CG_Street) || ((mpcBuses != NULL) && mpcBuses->IsAtStop(SInt32Vec2(x, y))))
	{
		return false;
	}
	GetFeatures(x, y, &sFeatures);
	if ((sFeatures.uiKerbs != (1 << eKerb)) || (sFeatures.uiLine == SL_Crossing) || (mpcGrid->GetSlope(x, y) != SLOPE_FLAT))
	{
		return false;
	}
	psLot = GetLotBehind(x, y, eKerb);
	if ((psLot != NULL) && (psLot->eDealer == DL_Scooters) && (psLot->eFront == GetOppositeSide(eKerb)))
	{
		return false;
	}
	sStep = GetSideStep(eKerb);
	GetFeatures(x + sStep.x, y + sStep.y, &sFeatures);
	return (sFeatures.uiDropped == 0) && (sFeatures.uiThing != ST_Hydrant);
}


//////////////////////////////////////////////////////////////////////////
//
// The lot across the pavement on that side of a game cell of a road or of the pavement itself.  NULL if there's none.
//
//////////////////////////////////////////////////////////////////////////
SLayoutLot* CStreetBuilder::GetLotBehind(int32 x, int32 y, ECitySide eSide)
{
	SLayoutLot*	psLot;
	SInt32Vec2	sStep;
	int32		i;

	sStep = GetSideStep(eSide);
	for (i = 1; (i <= PAVEMENT_MOST) && mpcLayout->IsInside(x + i * sStep.x, y + i * sStep.y); i++)
	{
		psLot = mpcLayout->GetLotAt(x + i * sStep.x, y + i * sStep.y);
		if (psLot != NULL)
		{
			return psLot;
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// What's left outside the lot behind the pavement, if that has vehicles of its own: VK_Max if it doesn't.
//
//////////////////////////////////////////////////////////////////////////
uint8 CStreetBuilder::GetParkedKind(int32 x, int32 y, ECitySide eKerb)
{
	SLayoutLot*	psLot;
	uint8		uiKind;

	psLot = GetLotBehind(x, y, eKerb);
	uiKind = (psLot != NULL) ? GetServiceVehicle(psLot->eUse) : (uint8)VK_Max;
	return (((uiKind == VK_Police) || (uiKind == VK_Ambulance)) && ((psLot->eFront == GetOppositeSide(eKerb)) || (GetChance(x, y, CH_ParkedService) < SERVICE_CHANCE))) ? uiKind : (uint8)VK_Max;
}


//////////////////////////////////////////////////////////////////////////
//
// Places for vehicles along the kerbs of the streets, once the ground has its heights.
// Traffic keeps to the left, so what's parked points the way that has the
// kerb on its left.  Some streets have more than others, and every one has some that nobody else may stand in, and
// some of those that no car can stand in are for scooters.
//
//////////////////////////////////////////////////////////////////////////
void CStreetBuilder::Park(CBusLines* pcBuses)
{
	SInt32Vec2			sStep;
	SInt32Vec2			sBefore;
	ECitySide			eSide;
	uint8				uiKind;
	bool				bRoom;
	bool				bHelp;
	bool				bScooters;
	bool				bGap;
	int32				iAlong;
	int32				iKerb;
	int32				iChance;
	int32				i;
	int32				x;
	int32				y;

	mpcBuses = pcBuses;
	for (y = 0; y < mpcLayout->GetDepth(); y++)
	{
		for (x = 0; x < mpcLayout->GetWidth(); x++)
		{
			if (mpcLayout->GetGround(x, y) != CG_Street)
			{
				continue;
			}
			for (iKerb = 0; iKerb < CS_Max; iKerb++)
			{
				eSide = GetSideAfter(iKerb);
				sStep = GetSideStep(eSide);
				iChance = GetChance(x, y, CH_Parked);
				uiKind = GetParkedKind(x, y, (ECitySide)iKerb);
				iAlong = (sStep.x != 0) ? x : y;
				bHelp = (uiKind == VK_Max) && (iAlong % HELP_EVERY == 0);
				bGap = (uiKind == VK_Max) && !bHelp && (iChance >= PARKING_LEAST + GetChance(mpcLayout->GetCell(x, y)->uiRoad, iKerb, CH_ParkedStreet) * 7 / 10);
				bScooters = bGap && (GetChance(x, y, CH_ParkedScooters) < SCOOTERS_IN_GAPS);
				if ((iAlong % PARKING_EVERY != 0) || (bGap && !bScooters))
				{
					continue;
				}

				//Room for it and to get out, and all of it on the level.
				bRoom = true;
				for (i = -3; bRoom && (i <= 2); i++)
				{
					bRoom = IsParking(x + i * sStep.x, y + i * sStep.y, (ECitySide)iKerb);
				}
				sBefore.Init(x - sStep.x, y - sStep.y);
				if (bRoom && mpcGrid->IsSameGround(x, y, sBefore.x, sBefore.y))
				{
					mpcGrid->PutVehicle(x, y, mpcGrid->GetGroundLevel(x, y), (uiKind != VK_Max) ? uiKind : (uint8)VK_Car, 0, eSide);
					if (bHelp || bScooters)
					{
						mpcGrid->KeepVehicle(x, y, bHelp ? PROP_KEPT : PROP_SCOOTERS);
					}
				}
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A line is on the edge between two lanes, so it belongs to the cell on
// one side of it; the two halves of an arterial are each other turned
// half round.  There are none in a junction.
//
//////////////////////////////////////////////////////////////////////////
void CStreetBuilder::GetCarriagewayFeatures(int32 x, int32 y, SStreetFeatures* psDest)
{
	SLayoutCell*	psCell;
	SLayoutRoad*	psRoad;
	SInt32Vec2		sStep;
	bool			bAlongX;
	uint8			uiNear;
	uint8			uiFar;
	int32			iAcross;
	int32			iAlong;
	int32			iSide;

	for (iSide = 0; iSide < CS_Max; iSide++)
	{
		sStep = GetSideStep((ECitySide)iSide);
		if (mpcLayout->GetGround(x + sStep.x, y + sStep.y) == CG_Pavement)
		{
			psDest->uiKerbs |= 1 << iSide;
			psDest->uiDropped |= IsDropped(x + sStep.x, y + sStep.y, GetOppositeSide((ECitySide)iSide)) ? (1 << iSide) : 0;
		}
	}

	psCell = mpcLayout->GetCell(x, y);
	if ((psCell->uiMarks & (LAYOUT_ALONG_X | LAYOUT_ALONG_Y)) == (LAYOUT_ALONG_X | LAYOUT_ALONG_Y))
	{
		return;
	}

	bAlongX = (psCell->uiMarks & LAYOUT_ALONG_X) != 0;
	uiNear = GetSideOver(bAlongX, false);	//The side of the road that places across it are counted from.
	uiFar = GetSideOver(bAlongX, true);
	if ((psCell->uiMarks & LAYOUT_CROSSING) != 0)
	{
		psDest->uiLine = SL_Crossing;
		psDest->uiLineSide = bAlongX ? CS_North : CS_East;
		return;
	}

	psRoad = mpcLayout->GetRoads()->Get(psCell->uiRoad);
	iAcross = GetAcross(&psRoad->cRect, bAlongX, x, y) - gasRoadKinds[psRoad->eKind].iPavement;
	iAlong = bAlongX ? x : y;
	if (psRoad->eKind == CG_Arterial)
	{
		switch (iAcross)
		{
		case 1:	psDest->uiLine = SL_Dashes;	psDest->uiLineSide = uiFar;		break;
		case 3:	psDest->uiLine = SL_Centre;	psDest->uiLineSide = uiFar;		break;
		case 4:	psDest->uiLine = SL_Centre;	psDest->uiLineSide = uiNear;	break;
		case 6:	psDest->uiLine = SL_Dashes;	psDest->uiLineSide = uiNear;	break;
		}
	}
	else if (iAcross == 1)
	{
		psDest->uiLine = SL_Dashes;
		psDest->uiLineSide = uiFar;
	}

	if ((psDest->uiKerbs != 0) && (iAlong % STREET_DRAIN_EVERY == 0))
	{
		psDest->uiThing = ST_Drain;
		psDest->uiThingSide = (iAcross == 0) ? uiNear : uiFar;
	}
	else if ((psDest->uiKerbs == 0) && (psDest->uiLine == SL_None) && ((iAlong + psCell->uiRoad * 5) % STREET_MANHOLE_EVERY == 0))
	{
		psDest->uiThing = ST_Manhole;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// An arcade is paved, and its own shops light it.
//
//////////////////////////////////////////////////////////////////////////
void CStreetBuilder::GetAlleyFeatures(int32 x, int32 y, SStreetFeatures* psDest)
{
	SLayoutCell*	psCell;
	SLayoutRoad*	psRoad;
	int32			iAcross;
	int32			iAlong;

	psCell = mpcLayout->GetCell(x, y);
	psRoad = mpcLayout->GetRoads()->Get(psCell->uiRoad);
	iAcross = GetAcross(&psRoad->cRect, psRoad->bAlongX, x, y);
	iAlong = GetAlong(&psRoad->cRect, psRoad->bAlongX, x, y);
	if (psRoad->bArcade)
	{
		psDest->uiGround = CG_Pavement;
		return;
	}
	if (psRoad->bAlongX)
	{
		psDest->uiLineSide = (iAcross == 0) ? CS_South : CS_North;
	}
	else
	{
		psDest->uiLineSide = (iAcross == 0) ? CS_East : CS_West;
	}
	if ((iAcross == 1) && (GetBreadth(&psRoad->cRect, psRoad->bAlongX) > 2))
	{
		return;		//In the middle, with no wall for anything to be against.
	}

	iAlong += psCell->uiRoad * 3 + iAcross * 5;
	if (iAlong % STREET_RUBBISH_EVERY == 4)
	{
		psDest->uiThing = ST_Rubbish;
	}
	else if (iAlong % STREET_VENT_EVERY == 9)
	{
		psDest->uiThing = ST_SteamVent;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CStreetBuilder::GetPavementFeatures(int32 x, int32 y, SStreetFeatures* psDest)
{
	SLayoutCell*	psNext;
	SInt32Vec2		sStep;
	SInt32Vec2		sBefore;
	int32			iSide;
	int32			iMask;
	int32			iKerbs;
	int32			iKerb;

	iKerbs = 0;
	iKerb = 0;
	psDest->uiDrive = IsDrive(x, y) ? 1 : 0;
	for (iSide = 0; iSide < CS_Max; iSide++)
	{
		iMask = 1 << iSide;
		sStep = GetSideStep((ECitySide)iSide);
		if (IsRoadway(x + sStep.x, y + sStep.y))
		{
			psDest->uiKerbs |= iMask;
			iKerbs++;
			iKerb = iSide;
			psDest->uiCrossings |= ((mpcLayout->GetCell(x + sStep.x, y + sStep.y)->uiMarks & LAYOUT_CROSSING) != 0) ? iMask : 0;
			psDest->uiDropped |= IsDropped(x, y, (ECitySide)iSide) ? iMask : 0;
			continue;
		}

		//The corner this side starts at is between it and the side before.
		sBefore = GetSideStep(GetSideBefore(iSide));
		if (!IsRoadway(x + sBefore.x, y + sBefore.y) && IsRoadway(x + sStep.x + sBefore.x, y + sStep.y + sBefore.y))
		{
			psDest->uiCorners |= iMask;
			psNext = mpcLayout->GetCell(x + sStep.x + sBefore.x, y + sStep.y + sBefore.y);
			if ((psNext->uiGround == CG_Arterial) && ((psNext->uiMarks & LAYOUT_CROSSING) == 0))
			{
				psDest->uiThing = ST_TrafficLight;
				psDest->uiThingSide = (uint8)iSide;
			}
		}
	}

	if (iKerbs == 2)
	{
		//Between two crossings, at a junction's corner: the light is by the corner they share.
		for (iSide = 0; iSide < CS_Max; iSide++)
		{
			iMask = (1 << iSide) | (1 << GetSideBefore(iSide));
			sStep = GetSideStep((ECitySide)iSide);
			if ((psDest->uiCrossings == iMask) && ((mpcLayout->GetGround(x + sStep.x, y + sStep.y) == CG_Arterial) || (mpcLayout->GetGround(x + GetSideStep(GetSideBefore(iSide)).x, y + GetSideStep(GetSideBefore(iSide)).y) == CG_Arterial)))
			{
				psDest->uiThing = ST_TrafficLight;
				psDest->uiThingSide = (uint8)iSide;
			}
		}
	}
	else if ((iKerbs == 1) && (psDest->uiDropped == 0))
	{
		PutOnPavement(x, y, (ECitySide)iKerb, psDest);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether vehicles come over the pavement there, from a kerb that they're driven over to the lot behind.
//
//////////////////////////////////////////////////////////////////////////
bool CStreetBuilder::IsDrive(int32 x, int32 y)
{
	SInt32Vec2	sStep;
	SInt32Vec2	sCell;
	int32		iSide;
	int32		i;

	for (iSide = 0; iSide < CS_Max; iSide++)
	{
		sStep = GetSideStep((ECitySide)iSide);
		sCell.Init(x, y);
		for (i = 0; (i < PAVEMENT_MOST) && (mpcLayout->GetGround(sCell.x, sCell.y) == CG_Pavement); i++)
		{
			sCell += sStep;
		}
		if (IsRoadway(sCell.x, sCell.y) && ((mpcLayout->GetCell(sCell.x, sCell.y)->uiMarks & LAYOUT_CROSSING) == 0) && IsWayInBehind(x, y, (ECitySide)iSide))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// The kerb's dropped before each of the vehicles that the city's services keep, once those have been parked: they're driven straight out.
//
//////////////////////////////////////////////////////////////////////////
void CStreetBuilder::OpenKerbs(void)
{
	SCityProp*	psProp;
	size		uiProps;
	int32		x;
	int32		y;

	psProp = NULL;
	for (y = 0; y < mpcLayout->GetDepth(); y++)
	{
		for (x = 0; x < mpcLayout->GetWidth(); x++)
		{
			for (uiProps = (mpcLayout->GetGround(x, y) == CG_Lot) ? mpcGrid->GetProps(x, y, &psProp) : 0; uiProps > 0; uiProps--)
			{
				if (IsOwnVehicle(psProp->uiProp) && !IsTail(psProp->uiProp))
				{
					OpenKerb(SInt32Vec2(x, y), (ECitySide)GetPropTurn(psProp));
					break;		//The props are put elsewhere while what's before it is changed.
				}
				psProp++;
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// As wide as it needs to turn, where nothing stands and nothing else has changed the pavement.
//
//////////////////////////////////////////////////////////////////////////
void CStreetBuilder::OpenKerb(SInt32Vec2 sNose, ECitySide eFront)
{
	SStreetFeatures	sFeatures;
	STurnedPattern	sPattern;
	SInt32Vec2		sStep;
	SInt32Vec2		sFirst;
	SInt32Vec2		sCell;
	int32			iAside;
	int32			i;
	bool			bClear;

	sStep = GetSideStep(eFront);
	while (mpcLayout->GetGround(sNose.x, sNose.y) == CG_Lot)
	{
		sNose += sStep;
	}
	for (iAside = -1; iAside <= 1; iAside++)
	{
		sFirst.Init(sNose.x - iAside * sStep.y, sNose.y + iAside * sStep.x);
		bClear = true;
		sCell = sFirst;
		for (i = 0; bClear && (mpcLayout->GetGround(sCell.x, sCell.y) == CG_Pavement); i++)
		{
			GetFeatures(sCell.x, sCell.y, &sFeatures);
			sPattern = mpcGrid->GetPattern(sCell.x, sCell.y, mpcGrid->GetGroundLevel(sCell.x, sCell.y));
			bClear = !mpcGrid->HasProps(sCell.x, sCell.y) && (sPattern.uiPattern == GetMade(&sFeatures).uiPattern);
			sCell += sStep;
		}
		if (!bClear || !IsRoadway(sCell.x, sCell.y) || ((mpcLayout->GetCell(sCell.x, sCell.y)->uiMarks & LAYOUT_CROSSING) != 0))
		{
			continue;
		}
		for (sCell = sFirst; mpcLayout->GetGround(sCell.x, sCell.y) == CG_Pavement; sCell += sStep)
		{
			GetFeatures(sCell.x, sCell.y, &sFeatures);
			sFeatures.uiDrive = 1;
			sFeatures.uiDropped = (uint8)(sFeatures.uiDropped | (sFeatures.uiKerbs & (1 << eFront)));
			mpcGrid->SetPattern(sCell.x, sCell.y, mpcGrid->GetGroundLevel(sCell.x, sCell.y), GetMade(&sFeatures));
		}
		GetFeatures(sCell.x, sCell.y, &sFeatures);
		if (mpcGrid->GetPattern(sCell.x, sCell.y, mpcGrid->GetGroundLevel(sCell.x, sCell.y)).uiPattern == GetMade(&sFeatures).uiPattern)
		{
			sFeatures.uiDropped = (uint8)(sFeatures.uiDropped | (1 << GetOppositeSide(eFront)));		//There's no gutter to drive over.
			mpcGrid->SetPattern(sCell.x, sCell.y, mpcGrid->GetGroundLevel(sCell.x, sCell.y), GetMade(&sFeatures));
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// How many game cells of pavement there are behind the one at the kerb.
//
//////////////////////////////////////////////////////////////////////////
int32 CStreetBuilder::GetPavementDepth(int32 x, int32 y, ECitySide eKerb)
{
	SInt32Vec2	sBack;
	int32		iDepth;

	sBack = GetSideStep(GetOppositeSide(eKerb));
	iDepth = 0;
	while (mpcLayout->GetGround(x + (iDepth + 1) * sBack.x, y + (iDepth + 1) * sBack.y) == CG_Pavement)
	{
		iDepth++;
	}
	return iDepth;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether vehicles are driven over this kerb to where they park, in the lot behind the pavement.  That's in from the end of what's
// under the motorway, from any side of a car park but its back, and by the front of a yard that a service's vehicles stand in.
//
//////////////////////////////////////////////////////////////////////////
bool CStreetBuilder::IsWayInBehind(int32 x, int32 y, ECitySide eKerb)
{
	SLayoutLot*	psLot;
	SInt32Vec2	sStep;
	int32		i;
	int32		iAlong;
	int32		iLength;

	sStep = GetSideStep(eKerb);
	i = GetPavementDepth(x, y, eKerb) + 1;
	psLot = mpcLayout->GetLotAt(x - i * sStep.x, y - i * sStep.y);
	if (psLot == NULL)
	{
		return false;
	}
	if (psLot->eUse == LU_Undercroft)
	{
		return true;
	}
	if ((psLot->eUse == LU_CarPark) ? (eKerb == GetOppositeSide(psLot->eFront)) : ((eKerb != psLot->eFront) || (GetServiceVehicle(psLot->eUse) == VK_Max)))
	{
		return false;
	}
	iAlong = (sStep.x != 0) ? y - psLot->cRect.GetTop() : x - psLot->cRect.GetLeft();
	iLength = (sStep.x != 0) ? psLot->cRect.GetHeight() : psLot->cRect.GetWidth();
	if (abs(2 * iAlong + 1 - iLength) <= WAY_IN_WIDE)
	{
		return true;
	}
	//The bay before it may be half over it as well.
	iAlong--;
	return (psLot->eUse == LU_CarPark) && (eKerb == psLot->eFront) && (abs(2 * iAlong + 1 - iLength) <= WAY_IN_WIDE) && ((iAlong - CAR_PARK_LANE) % PARKING_BAY_CELLS == 1);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether an alley meets the pavement behind this kerb.
//
//////////////////////////////////////////////////////////////////////////
bool CStreetBuilder::IsAlleyBehind(int32 x, int32 y, ECitySide eKerb)
{
	SInt32Vec2	sStep;
	int32		i;

	sStep = GetSideStep(eKerb);
	i = GetPavementDepth(x, y, eKerb) + 1;
	return mpcLayout->GetGround(x - i * sStep.x, y - i * sStep.y) == CG_Alley;
}


//////////////////////////////////////////////////////////////////////////
//
// The district of the lot behind the pavement, light housing if there's
// none.
//
//////////////////////////////////////////////////////////////////////////
ECityDistrict CStreetBuilder::GetDistrictBehind(int32 x, int32 y, ECitySide eKerb)
{
	SInt32Vec2	sStep;
	int32		i;

	sStep = GetSideStep(eKerb);
	i = GetPavementDepth(x, y, eKerb) + 1;
	return mpcLayout->GetDistrictAt(x - i * sStep.x, y - i * sStep.y, CD_LightHousing);
}


//////////////////////////////////////////////////////////////////////////
//
// What stands by a kerb at this place, at even distances along the road
// and never two in one place: a lamp first.
//
//////////////////////////////////////////////////////////////////////////
void CStreetBuilder::PutOnPavement(int32 x, int32 y, ECitySide eKerb, SStreetFeatures* psDest)
{
	ECityDistrict	eDistrict;
	SLayoutLot*		psLot;
	uint8			uiWhere;
	int32			iAlong;
	size			ui;

	iAlong = (!IsAlongX(eKerb) ? x : y) + eKerb * 5;
	eDistrict = GetDistrictBehind(x, y, eKerb);
	uiWhere = IsCommerce(eDistrict) ? KP_Busy : KP_Quiet;
	psLot = GetLotBehind(x, y, GetOppositeSide(eKerb));
	uiWhere = ((psLot != NULL) && (psLot->eDealer == DL_Scooters)) ? KP_ForSale : uiWhere;

	psDest->uiThingSide = 0;
	for (ui = 0; ui < NUM_ROWS(gasKerbThings); ui++)
	{
		if (((gasKerbThings[ui].uiWhere & uiWhere) != 0) && (iAlong % gasKerbThings[ui].iEvery == gasKerbThings[ui].iAt))
		{
			psDest->uiThing = gasKerbThings[ui].uiThing;
			psDest->uiThingSide = (uint8)eKerb;
			return;
		}
	}
}

