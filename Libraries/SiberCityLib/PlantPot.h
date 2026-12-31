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
#ifndef __PLANT_POT_H__
#define __PLANT_POT_H__

#include "ColourPicture.h"
#include "Guide.h"


//Tells a plant from the box of earth that it's in, on one picture of both.  They're told apart by their colours: a box and its earth are grey and brown.
//
//What the plant hides of the box is made up, for when the wind moves it.  A box's two far edges go down to the left and to the right, two pixels along for
//each one down, so what's hidden of them is as it is farther along where it's seen.  Between them and the plant's foot is earth.
class CPlantPot
{
protected:
	CColourPicture*			mpcPicture;		//Not held.
	CDepthPicture*			mpcDepths;
	CArrayTemplate<bool>	mabPlant;		//The picture's pixels that are.
	int32					miMiddle;		//The column that the box's far corner's in.

public:
	void	Init(CColourPicture* pcPicture, CDepthPicture* pcDepths);
	void	Kill(void);

	bool	IsPlant(int32 x, int32 y);
	ARGB32	GetBox(int32 x, int32 y, int32* piDepth);		//COLOUR_CLEAR if there's none behind the plant there.

protected:
	bool	IsPlantColour(ARGB32 sColour);
	int32	CountPlant(int32 x, int32 y);
	int32	FindAlong(int32 x, int32 y);
	ARGB32	GetEarth(int32 x, int32 y);
	void	KeepLargest(void);
	void	FindMiddle(void);
};


#endif // __PLANT_POT_H__

