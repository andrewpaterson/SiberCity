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
#include "CityNumbers.h"
#include "DoorTurns.h"
#include "SavedItems.h"


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CDoorTurns::Init(void) { masDoors.Init(); }
void CDoorTurns::Kill(void) { masDoors.Kill(); }


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CDoorTurns::Write(CFileWriter* pcFile) { return WriteItems(pcFile, &masDoors); }
bool CDoorTurns::Read(CFileReader* pcFile) { return ReadItems(pcFile, &masDoors, UINT16_MAX); }


//////////////////////////////////////////////////////////////////////////
//
// What's known of a door, or NULL if nobody's come out of it lately.
//
//////////////////////////////////////////////////////////////////////////
SDoorTurn* CDoorTurns::Find(uint32 uiDoor, int32 iTick)
{
	SDoorTurn*	psDoor;
	size		ui;

	for (ui = 0; ui < masDoors.NumElements(); ui++)
	{
		psDoor = masDoors.Get(ui);
		if ((psDoor->uiDoor == uiDoor) && (iTick < psDoor->iUntil + DOOR_FORGOTTEN))
		{
			return psDoor;
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Somebody's getting out, or is about to, and isn't clear of the door for some ticks.
//
//////////////////////////////////////////////////////////////////////////
void CDoorTurns::LetOut(uint32 uiDoor, int32 iTick, int32 iTicks)
{
	SDoorTurn*	psDoor;
	size		ui;

	psDoor = Find(uiDoor, iTick);
	if (psDoor == NULL)
	{
		for (ui = 0; (ui < masDoors.NumElements()) && (iTick < masDoors.Get(ui)->iUntil + DOOR_FORGOTTEN); ui++)
		{
		}
		psDoor = (ui < masDoors.NumElements()) ? masDoors.Get(ui) : masDoors.Add();
		psDoor->uiDoor = uiDoor;
		psDoor->iUntil = iTick;
	}
	psDoor->iFirst = (iTick >= psDoor->iUntil) ? iTick : psDoor->iFirst;
	psDoor->iUntil = Greater(psDoor->iUntil, iTick + iTicks);
}


//////////////////////////////////////////////////////////////////////////
//
// A door's open.  If it's only just opened then those outside wait for a moment, to see whether anybody gets out.
//
//////////////////////////////////////////////////////////////////////////
void CDoorTurns::Open(uint32 uiDoor, int32 iTick, int32 iTicks)
{
	if (Find(uiDoor, iTick) == NULL)
	{
		LetOut(uiDoor, iTick, iTicks);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// How many ticks it is since they began to come out, this time round, or -1 if nobody's coming out.
//
//////////////////////////////////////////////////////////////////////////
int32 CDoorTurns::GetTurn(uint32 uiDoor, int32 iTick)
{
	SDoorTurn*	psDoor;

	psDoor = Find(uiDoor, iTick);
	return ((psDoor != NULL) && (iTick < psDoor->iUntil)) ? (iTick - psDoor->iFirst) % (DOOR_OUT_TICKS + DOOR_IN_TICKS) : -1;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether those outside stand aside, and whether those who'd come out wait inside.  Neither does for ever: if people keep coming
// then both take turns.
//
//////////////////////////////////////////////////////////////////////////
bool CDoorTurns::IsLettingOut(uint32 uiDoor, int32 iTick)
{
	int32	iTurn;

	iTurn = GetTurn(uiDoor, iTick);
	return (iTurn >= 0) && ((iTurn < DOOR_OUT_TICKS + DOOR_CLEAR_TICKS) || (iTurn >= DOOR_OUT_TICKS + DOOR_IN_TICKS - DOOR_CLEAR_TICKS));
}
bool CDoorTurns::IsLettingIn(uint32 uiDoor, int32 iTick) { return GetTurn(uiDoor, iTick) >= DOOR_OUT_TICKS; }

