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
#ifndef __PANE_PICTURES_H__
#define __PANE_PICTURES_H__
#include "ColourPicture.h"
#include "PictureStore.h"
#include "WindowGlass.h"


//What's behind a window.
enum EPaneLight
{
	PL_Lit,
	PL_Dim,			//A shop's, when something's on its screens, and
	PL_Faint,		//when its tube is going.
	PL_Dark,

	PL_Max
};


//How windows are over what's seen through them: a storey of a wall, GLASS_WIDTH by GLASS_HEIGHT, seen from straight in front, of which only
//what's glass is used.  Its colours are as see-through as they are.  Each is made when it's first asked for.
class CPanePictures
{
protected:
	CPictureStore*	mpcStore;
	ARGB32			maasTints[PL_Max][GLASS_WIDTH * GLASS_HEIGHT];

public:
	void			Init(CPictureStore* pcStore);
	void			Kill(void);

	const ARGB32*	Get(const SGlazing* psGlazing, EPaneLight eLight);
	const ARGB32*	GetShutter(const SGlazing* psGlazing, uint8 uiLook);
};


#endif // __PANE_PICTURES_H__

