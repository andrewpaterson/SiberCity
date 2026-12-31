/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela SiberCityLib

Codaphela SiberCityLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela SiberCityLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela SiberCityLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#ifndef __AREA_ENLARGER_H__
#define __AREA_ENLARGER_H__
#include "SupportLib/Int32Rect.h"


class CCityThreads;


//An area's pixels made a whole number of times larger, straight onto others that are laid out as they are: each of its rows is
//made once, then copied to those under it.  The area's top left corner can be off the edge of what it's drawn on.
class CAreaEnlarger
{
protected:
	const uint32*	mpuiSource;
	SInt32Vec2		msSource;
	uint32*			mpuiDest;
	int32			miDestWidth;
	int32			miTimes;
	SInt32Vec2		msCorner;	//Of the area, on what it's drawn on.
	CInt32Rect		mcPart;		//Of what it's drawn on that's to be written, the right and bottom exclusive.

public:
	void	Init(const uint32* puiSource, SInt32Vec2 sSource, uint32* puiDest, SInt32Vec2 sDest);

	void	Draw(SInt32Vec2 sCorner, int32 iTimes, CInt32Rect* pcClip, CCityThreads* pcThreads);
	void	DrawRow(int32 iRow);

protected:
	void	EnlargeRow(const uint32* puiFrom, uint32* puiTo);
};


#endif // __AREA_ENLARGER_H__

