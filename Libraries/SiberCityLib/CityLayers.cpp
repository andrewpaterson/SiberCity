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
#include <string.h>
#include "BaseLib/IntegerHelper.h"
#include "CityLayers.h"
#include "City.h"
#include "TableRows.h"
#include "Props.h"


#define PASSING_VEHICLE		3		//Of a vehicle or someone on foot that's in a square at the minute, in an hour's 60 of them.
#define PASSING_PERSON		1
#define TRAFFIC_ARTERIAL	3		//What each game cell of a road is reckoned to have before any's been counted.
#define TRAFFIC_STREET		1
#define TRAFFIC_KEEPS		3		//Of four parts of what a square's traffic was, how many an hour leaves.
#define CRIME_PARTS			128
#define CRIME_NEAR			3		//In the squares around where it happened it's one part in this of what it is there.
#define CRIME_FADES			64		//One part in this goes each hour: half of it in two days.
#define POLLUTION_TRAFFIC	3		//One part in this of a square's traffic is as bad as so much from works.
#define POLLUTION_REACH		2		//Squares each way that it's spread over,
#define POLLUTION_TIMES		2		//and how many times.
#define POLLUTION_PARTS		64		//Of one, while it's being spread.
#define POLLUTION_HOW		3		//Times what's left once it's spread.
#define STATION_NEAR		14		//Squares that a station's worth something for,
#define STATION_WORTH		70		//and how much beside it.
#define LAND_WORTH			150		//Clean, quiet and far from any station.
#define RENT_LEAST			70		//Of RENT_AS_LISTED: for land that's worth nothing,
#define RENT_RANGE			60		//and what the best adds to that.
#define SAFE_DARK			30		//What's taken off by night,
#define SAFE_NO_LAMP		30		//where there's no lamp either,
#define SAFE_ALONE			15		//and with nobody else about.
#define SAFE_POLICE			70		//What police in sight put back.
#define SAFE_COMPANY		4		//People.


//How much a square that's all one kind of lot fouls the air.
static const struct
{
	uint8	uiUse;
	uint8	uiHow;
}
gasLotWorks[] =
{
	{LU_PowerStation,	255},
	{LU_Factory,		170},
	{LU_Warehouse,		50},
	{LU_Undercroft,		110},	//The motorway's over it.
	{LU_Slip,			90},
	{LU_Arch,			40},
	{LU_DataHall,		25},
	{LU_CarPark,		25},
};


