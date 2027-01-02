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
#ifndef __LEVELS_CANVAS_DRAW_H__
#define __LEVELS_CANVAS_DRAW_H__
#include "WindowLib/CanvasDraw.h"


//Draws the gauge of the city's levels: a bar for each, two to a storey, lit from the bottom up for those that are shown.
//Every fifth storey has a mark beside it.
class CLevelsCanvasDraw : public CCanvasDraw
{
CONSTRUCTABLE(CLevelsCanvasDraw);
DESTRUCTABLE(CLevelsCanvasDraw);
protected:
	int32	miLowest;
	int32	miAll;
	int32	miShown;
	ARGB32	msBackground;
	ARGB32	msLit;
	ARGB32	msTop;			//The highest that's shown, which is what's dragged.
	ARGB32	msDark;
	ARGB32	msMark;

public:
	void	Init(int32 iLowest, int32 iAll, ARGB32 sBackground, ARGB32 sDark, ARGB32 sMark);
	void	Class(void) override;

	bool	Draw(Ptr<CCanvas> pCanvas) override;
	void	SetShown(int32 iShown);
	int32	GetShown(void) const;
};


#endif // __LEVELS_CANVAS_DRAW_H__

