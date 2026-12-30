/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela SiberCity

Codaphela SiberCity is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela SiberCity is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela SiberCity.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
//////////////////////////////////////////////////////////////////////////
//
// How hot and smoky it is where people are: what heats their rooms, what's open, and the fans that switch themselves on.
//
//////////////////////////////////////////////////////////////////////////
#include "BaseLib/HashOf.h"
#include "CityBehaviour.h"
#include "CityMaker.h"


#define WINDOW_BLOWS		0.6f	//Game cells of air that go through one that's open in a minute.
#define WINDOW_TILT_BLOWS	0.3f
#define WALL_FAN_BLOWS		1.7f	//The same, by a fan in a wall.
#define STANDING_FAN_BLOWS	1.5f	//How much more goes everywhere round a standing one.
#define COOLER_COOLS		0.12f	//Of each game cell's heat in a minute that a cooler takes away,
#define CHILLER_COOLS		0.25f	//and a machine room's.
#define COOLER_STOREYS		3		//That one on a roof cools.
#define HOT_ON				29.0f	//What runs by itself when it's hot does from this,
#define HOT_OFF				27.0f	//until this.
#define COOLED_ON			27.0f	//An air conditioner the same.
#define COOLED_OFF			23.5f
#define RUNS_LEAST			15		//Minutes that what switches itself stays as it is.
#define SHOP_FAN_FROM		(7 * 60)	//The minutes that the fan in the street outside a shop that has no rooms goes on and off again from,
#define SHOP_FAN_TO			(19 * 60)
#define SHOP_FAN_APART		180			//and how much later than that some do.
#define HEAT_NEAR			5
#define SETTLES				40		//Minutes that the air's worked out for before anybody looks.


