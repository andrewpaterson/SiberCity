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
#ifndef __CITY_WINDOWS_H__
#define __CITY_WINDOWS_H__
#include "BaseLib/ArrayTemplate.h"
#include "CityFormat.h"
#include "WindowGlass.h"


class CCityRooms;


#define CITY_WINDOW_NONE	UINT32_MAX
#define WINDOW_BARRED		0x01		//It has burglar bars.
#define WINDOW_BY_ESCAPE	0x02		//A fire escape goes past it.
#define WINDOW_LOW			0x04		//It's got to from the ground.


//A window of a room.
struct SCityWindow
{
	uint16	uiX;
	uint16	uiY;
	uint16	uiRoom;			//That it's of.
	uint8	uiStorey;		//Over its building's ground.
	uint8	uiSide;			//ECitySide.
	uint8	uiGlazing;		//EGlazing.
	uint8	uiOpens;		//EWindowOpens.
	uint8	uiFlags;		//WINDOW_...
	uint8	uiPad;
	SGlassBox	sOpen;		//The part of its storey that's open when it is.  Nothing if it doesn't open.
};


//The windows of the city's rooms, on every side of them, those of each room together.  Which are open is the simulation's (CWindowsNow).
class CCityWindows
{
protected:
	CArrayTemplate<SCityWindow>		masWindows;
	CArrayTemplate<uint32>			mauiFirst;		//By room, and one more.

public:
	void			Init(void);
	void			Kill(void);

	void			Add(SCityWindow* psWindow);		//In any order, and then
	void			Finish(size uiRooms);			//this, before any's asked for.

	size			NumWindows(void) const;
	SCityWindow*	Get(size uiWindow);
	uint32			GetFirst(uint16 uiRoom);
	uint32			NumIn(uint16 uiRoom);
	uint32			Find(uint16 uiRoom, uint16 uiX, uint16 uiY, ECitySide eSide);
};


#endif // __CITY_WINDOWS_H__

