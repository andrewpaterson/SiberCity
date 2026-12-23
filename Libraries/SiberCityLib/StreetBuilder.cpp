/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela SiberCityLib

Codaphela SiberCityLib is free software: you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela SiberCityLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with Codaphela SiberCityLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include <string.h>
#include "StreetBuilder.h"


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
// of the line.  What stands in it is against the wall on the other.
//
//////////////////////////////////////////////////////////////////////////
void MakeAlley(SStreetFeatures* psFeatures, SFinePattern* psGround)
{
	ECitySide	eWall;

	FillPattern(psGround, 0, 0, 0, 8, 8, PAVEMENT_SURFACE_Z, FK_Asphalt);
	FillPattern(psGround, 0, 0, PAVEMENT_SURFACE_Z, 8, 8, PAVEMENT_SURFACE_Z + 1, FK_Cobble);
	FillSide(psGround, (ECitySide)psFeatures->uiLineSide, 0, 8, 0, 1, PAVEMENT_SURFACE_Z, PAVEMENT_SURFACE_Z + 1, FK_Gutter);

	eWall = (ECitySide)((psFeatures->uiLineSide + 2) & 3);
	if (psFeatures->uiThing == ST_Rubbish)
	{
		FillSide(psGround, eWall, 1, 4, 0, 3, 2, 4, FK_CardboardBox);
		FillSide(psGround, eWall, 2, 4, 0, 2, 4, 5, FK_NewspaperPile);
		FillSide(psGround, eWall, 4, 7, 0, 3, 2, 3, FK_Rubbish);
		FillSide(psGround, eWall, 5, 7, 0, 2, 3, 4, FK_Rubbish);
	}
	else if (psFeatures->uiThing == ST_SteamVent)
	{
		FillSide(psGround, eWall, 2, 6, 0, 2, 2, 3, FK_Concrete);
		FillSide(psGround, eWall, 3, 5, 0, 2, 3, 6, FK_SteamPipe);
		FillSide(psGround, eWall, 3, 5, 0, 2, 6, 7, FK_SteamVent);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Something on a pavement, by the side its kerb is on: iIn 0 is the kerb.
//
//////////////////////////////////////////////////////////////////////////
void MakePavementThing(uint8 uiThing, ECitySide eKerb, SFinePattern* pasLevels)
{
	switch (uiThing)
	{
	case ST_Lamp:
		FillSide(&pasLevels[0], eKerb, 3, 5, 1, 3, 2, 3, FK_LampPost);
		FillSide(&pasLevels[0], eKerb, 3, 4, 1, 2, 3, 8, FK_LampPost);
		FillSide(&pasLevels[1], eKerb, 3, 4, 1, 2, 0, 8, FK_LampPost);
		FillSide(&pasLevels[2], eKerb, 3, 4, 1, 2, 0, 6, FK_LampPost);
		FillSide(&pasLevels[2], eKerb, 3, 4, 0, 4, 6, 7, FK_LampPost);
		FillSide(&pasLevels[2], eKerb, 3, 4, 0, 1, 5, 6, FK_StreetLamp);
		FillSide(&pasLevels[2], eKerb, 3, 4, 3, 4, 5, 6, FK_StreetLamp);
		break;
	case ST_Bin:
		FillSide(&pasLevels[0], eKerb, 3, 5, 2, 4, 2, 6, FK_Bin);
		break;
	case ST_Hydrant:
		FillSide(&pasLevels[0], eKerb, 3, 5, 2, 4, 2, 3, FK_FireHydrant);
		FillSide(&pasLevels[0], eKerb, 3, 4, 2, 3, 3, 6, FK_FireHydrant);
		break;
	case ST_Meter:
		FillSide(&pasLevels[0], eKerb, 4, 5, 1, 2, 2, 6, FK_Pole);
		FillSide(&pasLevels[0], eKerb, 4, 5, 1, 2, 6, 8, FK_ParkingMeter);
		break;
	case ST_Terminal:
		//A booth with its back to the road, used from the pavement: a hood over a screen and keyboard.
		FillSide(&pasLevels[0], eKerb, 2, 6, 1, 3, 2, 8, FK_PublicTerminalBooth);
		FillSide(&pasLevels[0], eKerb, 2, 6, 3, 4, 2, 5, FK_PublicTerminalBooth);
		FillSide(&pasLevels[0], eKerb, 2, 6, 3, 4, 5, 6, FK_Keyboard);
		FillSide(&pasLevels[0], eKerb, 5, 6, 3, 4, 5, 6, FK_CoinSlot);
		FillSide(&pasLevels[0], eKerb, 3, 5, 2, 3, 6, 8, FK_ComputerTerminalDisplay);
		FillSide(&pasLevels[1], eKerb, 2, 6, 1, 4, 0, 1, FK_PublicTerminalBooth);
		FillSide(&pasLevels[1], eKerb, 2, 6, 3, 4, 1, 2, FK_BacklitSignBox);
		break;
	case ST_Bench:
		FillSide(&pasLevels[0], eKerb, 1, 2, 2, 4, 2, 3, FK_SteelGirder);
		FillSide(&pasLevels[0], eKerb, 6, 7, 2, 4, 2, 3, FK_SteelGirder);
		FillSide(&pasLevels[0], eKerb, 1, 7, 2, 4, 3, 4, FK_Bench);
		FillSide(&pasLevels[0], eKerb, 1, 7, 2, 3, 4, 6, FK_Bench);
		break;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void MakePavement(SStreetFeatures* psFeatures, SFinePattern* pasLevels)
{
	ECitySide	eSide;
	int32		iSide;
	int32		iMask;
	uint16		uiKerb;

	FillPattern(&pasLevels[0], 0, 0, 0, 8, 8, PAVEMENT_SURFACE_Z, FK_Concrete);
	FillPattern(&pasLevels[0], 0, 0, PAVEMENT_SURFACE_Z, 8, 8, PAVEMENT_SURFACE_Z + 1, FK_PavingSlab);

	for (iSide = 0; iSide < CS_Max; iSide++)
	{
		if ((psFeatures->uiCrossings & (1 << iSide)) != 0)
		{
			FillSide(&pasLevels[0], (ECitySide)iSide, 0, 8, 1, 3, PAVEMENT_SURFACE_Z, PAVEMENT_SURFACE_Z + 1, FK_TactilePaving);
		}
	}
	for (iSide = 0; iSide < CS_Max; iSide++)
	{
		iMask = 1 << iSide;
		eSide = (ECitySide)iSide;
		if ((psFeatures->uiKerbs & iMask) != 0)
		{
			uiKerb = ((psFeatures->uiDropped & iMask) != 0) ? FK_DroppedKerb : FK_ConcreteKerb;
			FillSide(&pasLevels[0], eSide, 0, 8, 0, 1, PAVEMENT_SURFACE_Z, PAVEMENT_SURFACE_Z + 1, uiKerb);
		}
		if ((psFeatures->uiCorners & iMask) != 0)
		{
			FillSide(&pasLevels[0], eSide, 0, 1, 0, 1, PAVEMENT_SURFACE_Z, PAVEMENT_SURFACE_Z + 1, FK_ConcreteKerb);
		}
	}

	eSide = (ECitySide)psFeatures->uiThingSide;
	if (psFeatures->uiThing == ST_TrafficLight)
	{
		//By the corner the thing's side starts at.
		FillSide(&pasLevels[0], eSide, 1, 2, 1, 2, 2, 8, FK_Pole);
		FillSide(&pasLevels[1], eSide, 1, 2, 1, 2, 0, 3, FK_Pole);
		FillSide(&pasLevels[1], eSide, 1, 2, 1, 2, 3, 6, FK_TrafficLight);
		FillSide(&pasLevels[1], eSide, 1, 2, 1, 2, 5, 6, FK_LitTrafficLight);
	}
	else
	{
		MakePavementThing(psFeatures->uiThing, eSide, pasLevels);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The STREET_LEVELS patterns of a cell with these features.
//
//////////////////////////////////////////////////////////////////////////
void MakeStreetPatterns(SStreetFeatures* psFeatures, SFinePattern* pasLevels)
{
	int32	i;

	for (i = 0; i < STREET_LEVELS; i++)
	{
		ClearPattern(&pasLevels[i]);
	}

	switch (psFeatures->uiGround)
	{
	case CG_Arterial:
	case CG_Street:
		MakeCarriageway(psFeatures, &pasLevels[0]);
		break;
	case CG_Alley:
		MakeAlley(psFeatures, &pasLevels[0]);
		break;
	case CG_Pavement:
		MakePavement(psFeatures, pasLevels);
		break;
	default:
		FillPattern(&pasLevels[0], 0, 0, 0, 8, 8, PAVEMENT_SURFACE_Z + 1, FK_Earth);
		break;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CStreetBuilder::Init(CCityLayout* pcLayout, CCityGrid* pcGrid)
{
	mpcLayout = pcLayout;
	mpcGrid = pcGrid;
	mcMade.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CStreetBuilder::Kill(void)
{
	mcMade.Kill();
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
	SStreetPatterns*	psMade;
	SFinePattern		asLevels[STREET_LEVELS];
	bool				bAdded;
	int32				i;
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
				MakeStreetPatterns(&sFeatures, asLevels);
				for (i = 0; i < STREET_LEVELS; i++)
				{
					psMade->asLevels[i] = mpcGrid->GetPatterns()->Add(&asLevels[i]);
				}
			}
			mpcGrid->SetColumn(x, y, psMade->asLevels, STREET_LEVELS);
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
	if (psRoad->bAlongX)
	{
		psDest->uiLineSide = (iAcross == 0) ? CS_South : CS_North;
	}
	else
	{
		psDest->uiLineSide = (iAcross == 0) ? CS_East : CS_West;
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
// The district of the lot behind the pavement, housing if there is none.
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
		return CD_Housing;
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
	bBusy = (eDistrict == CD_Core) || (eDistrict == CD_Commerce);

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

