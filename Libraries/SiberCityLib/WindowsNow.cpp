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
#include "BaseLib/IntegerHelper.h"
#include "StandardLib/ObjectReader.h"
#include "StandardLib/ObjectWriter.h"
#include "WindowsNow.h"
#include "WindowOpening.h"


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CWindowsNow::Init(void)
{
	mpcWindows = NULL;
	masNow.Init();
	mauiOpenIn.Init();
	masSaved.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CWindowsNow::Kill(void)
{
	masSaved.Kill();
	mauiOpenIn.Kill();
	masNow.Kill();
	mpcWindows = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CWindowsNow::Make(CCityWindows* pcWindows, size uiRooms, uint32 uiTick)
{
	SWindowNow*	psNow;
	uint16*		puiOpenIn;
	uint32		ui;
	bool		bSaved;

	mpcWindows = pcWindows;
	masNow.ReInit();
	masNow.AddNum(pcWindows->NumWindows());
	mauiOpenIn.ReInit();
	mauiOpenIn.AddNum(uiRooms);
	mauiOpenIn.Zero();
	bSaved = masSaved.NumElements() == masNow.NumElements();
	for (ui = 0; ui < masNow.NumElements(); ui++)
	{
		psNow = masNow.Get(ui);
		if (bSaved)
		{
			*psNow = *masSaved.Get(ui);
			puiOpenIn = mauiOpenIn.Get(pcWindows->Get(ui)->uiRoom);
			*puiOpenIn = (uint16)(*puiOpenIn + (psNow->bOpen ? 1 : 0));
			continue;
		}
		psNow->uiMoved = uiTick - WINDOW_OPEN;
		psNow->bOpen = false;
		psNow->bBarred = false;
		psNow->uiPad = 0;
	}
	masSaved.ReInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CWindowsNow::Write(CObjectWriter* pcFile) { return masNow.Write(pcFile); }
bool CWindowsNow::Read(CObjectReader* pcFile) { return masSaved.Read(pcFile); }


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
CCityWindows* CWindowsNow::GetWindows(void) { return mpcWindows; }
bool CWindowsNow::IsOpen(uint32 uiWindow) { return masNow.Get(uiWindow)->bOpen; }
uint32 CWindowsNow::GetMoved(uint32 uiWindow) { return masNow.Get(uiWindow)->uiMoved; }
bool CWindowsNow::IsBarred(uint32 uiWindow) { return masNow.Get(uiWindow)->bBarred || ((mpcWindows->Get(uiWindow)->uiFlags & WINDOW_BARRED) != 0); }
void CWindowsNow::Bar(uint32 uiWindow) { masNow.Get(uiWindow)->bBarred = true; }
int32 CWindowsNow::NumOpenIn(uint16 uiRoom) { return *mauiOpenIn.Get(uiRoom); }


//////////////////////////////////////////////////////////////////////////
//
// Or shuts it.  One that's still moving goes back from where it's got to.
//
//////////////////////////////////////////////////////////////////////////
void CWindowsNow::Open(uint32 uiWindow, bool bOpen, uint32 uiTick)
{
	SWindowNow*	psNow;
	uint16*		puiOpenIn;

	psNow = masNow.Get(uiWindow);
	if (psNow->bOpen == bOpen)
	{
		return;
	}
	psNow->uiMoved = uiTick - (uint32)(WINDOW_OPEN - (int32)Lesser(uiTick - psNow->uiMoved, (uint32)WINDOW_OPEN));
	psNow->bOpen = bOpen;
	puiOpenIn = mauiOpenIn.Get(mpcWindows->Get(uiWindow)->uiRoom);
	*puiOpenIn = (uint16)(*puiOpenIn + (bOpen ? 1 : -1));
}


//////////////////////////////////////////////////////////////////////////
//
// How far open it is, of WINDOW_OPEN.
//
//////////////////////////////////////////////////////////////////////////
int32 CWindowsNow::GetOpen(uint32 uiWindow, uint32 uiTick)
{
	SWindowNow*	psNow;
	int32		iMoved;

	psNow = masNow.Get(uiWindow);
	iMoved = (int32)Lesser(uiTick - psNow->uiMoved, (uint32)WINDOW_OPEN);
	return psNow->bOpen ? iMoved : (WINDOW_OPEN - iMoved);
}

