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
#ifndef __CITY_SIDES_H__
#define __CITY_SIDES_H__
#include "SupportLib/Int32Rect.h"
#include "CityFormat.h"


//The next side to the right of one, and to the left, and the one over from it.  A number that isn't an ECitySide yet will do.
inline ECitySide	GetOppositeSide(int32 iSide) { return (ECitySide)((iSide + 2) & (CS_Max - 1)); }
inline ECitySide	GetSideAfter(int32 iSide) { return (ECitySide)((iSide + 1) & (CS_Max - 1)); }
inline ECitySide	GetSideBefore(int32 iSide) { return (ECitySide)((iSide + 3) & (CS_Max - 1)); }


//Whether whoever goes that way goes along x.  A wall on that side then runs along y.
inline bool			IsAlongX(int32 iSide) { return (iSide == CS_East) || (iSide == CS_West); }


//The two sides that whoever looks at the city sees, and the way along a wall on one of them to the cell that's nearer them.
#define SEEN_SIDES	((1 << CS_East) | (1 << CS_South))
inline bool			IsSeenSide(int32 iSide) { return ((1 << iSide) & SEEN_SIDES) != 0; }
inline ECitySide	GetAlongSeen(int32 iSide) { return (iSide == CS_South) ? CS_East : CS_South; }


SInt32Vec2	GetSideStep(ECitySide eSide);
SInt32Vec2	GetBeside(int32 x, int32 y, ECitySide eSide);
ECitySide	GetSideTo(SInt32Vec2 sFrom, SInt32Vec2 sTo);
SInt32Vec2	GetSideAlong(int32 iSide);
ECitySide	GetSideOver(bool bAlongX, bool bFar);
ECitySide	GetSideOn(bool bAlongX, bool bBack);

//What goes along x or along y: a road, a line, a lot by its longer way.
int32		GetStart(const CInt32Rect* pcRect, bool bAlongX);
int32		GetEnd(const CInt32Rect* pcRect, bool bAlongX);
int32		GetLength(const CInt32Rect* pcRect, bool bAlongX);
int32		GetBreadth(const CInt32Rect* pcRect, bool bAlongX);
bool		IsLongAlongX(const CInt32Rect* pcRect);
int32		GetLongSide(const CInt32Rect* pcRect);
int32		GetShortSide(const CInt32Rect* pcRect);
int32		GetAlong(const CInt32Rect* pcRect, bool bAlongX, int32 x, int32 y);
int32		GetAcross(const CInt32Rect* pcRect, bool bAlongX, int32 x, int32 y);
int32		GetAlongOf(SInt32Vec2 sPlace, bool bAlongX);
SInt32Vec2	GetPlaceAlong(bool bAlongX, int32 iAlong, int32 iAcross);
SInt32Vec2	GetCellAlong(const CInt32Rect* pcRect, bool bAlongX, int32 iAlong, int32 iAcross);
int32		GetInFrom(const CInt32Rect* pcRect, ECitySide eSide, int32 x, int32 y);
SInt32Vec2	GetCellInFrom(const CInt32Rect* pcRect, ECitySide eSide, int32 iAlong, int32 iIn);
void		InitAlong(CInt32Rect* pcDest, bool bAlongX, int32 iFrom, int32 iTo, int32 iAcross1, int32 iAcross2);


#endif // __CITY_SIDES_H__