//////////////////////////////////////////////////////////////////////////
//
// As it was saved, or as it is outside.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::MakeAir(void)
{
	SStreetDoor*	psDoor;
	SPlace			sInside;
	uint16			uiRoom;
	uint32			ui;

	mcAir.Make(&msParts.pcCity->mcRooms);
	mcHeats.Make(&msParts.pcCity->mcGrid, &msParts.pcCity->mcRooms, msParts.pcHomes, &mcAir);
	for (ui = 0; ui < msParts.pcWays->NumDoors(); ui++)
	{
		psDoor = msParts.pcWays->GetDoor(ui);
		sInside = MakeCityPlace(psDoor->sInside, 0);
		uiRoom = GetRoomAt(sInside);
		if (uiRoom != CITY_NONE)
		{
			mcAir.OpenDoor(mcAir.Find(uiRoom, GetPlaceCell(sInside).x, GetPlaceCell(sInside).y));
		}
	}
	for (ui = 0; ui < mcWindows.GetWindows()->NumWindows(); ui++)
	{
		if (mcWindows.IsOpen(ui))
		{
			AddWindowAir(ui, true);
		}
	}
	for (ui = 0; ui < mcFans.GetFans()->NumFans(); ui++)
	{
		if (mcFans.IsOn(ui))
		{
			AddFanAir(ui, true);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// As if everything had been going on as it is now for a while.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::SettleAir(void)
{
	int32	i;
	int32	iPart;

	for (i = 0; i < SETTLES; i++)
	{
		for (iPart = 0; iPart < AIR_PARTS; iPart++)
		{
			HeatRooms(iPart);
			mcAir.Tick();
		}
		CountInRooms(muiTicks - BLINDS_DOWN);
	}
	for (iPart = 0; iPart < AIR_PARTS; iPart++)
	{
		SwitchFans(iPart);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A part of it at each tick, so that no tick is any longer than another.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::PassAir(void)
{
	int32	iPart;

	iPart = (int32)(muiTicks % AIR_PARTS);
	HeatRooms(iPart);
	SwitchFans(iPart);
	mcAir.Tick();
}


//////////////////////////////////////////////////////////////////////////
//
// What's lit while somebody's at it, by whether anybody is.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::HeatRooms(int32 iPart)
{
	SHeatSource*	psSource;
	uint16			uiWho;
	size			uiFrom;
	size			uiEnd;
	size			ui;

	uiFrom = mcHeats.NumSources() * iPart / AIR_PARTS;
	uiEnd = mcHeats.NumSources() * (iPart + 1) / AIR_PARTS;
	for (ui = uiFrom; ui < uiEnd; ui++)
	{
		psSource = mcHeats.Get(ui);
		if (psSource->psKind->bManned)
		{
			uiWho = (psSource->uiSpot != HOME_SPOTS_NONE) ? mcStanding.GetWho(GetSpot(psSource->uiSpot)->sPlace) : (uint16)STANDING_NOBODY;
			psSource->bOn = (uiWho != STANDING_NOBODY) && !IsGoing(uiWho) && !IsAsleep(uiWho) && GetPlace(uiWho).Is(GetSpot(psSource->uiSpot)->sPlace);
		}
	}
	mcHeats.Pass(&mcAir, uiFrom, uiEnd);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a stove, a wok, a welding bench or a fire that stands there is lit.  What only burns while somebody's at it never does out of doors, where nobody is.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::IsHeatOn(uint16 uiX, uint16 uiY, uint16 uiProp, uint16 uiLevel)
{
	uint32	uiSource;

	uiSource = mcHeats.Find(uiX, uiY, uiProp, uiLevel);
	if (uiSource == HEAT_SOURCE_NONE)
	{
		return (GetHeatKind(uiProp) == NULL) || !GetHeatKind(uiProp)->bManned;
	}
	return mcHeats.Get(uiSource)->bOn;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether one of those is lit in the same room within HEAT_NEAR game cells: what's seen of a welder over the screen beside their bench.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::IsHeatNear(uint16 uiX, uint16 uiY, uint16 uiProp, uint16 uiLevel)
{
	SRoomCell*	psCell;
	uint16		uiRoom;
	uint32		uiSource;
	int32		x;
	int32		y;

	psCell = msParts.pcCity->mcRooms.GetCell(uiX, uiY, uiLevel / LEVELS_IN_STOREY);
	uiRoom = (psCell != NULL) ? psCell->uiRoom : (uint16)CITY_NONE;
	for (y = Greater(uiY - HEAT_NEAR, 0); (y <= uiY + HEAT_NEAR) && (uiRoom != CITY_NONE); y++)
	{
		for (x = Greater(uiX - HEAT_NEAR, 0); x <= uiX + HEAT_NEAR; x++)
		{
			uiSource = mcHeats.Find((uint16)x, (uint16)y, uiProp, uiLevel);
			if ((uiSource != HEAT_SOURCE_NONE) && mcHeats.Get(uiSource)->bOn && (mcAir.GetCell(mcHeats.Get(uiSource)->uiCell)->uiRoom == uiRoom))
			{
				return true;
			}
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::AddWindowAir(uint32 uiWindow, bool bOpen)
{
	SCityWindow*	psWindow;
	float32			fBlows;

	psWindow = mcWindows.GetWindows()->Get(uiWindow);
	fBlows = (psWindow->uiOpens == WN_Tilts) ? WINDOW_TILT_BLOWS : WINDOW_BLOWS;
	mcAir.Open(mcAir.Find(psWindow->uiRoom, psWindow->uiX, psWindow->uiY), bOpen ? fBlows : -fBlows);
}
void CCityBehaviour::OpenWindow(uint32 uiWindow, bool bOpen)
{
	if (mcWindows.IsOpen(uiWindow) != bOpen)
	{
		mcWindows.Open(uiWindow, bOpen, muiTicks);
		AddWindowAir(uiWindow, bOpen);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// One in a wall or with a duct blows out, one that stands on the floor stirs the air towards wherever it can go, and a cooler cools whatever's under it.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::AddFanAir(uint32 uiFan, bool bOn)
{
	SCityFan*	psFan;
	SRoomCell*	psCell;
	uint32		uiCell;
	float32		fSign;
	float32		fCools;
	int32		iStorey;
	int32		i;

	psFan = mcFans.GetFans()->Get(uiFan);
	if ((psFan->uiRoom == CITY_NONE) || (psFan->uiKind == FN_Street))
	{
		return;
	}
	fSign = bOn ? 1.0f : -1.0f;
	iStorey = msParts.pcCity->mcRooms.GetRoom(psFan->uiRoom)->uiStorey;
	if ((psFan->uiKind == FN_Wall) || (psFan->uiKind == FN_Standing) || (psFan->uiKind == FN_Duct))
	{
		uiCell = mcAir.Find(psFan->uiRoom, psFan->uiX, psFan->uiY);
		if (psFan->uiKind != FN_Standing)
		{
			mcAir.Open(uiCell, WALL_FAN_BLOWS * fSign);
		}
		else
		{
			mcAir.Blow(uiCell, STANDING_FAN_BLOWS * fSign);
		}
		return;
	}
	for (i = 0; (i < ((psFan->uiKind == FN_Cooler) ? COOLER_STOREYS : 1)) && (iStorey - i >= 0); i++)
	{
		psCell = msParts.pcCity->mcRooms.GetCell(psFan->uiX, psFan->uiY, iStorey - i);
		if ((psCell == NULL) || (psCell->uiRoom == CITY_NONE))
		{
			continue;
		}
		for (uiCell = mcAir.GetFirst(psCell->uiRoom); uiCell < mcAir.GetFirst(psCell->uiRoom) + mcAir.NumIn(psCell->uiRoom); uiCell++)
		{
			fCools = ((psFan->uiKind == FN_Cooler) ? COOLER_COOLS / (float32)mcAir.NumIn(psCell->uiRoom) : CHILLER_COOLS / (float32)mcAir.NumIn(psCell->uiRoom)) * (float32)mcAir.GetCell(uiCell)->uiCells;
			mcAir.AddCool(uiCell, fCools * fSign);
		}
	}
}
void CCityBehaviour::SwitchFan(uint32 uiFan, bool bOn)
{
	if (mcFans.IsOn(uiFan) != bOn)
	{
		mcFans.Switch(uiFan, bOn, muiTicks);
		AddFanAir(uiFan, bOn);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Those that nobody has to, once a minute.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::SwitchFans(int32 iPart)
{
	size	uiFans;
	uint32	ui;

	uiFans = mcFans.GetFans()->NumFans();
	for (ui = (uint32)(uiFans * iPart / AIR_PARTS); ui < uiFans * (iPart + 1) / AIR_PARTS; ui++)
	{
		if ((mcFans.GetFans()->Get(ui)->uiSwitch == FS_Shop) || ((mcFans.GetFans()->Get(ui)->uiSwitch != FS_Hand) && (mcFans.GetFans()->Get(ui)->uiRoom != CITY_NONE)))
		{
			SwitchFan(ui, WouldRun(ui));
		}
	}
}
bool CCityBehaviour::WouldRun(uint32 uiFan)
{
	SCityFan*	psFan;
	uint32		uiOwn;
	uint16		uiArea;

	psFan = mcFans.GetFans()->Get(uiFan);
	if (((psFan->uiSwitch == FS_Hot) || (psFan->uiSwitch == FS_InUse)) && (muiTicks - mcFans.GetMoved(uiFan) < RUNS_LEAST * TICKS_IN_MINUTE) && (mcFans.GetMoved(uiFan) != 0))
	{
		return mcFans.IsOn(uiFan);
	}
	switch (psFan->uiSwitch)
	{
	case FS_Light:
		return IsRoomLit(psFan->uiRoom);
	case FS_Hot:
		return mcAir.GetRoomDegrees(psFan->uiRoom) >= (mcFans.IsOn(uiFan) ? HOT_OFF : HOT_ON);
	case FS_InUse:
		return IsCoolerWanted(psFan, mcFans.IsOn(uiFan));
	case FS_Work:
		return *mauiWorking.Get(psFan->uiRoom) != 0;
	case FS_Shop:
		if (psFan->uiRoom == CITY_NONE)		//It's a shop that nobody's in, so it keeps hours of its own.
		{
			uiOwn = HashMix32(uiFan * 7919 + 1);
			return (muiMinute >= SHOP_FAN_FROM + uiOwn % SHOP_FAN_APART) && (muiMinute < SHOP_FAN_TO + (uiOwn >> 8) % SHOP_FAN_APART);
		}
		uiArea = msParts.pcHomes->GetAreaAt(MakeCellPlace(SInt32Vec2(msParts.pcCity->mcRooms.GetRoom(psFan->uiRoom)->uiX, msParts.pcCity->mcRooms.GetRoom(psFan->uiRoom)->uiY)));
		return ((uiArea != BEHAVIOUR_NONE) && (GetArea(uiArea)->uiArea == HA_Shop)) ? (*mauiOpen.Get(uiArea) != 0) : IsRoomLit(psFan->uiRoom);
	default:
		return false;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether anybody's up in one of the rooms that it cools, and it's hot there.  Once it's on it goes on until that's cooler than it is outside.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::IsCoolerWanted(SCityFan* psFan, bool bOn)
{
	SRoomCell*	psCell;
	int32		iStorey;
	int32		i;

	iStorey = msParts.pcCity->mcRooms.GetRoom(psFan->uiRoom)->uiStorey;
	for (i = 0; (i < COOLER_STOREYS) && (iStorey - i >= 0); i++)
	{
		psCell = msParts.pcCity->mcRooms.GetCell(psFan->uiX, psFan->uiY, iStorey - i);
		if ((psCell != NULL) && (psCell->uiRoom != CITY_NONE) && (*mauiUp.Get(psCell->uiRoom) != 0) && (mcAir.GetRoomDegrees(psCell->uiRoom) >= (bOn ? COOLED_OFF : COOLED_ON)))
		{
			return true;
		}
	}
	return false;
}

