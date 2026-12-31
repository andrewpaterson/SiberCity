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
#ifndef __PICTURE_WALLS_H__
#define __PICTURE_WALLS_H__
#include "ColourPicture.h"
#include "CitySides.h"


class CPictureStore;
struct SWallGlass;


//The two sides of a pattern that can be seen, each a row of fine cells for each of its heights.
struct SPatternSides
{
	uint16	auiEast[PATTERN_SIZE * PATTERN_SIZE];
	uint16	auiSouth[PATTERN_SIZE * PATTERN_SIZE];
};


//What's in the walls that a store's pictures show: their doors and shutters, the glass in their windows and their fans, and how those are drawn opened or
//turned.
class CPictureWalls
{
protected:
	CPictureStore*	mpcStore;	//Whose it is.  It has this.

public:
	void			Init(CPictureStore* pcStore);

	bool			HasWall(size uiPicture);
	bool			HasGlass(size uiPicture);
	void			FindGlass(SWallGlass* psDest, size uiPicture);

	bool			HasFan(size uiPicture);
	bool			HasFarFan(size uiPicture, ECitySide* peSide, bool* pbUpper, float32* pfMiddle);
	void			DrawTurnedFans(CColourPicture* pacDest, size uiPicture);

	uint8			GetDoorSides(size uiPicture);
	bool			HasDoubleDoor(size uiPicture, ECitySide eSide);
	uint8			GetShutterSides(size uiPicture);
	const ARGB32*	GetShutter(uint8 uiStyle, uint8 uiLook);
	void			DrawOpened(CColourPicture* pcDest, CDepthPicture* pcDepths, size uiPicture, ECitySide eSide);

protected:
	void			GetSides(SPatternSides* psDest, size uiPicture);
	bool			HasFarGlass(size uiPicture);
};


#endif // __PICTURE_WALLS_H__

