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
#ifndef __MAP_KEY_PANE_H__
#define __MAP_KEY_PANE_H__
#include "SiberCityLib/CityMap.h"
#include "SupportLib/Font.h"
#include "WindowLib/GridContainer.h"


//What the map's colours mean: a square of each with what it's of beside it, in columns.
class CMapKeyPane : public CGridContainer
{
CONSTRUCTABLE(CMapKeyPane);
DESTRUCTABLE(CMapKeyPane);
protected:
	Ptr<CFont>	mpFont;
	ARGB32		msEdge;		//Round each square, as some of the colours are nearly the window's.

public:
	void	Init(Ptr<CWindow> pWindow, Ptr<CFont> pFont, ARGB32 sEdge);
	void	Class(void) override;

	void	SetColours(ECityMapColours eColours);

protected:
	void	AddSquare(Ptr<CGridContainer> pEntry, ARGB32 sColour, int32 iWidth);
};


#endif // __MAP_KEY_PANE_H__

