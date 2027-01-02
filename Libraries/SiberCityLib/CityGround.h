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
#ifndef __CITY_GROUND_H__
#define __CITY_GROUND_H__
#include "BaseLib/ArrayTemplate.h"
#include "SupportLib/Int32Rect.h"


#define CITY_RELIEF		64		//From the lowest ground to the highest, in fine cells: 14 m.
#define LAND_PARTS		16		//Of a fine cell, that the land's height is in.


//The land as it is before there's a city on it, which is all that the city asks of it.  A place is a game cell's corner, and a height is
//over the city's lowest ground.  It's all in whole numbers, and by the seed and the place alone, so it's the same on any machine.
//
//What the city does to it, its cuttings, its fill and what it digs out, is CGroundMaker's, so the same land could have another city on it.
//Nothing else knows where the answers are from: they're random hills, and what has to be lowest is asked for as the city's laid out first.
class CCityGround
{
protected:
	int32					miRelief;
	int32					miHillsAcross;
	CArrayTemplate<int32>	maiHills;		//In LAND_PARTS.
	CArrayInt32Rect			macLowest;		//What's kept at the lowest height.

public:
	void	Init(int32 iWidth, int32 iDepth, uint32 uiSeed, int32 iRelief);
	void	Kill(void);

	void	AddLowest(CInt32Rect* pcRect);
	void	Flatten(void);					//By a quarter, where a city can't be built on it as it is.

	int32	GetLand(int32 x, int32 y);		//In LAND_PARTS, 0 to the relief.
	int32	GetRelief(void) const;			//What was asked for, or less once it's been made flatter.
	bool	IsLowest(int32 iLeft, int32 iTop, int32 iRight, int32 iBottom);
};


#endif // __CITY_GROUND_H__

