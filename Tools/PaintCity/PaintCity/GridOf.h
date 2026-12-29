/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela PaintCity

Codaphela PaintCity is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela PaintCity is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela PaintCity.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#ifndef __GRID_OF_H__
#define __GRID_OF_H__
#include "ListOf.h"


//Something known of each pixel of a picture that isn't large.  It can be asked about places outside it, and they're all the same.
template<class V>
class CGridOf
{
protected:
	CListOf<V>	mcValues;
	int32		miWidth;
	int32		miHeight;
	V			mtOutside;

public:
				CGridOf() : miWidth(0), miHeight(0), mtOutside() {}
	void		Init(int32 iWidth, int32 iHeight, const V& tInside, const V& tOutside);

	const V&	Get(int32 x, int32 y) const { return IsInside(x, y) ? mcValues[y * miWidth + x] : mtOutside; }
	void		Set(int32 x, int32 y, const V& t);			//Nothing if it's outside.
	bool		IsInside(int32 x, int32 y) const { return (x >= 0) && (y >= 0) && (x < miWidth) && (y < miHeight); }
	int32		GetWidth(void) const { return miWidth; }
	int32		GetHeight(void) const { return miHeight; }
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class V>
void CGridOf<V>::Init(int32 iWidth, int32 iHeight, const V& tInside, const V& tOutside)
{
	int32	i;

	miWidth = iWidth;
	miHeight = iHeight;
	mtOutside = tOutside;
	mcValues.Empty();
	mcValues.Reserve(iWidth * iHeight);
	for (i = 0; i < iWidth * iHeight; i++)
	{
		mcValues.Add(tInside);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class V>
void CGridOf<V>::Set(int32 x, int32 y, const V& t)
{
	if (IsInside(x, y))
	{
		mcValues[y * miWidth + x] = t;
	}
}


#endif // __GRID_OF_H__

