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
#ifndef __SASH_DRAWER_H__
#define __SASH_DRAWER_H__
#include "AreaGlow.h"
#include "RunPicture.h"
#include "WindowOpening.h"


//Where a storey of a wall is on the area: the upper left of it seen from outside, though it may only be seen from inside.
struct SWallPlace
{
	bool		bThere;
	float32		fX;
	float32		fY;
	float32		fDepth;
};


//A window that's open, or a pane of one.
struct SOpenSash
{
	SWindowOpening	sOpening;
	SWallPlace		sWall;
	ECitySide		eSide;
	int32			iOpen;		//Of WINDOW_OPEN.
};


void	FindWallPlace(SWallPlace* psDest, const SGlassPixel* psPixel, SInt32Vec2 sPlace, int32 iDepth);
void	DrawSash(const SAreaRows* psRows, CAreaGlow* pcGlow, const SOpenSash* psSash);
ARGB32	GetSlidAt(const SPaneBox* psPane, int32 iOpen, int32 iAcross, int32 iDown, ARGB32 sGlass);
ARGB32	GetBarAt(const SGlazing* psGlazing, int32 iAcross, int32 iDown);
void	PutSolid(const SAreaRows* psRows, CAreaGlow* pcGlow, ARGB32* pasColours, const int32* piDepths, int32 x, int32 y, int32 iWide);


#endif // __SASH_DRAWER_H__

