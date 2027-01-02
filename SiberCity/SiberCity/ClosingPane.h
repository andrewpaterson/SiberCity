/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2027 Andrew Paterson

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
#ifndef __CLOSING_PANE_H__
#define __CLOSING_PANE_H__
#include "SupportLib/FontFamily.h"
#include "WindowLib/BusyBar.h"
#include "WindowLib/FillContainer.h"
#include "WindowLib/WindowTheme.h"


//What fills the window while the city's saved as it closes.  How long that takes is up to the disk, so its bar only shows that it's being done.
class CClosingPane : public CFillContainer
{
CONSTRUCTABLE(CClosingPane);
DESTRUCTABLE(CClosingPane);
protected:
	Ptr<CBusyBar>	mpBar;

public:
	void	Init(Ptr<CWindow> pWindow, Ptr<CWindowTheme> pTheme, Ptr<CFontFamily> pFontFamily);
	void	Class(void) override;

	void	Advance(int64 iMilliseconds);
};


#endif // __CLOSING_PANE_H__

