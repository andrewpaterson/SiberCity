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
#ifndef __WINDOWS_NOW_H__
#define __WINDOWS_NOW_H__
#include "BaseLib/ArrayTemplate.h"
#include "CityWindows.h"


class CObjectReader;
class CObjectWriter;


//A window that's open, or that's just been shut.
struct SWindowNow
{
	uint32	uiMoved;		//The tick that it was last opened or shut.
	bool	bOpen;
	bool	bBarred;		//Those who have it have put bars on it since the city was made.
	uint16	uiPad;
};

DATA_OF_FIXED_WIDTH(SWindowNow, 8);


//Which of a city's windows are open, and which have had bars put on.
class CWindowsNow
{
protected:
	CCityWindows*				mpcWindows;		//Not held.
	CArrayTemplate<SWindowNow>	masNow;
	CArrayTemplate<uint16>		mauiOpenIn;		//By room, how many are.
	CArrayTemplate<SWindowNow>	masSaved;		//Only between Read and Make.

public:
	void			Init(void);
	void			Kill(void);

	void			Make(CCityWindows* pcWindows, size uiRooms, uint32 uiTick);		//All shut, or as they were read, uiTick being the same clock's.
	bool			Write(CObjectWriter* pcFile);
	bool			Read(CObjectReader* pcFile);

	CCityWindows*	GetWindows(void);
	void			Open(uint32 uiWindow, bool bOpen, uint32 uiTick);
	void			Bar(uint32 uiWindow);
	bool			IsOpen(uint32 uiWindow);
	uint32			GetMoved(uint32 uiWindow);		//The tick that it was last opened or shut.
	bool			IsBarred(uint32 uiWindow);
	int32			GetOpen(uint32 uiWindow, uint32 uiTick);
	int32			NumOpenIn(uint16 uiRoom);
};


#endif // __WINDOWS_NOW_H__

