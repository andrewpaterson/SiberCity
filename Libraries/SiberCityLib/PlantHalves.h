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
#ifndef __PLANT_HALVES_H__
#define __PLANT_HALVES_H__

#include "ColourPicture.h"


//Parts a plant's picture into a left and a right half, from its top down to the middle of its foot.
//
//The line between them goes where there's nothing, or along the dark side of a stem, and not across one if there's any other way.  Nearer the foot, where
//hardly anything moves, it matters less what it crosses.
class CPlantHalves
{
protected:
	CColourPicture*			mpcPicture;		//Not held.
	int32					miLeft;			//What's painted of it goes from here.
	int32					miTop;
	int32					miWide;
	int32					miHigh;
	CArrayTemplate<int32>	maiLine;		//The first column of the right half in each row, from miLeft.

public:
	void	Init(CColourPicture* pcPicture, int32 iLeft, int32 iTop, int32 iRight, int32 iFoot);
	void	Kill(void);

	bool	IsRight(int32 x, int32 y);		//On the picture.

protected:
	ARGB32	Get(int32 x, int32 y);
	float32	GetCut(ARGB32 sColour, ARGB32 sOther);
	float32	GetStep(int32 iAbove, int32 x, int32 y);
	float32	GetMiddle(void);
	void	FindLine(void);
};


#endif // __PLANT_HALVES_H__

