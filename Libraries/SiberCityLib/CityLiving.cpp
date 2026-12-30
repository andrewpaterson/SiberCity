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
// Whether they'd have a blind down: whoever has nothing on or only a towel, and whoever's in bed asleep, but not those who nod off somewhere.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::IsPrivate(uint16 uiWho)
{
	uint8	uiDress;

	uiDress = GetPerson(uiWho)->uiDress;
	return (uiDress == PDR_Bare) || (uiDress == PDR_Wash) || ((uiDress == PDR_Bed) && IsAsleep(uiWho));
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever's awake, whoever's at work, and whoever wouldn't be seen, by the room they're in.  Blinds that have to move begin to at uiMoved.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::CountInRooms(uint32 uiMoved)
{
	SRoomCell*	psCell;
	SInt32Vec2	sCell;
	uint16		uiWho;
	uint8		uiLeg;
	uint8*		puiCount;
	bool		bUp;
	bool		bPrivate;

	mauiUp.Zero();
	mauiPrivate.Zero();
	mauiWorking.Zero();
	if (mauiRoomOf.NumElements() != NumWhos())
	{
		mauiRoomOf.Resize(NumWhos());
	}
	for (uiWho = 0; uiWho < NumWhos(); uiWho++)
	{
		*mauiRoomOf.Get(uiWho) = CITY_NONE;
		uiLeg = mcWalkers.Get(uiWho)->uiLeg;
		if ((uiLeg != WK_None) && (uiLeg != WK_Waiting) && (uiLeg != WK_Indoors))
		{
			continue;
		}
		sCell = GetPlaceCell(GetPlace(uiWho));
		psCell = msParts.pcCity->mcRooms.GetCell(sCell.x, sCell.y, GetPlaceStorey(GetPlace(uiWho)));
		if ((psCell != NULL) && (psCell->uiRoom != CITY_NONE))
		{
			bUp = !IsAsleep(uiWho);
			bPrivate = IsPrivate(uiWho);
			*mauiRoomOf.Get(uiWho) = bUp ? psCell->uiRoom : (uint16)CITY_NONE;
			mcAir.AddHeat(mcAir.Find(psCell->uiRoom, sCell.x, sCell.y), PERSON_HEAT);
			puiCount = mauiUp.Get(psCell->uiRoom);
			*puiCount = (uint8)Lesser(*puiCount + (bUp ? 1 : 0), 255);
			puiCount = mauiWorking.Get(psCell->uiRoom);
			*puiCount = (uint8)Lesser(*puiCount + ((bUp && IsWorking(uiWho)) ? 1 : 0), 255);
			puiCount = mauiPrivate.Get(psCell->uiRoom);
			*puiCount = (uint8)Lesser(*puiCount + (bPrivate ? 1 : 0), 255);
		}
	}
	MoveBlinds(uiMoved);
}


//////////////////////////////////////////////////////////////////////////
//
// Down where somebody wouldn't be seen, and up again when nobody's left there who wouldn't.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::MoveBlinds(uint32 uiMoved)
{
	SRoomBlinds*	psBlinds;
	size			ui;
	bool			bDown;

	for (ui = 0; ui < masBlinds.NumElements(); ui++)
	{
		psBlinds = masBlinds.Get(ui);
		bDown = *mauiPrivate.Get(ui) != 0;
		if (bDown != psBlinds->bDown)
		{
			psBlinds->bDown = bDown;
			psBlinds->uiMoved = uiMoved;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// How far down a room's are, of BLINDS_DOWN.  They take as many ticks.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityBehaviour::GetBlinds(uint16 uiRoom)
{
	SRoomBlinds*	psBlinds;
	int32			iMoved;

	psBlinds = masBlinds.Get(uiRoom);
	iMoved = (int32)Lesser(muiTicks - psBlinds->uiMoved, (uint32)BLINDS_DOWN);
	return psBlinds->bDown ? iMoved : (BLINDS_DOWN - iMoved);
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
