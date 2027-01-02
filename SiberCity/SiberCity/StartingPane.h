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
#ifndef __STARTING_PANE_H__
#define __STARTING_PANE_H__
#include "SupportLib/FontColours.h"
#include "SupportLib/FontFamily.h"
#include "WindowLib/FillContainer.h"
#include "WindowLib/GridContainer.h"
#include "WindowLib/Label.h"
#include "WindowLib/ProgressBar.h"
#include "WindowLib/WindowTheme.h"


#define STARTING_PANE_CITY_SIZE		40.0f
#define STARTING_PANE_WIDTH			420		//Of the bar, and what's over it and under it.
#define STARTING_PANE_BAR_HEIGHT	6
#define STARTING_PANE_GAP			10


//What fills the window while a city's made and its first day goes by: which city, what's being done, and how much of it all has been.
class CStartingPane : public CFillContainer
{
CONSTRUCTABLE(CStartingPane);
DESTRUCTABLE(CStartingPane);
protected:
	Ptr<CLabel>			mpCity;
	Ptr<CLabel>			mpDoing;
	Ptr<CProgressBar>	mpBar;
	Ptr<CLabel>			mpKeys;
	Ptr<CLabel>			mpNote;

public:
	void	Init(Ptr<CWindow> pWindow, Ptr<CWindowTheme> pTheme, Ptr<CFontColours> pFontColours, Ptr<CFontFamily> pFontFamily);
	void	Class(void) override;

	void	SetCity(uint32 uiSeed);
	void	SetNote(const char* szNote);		//What's to be known of it, until another's set.
	void	Show(const char* szDoing, const char* szKeys, int64 iDone, int64 iTotal);

protected:
	void	SetTextOf(Ptr<CLabel> pLabel, const char* szText);
};


#endif // __STARTING_PANE_H__

