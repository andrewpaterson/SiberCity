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
#include "CityWindows.h"


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityWindows::Init(void)
{
	masWindows.Init();
	mauiFirst.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityWindows::Kill(void)
{
	mauiFirst.Kill();
	masWindows.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityWindows::Add(SCityWindow* psWindow) { masWindows.Add(psWindow); }


//////////////////////////////////////////////////////////////////////////
//
// Puts those of each room together, in the order that they were added.
//
//////////////////////////////////////////////////////////////////////////
void CCityWindows::Finish(size uiRooms)
{
	CArrayTemplate<SCityWindow>	asAdded;
	CArrayTemplate<uint32>		auiNext;
	size						ui;

	mauiFirst.ReInit();
	mauiFirst.AddNum(uiRooms + 1);
	mauiFirst.Zero();
	for (ui = 0; ui < masWindows.NumElements(); ui++)
	{
		(*mauiFirst.Get((size)masWindows.Get(ui)->uiRoom + 1))++;
	}
	for (ui = 0; ui < uiRooms; ui++)
	{
		*mauiFirst.Get(ui + 1) += *mauiFirst.Get(ui);
	}

	asAdded.Init();
	auiNext.Init();
	asAdded.Copy(&masWindows);
	auiNext.Copy(&mauiFirst);
	for (ui = 0; ui < asAdded.NumElements(); ui++)
	{
		*masWindows.Get((*auiNext.Get(asAdded.Get(ui)->uiRoom))++) = *asAdded.Get(ui);
	}
	auiNext.Kill();
	asAdded.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
size CCityWindows::NumWindows(void) const { return masWindows.NumElements(); }
SCityWindow* CCityWindows::Get(size uiWindow) { return masWindows.Get(uiWindow); }
uint32 CCityWindows::GetFirst(uint16 uiRoom) { return *mauiFirst.Get(uiRoom); }
uint32 CCityWindows::NumIn(uint16 uiRoom) { return *mauiFirst.Get((size)uiRoom + 1) - *mauiFirst.Get(uiRoom); }


//////////////////////////////////////////////////////////////////////////
//
// CITY_WINDOW_NONE if there's none there.
//
//////////////////////////////////////////////////////////////////////////
uint32 CCityWindows::Find(uint16 uiRoom, uint16 uiX, uint16 uiY, ECitySide eSide)
{
	SCityWindow*	psWindow;
	uint32			ui;

	for (ui = GetFirst(uiRoom); ui < GetFirst(uiRoom) + NumIn(uiRoom); ui++)
	{
		psWindow = masWindows.Get(ui);
		if ((psWindow->uiX == uiX) && (psWindow->uiY == uiY) && (psWindow->uiSide == eSide))
		{
			return ui;
		}
	}
	return CITY_WINDOW_NONE;
}

