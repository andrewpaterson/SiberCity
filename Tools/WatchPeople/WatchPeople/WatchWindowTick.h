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
#ifndef __WATCH_WINDOW_TICK_H__
#define __WATCH_WINDOW_TICK_H__
#include "WindowLib/WindowTick.h"


class CWatchWindow;


//The window's tick, which is the tool's (CWatchWindow::Tick).  The tool holds the window and so this: it isn't held back.
class CWatchWindowTick : public CWindowTick
{
CONSTRUCTABLE(CWatchWindowTick);
DESTRUCTABLE(CWatchWindowTick);
protected:
	CWatchWindow*		mpcWatchWindow;

public:
	void	Init(CWatchWindow* pcWatchWindow);
	void	Class(void) override;
	void	Tick(Ptr<CWindow> pWindow, int64 iUpdateTimeInMillieconds, int64 iTotalTimeInMillieconds) override;
};


#endif // __WATCH_WINDOW_TICK_H__

