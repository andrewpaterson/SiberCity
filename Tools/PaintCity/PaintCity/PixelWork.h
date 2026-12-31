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
#ifndef __PIXEL_WORK_H__
#define __PIXEL_WORK_H__
#include "Paint.h"
#include "PixelMap.h"


#define MOST_FAR		300				//As different as two colours can be.
#define NEIGHBOURS		4
#define NEAR_SPOTS		81				//The places up to 4 each way.
#define ALL_NEAR		32				//And how far the last of those is, squared.
#define PAINTED_WIDE	80				//Someone's picture, with the feet's place at 32, 57.
#define PAINTED_HIGH	80


typedef CPixelMap<SPaint>	CPixels;
typedef CPixelMap<uint8>	CSlotMap;		//EWardrobeSlot, or something else as small, for each pixel.
typedef CListOf<SPaint>		CPaints;
typedef CListOf<SPoint>		CPoints;


//Somewhere near a place.
struct SNearSpot
{
	SPoint	sOff;
	int32	iFar;		//Squared.
};


extern const CListOf<SNearSpot>	gcNear;		//The nearest first: of those as near as each other, the furthest left and then the highest.
extern const SPoint	gasRightFirst[NEIGHBOURS];		//Right, left, below and above.
extern const SPoint	gasLeftFirst[NEIGHBOURS];		//Left, right, below and above.


int32		Off(const SPaint& a, const SPaint& b);						//How different two colours are: the sum of how far each of red, green and blue is.
int32		Far(const SPaint& a, const SPaint& b);						//The same, and MOST_FAR at most.
int32		Far(const SPaint* psA, const SPaint* psB);					//MOST_FAR if either's NULL.
int32		OffSquared(const SPaint& a, const SPaint& b);
int32		Least(const SPaint& sPaint, const CPaints& cPaints);		//How far it is from the nearest of them.  0x7fffffff if there's none.
SPaint		Nearest(const SPaint& sPaint, const CPaints& cPaints);		//By how it looks.
int32		MostOf(const SPaint& sPaint);								//The brightest of red, green and blue.
int32		LeastOf(const SPaint& sPaint);
int32		Spread(const SPaint& sPaint);								//How far apart those are.
int32		SumOf(const SPaint& sPaint);
int32		Lum(const SPaint& sPaint);									//How light it is, times 10.
float64		GetHueApart(const SPaint& a, const SPaint& b);				//How far apart their hues are, however light each is.
float64		GetClearHueApart(const SPaint& a, const SPaint& b);			//The same, but less for dark colours, whose hues hardly show.
bool		IsLit(const SPaint& sPaint);								//A lamp's.
SPaint		Darken(const SPaint& sPaint, float64 f);					//Whole numbers, not to the nearest.

CListOf<CPointSet>	Pieces(const CPointSet& cPoints);					//Those that touch, at corners too.
CListOf<CPointSet>	SortedPieces(const CPointSet& cPoints);				//The biggest is last.
void		KeepBiggest(CPixels* pcPixels);								//Only the biggest piece.
void		Clean(CPixels* pcPixels);									//Without pieces of under 6 pixels.
void		SortByLight(CPaints* pcPaints);								//Dark to light, by Lum.
CPoints		ByLight(const CPoints& cPoints, const CPixels& cPixels);
void		KeepMiddle(CPaints* pcPaints);								//Without the darkest and lightest twelfths.
void		ShadeAs(CPixels* pcPixels, const CPoints& cPoints, const CPaints& cPaints);		//Points, dark to light, in colours that are dark to light: everything that was one shade stays one shade.
CPixels		Crop(const CPixels& cPixels, int32 xFrom, int32 yFrom, int32 iWide, int32 iHigh);	//A cell of a sheet, from its own corner.
bool		IsAtEdge(const CPixels& cPixels, int32 x, int32 y);			//Whether nothing's beside it on any side.
void		AddNew(CPaints* pcPaints, const SPaint& sPaint);			//If it isn't there already.
int32		GetFarSquared(const SPoint& a, const SPoint& b);
bool		IsNear(const CPointSet& cPoints, const SPoint& sAt, int32 iMost);		//Whether any of them's within iMost, squared.


//The nearest of all of a picture's pixels to a place, and the first of those as near as each other.  NULL if it has none.
template<class V>
const SPixelOf<V>* FindNearest(const CPixelMap<V>& cPixels, const SPoint& sAt)
{
	const SPixelOf<V>*	psNearest;

	psNearest = NULL;
	for (const SPixelOf<V>& s : cPixels)
	{
		if ((psNearest == NULL) || (GetFarSquared(s.At(), sAt) < GetFarSquared(psNearest->At(), sAt)))
		{
			psNearest = &s;
		}
	}
	return psNearest;
}


//The nearest of a picture's pixels to a place, within iMost, squared, or NULL.
template<class V>
const V* GetNearest(const CPixelMap<V>& cPixels, const SPoint& sAt, int32 iMost)
{
	const V*	pt;

	for (const SNearSpot& s : gcNear)
	{
		if (s.iFar > iMost)
		{
			break;
		}
		pt = cPixels.Get(sAt + s.sOff);
		if (pt != NULL)
		{
			return pt;
		}
	}
	return NULL;
}


#endif // __PIXEL_WORK_H__

