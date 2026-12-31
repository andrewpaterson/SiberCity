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
#ifndef __SHEET_H__
#define __SHEET_H__
#include "BaseLib/ArrayChars.h"
#include "SiberCityLib/ColourPicture.h"
#include "Paint.h"


#define GUIDE_SIZE		256		//What PixelLab's given to paint, each way.
#define GUIDE_STRIP		28		//How much of that is a strip of the look, for it to match.


//A picture that's drawn a pixel at a time and only written when it's changed.
class CSheet : public CColourPicture
{
public:
	bool	LoadWhole(const char* szFileName);				//As it is in the file: what's clear too, and how clear.  False if it can't be, and it says so.
	bool	StartGuide(const char* szStrip);				//One to paint: dark, with the strip along its top.
	bool	SaveChanged(const char* szFileName);			//Leaves the file as it was if it's the same picture.  False if it can't be written, and it says so.

	SPaint	GetPaint(int32 x, int32 y);						//Whatever's in it, clear or not.
	bool	IsClear(int32 x, int32 y);
	void	SetPaint(int32 x, int32 y, const SPaint& sPaint);
	void	FillSquare(int32 xFrom, int32 yFrom, int32 iWide, int32 iHigh, const SPaint& sPaint);

protected:
	bool	IsSame(CSheet* pcSheet);
};


//Things of any size put side by side on a page, in rows from its top.
struct SSheetRows
{
	int32	iAcross;		//Where the next goes.
	int32	iDown;
	int32	iHighest;		//Of this row's.
	int32	iRow;			//From 1.
	int32	iInRow;			//How many this one has.

	void	Init(void);

	void	StartNext(int32 iWide, int32 iPageWide, int32 iGap);	//In another row if it's too wide for what's left of this one.
	void	Add(int32 iWide, int32 iHigh);							//It, or a piece of it.
	int32	GetHigh(void) const;									//Of them all.
};


//Folders of the city's pictures, from the repository's own, where PaintCity's run.
#define PICTURES_FOLDER		"Pictures/"
#define PAINTED_FOLDER		"scripts/propmodels/painted/"


int32	ClampByte(int32 i);
float64	GetLuminance(const SPaint& sPaint);
SPaint	Truncate(float64 r, float64 g, float64 b);			//Whole numbers, not to the nearest.
void	FindFileNames(CArrayChars* paszDest, const char* szFolder, const char* szExtension);	//Sorted.  Initialises it.


//////////////////////////////////////////////////////////////////////////
//
// Whether a place is in a shape that's given by its corners, one after another, which are any that have an x and a y.
//
//////////////////////////////////////////////////////////////////////////
template<class P>
bool IsInOutline(const P* asCorners, int32 iCorners, float64 x, float64 y)
{
	const P*	psA;
	const P*	psB;
	int32		i;
	bool		bIn;

	bIn = false;
	for (i = 0; i < iCorners; i++)
	{
		psA = &asCorners[i];
		psB = &asCorners[(i + 1) % iCorners];
		if (((psA->y > y) != (psB->y > y)) && (x < (psB->x - psA->x) * (y - psA->y) / (psB->y - psA->y) + psA->x))
		{
			bIn = !bIn;
		}
	}
	return bIn;
}


#endif // __SHEET_H__

