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
//
//
//////////////////////////////////////////////////////////////////////////
void CCityGrief::Init(CPersonWorld* pcWorld)
{
	CPersonGrief::Init(pcWorld);
	mpcPeople = (CCityBehaviour*)pcWorld;
}


//////////////////////////////////////////////////////////////////////////
//
// Where flowers are laid for somebody: where they died if anybody may go there, or else in the street outside.
//
//////////////////////////////////////////////////////////////////////////
SPlace CCityGrief::GetSpotOf(const SDead* psDead)
{
	uint16	uiUnit;

	uiUnit = mpcPeople->GetDoors()->GetUnitAt(psDead->sPlace);
	if ((GetPlaceStorey(psDead->sPlace) != CITY_PLACE_INSIDE) && ((uiUnit == CITY_NONE) || IsOpenKind(mpcPeople->GetParts()->pcCity->GetRooms()->GetHome(uiUnit)->uiKind)))
	{
		return psDead->sPlace;
	}
	return GetStreetPlace(mpcPeople->GetParts()->pcWays->GetDoors()->GetStreetCell(psDead->sPlace));
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CCityGrief::FindSpot(uint16, const SDead* psDead, SPlace* psDest)
{
	*psDest = GetSpotOf(psDead);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Before the wall of lights that's nearest to where they died.  False in a city that has none.
//
//////////////////////////////////////////////////////////////////////////
bool CCityGrief::FindRest(uint16, const SDead* psDead, SPlace* psDest)
{
	SHomeThing*	psWall;
	SHomeThing*	psNearest;
	SInt32Vec2	sFrom;
	size		ui;
	int32		iNearest;
	int32		iFar;

	sFrom = mpcPeople->GetParts()->pcWays->GetDoors()->GetStreetCell(psDead->sPlace);
	psNearest = NULL;
	iNearest = INT32_MAX;
	for (ui = 0; ui < mpcPeople->GetHomeThings()->NumWalls(); ui++)
	{
		psWall = mpcPeople->GetHomeThings()->GetWall(ui);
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
	*psDest = mpcPeople->GetOwning()->GetPlaceOfProp(psNearest->sCell, psNearest->psProp);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether there's nobody they'd have to ask to be let in by, wherever somebody is.
//
//////////////////////////////////////////////////////////////////////////
bool CCityGrief::MayComeTo(uint16 uiWho, uint16 uiThem)
{
	uint16	uiUnit;

	uiUnit = mpcPeople->GetDoors()->GetUnitAt(mpcPeople->GetPlace(uiThem));
	return (uiUnit == CITY_NONE) || mpcPeople->GetDoors()->KnowsCode(uiWho, uiUnit) || !mpcPeople->GetDoors()->MustKnock(uiUnit);
}


//////////////////////////////////////////////////////////////////////////
//
// A place of their own by where flowers are laid, or by the wall.
//
//////////////////////////////////////////////////////////////////////////
bool CCityGrief::FindGrieving(uint16 uiWho, uint8 uiAt, const STaskStep* psStep, SStepAt* psAt)
{
	SPlace	sPlace;

	ReturnOnFalse(mpcPeople->CPersonWorld::FindAt(uiWho, uiAt, psStep, psAt));
	if (mpcPeople->GetStanding()->FindFree(uiWho, psAt->sPlace, &sPlace, 1) && mpcPeople->GetStanding()->Take(uiWho, sPlace))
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
bool CCityGrief::FindGrievingPlace(uint16 uiWho, SPlace* psDest)
{
	SInt32Vec2	sMine;
	SInt32Vec2	sTheirs;
	SPlace		sThem;
	uint16		uiTask;
	bool		bNextTo;

	uiTask = mpcPeople->GetTaskOf(uiWho);
	if (uiTask == PTA_Mourn)
	{
		*psDest = mpcPeople->GetSpots()->FindBeside(uiWho, mpcPeople->GetPlace(mpcPeople->GetThem(uiWho)), MOURNING_FAR);
		return true;
	}
	if ((uiTask != PTA_Hold) && (uiTask != PTA_BeComforted))
	{
		return false;
	}
	*psDest = mpcPeople->GetPlace(uiWho);
	if (uiTask == PTA_Hold)
	{
		sThem = mpcPeople->GetPlace(mpcPeople->GetThem(uiWho));
		sMine = GetPlaceFine(*psDest);
		sTheirs = GetPlaceFine(sThem);
		bNextTo = (sMine.x == sTheirs.x) ? (abs(sMine.y - sTheirs.y) == HOLDING_FAR) : ((sMine.y == sTheirs.y) && (abs(sMine.x - sTheirs.x) == HOLDING_FAR));
		if (!bNextTo && (GetPlaceStorey(sThem) != CITY_PLACE_INSIDE))
		{
			mpcPeople->GetSpots()->FindNextTo(uiWho, sThem, HOLDING_FAR, psDest);
		}
	}
	mpcPeople->GetStanding()->Take(uiWho, *psDest);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
int32 CCityGrief::GetBesideFar(uint16 uiWho, int32 iBeside) { return (mpcPeople->GetTaskOf(uiWho) == PTA_Hold) ? HOLDING_FAR : iBeside; }


//////////////////////////////////////////////////////////////////////////
//
// Whether there are flowers still where they were laid for somebody.
//
//////////////////////////////////////////////////////////////////////////
bool CCityGrief::HasFlowers(const SDead* psDead)
{
	uint16	uiDays;

	uiDays = mpcPeople->GetDaysSince(psDead->uiDay);
	return (psDead->uiFlowers != DEAD_NO_FLOWERS) && (uiDays >= psDead->uiFlowers) && (uiDays <= psDead->uiFlowers + FLOWERS_LAST);
}
