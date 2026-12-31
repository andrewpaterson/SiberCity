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
#ifndef __RUN_PICTURE_H__
#define __RUN_PICTURE_H__
#include "ChangingPictures.h"
#include "ColourPicture.h"
#include "Guide.h"


#define DEPTH_BEHIND	(DEPTH_UNITS * 3 / 2)	//What something stands on and leans against is as near as it is, or a little nearer.


//Some of the rows of an area, which one thread draws.
struct SAreaRows
{
	uint32*		puiColours;		//Of the whole area, one row after another,
	int32*		piDepths;		//and how near each of its pixels is, as CAreaDepths has it,
	int32*		piMoved;		//and how near what moves is where it's seen, until it's settled.  -1 for none.
	int32		iWidth;
	int32		iTop;			//The first row,
	int32		iEnd;			//and past the last.
	bool		bBlueFirst;		//The order of the colours' bytes: blue, green, red and not red, green, blue.

	void	Settle(void) const;
};


//Pixels next to each other in a row of a picture, none of which is clear.  All of them have depths, or none has.
struct SPixelRun
{
	int16		iX;
	int16		iY;
	uint16		uiPixels;
	bool		bDepths;
	uint32		uiFirst;		//Of its picture's colours, and of its depths.
};


//A picture as it's drawn on an area again and again: only what isn't clear, copied a run at a time.  Its colours are in the
//area's own order.  One that changes has all of its pixels again in each of its looks: as it is, and then each of its frames.
class CRunPicture
{
protected:
	CArrayTemplate<SPixelRun>	masRuns;		//A row's after those of the row above, from the left.
	CArrayTemplate<uint32>		mauiRows;		//The first run of each row, and then how many there are.
	CArrayTemplate<uint32>		mauiColours;	//Of each look.
	CArrayTemplate<uint16>		mauiDepths;		//From the corner's.

public:
	void	Init(void);
	void	Make(CColourPicture* pcColours, CDepthPicture* pcDepths, CDepthPicture* pcPieces, int32 iPiece, bool bBlueFirst);
	void	Kill(void);
	void	Remake(const ARGB32* psColours, const uint16* puiDepths, int32 iWidth, int32 iHeight, bool bBlueFirst);

	int32	GetHeight(void) const;
	bool	IsEmpty(void) const;
	size	NumLooks(void) const;
	void	AddFrames(SChangingPicture* psChanging, bool bBlueFirst);
	void	GetColours(CColourPicture* pcDest, size uiLook, bool bBlueFirst);
	void	DrawRows(const SAreaRows* psRows, SInt32Vec2 sPlace, int32 iDepth, size uiLook = 0);
	void	DrawNearer(const SAreaRows* psRows, SInt32Vec2 sPlace, int32 iDepth);

protected:
	size	FindPixel(int32 x, int32 y);
	void	AddRuns(CColourPicture* pcColours, CDepthPicture* pcDepths, CDepthPicture* pcPieces, int32 iPiece, int32 y);
};


uint32	GetOrderedColour(ARGB32 sColour, bool bBlueFirst);


#endif // __RUN_PICTURE_H__
