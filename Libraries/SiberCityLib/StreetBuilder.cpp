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
#include "BuildingBuilder.h"
#include "CityTraffic.h"
#include "LineBuilder.h"
#include "ServiceParking.h"
#include "StreetBuilder.h"


#define STREET_DESIGNS			1190	//What GetChance is asked for.
#define STREET_LAMP_EVERY		14		//Game cells: 24.5 m.
#define STREET_BIN_EVERY		28
#define STREET_HYDRANT_EVERY	56
#define STREET_TERMINAL_EVERY	56
#define STREET_BENCH_EVERY		28
#define STREET_METER_EVERY		7
#define STREET_DRAIN_EVERY		16
#define STREET_MANHOLE_EVERY	37
#define STREET_RUBBISH_EVERY	11
#define STREET_VENT_EVERY		29
#define PARKING_EVERY			3	//A vehicle's two game cells and some room.
#define PAVEMENT_MOST			6		//Game cells from a kerb to the lots by it.
#define SERVICE_CHANCE			65		//Of what's at the kerb outside a police station or a hospital being theirs.
#define PARKING_CHANCES			1100


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void MakeCarriageway(SStreetFeatures* psFeatures, SFinePattern* psGround)
{
	ECitySide	eSide;
	int32		iSide;

	FillPattern(psGround, 0, 0, ROAD_SURFACE_Z, 8, 8, ROAD_SURFACE_Z + 1, FK_Asphalt);

	eSide = (ECitySide)psFeatures->uiLineSide;
	switch (psFeatures->uiLine)
	{
	case SL_Centre:
		FillSide(psGround, eSide, 0, 8, 0, 1, ROAD_SURFACE_Z, ROAD_SURFACE_Z + 1, FK_YellowRoadLine);
		break;
	case SL_Dashes:
		FillSide(psGround, eSide, 0, 4, 0, 1, ROAD_SURFACE_Z, ROAD_SURFACE_Z + 1, FK_PaintedRoadLine);
		break;
	case SL_Crossing:
		FillSide(psGround, eSide, 0, 8, 1, 3, ROAD_SURFACE_Z, ROAD_SURFACE_Z + 1, FK_CrossingStripe);
		FillSide(psGround, eSide, 0, 8, 5, 7, ROAD_SURFACE_Z, ROAD_SURFACE_Z + 1, FK_CrossingStripe);
		break;
	}

	for (iSide = 0; iSide < CS_Max; iSide++)
	{
		if ((psFeatures->uiKerbs & (1 << iSide)) != 0)
		{
			FillSide(psGround, (ECitySide)iSide, 0, 8, 0, 1, ROAD_SURFACE_Z, ROAD_SURFACE_Z + 1, FK_Gutter);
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
	FillPattern(psGround, 0, 0, 0, 8, 8, PAVEMENT_SURFACE_Z, FK_Asphalt);
	FillPattern(psGround, 0, 0, PAVEMENT_SURFACE_Z, 8, 8, PAVEMENT_SURFACE_Z + 1, FK_Cobble);
	FillSide(psGround, (ECitySide)psFeatures->uiLineSide, 0, 8, 0, 1, PAVEMENT_SURFACE_Z, PAVEMENT_SURFACE_Z + 1, FK_Gutter);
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
	uint16		uiKerb;

	FillPattern(psGround, 0, 0, 0, 8, 8, PAVEMENT_SURFACE_Z, FK_Concrete);
	FillPattern(psGround, 0, 0, PAVEMENT_SURFACE_Z, 8, 8, PAVEMENT_SURFACE_Z + 1, FK_PavingSlab);

	for (iSide = 0; iSide < CS_Max; iSide++)
	{
		if ((psFeatures->uiCrossings & (1 << iSide)) != 0)
		{
			FillSide(psGround, (ECitySide)iSide, 0, 8, 1, 3, PAVEMENT_SURFACE_Z, PAVEMENT_SURFACE_Z + 1, FK_TactilePaving);
		}
	}
	for (iSide = 0; iSide < CS_Max; iSide++)
	{
		iMask = 1 << iSide;
		eSide = (ECitySide)iSide;
		if ((psFeatures->uiKerbs & iMask) != 0)
		{
			uiKerb = ((psFeatures->uiDropped & iMask) != 0) ? FK_DroppedKerb : FK_ConcreteKerb;
			FillSide(psGround, eSide, 0, 8, 0, 1, PAVEMENT_SURFACE_Z, PAVEMENT_SURFACE_Z + 1, uiKerb);
		}
		if ((psFeatures->uiCorners & iMask) != 0)
		{
			FillSide(psGround, eSide, 0, 1, 0, 1, PAVEMENT_SURFACE_Z, PAVEMENT_SURFACE_Z + 1, FK_ConcreteKerb);
		}
	}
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
		FillPattern(psPattern, 0, 0, 0, 8, 8, PAVEMENT_SURFACE_Z + 1, FK_Earth);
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
	*puiTurn = (psFeatures->uiLineSide + 2) & 3;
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
	SFinePattern		sPattern;
	STurnedPattern*		psMade;
	bool				bAdded;
	uint16				uiProp;
	uint8				uiTurn;
	int32				x;
	int32				y;

	for (y = 0; y < mpcLayout->GetDepth(); y++)
	{
		for (x = 0; x < mpcLayout->GetWidth(); x++)
		{
			GetFeatures(x, y, &sFeatures);
			psMade = mcMade.FindOrAdd(&sFeatures, &bAdded);
			if (bAdded)
			{
				MakeStreetPattern(&sFeatures, &sPattern);
				*psMade = mpcGrid->GetPatterns()->Add(&sPattern);
			}
			mpcGrid->SetColumn(x, y, psMade, 1);
			if (GetStreetProp(&sFeatures, &uiProp, &uiTurn))
			{
				mpcGrid->PutProp(x, y, 0, GetPropDesign(uiProp, GetChance(mpcLayout->GetCell(x, y)->uiRoad, uiProp, STREET_DESIGNS)), uiTurn);
			}
		}
	}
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
// Whether a vehicle may stand in this cell of a street, by its kerb on that
// side: not by a crossing, an alley's mouth or a hydrant, and not on a slope.
//
//////////////////////////////////////////////////////////////////////////
bool CStreetBuilder::IsParking(int32 x, int32 y, ECitySide eKerb)
{
	SStreetFeatures	sFeatures;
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
	sStep = GetSideStep(eKerb);
	GetFeatures(x + sStep.x, y + sStep.y, &sFeatures);
	return (sFeatures.uiDropped == 0) && (sFeatures.uiThing != ST_Hydrant);
}


uint8 CStreetBuilder::GetParkedKind(int32 x, int32 y, ECitySide eKerb)
{
	SInt32Vec2	sStep;
	size		uiLot;
	uint8		uiKind;
	int32		i;

	sStep = GetSideStep(eKerb);
	for (i = 1; i <= PAVEMENT_MOST; i++)
	{
		if (!mpcLayout->IsInside(x + i * sStep.x, y + i * sStep.y))
		{
			return VK_Max;
		}
		uiLot = mpcLayout->GetCell(x + i * sStep.x, y + i * sStep.y)->uiLot;
		if (uiLot != CITY_NONE)
		{
			uiKind = GetServiceVehicle(mpcLayout->GetLots()->Get(uiLot)->eUse);
			return ((uiKind == VK_Police) || (uiKind == VK_Ambulance)) && (GetChance(x, y, PARKING_CHANCES + 4) < SERVICE_CHANCE) ? uiKind : (uint8)VK_Max;
		}
	}
	return VK_Max;
}


//////////////////////////////////////////////////////////////////////////
//
// Vehicles along the kerbs of the streets, once the ground has its heights.
// Traffic keeps to the left, so what's parked points the way that has the
// kerb on its left.  Some streets have more than others.
//
//////////////////////////////////////////////////////////////////////////
void CStreetBuilder::Park(CBusLines* pcBuses)
{
	static const uint8	auiKinds[] = {0, 0, 0, 1, 1, 1, 2, 2, 3};
	SInt32Vec2			sStep;
	SInt32Vec2			sBefore;
	ECitySide			eSide;
	uint8				uiKind;
	bool				bRoom;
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
				eSide = (ECitySide)((iKerb + 1) & 3);
				sStep = GetSideStep(eSide);
				iChance = GetChance(x, y, PARKING_CHANCES);
				if ((((sStep.x != 0) ? x : y) % PARKING_EVERY != 0) || (iChance >= 15 + GetChance(mpcLayout->GetCell(x, y)->uiRoad, iKerb, PARKING_CHANCES + 1) * 7 / 10))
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
				if (bRoom && (mpcGrid->GetGroundHeight(x, y) == mpcGrid->GetGroundHeight(sBefore.x, sBefore.y)) && (mpcGrid->GetGroundLevel(x, y) == mpcGrid->GetGroundLevel(sBefore.x, sBefore.y)))
				{
					uiKind = GetParkedKind(x, y, (ECitySide)iKerb);
					uiKind = (uiKind != VK_Max) ? uiKind : auiKinds[GetChance(x, y, PARKING_CHANCES + 2) % (sizeof(auiKinds) / sizeof(auiKinds[0]))];
					mpcGrid->PutVehicle(x, y, mpcGrid->GetGroundLevel(x, y), uiKind, PickVehicleColour(uiKind, GetChance(x, y, PARKING_CHANCES + 3) * 9 / 10), eSide);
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
		}
	}

	psCell = mpcLayout->GetCell(x, y);
	if ((psCell->uiMarks & (LAYOUT_ALONG_X | LAYOUT_ALONG_Y)) == (LAYOUT_ALONG_X | LAYOUT_ALONG_Y))
	{
		return;
	}

	bAlongX = (psCell->uiMarks & LAYOUT_ALONG_X) != 0;
	uiNear = bAlongX ? CS_North : CS_West;	//The side of the road that places across it are counted from.
	uiFar = bAlongX ? CS_South : CS_East;
	if ((psCell->uiMarks & LAYOUT_CROSSING) != 0)
	{
		psDest->uiLine = SL_Crossing;
		psDest->uiLineSide = bAlongX ? CS_North : CS_East;
		return;
	}

	psRoad = mpcLayout->GetRoads()->Get(psCell->uiRoad);
	iAcross = (bAlongX ? (y - psRoad->cRect.GetTop()) : (x - psRoad->cRect.GetLeft())) - gasRoadKinds[psRoad->eKind].iPavement;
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
	iAcross = psRoad->bAlongX ? (y - psRoad->cRect.GetTop()) : (x - psRoad->cRect.GetLeft());
	iAlong = psRoad->bAlongX ? (x - psRoad->cRect.GetLeft()) : (y - psRoad->cRect.GetTop());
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
	if ((iAcross == 1) && ((psRoad->bAlongX ? psRoad->cRect.GetHeight() : psRoad->cRect.GetWidth()) > 2))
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
	for (iSide = 0; iSide < CS_Max; iSide++)
	{
		iMask = 1 << iSide;
		sStep = GetSideStep((ECitySide)iSide);
		if (IsRoadway(x + sStep.x, y + sStep.y))
		{
			psDest->uiKerbs |= iMask;
			iKerbs++;
			iKerb = iSide;
			psNext = mpcLayout->GetCell(x + sStep.x, y + sStep.y);
			if ((psNext->uiMarks & LAYOUT_CROSSING) != 0)
			{
				psDest->uiDropped |= iMask;
				psDest->uiCrossings |= iMask;
			}
			else if (IsAlleyBehind(x, y, (ECitySide)iSide))
			{
				psDest->uiDropped |= iMask;
			}
			continue;
		}

		//The corner this side starts at is between it and the side before.
		sBefore = GetSideStep((ECitySide)((iSide + 3) & 3));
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
			iMask = (1 << iSide) | (1 << ((iSide + 3) & 3));
			sStep = GetSideStep((ECitySide)iSide);
			if ((psDest->uiCrossings == iMask) && ((mpcLayout->GetGround(x + sStep.x, y + sStep.y) == CG_Arterial) || (mpcLayout->GetGround(x + GetSideStep((ECitySide)((iSide + 3) & 3)).x, y + GetSideStep((ECitySide)((iSide + 3) & 3)).y) == CG_Arterial)))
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
// Whether an alley meets the pavement behind this kerb.
//
//////////////////////////////////////////////////////////////////////////
bool CStreetBuilder::IsAlleyBehind(int32 x, int32 y, ECitySide eKerb)
{
	SInt32Vec2	sStep;
	int32		i;

	sStep = GetSideStep(eKerb);
	for (i = 1; mpcLayout->GetGround(x - i * sStep.x, y - i * sStep.y) == CG_Pavement; i++);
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
	SLayoutCell*	psCell;
	SInt32Vec2		sStep;
	int32			i;

	sStep = GetSideStep(eKerb);
	for (i = 1; mpcLayout->GetGround(x - i * sStep.x, y - i * sStep.y) == CG_Pavement; i++);
	psCell = mpcLayout->GetCell(x - i * sStep.x, y - i * sStep.y);
	if ((psCell == NULL) || (psCell->uiDistrict == CITY_NONE))
	{
		return CD_LightHousing;
	}
	return mpcLayout->GetDistricts()->Get(psCell->uiDistrict)->eKind;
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
	int32			iAlong;
	bool			bBusy;

	iAlong = (((eKerb == CS_North) || (eKerb == CS_South)) ? x : y) + eKerb * 5;
	eDistrict = GetDistrictBehind(x, y, eKerb);
	bBusy = (eDistrict == CD_DenseCommerce) || (eDistrict == CD_LightCommerce);

	psDest->uiThingSide = (uint8)eKerb;
	if (iAlong % STREET_LAMP_EVERY == 0)
	{
		psDest->uiThing = ST_Lamp;
	}
	else if (iAlong % STREET_BIN_EVERY == 5)
	{
		psDest->uiThing = ST_Bin;
	}
	else if (iAlong % STREET_HYDRANT_EVERY == 19)
	{
		psDest->uiThing = ST_Hydrant;
	}
	else if (bBusy && (iAlong % STREET_TERMINAL_EVERY == 36))
	{
		psDest->uiThing = ST_Terminal;
	}
	else if (!bBusy && (iAlong % STREET_BENCH_EVERY == 8))
	{
		psDest->uiThing = ST_Bench;
	}
	else if (bBusy && (iAlong % STREET_METER_EVERY == 3))
	{
		psDest->uiThing = ST_Meter;
	}
	else
	{
		psDest->uiThingSide = 0;
	}
}

