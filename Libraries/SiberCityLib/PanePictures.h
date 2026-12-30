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
#include "BlindPainter.h"
#include "ColourPicture.h"
#include "PanePainter.h"
#include "PictureStore.h"
#include "WindowGlass.h"


//What's behind a window.
enum EPaneLight
{
	PL_Lit,
	PL_Dim,			//A shop's, when something's on its screens, and
	PL_Faint,		//when its tube is going.
	PL_Dark,
	PL_Inside,		//The street, seen from the room.

	PL_Max
};


//How windows are over what's seen through them: a storey of a wall, GLASS_WIDTH by GLASS_HEIGHT, seen from straight in front, of which only
//what's glass is used.  Its colours are as see-through as they are, and a big window's bars and patches aren't at all.  Some big windows have an
//advert inside, and behind that any window may have a blind that's down.  Each is made when it's first asked for.
class CPanePictures
{
protected:
	CPictureStore*	mpcStore;
	ARGB32*			maapasPictures[GZ_Max][PL_Max][PANE_KINDS];		//NULL until they're made.
	ARGB32*			maapasBlinds[GZ_Max][PL_Max][PANE_KINDS];		//The same with a blind down.  Those of small windows are by BLIND_KINDS.

public:
	void			Init(CPictureStore* pcStore);
	void			Kill(void);

	const ARGB32*	Get(const SGlazing* psGlazing, EPaneLight eLight, uint32 uiOwn);
	const ARGB32*	GetBlind(const SGlazing* psGlazing, EPaneLight eLight, uint32 uiOwn, uint32 uiRoom);
	const ARGB32*	GetShutter(const SGlazing* psGlazing, uint8 uiLook, uint32 uiOwn);

protected:
	void			PaintPanes(ARGB32* pasDest, EGlazing eGlazing, EPaneLight eLight, uint32 uiKind);
};


ARGB32	GetPaneTint(EGlazing eGlazing, EPaneLight eLight);
uint32	GetPanesNumber(uint16 uiX, uint16 uiY, uint16 uiLevel);


#endif // __PANE_PICTURES_H__

