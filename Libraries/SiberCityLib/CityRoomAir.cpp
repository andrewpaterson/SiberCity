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
#include "StandardLib/ObjectReader.h"
#include "StandardLib/ObjectWriter.h"
#include "CityBehaviour.h"
#include "City.h"
#include "CityPlaces.h"
#include "CityRoomAir.h"
#include "CityWeather.h"
#include "WindowOpening.h"
#include "SavedItems.h"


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
//
//
//////////////////////////////////////////////////////////////////////////
void CCityRoomAir::Init(CCityBehaviour* pcPeople)
{
	mpcPeople = pcPeople;
	mcWindows.Init();
	mcFans.Init();
	mcAir.Init();
	mcHeats.Init();
	masErrands.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityRoomAir::Kill(void)
{
	masErrands.Kill();
	mcHeats.Kill();
	mcAir.Kill();
	mcFans.Kill();
	mcWindows.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CCityRoomAir::WriteNow(CFileWriter* pcFile)
{
	ReturnOnFalse(mcAir.Write(pcFile));
	return mcHeats.Write(pcFile);
}
bool CCityRoomAir::ReadNow(CFileReader* pcFile)
{
	ReturnOnFalse(mcAir.Read(pcFile));
	return mcHeats.Read(pcFile);
}


//////////////////////////////////////////////////////////////////////////
//
// What heats the rooms is found again each time.
//
//////////////////////////////////////////////////////////////////////////
bool CCityRoomAir::Write(CObjectWriter* pcFile)
{
	ReturnOnFalse(mcWindows.Write(pcFile));
	ReturnOnFalse(mcFans.Write(pcFile));
	return masErrands.Write(pcFile);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CCityRoomAir::Read(CObjectReader* pcFile)
{
	ReturnOnFalse(mcWindows.Read(pcFile));
	ReturnOnFalse(mcFans.Read(pcFile));
	return masErrands.Read(pcFile);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
CWindowsNow* CCityRoomAir::GetWindows(void) { return &mcWindows; }
CFansNow* CCityRoomAir::GetFans(void) { return &mcFans; }
CRoomAir* CCityRoomAir::GetAir(void) { return &mcAir; }
CRoomHeats* CCityRoomAir::GetHeats(void) { return &mcHeats; }


//////////////////////////////////////////////////////////////////////////
//
// As it was saved, or as it is outside.
//
//////////////////////////////////////////////////////////////////////////
void CCityRoomAir::Make(void)
{
	SStreetDoor*	psDoor;
	SPlace			sInside;
	uint16			uiRoom;
	uint32			ui;

	mcWindows.Make(mpcPeople->GetParts()->pcCity->GetWindows(), mpcPeople->GetParts()->pcCity->GetRooms()->NumRooms(), mpcPeople->GetTicks());
	mcFans.Make(mpcPeople->GetParts()->pcCity->GetFans(), mpcPeople->GetTicks());
	mcAir.Make(mpcPeople->GetParts()->pcCity->GetRooms());
	mcHeats.Make(mpcPeople->GetParts()->pcCity->GetGrid(), mpcPeople->GetParts()->pcCity->GetRooms(), mpcPeople->GetParts()->pcHomes, &mcAir);
	for (ui = 0; ui < mpcPeople->GetParts()->pcWays->GetDoors()->NumDoors(); ui++)
	{
		psDoor = mpcPeople->GetParts()->pcWays->GetDoors()->Get(ui);
		sInside = MakeCityPlace(psDoor->sInside, 0);
		uiRoom = mpcPeople->GetRoomAt(sInside);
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
void CCityRoomAir::Settle(void)
{
	int32	i;
	int32	iPart;

	mcAir.SetOutside(GetOutdoorDegrees(mpcPeople->GetMinuteOfDay() + MINUTES_IN_DAY - SETTLES));
	mcAir.SetAllDegrees(mcAir.GetOutside());
	for (i = 0; i < SETTLES; i++)
	{
		mcAir.SetOutside(GetOutdoorDegrees(mpcPeople->GetMinuteOfDay() + MINUTES_IN_DAY - SETTLES + i + 1));
		for (iPart = 0; iPart < AIR_PARTS; iPart++)
		{
			HeatRooms(iPart);
			mcAir.Tick();
		}
		mpcPeople->GetRoomsNow()->Count(mpcPeople->GetTicks() - BLINDS_DOWN);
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
void CCityRoomAir::Tick(void)
{
	int32	iPart;

	iPart = (int32)(mpcPeople->GetTicks() % AIR_PARTS);
	HeatRooms(iPart);
	SwitchFans(iPart);
	if (mcAir.Tick())
	{
		mcAir.SetOutside(GetOutdoorDegrees(mpcPeople->GetMinuteOfDay()));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What's lit while somebody's at it, by whether anybody is.
//
//////////////////////////////////////////////////////////////////////////
void CCityRoomAir::HeatRooms(int32 iPart)
{
	SHeatSource*	psSource;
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
			psSource->bOn = ((psSource->uiProp == PR_WeldingBench) ? GetWhoWelds(psSource) : GetWhoIsAt(psSource)) != STANDING_NOBODY;
		}
	}
	mcHeats.Pass(&mcAir, uiFrom, uiEnd);
}


//////////////////////////////////////////////////////////////////////////
//
// Who stands where it's used from, or STANDING_NOBODY.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityRoomAir::GetWhoIsAt(SHeatSource* psSource) { return (psSource->uiSpot != HOME_SPOTS_NONE) ? mpcPeople->GetWhoIsAt(psSource->uiSpot) : (uint16)STANDING_NOBODY; }


//////////////////////////////////////////////////////////////////////////
//
// Whether a stove, a wok, a welding bench or a fire that stands there is lit.  What only burns while somebody's at it never does out of doors, where nobody is.
//
//////////////////////////////////////////////////////////////////////////
bool CCityRoomAir::IsHeatOn(uint16 uiX, uint16 uiY, uint16 uiProp, uint16 uiLevel)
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
// Who welds at a bench at this moment, STANDING_NOBODY if nobody does: whoever's only talking there or has just left has put the torch down, though what
// it warmed is only looked at once a minute.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityRoomAir::GetWelder(uint16 uiX, uint16 uiY, uint16 uiLevel)
{
	uint32	uiSource;

	uiSource = mcHeats.Find(uiX, uiY, PR_WeldingBench, uiLevel);
	return (uiSource != HEAT_SOURCE_NONE) ? GetWhoWelds(mcHeats.Get(uiSource)) : (uint16)STANDING_NOBODY;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityRoomAir::GetWhoWelds(SHeatSource* psBench)
{
	uint16	uiWho;

	uiWho = GetWhoIsAt(psBench);
	return ((uiWho != STANDING_NOBODY) && (mpcPeople->GetMovementAtWork(uiWho) == WV_Welding)) ? uiWho : (uint16)STANDING_NOBODY;
}


//////////////////////////////////////////////////////////////////////////
//
// The same for the nearest bench in the same room, within HEAT_NEAR game cells: whose welding is seen over the screen beside it.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityRoomAir::GetWelderNear(uint16 uiX, uint16 uiY, uint16 uiLevel)
{
	uint16	uiRoom;
	uint16	uiWho;
	uint16	uiNearest;
	uint32	uiSource;
	int32	iNearest;
	int32	x;
	int32	y;

	uiRoom = mpcPeople->GetParts()->pcCity->GetRooms()->GetRoomAt(uiX, uiY, uiLevel / LEVELS_IN_STOREY);
	uiNearest = STANDING_NOBODY;
	iNearest = INT32_MAX;
	for (y = Greater(uiY - HEAT_NEAR, 0); (y <= uiY + HEAT_NEAR) && (uiRoom != CITY_NONE); y++)
	{
		for (x = Greater(uiX - HEAT_NEAR, 0); x <= uiX + HEAT_NEAR; x++)
		{
			uiSource = mcHeats.Find((uint16)x, (uint16)y, PR_WeldingBench, uiLevel);
			if ((uiSource == HEAT_SOURCE_NONE) || (abs(x - uiX) + abs(y - uiY) >= iNearest) || (mcAir.GetCell(mcHeats.Get(uiSource)->uiCell)->uiRoom != uiRoom))
			{
				continue;
			}
			uiWho = GetWhoWelds(mcHeats.Get(uiSource));
			if (uiWho != STANDING_NOBODY)
			{
				uiNearest = uiWho;
				iNearest = abs(x - uiX) + abs(y - uiY);
			}
		}
	}
	return uiNearest;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCityRoomAir::AddWindowAir(uint32 uiWindow, bool bOpen)
{
	SCityWindow*	psWindow;
	float32			fBlows;

	psWindow = mcWindows.GetWindows()->Get(uiWindow);
	fBlows = (psWindow->uiOpens == WN_Tilts) ? WINDOW_TILT_BLOWS : WINDOW_BLOWS;
	mcAir.Open(mcAir.Find(psWindow->uiRoom, psWindow->uiX, psWindow->uiY), bOpen ? fBlows : -fBlows);
}
void CCityRoomAir::OpenWindow(uint32 uiWindow, bool bOpen)
{
	if (mcWindows.IsOpen(uiWindow) != bOpen)
	{
		mcWindows.Open(uiWindow, bOpen, mpcPeople->GetTicks());
		AddWindowAir(uiWindow, bOpen);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// One in a wall or with a duct blows out, one that stands on the floor stirs the air towards wherever it can go, and a cooler cools whatever's under it.
//
//////////////////////////////////////////////////////////////////////////
void CCityRoomAir::AddFanAir(uint32 uiFan, bool bOn)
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
	iStorey = mpcPeople->GetParts()->pcCity->GetRooms()->GetRoom(psFan->uiRoom)->uiStorey;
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
		psCell = mpcPeople->GetParts()->pcCity->GetRooms()->GetCell(psFan->uiX, psFan->uiY, iStorey - i);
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
void CCityRoomAir::SwitchFan(uint32 uiFan, bool bOn)
{
	if (mcFans.IsOn(uiFan) != bOn)
	{
		mcFans.Switch(uiFan, bOn, mpcPeople->GetTicks());
		AddFanAir(uiFan, bOn);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Those that nobody has to, once a minute.
//
//////////////////////////////////////////////////////////////////////////
void CCityRoomAir::SwitchFans(int32 iPart)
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
bool CCityRoomAir::WouldRun(uint32 uiFan)
{
	SCityFan*	psFan;
	uint32		uiOwn;
	uint16		uiArea;

	psFan = mcFans.GetFans()->Get(uiFan);
	if (((psFan->uiSwitch == FS_Hot) || (psFan->uiSwitch == FS_InUse)) && (mpcPeople->GetTicks() - mcFans.GetMoved(uiFan) < RUNS_LEAST * TICKS_IN_MINUTE) && (mcFans.GetMoved(uiFan) != 0))
	{
		return mcFans.IsOn(uiFan);
	}
	switch (psFan->uiSwitch)
	{
	case FS_Light:
		return mpcPeople->GetRoomsNow()->IsLit(psFan->uiRoom);
	case FS_Hot:
		return mcAir.GetRoomDegrees(psFan->uiRoom) >= (mcFans.IsOn(uiFan) ? HOT_OFF : HOT_ON);
	case FS_InUse:
		return IsCoolerWanted(psFan, mcFans.IsOn(uiFan));
	case FS_Work:
		return mpcPeople->GetRoomsNow()->IsWorkedIn(psFan->uiRoom);
	case FS_Shop:
		if (psFan->uiRoom == CITY_NONE)		//It's a shop that nobody's in, so it keeps hours of its own.
		{
			uiOwn = HashMix32(uiFan * 7919 + 1);
			return (mpcPeople->GetMinuteOfDay() >= SHOP_FAN_FROM + uiOwn % SHOP_FAN_APART) && (mpcPeople->GetMinuteOfDay() < SHOP_FAN_TO + (uiOwn >> 8) % SHOP_FAN_APART);
		}
		uiArea = mpcPeople->GetParts()->pcHomes->GetAreaAt(MakeCellPlace(SInt32Vec2(mpcPeople->GetParts()->pcCity->GetRooms()->GetRoom(psFan->uiRoom)->uiX, mpcPeople->GetParts()->pcCity->GetRooms()->GetRoom(psFan->uiRoom)->uiY)));
		return ((uiArea != BEHAVIOUR_NONE) && (mpcPeople->GetArea(uiArea)->uiArea == HA_Shop)) ? mpcPeople->GetShops()->IsAnythingOpen(uiArea) : mpcPeople->GetRoomsNow()->IsLit(psFan->uiRoom);
	default:
		return false;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether anybody's up in one of the rooms that it cools, and it's hot there.  Once it's on it goes on until it's cool.
//
//////////////////////////////////////////////////////////////////////////
bool CCityRoomAir::IsCoolerWanted(SCityFan* psFan, bool bOn)
{
	SRoomCell*	psCell;
	int32		iStorey;
	int32		i;

	iStorey = mpcPeople->GetParts()->pcCity->GetRooms()->GetRoom(psFan->uiRoom)->uiStorey;
	for (i = 0; (i < COOLER_STOREYS) && (iStorey - i >= 0); i++)
	{
		psCell = mpcPeople->GetParts()->pcCity->GetRooms()->GetCell(psFan->uiX, psFan->uiY, iStorey - i);
		if ((psCell != NULL) && (psCell->uiRoom != CITY_NONE) && (mpcPeople->GetRoomsNow()->NumUp(psCell->uiRoom) != 0) && (mcAir.GetRoomDegrees(psCell->uiRoom) >= (bOn ? COOLED_OFF : COOLED_ON)))
		{
			return true;
		}
	}
	return false;
}

