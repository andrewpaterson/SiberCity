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
#ifndef __WINDOW_OPENING_H__
#define __WINDOW_OPENING_H__
#include "PanePainter.h"
#include "WindowGlass.h"


#define WINDOW_OPEN		16		//How far one opens, and the ticks that it takes.


//How a window opens.
enum EWindowOpens
{
	WN_Shut,		//It doesn't.
	WN_Swings,		//Out, on its side.
	WN_Slides,		//Half of it goes over the other half.
	WN_Tilts,		//One pane of a big one goes out at its foot.
};


//Which part of a window it is that opens.
struct SWindowOpening
{
	EWindowOpens	eOpens;
	SPaneBox		sPane;		//On its storey.

	void		Init(void);
	SGlassBox	GetOpen(void) const;	//What there's no glass in once it's open.
};


void	FindOpening(SWindowOpening* psDest, const SGlazing* psGlazing, uint32 uiPanes);
uint32	GetSidePanes(uint32 uiPanes, ECitySide eSide);


#endif // __WINDOW_OPENING_H__

