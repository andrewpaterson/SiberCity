/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela TreeBuilder

Codaphela TreeBuilder is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela TreeBuilder is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela TreeBuilder.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#ifndef __TREE_WINDOW_TICK_H__
#define __TREE_WINDOW_TICK_H__
#include "WindowLib/WindowTick.h"


class CTreeWindow;


//The window's tick, which is CTreeWindow::Tick.  CTreeWindow holds the window and so this: it isn't held back.
class CTreeWindowTick : public CWindowTick
{
CONSTRUCTABLE(CTreeWindowTick);
DESTRUCTABLE(CTreeWindowTick);
protected:
	CTreeWindow*	mpcTreeWindow;

public:
	void	Init(CTreeWindow* pcTreeWindow);
	void	Class(void) override;
	void	Tick(Ptr<CWindow> pWindow, int64 iUpdateTimeInMillieconds, int64 iTotalTimeInMillieconds) override;
};


#endif // __TREE_WINDOW_TICK_H__
