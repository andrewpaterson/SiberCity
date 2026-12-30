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
#ifndef __DEATHS_PANE_H__
#define __DEATHS_PANE_H__
#include "SiberCityLib/DeathsCard.h"
#include "CardPage.h"


//Everybody who's died, the latest first, with how old they were, of what, when and where.  Each name's a link to where it was
//(GetGoToEvent of the page).
class CDeathsPane : public CCardPage
{
CONSTRUCTABLE(CDeathsPane);
DESTRUCTABLE(CDeathsPane);
public:
	void	Init(Ptr<CWindow> pWindow, Ptr<CWindowTheme> pTheme, Ptr<CFontFamily> pFamily);
	void	Class(void) override;
	void	Free(void) override;

	void	Show(CDeathsCard* pcCard, CCityBehaviour* pcPeople);
};


#endif // __DEATHS_PANE_H__

