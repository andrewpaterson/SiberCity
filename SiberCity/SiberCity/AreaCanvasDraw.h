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


class CCityThreads;


//Draws the area in the middle of its canvas, as many whole times its size as it's told (SetTimes), though that's past the
//canvas's edges, or as there's room for, so that each of its pixels is a square of the same size.  Where there isn't
//room for it once, and it isn't told, it's shrunk to what there is.
class CAreaCanvasDraw : public CImageCanvasDraw
{
CONSTRUCTABLE(CAreaCanvasDraw);
DESTRUCTABLE(CAreaCanvasDraw);
protected:
	CCityThreads*		mpcThreads;	//To share its rows out among, or NULL.
	int32				miTimes;	//Or 0 for as many as there's room for.

public:
	void				Init(ARGB32 sBackground);
	void				Class(void) override;

	bool				Draw(Ptr<CCanvas> pCanvas) override;
	bool				CanDrawPart(Ptr<CCanvas> pCanvas) override;

	void				SetTimes(int32 iTimes);
	void				SetThreads(CCityThreads* pcThreads);

	bool				GetAreaPoint(Ptr<CCanvas> pCanvas, int32 x, int32 y, SInt32Vec2* psPoint);

protected:
	void				GetDrawn(Ptr<CCanvas> pCanvas, SInt32Vec2* psCorner, SInt32Vec2* psSize);
	bool				DrawEnlarged(Ptr<CCanvas> pCanvas, SInt32Vec2 sCorner, SInt32Vec2 sSize);
	bool				IsCovering(Ptr<CCanvas> pCanvas, SInt32Vec2 sCorner, SInt32Vec2 sSize);
};


#endif // __AREA_CANVAS_DRAW_H__

