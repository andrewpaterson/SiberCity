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
#ifndef __AREA_DEPTHS_H__
#define __AREA_DEPTHS_H__
#include "PictureStore.h"


//How near what each pixel of an area shows is, so that something drawn over the area can go behind what's in front of it.
//
//People, vehicles and whatever else goes about are put in order before they're drawn, so they're only tested against what stays in its place, and how
//near they are is kept apart until all of them are drawn (Settle).  From then on theirs is what a pixel's depth is, and what they're in front of is
//what's kept apart.
class CAreaDepths
{
protected:
	CPictureStore*					mpcStore;
	CArrayTemplate<CDepthPicture>	macPictures;	//By the store's pictures, of no size until one is first seen.
	CArrayTemplate<int32>			maiDepths;		//x + y from the city's northern corner, in DEPTH_UNITS.  -1 where nothing is.
	CArrayTemplate<int32>			maiOthers;		//What moves, until it's settled, and then what's behind it.  -1 where nothing that moves is seen.
	int32							miWidth;
	int32							miHeight;

public:
	void	Init(CPictureStore* pcStore, int32 iWidth, int32 iHeight);
	void	Kill(void);

	void	ClearRows(int32 iTop, int32 iEnd);

	int32	GetWidth(void) const;
	int32	GetHeight(void) const;
	int32	Get(int32 x, int32 y);
	int32*	GetRow(int32 y);
	int32*	GetOtherRow(int32 y);
	int32	GetStill(int32 x, int32 y);
	void	Reach(size uiPictures);
	CDepthPicture*	MakePicture(size uiPicture);
	CDepthPicture*	GetPicture(size uiPicture);
	bool	IsSeen(size uiPicture, int32 iLeft, int32 iTop, int32 iDepth, int32 x, int32 y);
};


#endif // __AREA_DEPTHS_H__

