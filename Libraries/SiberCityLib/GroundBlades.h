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
#ifndef __GROUND_BLADES_H__
#define __GROUND_BLADES_H__
#include "GroundSlabs.h"


#define BLADES_NAME			" blades"	//After its slab's, a sheet's file is called this.
#define BLADES_BESIDE		12			//How far past a slab's picture its blades can go, to each side
#define BLADES_ABOVE		22			//and up, in pixels.
#define BLADES_WIDTH		(SLAB_WIDTH + 2 * BLADES_BESIDE)
#define BLADES_HEIGHT		(SLAB_HEIGHT + BLADES_ABOVE)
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
	int16		iX;				//Where its foot is, from the upper left of its game cell's ground.
	int16		iY;
	uint16		uiPixels;
	uint8		uiUp;			//How far up the highest of them is.
	uint8		uiLong;			//The rows that the longest of its kind have, which bend the most.
	uint32		uiFirst;		//The first of its pixels.
};


//The blades that grow on the slabs of grass, apart from the ground that they're over, so that the wind can lean them and so that they go over whatever's behind them.
//
//A slab's are a sheet with two pictures of it, one over the other, with room beside it and above it for those that go past its edges. The upper has
//the blades' colours. In the lower each of the same pixels says where its blade's foot is: its red how far right, from BLADE_FOOT_MIDDLE, and its green how far down. Its
//blue is how many rows the longest blades there have. "PaintCity grounds grass" makes them. A slab with no sheet has no blades but those that are painted on it.
class CGroundBlades
{
protected:
	CArrayTemplate<SGroundBlade>	masBlades;		//A part's after another's, the farthest first.
	CArrayTemplate<SBladePixel>		masPixels;
	CArrayTemplate<uint32>			mauiFirst;		//The first of each of CGroundSlabs' parts, and one more past the last.

public:
	void				Init(const char* szDirectory);
	void				Kill(void);

	int32				NumBlades(size uiPart);
	SGroundBlade*		GetBlades(size uiPart);
	const SBladePixel*	GetPixels(const SGroundBlade* psBlade);

protected:
	void				AddSlab(CColourPicture* pcSheet, bool bMirrored);
	void				AddPart(CArrayTemplate<SGroundBlade>* pasSlab, int32 iPart);
};


#endif // __GROUND_BLADES_H__

