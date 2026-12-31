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
#ifndef __CLOCK_CANVAS_DRAW_H__
#define __CLOCK_CANVAS_DRAW_H__
#include "BaseLib/Chars.h"
#include "WindowLib/CanvasDraw.h"


//Draws a time as a fluorescent display shows it: digits of seven segments, with those that aren't lit just seen, and a colon.
class CClockCanvasDraw : public CCanvasDraw
{
CONSTRUCTABLE(CClockCanvasDraw);
DESTRUCTABLE(CClockCanvasDraw);
protected:
	CChars	mszTime;		//Digits and colons.
	ARGB32	msBackground;
	ARGB32	msLit;
	ARGB32	msDark;

public:
	void		Init(ARGB32 sBackground);
	void		Class(void) override;
	void		Free(void) override;

	bool		Draw(Ptr<CCanvas> pCanvas) override;
	bool		SetTime(const char* szTime);		//False if it's the same.
	SInt32Vec2	GetTimeSize(void);

protected:
	void		DrawDigit(Ptr<CCanvas> pCanvas, int32 iX, uint8 uiSegments);
	void		DrawSegment(Ptr<CCanvas> pCanvas, int32 iX, int32 iY, bool bUpright, bool bLit);
	void		DrawColon(Ptr<CCanvas> pCanvas, int32 iX);
};


#endif // __CLOCK_CANVAS_DRAW_H__

