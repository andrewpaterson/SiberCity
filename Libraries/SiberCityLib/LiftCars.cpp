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
#include "LiftCars.h"
#include "BaseLib/IntegerHelper.h"
#include "FootPaths.h"
#include "TableRows.h"
#include "CityUnits.h"
#include "SavedItems.h"


#define LIFT_CAR_STOREYS	5					//One more car for each so many that it goes to.
#define LIFT_APART			110					//Between those who stand in one, in WALK_UNITS.
#define STOREY_BIT(I)		(1u << (I))
#define LIFT_FULL			((1 << LIFT_CAR_HOLDS) - 1)	//Every place taken.


//Where they stand, from its middle: towards its back, and to the left of whoever goes in.  Those at the back are taken first.
static const SInt32Vec2	gasLiftPlaces[] = {
	SInt32Vec2(LIFT_APART, 0), SInt32Vec2(LIFT_APART, LIFT_APART), SInt32Vec2(LIFT_APART, -LIFT_APART),
	SInt32Vec2(0, LIFT_APART), SInt32Vec2(0, -LIFT_APART), SInt32Vec2(0, 0),
	SInt32Vec2(-LIFT_APART, LIFT_APART), SInt32Vec2(-LIFT_APART, -LIFT_APART), SInt32Vec2(-LIFT_APART, 0)
};
static_assert(NUM_ROWS(gasLiftPlaces) == LIFT_CAR_HOLDS, "A place for everybody whom one holds.");


