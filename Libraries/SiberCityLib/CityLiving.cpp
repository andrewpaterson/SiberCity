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
//////////////////////////////////////////////////////////////////////////
//
// How it is to live in a city: how safe and how dark a street is, how healthy a home, what it costs, and how many are about.
//
//////////////////////////////////////////////////////////////////////////
#include "CityBehaviour.h"
#include "CityMaker.h"
#include "CityOwners.h"
#include "HomeTables.h"


#define COWED_FEAR			30		//What it takes off how safe someone feels that they've just been intimidated,
#define ROBBED_FEAR			40		//and after dark that they were robbed not long ago.
#define DARK_FROM			(19 * 60)
#define DARK_UNTIL			(6 * 60)
#define DAYS_WELL_MOST		120		//They're ill on one day in this where the air's clean,
#define DAYS_WELL_LEAST		30		//and in this where it couldn't be worse.
#define CRIME_THEFT			60		//Of 255, what a square's known for after one.
#define CRIME_FIGHT			85


//////////////////////////////////////////////////////////////////////////
//
// Where someone's home is, by its first room.
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec2 CCityBehaviour::GetDwellingCell(uint16 uiDwelling)
{
	SCityRoom*	psRoom;

	psRoom = msParts.pcCity->mcRooms.GetRoom(msParts.pcCity->mcRooms.GetHome(GetArea(uiDwelling)->uiHome)->uiFirstRoom);
	return SInt32Vec2(psRoom->uiX, psRoom->uiY);
}


