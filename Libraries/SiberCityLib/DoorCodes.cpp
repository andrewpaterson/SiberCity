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
#include "BaseLib/FileReader.h"
#include "BaseLib/FileWriter.h"
#include "BaseLib/HashOf.h"
#include "CityHomes.h"
#include "CityRooms.h"
#include "DoorCodes.h"
#include "HomeTables.h"
#include "IndoorWays.h"


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CDoorCodes::Init(void)
{
	mauiCodes.Init();
	masTold.Init();
	mauiOuter.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CDoorCodes::Kill(void)
{
	mauiOuter.Kill();
	masTold.Kill();
	mauiCodes.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CDoorCodes::Write(CFileWriter* pcFile) { return mauiCodes.Write(pcFile) && masTold.Write(pcFile); }
bool CDoorCodes::Read(CFileReader* pcFile) { return mauiCodes.Read(pcFile) && masTold.Read(pcFile); }
size CDoorCodes::NumUnits(void) const { return mauiCodes.NumElements(); }
bool CDoorCodes::HasLock(uint16 uiUnit) const { return GetCode(uiUnit) != DOOR_NO_LOCK; }
uint16 CDoorCodes::GetCode(uint16 uiUnit) const { return (uint16)((uiUnit < mauiCodes.NumElements()) ? mauiCodes.GetData()[uiUnit] & ~DOOR_STRONG : DOOR_NO_LOCK); }
bool CDoorCodes::IsStrong(uint16 uiUnit) const { return (uiUnit < mauiCodes.NumElements()) && ((mauiCodes.GetData()[uiUnit] & DOOR_STRONG) != 0); }
uint16 CDoorCodes::GetOuter(uint16 uiUnit) const { return (uiUnit < mauiOuter.NumElements()) ? mauiOuter.GetData()[uiUnit] : (uint16)CITY_NONE; }
size CDoorCodes::NumTold(void) const { return masTold.NumElements(); }
SToldCode* CDoorCodes::GetTold(size uiTold) { return masTold.Get(uiTold); }


//////////////////////////////////////////////////////////////////////////
//
// Not a shack or a squat, what never shuts, nor what's there to be walked through or
// is used with nobody to look after it.
//
//////////////////////////////////////////////////////////////////////////
static bool IsLockable(CCityRooms* pcRooms, SCityHome* psHome)
{
	uint8	uiFirstKind;

	uiFirstKind = pcRooms->GetRoom(psHome->uiFirstRoom)->uiKind;
	if ((uiFirstKind == RK_Passage) || (uiFirstKind == RK_Market) || (uiFirstKind == RK_Laundrette) || (uiFirstKind == RK_Games))
	{
		return false;
	}
	switch (psHome->uiKind)
	{
	case HK_Squat:
	case HK_Shack:
	case HK_Police:
	case HK_Prison:			//The warders let in whoever's to go in.
	case HK_Hospital:
	case HK_School:
	case HK_Station:
	case HK_Shrine:
		return false;

	default:
		return true;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A new city's.  Where many sleep in one building, in pods or bunks, it has one code for all its doors.
//
//////////////////////////////////////////////////////////////////////////
void CDoorCodes::Make(CCityRooms* pcRooms, uint32 uiSeed)
{
	SCityHome*	psHome;
	uint32		uiFrom;
	uint16		uiCode;
	size		ui;

	mauiCodes.ReInit();
	masTold.ReInit();
	for (ui = 0; ui < pcRooms->NumHomes(); ui++)
	{
		psHome = pcRooms->GetHome(ui);
		uiFrom = IsSleepersKind(psHome->uiKind) ? (uint32)CITY_NONE + 1 + psHome->uiLot : (uint32)ui;
		uiCode = (uint16)(IsLockable(pcRooms, psHome) ? 1 + HashMix32(uiSeed + uiFrom) % DOOR_CODES : DOOR_NO_LOCK);
		mauiCodes.Add(&uiCode);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Which are got to only through another, such as the flat over a shop that has its
// stair in it: whose rooms are inside the door from the street.
//
//////////////////////////////////////////////////////////////////////////
void CDoorCodes::FindOuter(CCityRooms* pcRooms, CIndoorWays* pcWays)
{
	uint16	uiDoor;
	uint16	uiRoom;
	uint16	uiOuter;
	size	ui;

	mauiOuter.ReInit();
	for (ui = 0; ui < pcRooms->NumHomes(); ui++)
	{
		uiDoor = pcWays->GetDoors()->GetRoomWay(pcRooms->GetHome(ui)->uiFirstRoom)->uiDoor;
		uiRoom = (uiDoor != CITY_NONE) ? pcWays->GetRoomAt(MakeCityPlace(pcWays->GetDoors()->Get(uiDoor)->sInside, 0)) : (uint16)CITY_NONE;
		uiOuter = (uiRoom != CITY_NONE) ? pcRooms->GetRoom(uiRoom)->uiHome : (uint16)CITY_NONE;
		uiOuter = (uiOuter == ui) ? (uint16)CITY_NONE : uiOuter;
		mauiOuter.Add(&uiOuter);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Nobody who was told the old one knows the new.
//
//////////////////////////////////////////////////////////////////////////
void CDoorCodes::Change(uint16 uiUnit)
{
	uint16	uiCode;
	uint16	uiStrong;
	size	ui;

	uiCode = GetCode(uiUnit);
	if (uiCode == DOOR_NO_LOCK)
	{
		return;
	}
	uiStrong = (uint16)(IsStrong(uiUnit) ? DOOR_STRONG : 0);
	*mauiCodes.Get(uiUnit) = (uint16)((1 + (uiCode + HashMix32(((uint32)uiUnit << 16) | uiCode) % (DOOR_CODES - 1)) % DOOR_CODES) | uiStrong);		//Never the same.
	for (ui = masTold.NumElements(); ui > 0; ui--)
	{
		if (masTold.Get(ui - 1)->uiUnit == uiUnit)
		{
			masTold.RemoveAt(ui - 1);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// It stays so, whoever lives there.  Nothing for one that has no lock.
//
//////////////////////////////////////////////////////////////////////////
void CDoorCodes::Strengthen(uint16 uiUnit)
{
	if (HasLock(uiUnit))
	{
		*mauiCodes.Get(uiUnit) |= DOOR_STRONG;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CDoorCodes::Tell(uint16 uiWho, uint16 uiUnit)
{
	SToldCode	sTold;

	if (HasLock(uiUnit) && !IsTold(uiWho, uiUnit))
	{
		sTold.uiWho = uiWho;
		sTold.uiUnit = uiUnit;
		masTold.Add(&sTold);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Every one that they were told.
//
//////////////////////////////////////////////////////////////////////////
void CDoorCodes::Forget(uint16 uiWho)
{
	size	ui;

	for (ui = masTold.NumElements(); ui > 0; ui--)
	{
		if (masTold.Get(ui - 1)->uiWho == uiWho)
		{
			masTold.RemoveAt(ui - 1);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CDoorCodes::IsTold(uint16 uiWho, uint16 uiUnit)
{
	size	ui;

	for (ui = 0; ui < masTold.NumElements(); ui++)
	{
		if ((masTold.Get(ui)->uiWho == uiWho) && (masTold.Get(ui)->uiUnit == uiUnit))
		{
			return true;
		}
	}
	return false;
}
