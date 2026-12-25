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


#define STEAM_FRAMES		24
#define STEAM_WIDTH			28
#define STEAM_HEIGHT		56
#define FLAME_FRAMES		8
#define FLAME_WIDTH			14
#define FLAME_HEIGHT		18
#define PLUME_FRAME_TICKS	2


//Steam and flames, each a few frames that go round, made here and not painted.  What they rise from is at the middle of
//their pictures' bottom row.  Steam is thin: the top byte of its colours is how much of it there is, of 255.
class CPlumePictures
{
protected:
	CColourPicture		macSteam[STEAM_FRAMES];
	CColourPicture		macFlames[FLAME_FRAMES];

public:
	void				Init(void);
	void				Kill(void);

	CColourPicture*		GetSteam(uint32 uiFrame);
	CColourPicture*		GetFlame(uint32 uiFrame);

protected:
	void				DrawSteam(CColourPicture* pcDest, int32 iFrame);
	void				DrawFlame(CColourPicture* pcDest, int32 iFrame);
};


#endif // __PLUME_PICTURES_H__
