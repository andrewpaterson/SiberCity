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
#ifndef __MAP_CANVAS_DRAW_H__
#define __MAP_CANVAS_DRAW_H__
#include "WindowLib/ImageCanvasDraw.h"


#define MAP_MARK_REACH	14	//Pixels from the mark's middle to its corners.


//Draws the city's map with a white diamond, the shape a screen's ground is on it, round where the area is.  The mark isn't
//on the map's picture, so moving it leaves the picture as it is and only where it was and where it is are drawn again.
class CMapCanvasDraw : public CImageCanvasDraw
{
CONSTRUCTABLE(CMapCanvasDraw);
DESTRUCTABLE(CMapCanvasDraw);
protected:
	SInt32Vec2	msMark;		//Its middle, or -1 if there's none yet.

public:
	void	Init(void);
	void	Class(void) override;

	bool	Draw(Ptr<CCanvas> pCanvas) override;
	bool	CanDrawPart(Ptr<CCanvas> pCanvas) override;

	void	SetMark(Ptr<CCanvas> pCanvas, SInt32Vec2 sMark);

protected:
	void	InvalidateMark(Ptr<CCanvas> pCanvas);
	void	DrawMarkAt(Ptr<CCanvas> pCanvas, int32 x, int32 y);
};


#endif // __MAP_CANVAS_DRAW_H__

