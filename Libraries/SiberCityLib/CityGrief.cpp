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
#include "CityBehaviour.h"
#include "CityRooms.h"


#define FLOWERS_LAST		6		//Days that they lie there for.
#define HOLDING_FAR			2		//Fine cells between two who hold each other,
#define MOURNING_FAR		3		//and from whoever has died to those who've come to them.


//////////////////////////////////////////////////////////////////////////
//
// Where flowers are laid for somebody: where they died if anybody may go there, or else in the street outside.
//
//////////////////////////////////////////////////////////////////////////
SPlace CCityBehaviour::GetSpotOf(const SDead* psDead)
{
	uint16	uiUnit;

	uiUnit = GetUnitAt(psDead->sPlace);
	if ((GetPlaceStorey(psDead->sPlace) != CITY_PLACE_INSIDE) && ((uiUnit == CITY_NONE) || IsOpenKind(msParts.pcCity->GetRooms()->GetHome(uiUnit)->uiKind)))
	{
		return psDead->sPlace;
	}
	return GetStreetPlace(msParts.pcWays->GetStreetCell(psDead->sPlace));
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::FindSpot(uint16, const SDead* psDead, SPlace* psDest)
{
	*psDest = GetSpotOf(psDead);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Before the wall of lights that's nearest to where they died.  False in a city that has none.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::FindRest(uint16, const SDead* psDead, SPlace* psDest)
{
	SHomeThing*	psWall;
	SHomeThing*	psNearest;
	SInt32Vec2	sFrom;
	size		ui;
	int32		iNearest;
	int32		iFar;

	sFrom = msParts.pcWays->GetStreetCell(psDead->sPlace);
	psNearest = NULL;
	iNearest = INT32_MAX;
	for (ui = 0; ui < mcThings.NumWalls(); ui++)
	{
		psWall = mcThings.GetWall(ui);
		iFar = GetCellsApart(sFrom, psWall->sCell);
		if (iFar < iNearest)
		{
			iNearest = iFar;
			psNearest = psWall;
		}
	}
	if (psNearest == NULL)
	{
		return false;
	}
	*psDest = GetPlaceOfProp(psNearest->sCell, psNearest->psProp);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether there's nobody they'd have to ask to be let in by, wherever somebody is.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::MayComeTo(uint16 uiWho, uint16 uiThem)
{
	uint16	uiUnit;

	uiUnit = GetUnitAt(GetPlace(uiThem));
	return (uiUnit == CITY_NONE) || KnowsCode(uiWho, uiUnit) || !MustKnock(uiUnit);
}


//////////////////////////////////////////////////////////////////////////
//
// A place of their own by where flowers are laid, or by the wall.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::FindGrieving(uint16 uiWho, uint8 uiAt, const STaskStep* psStep, SStepAt* psAt)
{
	SPlace	sPlace;

	ReturnOnFalse(CPersonWorld::FindAt(uiWho, uiAt, psStep, psAt));
	if (mcStanding.FindFree(uiWho, psAt->sPlace, &sPlace, 1) && mcStanding.Take(uiWho, sPlace))
	{
		psAt->sPlace = sPlace;
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Those who mourn stand by whoever has died.  Whoever's held stays where they are, and whoever holds them stands straight to one side of them
// and not at a corner, as they're drawn to.  False for anybody else.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::FindGrievingPlace(uint16 uiWho, SPlace* psDest)
{
	SInt32Vec2	sMine;
	SInt32Vec2	sTheirs;
	SPlace		sThem;
	uint16		uiTask;
	bool		bNextTo;

	uiTask = GetTaskOf(uiWho);
	if (uiTask == PTA_Mourn)
	{
		*psDest = FindBeside(uiWho, GetPlace(GetThem(uiWho)), MOURNING_FAR);
		return true;
	}
	if ((uiTask != PTA_Hold) && (uiTask != PTA_BeComforted))
	{
		return false;
	}
	*psDest = GetPlace(uiWho);
	if (uiTask == PTA_Hold)
	{
		sThem = GetPlace(GetThem(uiWho));
		sMine = GetPlaceFine(*psDest);
		sTheirs = GetPlaceFine(sThem);
		bNextTo = (sMine.x == sTheirs.x) ? (abs(sMine.y - sTheirs.y) == HOLDING_FAR) : ((sMine.y == sTheirs.y) && (abs(sMine.x - sTheirs.x) == HOLDING_FAR));
		if (!bNextTo && (GetPlaceStorey(sThem) != CITY_PLACE_INSIDE))
		{
			FindNextTo(uiWho, sThem, HOLDING_FAR, psDest);
		}
	}
	mcStanding.Take(uiWho, *psDest);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
int32 CCityBehaviour::GetBesideFar(uint16 uiWho, int32 iBeside) { return (GetTaskOf(uiWho) == PTA_Hold) ? HOLDING_FAR : iBeside; }


//////////////////////////////////////////////////////////////////////////
//
// Whether there are flowers still where they were laid for somebody.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::HasFlowers(const SDead* psDead)
{
	uint16	uiDays;

	uiDays = (uint16)(muiDay - psDead->uiDay);
	return (psDead->uiFlowers != DEAD_NO_FLOWERS) && (uiDays >= psDead->uiFlowers) && (uiDays <= psDead->uiFlowers + FLOWERS_LAST);
}

