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
#ifndef __CITY_WINDOW_TICK_H__
#define __CITY_WINDOW_TICK_H__
#include "WindowLib/WindowTick.h"


class CCityWindow;


//The window's tick, which is the app's (CCityWindow::Tick).  The app holds the window and so this: it isn't held back.
class CCityWindowTick : public CWindowTick
{
CONSTRUCTABLE(CCityWindowTick);
DESTRUCTABLE(CCityWindowTick);
protected:
	CCityWindow*		mpcCityWindow;

public:
	void	Init(CCityWindow* pcCityWindow);
	void	Class(void) override;
	void	Tick(Ptr<CWindow> pWindow, int64 iUpdateTimeInMillieconds, int64 iTotalTimeInMillieconds) override;
};


#endif // __CITY_WINDOW_TICK_H__

