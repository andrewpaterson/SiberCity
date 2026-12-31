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
#ifndef __PLANT_CARD_H__
#define __PLANT_CARD_H__
#include "Guide.h"
#include "PropPictures.h"
#include "SwayLayers.h"


//Cuts parts of a prop's own picture out as layers, each on a card that's no larger than it has to be.  What's in which part is for what's made from this.
class CPlantCard
{
protected:
	CColourPicture*	mpcPicture;		//Not held.
	CDepthPicture*	mpcDepths;
	int32			miNearer;		//How much nearer than its picture says it is, for where it is in its game cell.
	SInt32Vec2		msCorner;		//What's painted of the picture's, from the game cell's, on the screen.
	SInt32Vec2		msMiddle;		//The game cell's middle, from there.
	int32			miTop;			//The rows that it goes from and
	int32			miFoot;			//to, which is the one under it.
	int32			miLeft;
	int32			miRight;

public:
	virtual ~CPlantCard(void) {}

protected:
	bool			Begin(SPropPicture* psPicture, CDepthPicture* pcDepths, SInt32Vec2 sHome);
	virtual ARGB32	GetPart(int32 x, int32 y, int32 iPart, int32* piDepth);
	virtual bool	IsIn(int32 x, int32 y, int32 iPart) = 0;
	SSwayLayer*		AddCard(CSwayView* pcDest, ESwayHold eHold, int32 iPart);
	SInt32Vec2		GetSize(void);
};


#endif // __PLANT_CARD_H__

