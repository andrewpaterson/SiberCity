/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela SiberCityLib

Codaphela SiberCityLib is free software: you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela SiberCityLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with Codaphela SiberCityLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#ifndef __PEOPLE_PICTURES_H__
#define __PEOPLE_PICTURES_H__
#include "CitySimulation.h"
#include "ColourPicture.h"


#define PERSON_FRAMES			8		//Of a walk, two steps.
#define PERSON_FRAME_UNITS		54		//How far someone walks in one, in WALK_UNITS.
#define PERSON_PICTURE_WIDTH	32
#define PERSON_PICTURE_HEIGHT	54
#define PERSON_FEET_X			16		//Where on a picture the ground they stand on is.
#define PERSON_FEET_Y			50


//Pictures of people walking each way.  They're drawn here, plainly, until there are painted ones.
class CPeoplePictures
{
protected:
	CArrayTemplate<CColourPicture>	macPictures;

public:
	void				Init(void);
	void				Kill(void);

	CColourPicture*		Get(uint8 uiLook, uint8 uiFacing, uint32 uiFrame);

protected:
	void				DrawPerson(CColourPicture* pcDest, uint8 uiLook, ECitySide eFacing, int32 iFrame);
	void				DrawLimb(CColourPicture* pcDest, int32 iX, int32 iTop, int32 iBottom, int32 iSwing, int32 iWidth, ARGB32 sColour, ARGB32 sEnd);
	void				FillBox(CColourPicture* pcDest, int32 iLeft, int32 iTop, int32 iRight, int32 iBottom, ARGB32 sColour);
};


#endif // __PEOPLE_PICTURES_H__