//////////////////////////////////////////////////////////////////////////
//
// Each home's, a week, by its kind and by what the land it's on is worth.  One that belongs to those who live there has a price instead, and
// costs them only what keeps it up.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::SetRents(void)
{
	SHomeArea*	psArea;
	uint16		ui;
	int32		iRent;

	for (ui = 0; ui < msParts.pcHomes->NumDwellings(); ui++)
	{
		psArea = GetArea(ui);
		iRent = GetListedRent(psArea->uiKind, psArea->uiBeds);
		iRent = (iRent * mcLayers.GetRentPart(GetDwellingCell(ui)) + RENT_AS_LISTED / 2) / RENT_AS_LISTED;
		mpHouseholds->GetDwelling(ui)->iPrice = IsOwnedHome(psArea->uiKind) ? iRent * HOME_PRICE : 0;
		mpHouseholds->GetDwelling(ui)->uiRent = (uint16)(IsOwnedHome(psArea->uiKind) ? iRent * HOME_UPKEEP / 100 : iRent);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Walking along it, or waiting for a bus.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::IsInStreet(uint16 uiWho)
{
	uint8	uiLeg;

	uiLeg = mcWalkers.Get(uiWho)->uiLeg;
	return (uiLeg == WK_Street) || (uiLeg == WK_AtStop);
}


//////////////////////////////////////////////////////////////////////////
//
// One of the police, in the hours they work.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::IsOnBeat(uint16 uiWho) { return IsJob(uiWho) && (GetPost(GetPerson(uiWho)->uiPost)->uiDress == PDR_Police) && IsDue(uiWho, 0); }


//////////////////////////////////////////////////////////////////////////
//
// Everyone and everything that's in the streets at this minute.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::CountPassing(void)
{
	SCityVehicle*	psVehicle;
	SCityWalker*	psWalker;
	uint16			uiWho;
	size			ui;

	mcLayers.StartMinute();
	for (uiWho = 0; uiWho < NumWhos(); uiWho++)
	{
		if (IsInStreet(uiWho))
		{
			psWalker = mcWalkers.Get(uiWho);
			mcLayers.AddPerson(GetWalkCell(psWalker->sPlace), IsOnBeat(uiWho));
		}
	}
	for (ui = 0; (msParts.pcTraffic != NULL) && (ui < msParts.pcTraffic->NumVehicles()); ui++)
	{
		psVehicle = msParts.pcTraffic->GetVehicle(ui);
		if (msParts.pcTraffic->IsAbout(psVehicle))
		{
			mcLayers.AddVehicle(GetWalkCell(psVehicle->sPlace));
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever's awake, by the room they're in.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::CountInRooms(void)
{
	SRoomCell*	psCell;
	SInt32Vec2	sCell;
	uint16		uiWho;
	uint8		uiLeg;
	uint8*		puiUp;

	mauiUp.Zero();
	for (uiWho = 0; uiWho < NumWhos(); uiWho++)
	{
		uiLeg = mcWalkers.Get(uiWho)->uiLeg;
		if (((uiLeg != WK_None) && (uiLeg != WK_Waiting) && (uiLeg != WK_Indoors)) || IsAsleep(uiWho))
		{
			continue;
		}
		sCell = GetPlaceCell(GetPlace(uiWho));
		psCell = msParts.pcCity->mcRooms.GetCell(sCell.x, sCell.y, GetPlaceStorey(GetPlace(uiWho)));
		if ((psCell != NULL) && (psCell->uiRoom != CITY_NONE))
		{
			puiUp = mauiUp.Get(psCell->uiRoom);
			*puiUp = (uint8)Lesser(*puiUp + 1, 255);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// While somebody's up in it.  The lights are always on in what's everybody's to walk through, and where there are only
// machines that take coins.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::IsRoomLit(uint16 uiRoom)
{
	uint8	uiKind;

	uiKind = msParts.pcCity->mcRooms.GetRoom(uiRoom)->uiKind;
	switch (uiKind)
	{
	case RK_Corridor:
	case RK_Lobby:
	case RK_Core:
	case RK_Passage:
	case RK_Reception:
	case RK_Laundrette:
	case RK_Games:
		return true;

	default:
		return *mauiUp.Get(uiRoom) != 0;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever was robbed some days ago doesn't like the dark.  Indoors there's a door between them and the street, and the police don't go home for fear of it.
//
//////////////////////////////////////////////////////////////////////////
uint8 CCityBehaviour::GetPlaceSafety(uint16 uiWho)
{
	SCityWalker*	psWalker;
	uint8			uiFear;

	uiFear = (GetMood(uiWho)->uiFearUntil > muiTicks) ? COWED_FEAR : (uint8)0;
	if (!IsInStreet(uiWho) || IsOnBeat(uiWho))
	{
		return (uint8)(NEED_MET - uiFear);
	}
	uiFear = (uint8)(uiFear + ((IsDark() && FeelsUnsafe(uiWho)) ? ROBBED_FEAR : 0));
	psWalker = mcWalkers.Get(uiWho);
	return LowerNeed(mcLayers.GetSafety(GetWalkCell(psWalker->sPlace), IsDark()), uiFear);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::IsDark(void) { return (muiMinute >= DARK_FROM) || (muiMinute < DARK_UNTIL); }


//////////////////////////////////////////////////////////////////////////
//
// The fouler the air is where they live, the fewer.
//
//////////////////////////////////////////////////////////////////////////
uint8 CCityBehaviour::GetDaysWell(uint16 uiWho)
{
	SHousehold*	psHousehold;
	uint8		uiFoul;

	if (!HasHome(uiWho))
	{
		return DAYS_WELL_MOST;
	}
	psHousehold = GetHouseholdOf(uiWho);
	if (psHousehold->uiDwelling == BEHAVIOUR_NONE)
	{
		return DAYS_WELL_MOST;
	}
	uiFoul = mcLayers.Get(CITY_LAYER_POLLUTION, GetDwellingCell(psHousehold->uiDwelling));
	return (uint8)(DAYS_WELL_MOST - uiFoul * (DAYS_WELL_MOST - DAYS_WELL_LEAST) / 255);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::TroubleAt(SPlace sPlace, uint8 uiKind)
{
	mcLayers.AddCrime(GetPlaceCell(sPlace), ((uiKind == CK_Theft) || (uiKind == CK_ShopTheft) || (uiKind == CK_Burglary) || (uiKind == CK_CarTheft)) ? CRIME_THEFT : CRIME_FIGHT);
	TellPaths();
}