//////////////////////////////////////////////////////////////////////////
//
// Shut, with nobody in it.
//
//////////////////////////////////////////////////////////////////////////
void SLiftCar::Init(uint16 uiCoreOf, SRoomCore* psCore, int32 iStoreyAt, int32 iTick)
{
	uiCore = uiCoreOf;
	uiState = LC_Shut;
	iWay = 0;
	iStorey = (int16)iStoreyAt;
	iGone = 0;
	iTicks = 0;
	iQuiet = 0;
	iHome = iStorey;
	bComing = false;
	uiPlaces = 0;
	uiPlacesNow = 0;
	uiTo = 0;
	uiToNow = 0;
	iUsed = iTick;
	bGlass = psCore->bGlass;
	bGoods = psCore->bGoods;
	memset(auiSpare, 0, sizeof(auiSpare));
}
int32 SLiftCar::GetStoreyTicks(void) const { return bGlass ? LIFT_GLASS_TICKS : (bGoods ? LIFT_GOODS_TICKS : LIFT_STOREY_TICKS); }
int32 SLiftCar::GetHeight(void) const { return iStorey * LIFT_STOREY_HIGH + iWay * iGone * LIFT_STOREY_HIGH / GetStoreyTicks(); }


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void SLiftCalls::Init(uint16 uiCoreOf)
{
	uiCore = uiCoreOf;
	uiSpare = 0;
	uiUp = 0;
	uiDown = 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CLiftCars::Init(void)
{
	masCars.Init();
	masCalls.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CLiftCars::Kill(void)
{
	masCalls.Kill();
	masCars.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CLiftCars::Write(CFileWriter* pcFile)
{
	ReturnOnFalse(WriteItems(pcFile, &masCars));
	return WriteItems(pcFile, &masCalls);
}
bool CLiftCars::Read(CFileReader* pcFile)
{
	ReturnOnFalse(ReadItems(pcFile, &masCars, UINT16_MAX));
	return ReadItems(pcFile, &masCalls, UINT16_MAX);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
size CLiftCars::NumCars(void) const { return masCars.NumElements(); }
SLiftCar* CLiftCars::GetCar(size uiCar) { return masCars.Get(uiCar); }


//////////////////////////////////////////////////////////////////////////
//
// The first of a lift's, or NULL if it has none.
//
//////////////////////////////////////////////////////////////////////////
SLiftCar* CLiftCars::FindCar(uint16 uiCore)
{
	size	ui;

	for (ui = 0; ui < masCars.NumElements(); ui++)
	{
		if (masCars.Get(ui)->uiCore == uiCore)
		{
			return masCars.Get(ui);
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// How many cars go up and down in it, the storey that one of them waits at while nobody wants it, and the middle of where somebody stands in one.
//
//////////////////////////////////////////////////////////////////////////
int32 GetLiftHome(SRoomCore* psCore, int32 iCar)
{
	int32	iLifts;

	iLifts = psCore->bGlass ? 1 : Greater((int32)psCore->uiLifts, 1);		//Side by side, they wait at different storeys.
	return (iCar * iLifts + (psCore->bGlass ? 0 : psCore->uiLift)) * psCore->iStoreys / (GetNumLiftCars(psCore) * iLifts);
}
int32 GetNumLiftCars(SRoomCore* psCore) { return (psCore->bGlass || psCore->bGoods) ? 1 : 1 + psCore->iStoreys / (LIFT_CAR_STOREYS * Greater((int32)psCore->uiLifts, 1)); }
SInt32Vec2 GetLiftPlace(SRoomCore* psCore, uint8 uiPlace)
{
	SInt32Vec2	sIn;

	sIn = GetSideStep(GetOppositeSide(psCore->eLiftSide));
	return SInt32Vec2((psCore->sLift.x * PATTERN_SIZE + PATTERN_SIZE / 2) * WALK_UNITS + sIn.x * gasLiftPlaces[uiPlace].x + sIn.y * gasLiftPlaces[uiPlace].y,
		(psCore->sLift.y * PATTERN_SIZE + PATTERN_SIZE / 2) * WALK_UNITS + sIn.y * gasLiftPlaces[uiPlace].x + sIn.x * gasLiftPlaces[uiPlace].y);
}


//////////////////////////////////////////////////////////////////////////
//
// Who waits for it, or NULL if nobody does.
//
//////////////////////////////////////////////////////////////////////////
SLiftCalls* CLiftCars::FindCalls(uint16 uiCore)
{
	size	ui;

	for (ui = 0; ui < masCalls.NumElements(); ui++)
	{
		if (masCalls.Get(ui)->uiCore == uiCore)
		{
			return masCalls.Get(ui);
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// One that no lift has any more, or another.
//
//////////////////////////////////////////////////////////////////////////
SLiftCar* CLiftCars::GetUnusedCar(void)
{
	size	ui;

	for (ui = 0; (ui < masCars.NumElements()) && (masCars.Get(ui)->uiCore != CITY_NONE); ui++)
	{
	}
	return (ui < masCars.NumElements()) ? masCars.Get(ui) : masCars.Add();
}


//////////////////////////////////////////////////////////////////////////
//
// They're empty, and stand at storeys all the way up it.
//
//////////////////////////////////////////////////////////////////////////
void CLiftCars::AddCars(uint16 uiCore, SRoomCore* psCore, int32 iTick)
{
	size	ui;
	int32	i;

	for (ui = 0; ui < masCars.NumElements(); ui++)
	{
		if (masCars.Get(ui)->uiCore == uiCore)
		{
			return;
		}
	}
	for (i = 0; i < GetNumLiftCars(psCore); i++)
	{
		GetUnusedCar()->Init(uiCore, psCore, GetLiftHome(psCore, i), iTick);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Somebody on a storey waits for it, and is still there this tick.
//
//////////////////////////////////////////////////////////////////////////
void CLiftCars::Call(uint16 uiCore, SRoomCore* psCore, int32 iStorey, int32 iTo, int32 iTick)
{
	SLiftCalls*	psCalls;

	AddCars(uiCore, psCore, iTick);
	psCalls = FindCalls(uiCore);
	if (psCalls == NULL)
	{
		psCalls = masCalls.Add();
		psCalls->Init(uiCore);
	}
	if (iTo > iStorey)
	{
		psCalls->uiUp |= STOREY_BIT(iStorey);
	}
	else
	{
		psCalls->uiDown |= STOREY_BIT(iStorey);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The car that so many people can get into now to go from one storey to another, or LIFT_CAR_NONE.  They wait until everybody who gets out there has.
//
//////////////////////////////////////////////////////////////////////////
uint16 CLiftCars::FindOpen(uint16 uiCore, int32 iStorey, int32 iTo, uint8 uiPeople)
{
	SLiftCar*	psCar;
	size		ui;
	int32		iFree;
	int32		i;

	for (ui = 0; ui < masCars.NumElements(); ui++)
	{
		psCar = masCars.Get(ui);
		if ((psCar->uiCore != uiCore) || (psCar->iStorey != iStorey) || (psCar->uiState != LC_Open) || (((psCar->uiTo | psCar->uiToNow) & STOREY_BIT(iStorey)) != 0) || ((psCar->iWay != 0) && ((psCar->iWay > 0) != (iTo > iStorey))))
		{
			continue;
		}
		iFree = 0;
		for (i = 0; i < LIFT_CAR_HOLDS; i++)
		{
			iFree += (((psCar->uiPlaces | psCar->uiPlacesNow) & STOREY_BIT(i)) == 0) ? 1 : 0;
		}
		if (iFree >= uiPeople)
		{
			return (uint16)ui;
		}
	}
	return LIFT_CAR_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// One of its places, which is kept as long as Hold says so each tick, for somebody who goes to a storey.  They're the ones who say which way it goes
// if nobody else has yet.  LIFT_PLACE_NONE if it's full.
//
//////////////////////////////////////////////////////////////////////////
uint8 CLiftCars::TakePlace(uint16 uiCar, int32 iTo)
{
	SLiftCar*	psCar;
	uint8		uiPlace;

	psCar = masCars.Get(uiCar);
	for (uiPlace = 0; uiPlace < LIFT_CAR_HOLDS; uiPlace++)
	{
		if (((psCar->uiPlaces | psCar->uiPlacesNow) & STOREY_BIT(uiPlace)) == 0)
		{
			psCar->iWay = (int8)((psCar->iWay != 0) ? psCar->iWay : ((iTo > psCar->iStorey) ? 1 : -1));
			Hold(uiCar, uiPlace, iTo, LR_Coming);
			return uiPlace;
		}
	}
	return LIFT_PLACE_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// They still have it, and may be on their way through its doors.
//
//////////////////////////////////////////////////////////////////////////
void CLiftCars::Hold(uint16 uiCar, uint8 uiPlace, int32 iTo, uint8 uiState)
{
	SLiftCar*	psCar;

	psCar = masCars.Get(uiCar);
	psCar->uiPlacesNow |= (uint16)STOREY_BIT(uiPlace);
	psCar->uiToNow |= STOREY_BIT(iTo);
	psCar->iQuiet = ((uiState == LR_GettingIn) || (uiState == LR_GettingOut)) ? (int16)0 : psCar->iQuiet;
	psCar->bComing = psCar->bComing || (uiState == LR_Coming);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether whoever goes to a storey can get out, and whether those who were walking to it on one still can get in.
//
//////////////////////////////////////////////////////////////////////////
bool CLiftCars::CanGetOut(uint16 uiCar, int32 iTo) { return (masCars.Get(uiCar)->uiState == LC_Open) && (masCars.Get(uiCar)->iStorey == iTo) && (masCars.Get(uiCar)->iTicks >= LIFT_OPEN_TICKS / 2); }
bool CLiftCars::CanStillGetIn(uint16 uiCar, uint16 uiCore, int32 iStorey) { return (masCars.Get(uiCar)->uiCore == uiCore) && (masCars.Get(uiCar)->iStorey == iStorey) && (masCars.Get(uiCar)->uiState == LC_Open); }


//////////////////////////////////////////////////////////////////////////
//
// Whether another car's at that storey with its doors open.
//
//////////////////////////////////////////////////////////////////////////
bool CLiftCars::IsOpenAt(uint16 uiCore, int32 iStorey)
{
	size	ui;

	for (ui = 0; ui < masCars.NumElements(); ui++)
	{
		if ((masCars.Get(ui)->uiCore == uiCore) && (masCars.Get(ui)->iStorey == iStorey) && (masCars.Get(ui)->uiState != LC_Shut))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether no other car with room is nearer to a storey that somebody waits on, or already on its way there.
//
//////////////////////////////////////////////////////////////////////////
bool CLiftCars::IsFirstTo(SLiftCar* psCar, int32 iStorey)
{
	SLiftCar*	psOther;
	size		ui;
	int32		iFar;

	iFar = abs(iStorey - psCar->iStorey);
	for (ui = 0; ui < masCars.NumElements(); ui++)
	{
		psOther = masCars.Get(ui);
		if ((psOther == psCar) || (psOther->uiCore != psCar->uiCore) || (psOther->uiPlaces == LIFT_FULL) || ((psOther->iWay != 0) && ((psOther->iWay > 0) != (iStorey > psOther->iStorey))))
		{
			continue;
		}
		if ((abs(iStorey - psOther->iStorey) < iFar) || ((abs(iStorey - psOther->iStorey) == iFar) && (psOther < psCar)))
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The storeys that it has a reason to go to.  A full one goes only where those in it do.
//
//////////////////////////////////////////////////////////////////////////
uint32 CLiftCars::GetWanted(SLiftCar* psCar)
{
	SLiftCalls*	psCalls;
	uint32		uiWanted;
	uint32		uiCalled;
	int32		i;

	uiWanted = psCar->uiTo;
	psCalls = FindCalls(psCar->uiCore);
	if ((psCalls == NULL) || (psCar->uiPlaces == LIFT_FULL))
	{
		return uiWanted;
	}
	uiCalled = (psCalls->uiUp | psCalls->uiDown) & ~uiWanted;
	for (i = 0; i < LIFT_STOREYS_MOST; i++)
	{
		if (((uiCalled & STOREY_BIT(i)) != 0) && !IsOpenAt(psCar->uiCore, i) && IsFirstTo(psCar, i))
		{
			uiWanted |= STOREY_BIT(i);
		}
	}
	return uiWanted;
}


//////////////////////////////////////////////////////////////////////////
//
// Which way it goes: on, if there's any reason to, or else back.
//
//////////////////////////////////////////////////////////////////////////
void CLiftCars::Choose(SLiftCar* psCar)
{
	uint32	uiWanted;
	uint32	uiAbove;
	uint32	uiBelow;

	uiWanted = GetWanted(psCar);
	uiBelow = uiWanted & (STOREY_BIT(psCar->iStorey) - 1);
	uiAbove = uiWanted & ~(STOREY_BIT(psCar->iStorey) - 1) & ~STOREY_BIT(psCar->iStorey);
	if ((psCar->iWay >= 0) && (uiAbove != 0))
	{
		psCar->iWay = 1;
	}
	else if (uiBelow != 0)
	{
		psCar->iWay = -1;
	}
	else
	{
		psCar->iWay = (int8)((uiAbove != 0) ? 1 : 0);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether it opens its doors at the storey that it's come to: for somebody in it, or for somebody there who goes its way or whom it goes no further
// than.  Another that's open there has to go first.
//
//////////////////////////////////////////////////////////////////////////
bool CLiftCars::StopsHere(SLiftCar* psCar)
{
	SLiftCalls*	psCalls;
	uint32		uiHere;
	bool		bFull;

	uiHere = STOREY_BIT(psCar->iStorey);
	if (IsOpenAt(psCar->uiCore, psCar->iStorey))
	{
		return false;
	}
	if ((psCar->uiTo & uiHere) != 0)
	{
		return true;
	}
	psCalls = FindCalls(psCar->uiCore);
	bFull = psCar->uiPlaces == LIFT_FULL;
	return !bFull && (psCalls != NULL) && ((((psCalls->uiUp & uiHere) != 0) && (psCar->iWay >= 0)) || (((psCalls->uiDown & uiHere) != 0) && (psCar->iWay <= 0)));
}


//////////////////////////////////////////////////////////////////////////
//
// With its doors shut, at a storey or on its way to the next.  One that nobody has wanted for a while goes back to where it waits.
//
//////////////////////////////////////////////////////////////////////////
void CLiftCars::Move(SLiftCar* psCar, int32 iTick)
{
	if (psCar->iGone == 0)
	{
		Choose(psCar);
		if (StopsHere(psCar))
		{
			psCar->uiState = LC_Open;
			psCar->iTicks = 0;
			psCar->iQuiet = 0;
			return;
		}
		if ((psCar->iWay == 0) && !psCar->bGlass && (iTick - psCar->iUsed > LIFT_HOME_AFTER))
		{
			psCar->iWay = (int8)((psCar->iHome > psCar->iStorey) ? 1 : ((psCar->iHome < psCar->iStorey) ? -1 : 0));
		}
		if ((psCar->iWay == 0) || ((psCar->uiTo & STOREY_BIT(psCar->iStorey)) != 0))
		{
			return;		//There's nothing to do, or somebody has to get out here once the doors are free.
		}
	}
	psCar->iGone++;
	if (psCar->iGone >= psCar->GetStoreyTicks())
	{
		psCar->iStorey = (int16)(psCar->iStorey + psCar->iWay);
		psCar->iGone = 0;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// At a storey with its doors open, until nobody has got in or out for a moment.
//
//////////////////////////////////////////////////////////////////////////
void CLiftCars::Stand(SLiftCar* psCar)
{
	psCar->iTicks++;
	psCar->iQuiet++;
	if (psCar->uiState == LC_Closing)
	{
		psCar->uiState = (uint8)((psCar->iTicks >= LIFT_SHUT_TICKS) ? LC_Shut : LC_Closing);
		return;
	}
	if ((psCar->iTicks >= (psCar->bGoods ? LIFT_GOODS_OPEN : LIFT_OPEN_TICKS)) && (psCar->iQuiet >= LIFT_QUIET_TICKS) && ((!psCar->bComing && ((psCar->uiTo & STOREY_BIT(psCar->iStorey)) == 0)) || (psCar->iQuiet >= LIFT_HELD_MOST)))
	{
		psCar->uiState = LC_Closing;
		psCar->iTicks = 0;
	}
	if (psCar->uiPlaces == 0)
	{
		psCar->iWay = 0;		//Whoever gets in first says where to.
	}
	psCar->bComing = false;
}


//////////////////////////////////////////////////////////////////////////
//
// A twentieth of a second, after everybody has said where they are.
//
//////////////////////////////////////////////////////////////////////////
void CLiftCars::Tick(int32 iTick)
{
	SLiftCar*	psCar;
	size		ui;

	for (ui = 0; ui < masCars.NumElements(); ui++)
	{
		psCar = masCars.Get(ui);
		psCar->uiPlaces = psCar->uiPlacesNow;
		psCar->uiTo = psCar->uiToNow;
		psCar->uiPlacesNow = 0;
		psCar->uiToNow = 0;
		psCar->iUsed = ((psCar->uiPlaces != 0) || (psCar->uiCore == CITY_NONE) || (FindCalls(psCar->uiCore) != NULL)) ? iTick : psCar->iUsed;
	}
	for (ui = 0; ui < masCars.NumElements(); ui++)
	{
		psCar = masCars.Get(ui);
		if (psCar->uiCore == CITY_NONE)
		{
			continue;
		}
		if ((psCar->uiState == LC_Shut) && !psCar->bGlass && (psCar->iStorey == psCar->iHome) && (psCar->iGone == 0) && (iTick - psCar->iUsed > LIFT_IDLE_MOST))
		{
			psCar->uiCore = CITY_NONE;
		}
		else if (psCar->uiState == LC_Shut)
		{
			Move(psCar, iTick);
		}
		else
		{
			Stand(psCar);
		}
	}
	masCalls.ReInit();
}

