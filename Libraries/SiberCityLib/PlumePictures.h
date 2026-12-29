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
#ifndef __PLUME_PICTURES_H__
#define __PLUME_PICTURES_H__
#include "ColourPicture.h"


#define FLAME_FRAMES		8
#define FLAME_WIDTH			14
#define FLAME_HEIGHT		18
#define PLUME_FRAME_TICKS	2


//Flames, a few frames that go round, made here and not painted.  What they rise from is at the middle of their pictures'
//bottom row.
class CPlumePictures
{
protected:
	CColourPicture		macFlames[FLAME_FRAMES];

public:
	void				Init(void);
	void				Kill(void);

	CColourPicture*		GetFlame(uint32 uiFrame);

protected:
	void				DrawFlame(CColourPicture* pcDest, int32 iFrame);
};


#endif // __PLUME_PICTURES_H__
