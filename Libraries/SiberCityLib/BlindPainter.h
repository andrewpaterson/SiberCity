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
#ifndef __BLIND_PAINTER_H__
#define __BLIND_PAINTER_H__
#include "ColourPicture.h"
#include "WindowGlass.h"


#define BLIND_CLOTHS	5
#define BLIND_KINDS		(2 * BLIND_CLOTHS)		//Each of slats, and as a sheet that rolls.


void	PaintBlind(ARGB32* pasDest, int32 iBlind, int32 iLight);


#endif // __BLIND_PAINTER_H__

