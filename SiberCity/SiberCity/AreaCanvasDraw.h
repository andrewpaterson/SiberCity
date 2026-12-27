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
#ifndef __AREA_CANVAS_DRAW_H__
#define __AREA_CANVAS_DRAW_H__
#include "WindowLib/ImageCanvasDraw.h"


//Draws the area in the middle of its canvas, as many whole times its size as there's room for, so that each of its
//pixels is a square of the same size.  Where there isn't room for it once it's shrunk to what there is.
class CAreaCanvasDraw : public CImageCanvasDraw
{
CONSTRUCTABLE(CAreaCanvasDraw);
DESTRUCTABLE(CAreaCanvasDraw);
public:
	void				Init(ARGB32 sBackground);
	void				Class(void) override;

	bool				Draw(Ptr<CCanvas> pCanvas) override;
	bool				CanDrawPart(Ptr<CCanvas> pCanvas) override;

	void				InvalidatePart(Ptr<CCanvas> pCanvas, CInt32Rect* pcPart);

	bool				GetAreaPoint(Ptr<CCanvas> pCanvas, int32 x, int32 y, SInt32Vec2* psPoint);

protected:
	void				GetDrawn(Ptr<CCanvas> pCanvas, SInt32Vec2* psCorner, SInt32Vec2* psSize);
};


#endif // __AREA_CANVAS_DRAW_H__

