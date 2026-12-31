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
#ifndef __BLADES_H__
#define __BLADES_H__
#include "ColourPicture.h"


#define BLADES_BESIDE		12			//How far past a picture the blades that grow on it can go, to each side
#define BLADES_ABOVE		22			//and up, in pixels.
#define BLADE_FOOT_MIDDLE	128			//The red of a pixel that's right over its foot.
#define BLADE_LONGEST		24			//The most rows that one can have.


//One pixel of a blade of grass, from its foot.
struct SBladePixel
{
	int8		iAcross;
	uint8		uiUp;
	ARGB32		sColour;
};


//A blade of grass.
struct SGroundBlade
{
	int16		iX;				//Where its foot is, from the upper left of what it grows on.
	int16		iY;
	uint16		uiPixels;
	uint8		uiUp;			//How far up the highest of them is.
	uint8		uiLong;			//The rows that the longest of its kind have, which bend the most.
	uint32		uiFirst;		//The first of its pixels.
};


//Which blades grow on one thing.
struct SBladeList
{
	uint32		uiFirst;
	uint32		uiBlades;
};


//Blades of grass that have been taken off the pictures that they were painted on, so that the wind can lean them and so that they go over whatever's behind them.
//
//Those of one picture are on a sheet as two of it, one over the other, with room beside it and above it for the blades that go past its edges. The upper has
//their colours. In the lower each of the same pixels says where its blade's foot is: its red how far right, from BLADE_FOOT_MIDDLE, and its green how far down. Its
//blue is how many rows the longest blades there have. PaintCity makes them, as it does the pictures.
class CBlades
{
protected:
	CArrayTemplate<SGroundBlade>	masBlades;		//A list's after another's, the farthest first.
	CArrayTemplate<SBladePixel>		masPixels;
	CArrayTemplate<SBladeList>		masLists;

public:
	void				Init(void);
	void				Kill(void);

	int32				NumBlades(size uiList);
	SGroundBlade*		GetBlades(size uiList);
	const SBladePixel*	GetPixels(const SGroundBlade* psBlade);

protected:
	void				ReadBlades(CArrayTemplate<SGroundBlade>* pasPlaces, CColourPicture* pcSheet, int32 iLeft, SInt32Vec2 sSize, bool bMirrored);
};


#endif // __BLADES_H__

