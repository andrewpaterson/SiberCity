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
#include "CitySides.h"


//////////////////////////////////////////////////////////////////////////
//
// One cell out of a cell by that side.
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec2 GetSideStep(ECitySide eSide)
{
	SInt32Vec2	sStep;

	sStep.Init(0, 0);
	switch (eSide)
	{
	case CS_North:	sStep.y = -1;	break;
	case CS_East:	sStep.x = 1;	break;
	case CS_South:	sStep.y = 1;	break;
	case CS_West:	sStep.x = -1;	break;
	default:		break;
	}
	return sStep;
}


//////////////////////////////////////////////////////////////////////////
//
// The game cell beside one, over that side of it.
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec2 GetBeside(int32 x, int32 y, ECitySide eSide)
{
	SInt32Vec2	sStep;

	sStep = GetSideStep(eSide);
	return SInt32Vec2(x + sStep.x, y + sStep.y);
}


//////////////////////////////////////////////////////////////////////////
//
// The way from one place to another that's straight on from it.
//
//////////////////////////////////////////////////////////////////////////
ECitySide GetSideTo(SInt32Vec2 sFrom, SInt32Vec2 sTo)
{
	return GetSideOn(sFrom.x != sTo.x, (sFrom.x != sTo.x) ? (sTo.x < sFrom.x) : (sTo.y < sFrom.y));
}


//////////////////////////////////////////////////////////////////////////
//
// A cell along the side, from its western or northern end: x is 1 for the
// north and the south, and y for the east and the west.
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec2 GetSideAlong(int32 iSide) { return IsAlongX(iSide) ? SInt32Vec2(0, 1) : SInt32Vec2(1, 0); }


//////////////////////////////////////////////////////////////////////////
//
// The side of what goes along x or along y that's nearer the city's north or
// west edge, or the farther one.
//
//////////////////////////////////////////////////////////////////////////
ECitySide GetSideOver(bool bAlongX, bool bFar) { return bAlongX ? (bFar ? CS_South : CS_North) : (bFar ? CS_East : CS_West); }


//////////////////////////////////////////////////////////////////////////
//
// The way along it, east or south, or back.
//
//////////////////////////////////////////////////////////////////////////
ECitySide GetSideOn(bool bAlongX, bool bBack) { return bAlongX ? (bBack ? CS_West : CS_East) : (bBack ? CS_North : CS_South); }


//////////////////////////////////////////////////////////////////////////
//
// A rectangle's edges and size along x, or along y: across what goes along
// x is along y.
//
//////////////////////////////////////////////////////////////////////////
int32 GetStart(const CInt32Rect* pcRect, bool bAlongX) { return bAlongX ? pcRect->GetLeft() : pcRect->GetTop(); }
int32 GetEnd(const CInt32Rect* pcRect, bool bAlongX) { return bAlongX ? pcRect->GetRight() : pcRect->GetBottom(); }
int32 GetLength(const CInt32Rect* pcRect, bool bAlongX) { return GetEnd(pcRect, bAlongX) - GetStart(pcRect, bAlongX); }
int32 GetBreadth(const CInt32Rect* pcRect, bool bAlongX) { return GetLength(pcRect, !bAlongX); }


//////////////////////////////////////////////////////////////////////////
//
// How far a cell is from the start of a rectangle, and from its nearer side.
//
//////////////////////////////////////////////////////////////////////////
int32 GetAlong(const CInt32Rect* pcRect, bool bAlongX, int32 x, int32 y) { return (bAlongX ? x : y) - GetStart(pcRect, bAlongX); }
int32 GetAcross(const CInt32Rect* pcRect, bool bAlongX, int32 x, int32 y) { return GetAlong(pcRect, !bAlongX, x, y); }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int32 GetAlongOf(SInt32Vec2 sPlace, bool bAlongX) { return bAlongX ? sPlace.x : sPlace.y; }


//////////////////////////////////////////////////////////////////////////
//
// So far along x and so far across it, or the other way round: from nowhere,
// and from a rectangle's north west corner.
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec2 GetPlaceAlong(bool bAlongX, int32 iAlong, int32 iAcross) { return bAlongX ? SInt32Vec2(iAlong, iAcross) : SInt32Vec2(iAcross, iAlong); }


SInt32Vec2 GetCellAlong(const CInt32Rect* pcRect, bool bAlongX, int32 iAlong, int32 iAcross)
{
	SInt32Vec2	sPlace;

	sPlace = GetPlaceAlong(bAlongX, iAlong, iAcross);
	return SInt32Vec2(pcRect->GetLeft() + sPlace.x, pcRect->GetTop() + sPlace.y);
}


//////////////////////////////////////////////////////////////////////////
//
// How far a cell is into a rectangle from one side of it, and the cell that's
// so far in from it and so far along it, from its western or northern end.
//
//////////////////////////////////////////////////////////////////////////
int32 GetInFrom(const CInt32Rect* pcRect, ECitySide eSide, int32 x, int32 y)
{
	int32	iAcross;

	iAcross = GetAlong(pcRect, IsAlongX(eSide), x, y);
	return !IsSeenSide(eSide) ? iAcross : GetLength(pcRect, IsAlongX(eSide)) - 1 - iAcross;
}


SInt32Vec2 GetCellInFrom(const CInt32Rect* pcRect, ECitySide eSide, int32 iAlong, int32 iIn)
{
	int32	iAcross;

	iAcross = !IsSeenSide(eSide) ? iIn : GetLength(pcRect, IsAlongX(eSide)) - 1 - iIn;
	return GetCellAlong(pcRect, !IsAlongX(eSide), iAlong, iAcross);
}


//////////////////////////////////////////////////////////////////////////
//
// From iFrom to iTo along it, and between two places across.
//
//////////////////////////////////////////////////////////////////////////
void InitAlong(CInt32Rect* pcDest, bool bAlongX, int32 iFrom, int32 iTo, int32 iAcross1, int32 iAcross2)
{
	SInt32Vec2	sFrom;
	SInt32Vec2	sTo;

	sFrom = GetPlaceAlong(bAlongX, iFrom, iAcross1);
	sTo = GetPlaceAlong(bAlongX, iTo, iAcross2);
	pcDest->Init(sFrom.x, sFrom.y, sTo.x, sTo.y);
}


//////////////////////////////////////////////////////////////////////////
//
// Which way something's longer, along x if it's the same both ways, and how long it is that way and the other.
//
//////////////////////////////////////////////////////////////////////////
bool IsLongAlongX(const CInt32Rect* pcRect) { return pcRect->GetWidth() >= pcRect->GetHeight(); }
int32 GetLongSide(const CInt32Rect* pcRect) { return GetLength(pcRect, IsLongAlongX(pcRect)); }
int32 GetShortSide(const CInt32Rect* pcRect) { return GetBreadth(pcRect, IsLongAlongX(pcRect)); }

