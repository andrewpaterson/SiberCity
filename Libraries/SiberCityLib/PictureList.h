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
#ifndef __PICTURE_LIST_H__
#define __PICTURE_LIST_H__
#include "CityGrid.h"


#define CELLS_ROUND		27		//A game cell and those that touch it, and
#define CELL_MIDDLE		13		//which of them it is itself, in GetCellRound's order.


//One picture the city needs: a pattern in a turn on ground of a slope.
struct SCityPicture
{
	uint64		uiHash;		//GetPictureHash's, which names its file.
	uint16		uiPattern;
	uint8		uiTurn;
	uint8		uiSlope;
	uint32		uiUses;		//How many game cells have it.
	SInt32Vec3	sPlace;		//One of them: a game cell and its level.  Of its places it's one whose neighbours are seen most often.
	uint32		uiAlike;	//How many of its places have those neighbours.
};


//Every picture a city needs, the most used first.  Two turns of a pattern that look the same have one.
class CPictureList
{
protected:
	CArrayTemplate<SCityPicture>		masPictures;
	CHashMapTemplate<uint64, uint32>	mcIndices;		//By a picture's hash.
	CHashMapTemplate<uint32, uint32>	mcFromPattern;	//By pattern, turn and slope.

public:
	void			Init(void);
	void			Kill(void);

	void			Gather(CCityGrid* pcGrid);
	size			NumPictures(void) const;
	SCityPicture*	Get(size uiPicture);
	SCityPicture*	Find(uint16 uiPattern, uint8 uiTurn, uint8 uiSlope);
	SCityPicture*	Find(uint64 uiHash);

protected:
	uint32			AddUse(CCityGrid* pcGrid, uint16 uiPattern, uint8 uiTurn, uint8 uiSlope, SInt32Vec3 sPlace);
	uint32			HashSurroundings(CCityGrid* pcGrid, SInt32Vec3 sPlace);
	void			SortByUses(void);
};


uint32		GetPictureKey(uint16 uiPattern, uint8 uiTurn, uint8 uiSlope);
SInt32Vec3	GetCellRound(SInt32Vec3 sPlace, int32 i);


#endif // __PICTURE_LIST_H__