//////////////////////////////////////////////////////////////////////////
//
// As far as the most it holds.
//
//////////////////////////////////////////////////////////////////////////
static void AddUpTo(uint8* puiSum, int32 iBy) { *puiSum = (uint8)Lesser(*puiSum + iBy, UINT8_MAX); }
static void AddUpTo(uint16* puiSum, int32 iBy) { *puiSum = (uint16)Lesser(*puiSum + iBy, UINT16_MAX); }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCityLayers::Init(void)
{
	msSize.Init(0, 0);
	mauiPassing.Init();
	mauiOut.Init();
	mauiWatched.Init();
	mauiTraffic.Init();
	mauiCrime.Init();
	mauiPollution.Init();
	mauiLandValue.Init();
	mauiGangs.Init();
	mauiWorks.Init();
	mauiStations.Init();
	mauiLamps.Init();
	mauiSpread.Init();
	mauiLine.Init();
	muiHours = 0;
	muiCrimes = 0;
	muiGangChanges = 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCityLayers::Kill(void)
{
	mauiLine.Kill();
	mauiSpread.Kill();
	mauiLamps.Kill();
	mauiStations.Kill();
	mauiWorks.Kill();
	mauiGangs.Kill();
	mauiLandValue.Kill();
	mauiPollution.Kill();
	mauiCrime.Kill();
	mauiTraffic.Kill();
	mauiWatched.Kill();
	mauiOut.Kill();
	mauiPassing.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// One for each square, all 0.
//
//////////////////////////////////////////////////////////////////////////
template<class M>
void CCityLayers::AddSquares(CArrayTemplate<M>* paDest)
{
	paDest->ReInit();
	paDest->AddNum((size)msSize.x * msSize.y);
	paDest->Zero();
}


//////////////////////////////////////////////////////////////////////////
//
// Its traffic is what its roads would have, and there's been no trouble yet, unless what was counted has been loaded.
//
//////////////////////////////////////////////////////////////////////////
void CCityLayers::Make(CCity* pcCity)
{
	size	uiSquares;
	size	ui;
	uint8	uiNobodys;
	bool	bLoaded;

	msSize.Init(pcCity->GetLayout()->GetWidth() >> LAYER_SHIFT, pcCity->GetLayout()->GetDepth() >> LAYER_SHIFT);
	uiSquares = (size)msSize.x * msSize.y;
	bLoaded = mauiTraffic.NumElements() == uiSquares;
	uiNobodys = UINT8_MAX;
	if (!bLoaded)
	{
		AddSquares(&mauiPassing);
		AddSquares(&mauiOut);
		AddSquares(&mauiWatched);
		AddSquares(&mauiTraffic);
		AddSquares(&mauiCrime);
		AddSquares(&mauiPollution);
		AddSquares(&mauiLandValue);
		mauiGangs.ReInit();
		for (ui = 0; ui < uiSquares; ui++)
		{
			mauiGangs.Add(&uiNobodys);
		}
		MakeTraffic(pcCity);
	}
	AddSquares(&mauiWorks);
	AddSquares(&mauiStations);
	AddSquares(&mauiLamps);
	AddSquares(&mauiSpread);
	mauiLine.ReInit();
	mauiLine.AddNum(Greater(msSize.x, msSize.y));
	MakeWorks(pcCity);
	MakeStations(pcCity);
	MakeLamps(pcCity);
	if (!bLoaded)
	{
		SetPollution();
		SetLandValue();
	}
	muiHours++;
}


//////////////////////////////////////////////////////////////////////////
//
// What changes.  Make has the rest from the city.
//
//////////////////////////////////////////////////////////////////////////
bool CCityLayers::Save(CObjectWriter* pcFile)
{
	ReturnOnFalse(mauiPassing.Write(pcFile));
	ReturnOnFalse(mauiOut.Write(pcFile));
	ReturnOnFalse(mauiWatched.Write(pcFile));
	ReturnOnFalse(mauiTraffic.Write(pcFile));
	ReturnOnFalse(mauiCrime.Write(pcFile));
	ReturnOnFalse(mauiPollution.Write(pcFile));
	return mauiLandValue.Write(pcFile) && mauiGangs.Write(pcFile);
}


//////////////////////////////////////////////////////////////////////////
//
// Before Make.
//
//////////////////////////////////////////////////////////////////////////
bool CCityLayers::Load(CObjectReader* pcFile)
{
	ReturnOnFalse(mauiPassing.Read(pcFile));
	ReturnOnFalse(mauiOut.Read(pcFile));
	ReturnOnFalse(mauiWatched.Read(pcFile));
	ReturnOnFalse(mauiTraffic.Read(pcFile));
	ReturnOnFalse(mauiCrime.Read(pcFile));
	ReturnOnFalse(mauiPollution.Read(pcFile));
	return mauiLandValue.Read(pcFile) && mauiGangs.Read(pcFile);
}


//////////////////////////////////////////////////////////////////////////
//
// The square a game cell's in, or the nearest to it if it's outside the city.
//
//////////////////////////////////////////////////////////////////////////
size CCityLayers::GetSquare(SInt32Vec2 sCell)
{
	int32	x;
	int32	y;

	x = Lesser(Greater(sCell.x, 0) >> LAYER_SHIFT, msSize.x - 1);
	y = Lesser(Greater(sCell.y, 0) >> LAYER_SHIFT, msSize.y - 1);
	return (size)y * msSize.x + x;
}


//////////////////////////////////////////////////////////////////////////
//
// How bad the air is from a use's lots.
//
//////////////////////////////////////////////////////////////////////////
static uint8 GetWorksHow(int32 iUse)
{
	size	ui;

	for (ui = 0; ui < NUM_ROWS(gasLotWorks); ui++)
	{
		if (gasLotWorks[ui].uiUse == iUse)
		{
			return gasLotWorks[ui].uiHow;
		}
	}
	return 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCityLayers::MakeWorks(CCity* pcCity)
{
	CArrayTemplate<uint32>	auiHow;
	uint16					uiLot;
	size					ui;
	int32					x;
	int32					y;

	auiHow.Init();
	auiHow.AddNum(mauiWorks.NumElements());
	auiHow.Zero();
	for (y = 0; y < pcCity->GetLayout()->GetDepth(); y++)
	{
		for (x = 0; x < pcCity->GetLayout()->GetWidth(); x++)
		{
			uiLot = pcCity->GetLayout()->GetCell(x, y)->uiLot;
			if (uiLot != CITY_NONE)
			{
				*auiHow.Get(GetSquare(SInt32Vec2(x, y))) += GetWorksHow(pcCity->GetLayout()->GetLots()->Get(uiLot)->eUse);
			}
		}
	}
	for (ui = 0; ui < auiHow.NumElements(); ui++)
	{
		*mauiWorks.Get(ui) = (uint8)(*auiHow.Get(ui) / (LAYER_CELLS * LAYER_CELLS));
	}
	auiHow.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCityLayers::MakeTraffic(CCity* pcCity)
{
	uint8*	puiTraffic;
	uint8	uiGround;
	int32	x;
	int32	y;

	for (y = 0; y < pcCity->GetLayout()->GetDepth(); y++)
	{
		for (x = 0; x < pcCity->GetLayout()->GetWidth(); x++)
		{
			uiGround = (uint8)pcCity->GetLayout()->GetGround(x, y);
			puiTraffic = mauiTraffic.Get(GetSquare(SInt32Vec2(x, y)));
			if (uiGround == CG_Arterial)
			{
				AddUpTo(puiTraffic, TRAFFIC_ARTERIAL);
			}
			else if (uiGround == CG_Street)
			{
				AddUpTo(puiTraffic, TRAFFIC_STREET);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCityLayers::MakeStations(CCity* pcCity)
{
	SLayoutStation*	psStation;
	uint8*			puiWorth;
	size			ui;
	int32			iFar;
	int32			x;
	int32			y;

	for (ui = 0; ui < pcCity->GetLayout()->GetStations()->NumElements(); ui++)
	{
		psStation = pcCity->GetLayout()->GetStations()->Get(ui);
		for (y = 0; y < msSize.y; y++)
		{
			for (x = 0; x < msSize.x; x++)
			{
				iFar = abs(x - ((psStation->cRect.GetLeft() + psStation->cRect.GetRight()) >> (LAYER_SHIFT + 1))) + abs(y - ((psStation->cRect.GetTop() + psStation->cRect.GetBottom()) >> (LAYER_SHIFT + 1)));
				puiWorth = mauiStations.Get((size)y * msSize.x + x);
				*puiWorth = (uint8)Greater((int32)*puiWorth, (STATION_NEAR - iFar) * STATION_WORTH / STATION_NEAR);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A street's lit by a lamp in the next square too.
//
//////////////////////////////////////////////////////////////////////////
void CCityLayers::MakeLamps(CCity* pcCity)
{
	SCityProp*	psProp;
	size		uiProps;
	int32		x;
	int32		y;
	int32		iX;
	int32		iY;

	for (y = 0; y < pcCity->GetLayout()->GetDepth(); y++)
	{
		for (x = 0; x < pcCity->GetLayout()->GetWidth(); x++)
		{
			for (uiProps = pcCity->GetGrid()->GetProps(x, y, &psProp); uiProps > 0; uiProps--, psProp++)
			{
				if ((GetPlainProp(psProp->uiProp) != PR_LampPost) && (psProp->uiProp != PR_LampsAcross))
				{
					continue;
				}
				for (iY = -LAYER_CELLS / 2; iY <= LAYER_CELLS / 2; iY += LAYER_CELLS)
				{
					for (iX = -LAYER_CELLS / 2; iX <= LAYER_CELLS / 2; iX += LAYER_CELLS)
					{
						*mauiLamps.Get(GetSquare(SInt32Vec2(x + iX, y + iY))) = 1;
					}
				}
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What goes on from here is counted anew.
//
//////////////////////////////////////////////////////////////////////////
void CCityLayers::StartMinute(void)
{
	mauiOut.Zero();
	mauiWatched.Zero();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCityLayers::AddVehicle(SInt32Vec2 sCell)
{
	uint16*	puiPassing;

	puiPassing = mauiPassing.Get(GetSquare(sCell));
	AddUpTo(puiPassing, PASSING_VEHICLE);
}


//////////////////////////////////////////////////////////////////////////
//
// Someone who's out in the street.  Police are seen from the squares round theirs too.
//
//////////////////////////////////////////////////////////////////////////
void CCityLayers::AddPerson(SInt32Vec2 sCell, bool bPolice)
{
	size	uiSquare;
	int32	iX;
	int32	iY;

	uiSquare = GetSquare(sCell);
	AddUpTo(mauiPassing.Get(uiSquare), PASSING_PERSON);
	AddUpTo(mauiOut.Get(uiSquare), 1);
	if (!bPolice)
	{
		return;
	}
	for (iY = -LAYER_CELLS; iY <= LAYER_CELLS; iY += LAYER_CELLS)
	{
		for (iX = -LAYER_CELLS; iX <= LAYER_CELLS; iX += LAYER_CELLS)
		{
			*mauiWatched.Get(GetSquare(SInt32Vec2(sCell.x + iX, sCell.y + iY))) = 1;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// iHow of 255 where it happened, and less of it around there.
//
//////////////////////////////////////////////////////////////////////////
void CCityLayers::AddCrime(SInt32Vec2 sCell, int32 iHow)
{
	SInt32Vec2	sNear;
	uint16*		puiCrime;
	int32		iX;
	int32		iY;

	muiCrimes++;
	for (iY = -1; iY <= 1; iY++)
	{
		for (iX = -1; iX <= 1; iX++)
		{
			sNear.Init((sCell.x >> LAYER_SHIFT) + iX, (sCell.y >> LAYER_SHIFT) + iY);
			if ((sNear.x >= 0) && (sNear.y >= 0) && (sNear.x < msSize.x) && (sNear.y < msSize.y))
			{
				puiCrime = mauiCrime.Get((size)sNear.y * msSize.x + sNear.x);
				*puiCrime = (uint16)Lesser(*puiCrime + iHow * CRIME_PARTS / (((iX == 0) && (iY == 0)) ? 1 : CRIME_NEAR), 255 * CRIME_PARTS);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The hour's traffic is what was counted in it with some of what there was before, trouble fades, and all that comes of the
// two is worked out.
//
//////////////////////////////////////////////////////////////////////////
void CCityLayers::PassHour(void)
{
	uint8*	puiTraffic;
	uint16*	puiCrime;
	size	ui;

	for (ui = 0; ui < mauiPassing.NumElements(); ui++)
	{
		puiTraffic = mauiTraffic.Get(ui);
		*puiTraffic = (uint8)((*puiTraffic * TRAFFIC_KEEPS + Lesser((int32)*mauiPassing.Get(ui), 255) * (4 - TRAFFIC_KEEPS) + 2) >> 2);
		puiCrime = mauiCrime.Get(ui);
		*puiCrime = (uint16)(*puiCrime - (*puiCrime + CRIME_FADES - 1) / CRIME_FADES);
	}
	mauiPassing.Zero();
	SetPollution();
	SetLandValue();
	muiHours++;
}


//////////////////////////////////////////////////////////////////////////
//
// Each of a line of squares gets the mean of those near it along the line, POLLUTION_REACH each way.  Beyond the city's
// edge it's as it is at it.  There are uiLines lines of uiAlong squares: uiLineStep is from one line's first to the next's, and
// uiStep from a square to the next in its line.
//
//////////////////////////////////////////////////////////////////////////
void CCityLayers::Spread(size uiLines, size uiLineStep, size uiAlong, size uiStep)
{
	size	uiFirst;
	size	uiAt;
	size	ui;
	int32	iSum;
	int32	i;

	for (ui = 0; ui < uiLines; ui++)
	{
		uiFirst = ui * uiLineStep;
		for (uiAt = 0; uiAt < uiAlong; uiAt++)
		{
			*mauiLine.Get(uiAt) = *mauiSpread.Get(uiFirst + uiAt * uiStep);
		}
		for (uiAt = 0; uiAt < uiAlong; uiAt++)
		{
			iSum = 0;
			for (i = -POLLUTION_REACH; i <= POLLUTION_REACH; i++)
			{
				iSum += *mauiLine.Get(Lesser(Greater((int32)uiAt + i, 0), (int32)uiAlong - 1));
			}
			*mauiSpread.Get(uiFirst + uiAt * uiStep) = (uint16)(iSum / (2 * POLLUTION_REACH + 1));
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// From the works and the traffic, and it spreads to the squares round them.
//
//////////////////////////////////////////////////////////////////////////
void CCityLayers::SetPollution(void)
{
	size	ui;
	int32	i;

	for (ui = 0; ui < mauiSpread.NumElements(); ui++)
	{
		*mauiSpread.Get(ui) = (uint16)((*mauiWorks.Get(ui) + *mauiTraffic.Get(ui) / POLLUTION_TRAFFIC) * POLLUTION_PARTS);
	}
	for (i = 0; i < POLLUTION_TIMES; i++)
	{
		Spread(msSize.y, msSize.x, msSize.x, 1);
		Spread(msSize.x, 1, msSize.y, msSize.x);
	}
	for (ui = 0; ui < mauiSpread.NumElements(); ui++)
	{
		*mauiPollution.Get(ui) = (uint8)Lesser(*mauiSpread.Get(ui) * POLLUTION_HOW / POLLUTION_PARTS, 255);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The cleaner and the quieter the more, and near a station more again.
//
//////////////////////////////////////////////////////////////////////////
void CCityLayers::SetLandValue(void)
{
	size	ui;
	int32	iWorth;

	for (ui = 0; ui < mauiLandValue.NumElements(); ui++)
	{
		iWorth = LAND_WORTH + *mauiStations.Get(ui) - *mauiPollution.Get(ui) / 2 - *mauiCrime.Get(ui) / (2 * CRIME_PARTS);
		*mauiLandValue.Get(ui) = (uint8)Lesser(Greater(iWorth, 0), 255);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Any of the four that are worked out here, 0 for the rest.
//
//////////////////////////////////////////////////////////////////////////
uint8 CCityLayers::Get(uint8 uiLayer, SInt32Vec2 sCell)
{
	size	uiSquare;

	uiSquare = GetSquare(sCell);
	switch (uiLayer)
	{
	case CITY_LAYER_TRAFFIC:	return *mauiTraffic.Get(uiSquare);
	case CITY_LAYER_CRIME:		return (uint8)(*mauiCrime.Get(uiSquare) / CRIME_PARTS);
	case CITY_LAYER_POLLUTION:	return *mauiPollution.Get(uiSquare);
	case CITY_LAYER_LAND_VALUE:	return *mauiLandValue.Get(uiSquare);
	default:					return 0;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Another number whenever a layer may not be as it was: trouble shows as soon as it happens, and the rest once an hour.
//
//////////////////////////////////////////////////////////////////////////
uint32 CCityLayers::GetChanges(uint8 uiLayer) { return muiHours + ((uiLayer == CITY_LAYER_CRIME) ? muiCrimes : 0); }


//////////////////////////////////////////////////////////////////////////
//
// Of RENT_AS_LISTED, what a home there costs.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityLayers::GetRentPart(SInt32Vec2 sCell) { return RENT_LEAST + *mauiLandValue.Get(GetSquare(sCell)) * RENT_RANGE / 255; }


//////////////////////////////////////////////////////////////////////////
//
// How safe someone feels out in the street there, 255 for as safe as can be: by what's happened there lately, the dark, the
// lamps, who else is about and whether there are police.
//
//////////////////////////////////////////////////////////////////////////
uint8 CCityLayers::GetSafety(SInt32Vec2 sCell, bool bDark)
{
	size	uiSquare;
	int32	iSafe;

	uiSquare = GetSquare(sCell);
	iSafe = 255 - *mauiCrime.Get(uiSquare) / (2 * CRIME_PARTS);
	if (bDark)
	{
		iSafe -= SAFE_DARK + ((*mauiLamps.Get(uiSquare) == 0) ? SAFE_NO_LAMP : 0) + ((*mauiOut.Get(uiSquare) < SAFE_COMPANY) ? SAFE_ALONE : 0);
	}
	iSafe += (*mauiWatched.Get(uiSquare) != 0) ? SAFE_POLICE : 0;
	return (uint8)Lesser(Greater(iSafe, 0), 255);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
uint8 CCityLayers::GetGang(SInt32Vec2 sCell) { return *mauiGangs.Get(GetSquare(sCell)); }
int32 CCityLayers::GetFarFrom(uint8 uiGang, SInt32Vec2 sCell)
{
	uint8*	puiGang;
	int32	iNearest;
	int32	iDown;
	int32	x;
	int32	y;

	iNearest = INT32_MAX;
	for (y = 0; y < msSize.y; y++)
	{
		iDown = abs((y << LAYER_SHIFT) - sCell.y);
		if (iDown >= iNearest)
		{
			continue;
		}
		puiGang = mauiGangs.Get((size)y * msSize.x);
		for (x = 0; x < msSize.x; x++)
		{
			if (puiGang[x] == uiGang)
			{
				iNearest = Lesser(iNearest, iDown + abs((x << LAYER_SHIFT) - sCell.x));
			}
		}
	}
	return iNearest;
}
uint32 CCityLayers::GetGangChanges(void) const { return muiGangChanges; }
void CCityLayers::SetGang(SInt32Vec2 sCell, uint8 uiGang)
{
	*mauiGangs.Get(GetSquare(sCell)) = uiGang;
	muiGangChanges++;
}


//////////////////////////////////////////////////////////////////////////
//
// Its first game cell of each.
//
//////////////////////////////////////////////////////////////////////////
void CCityLayers::FindSquaresOf(uint8 uiGang, CArrayTemplate<SInt32Vec2>* pasDest)
{
	SInt32Vec2	sCell;
	size		ui;

	for (ui = 0; ui < mauiGangs.NumElements(); ui++)
	{
		if (*mauiGangs.Get(ui) == uiGang)
		{
			sCell.Init((int32)(ui % msSize.x) << LAYER_SHIFT, (int32)(ui / msSize.x) << LAYER_SHIFT);
			pasDest->Add(&sCell);
		}
	}
}

