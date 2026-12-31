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
#ifndef __SWAY_PICTURE_H__
#define __SWAY_PICTURE_H__
#include "RunPicture.h"
#include "SwaySprings.h"


#define SWAY_BESIDE		32			//Pixels more than the tree's own picture has, on each side of it,
#define SWAY_ABOVE		16			//and over and under it.
#define SWAY_BEHIND		(32 * DEPTH_UNITS)	//How much farther than the prop's corner a branch can be.


//How far the picture is moved at a corner of the quads that a layer's drawn in, on the screen: where what's seen there comes from.
struct SSwayShift
{
	float32		x;			//Pixels to the right and
	float32		y;			//down, from there to where that is on the layer's card.
	float32		fNear;		//How much nearer it is than with no wind, in DEPTH_UNITS.
};


//A tree as the wind has it now, in one picture with how near each pixel of it is.
//
//Each layer's a picture on a card that's cut into quads, whose corners the springs move.  It's drawn from the screen's side: corners SWAY_QUAD pixels
//apart there are looked up on the bent card, and each pixel between them takes the nearest of the layer's, so that no holes open and none are
//blended.  With no wind that's the picture itself.
class CSwayPicture
{
protected:
	CArrayTemplate<ARGB32>		masPixels;		//Clear where there's nothing.
	CArrayTemplate<uint16>		mauiDepths;		//From SWAY_BEHIND behind the prop's corner, and one more.
	SInt32Vec2					msSize;
	CArrayTemplate<SSwayShift>	masMoved;		//The layer's corners', where they've gone.
	CArrayTemplate<SSwayShift>	masShifts;		//Those of the quads on the screen.
	SInt32Vec2					msQuads;		//The layer's.
	SInt32Vec2					msCard;
	bool						mbMoved;		//Some of a tree is, by a pixel.  Nothing else has dark edges that can come between what's painted.

public:
	void		Init(void);
	void		Kill(void);

	void		Draw(CSwayView* pcView, CSwaySprings* pcSprings);		//Over whatever it had.
	SInt32Vec2	GetSize(void) const;
	ARGB32		Get(int32 x, int32 y);
	int32		GetDepth(int32 x, int32 y);		//From the prop's corner.  Only where it isn't clear.
	void		Make(CRunPicture* pcDest, bool bBlueFirst);

protected:
	void		Clear(SInt32Vec2 sSize);
	void		MoveCorners(SSwayLayer* psLayer, CSwaySprings* pcSprings, int32 iLayer, SSwayShift* psLeast, SSwayShift* psMost);
	SSwayShift	GetMoved(float32 x, float32 y);
	SSwayShift	FindShift(float32 x, float32 y);
	void		CloseHoles(void);
	void		DrawLayer(SSwayLayer* psLayer, CSwaySprings* pcSprings, int32 iLayer, int32 iFoot);
	void		DrawQuad(SSwayLayer* psLayer, int32 iLeft, int32 iTop, const SSwayShift* psAbove, const SSwayShift* psBelow, int32 iDepth);
};


#endif // __SWAY_PICTURE_H__

