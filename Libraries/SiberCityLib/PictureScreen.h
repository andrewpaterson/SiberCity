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
#ifndef __PICTURE_SCREEN_H__
#define __PICTURE_SCREEN_H__
#include "PictureStore.h"


#define PAINTED_SCREEN_SIZE		256		//The most PixelLab takes, each way.
#define SCREEN_LEAST_SEEN		400		//Pixels: a picture with fewer in sight isn't cut out.
#define SCREEN_MARGIN			96		//More than a picture: what's in sight is known this far past the edges.


//A game cell that's on the screen, or a prop.
struct SScreenCell
{
	size		uiPicture;
	SInt32Vec2	sPlace;		//Its picture's upper left corner.
	int32		iSeen;		//How many of its pixels are on the screen with nothing in front of them.
	int32		iPast;		//How many have nothing in front of them but are past the screen's edges.
};


//A place in the city as one picture in full colour, to be painted all at once and then cut into the pictures of the game
//cells in it.  So what's in it matches, and one painting makes many pictures.  Props are on it but aren't cut out: they're
//painted by themselves, and what one hides isn't seen here.
class CPictureScreen
{
protected:
	CCityGrid*						mpcGrid;
	CPictureStore*					mpcStore;
	CColourPicture					mcPicture;
	CArrayTemplate<SScreenCell>		masCells;		//The farthest first.
	CArrayTemplate<uint32>			mauiOwners;		//For each pixel, the margin's too, which cell it's of, counted from 1, or 0.

public:
	void				Init(CCityGrid* pcGrid, CPictureStore* pcStore, SInt32Vec2 sMiddle, int32 iWidth, int32 iHeight);
	void				Kill(void);

	CColourPicture*		GetPicture(void);
	size				NumCells(void) const;
	SScreenCell*		FindBest(size uiPicture);
	bool				CutOut(CColourPicture* pcDest, CColourPicture* pcPainted, size uiPicture);
	size				CutAll(CColourPicture* pcPainted);
	void				Report(CChars* pszDest);

protected:
	void				AddColumn(int32 x, int32 y, SInt32Vec2 sCorner);
	void				AddCell(size uiPicture, SInt32Vec2 sPlace);
	void				DrawCell(SScreenCell* psCell);
	void				CountSeen(void);
	uint32*				GetOwner(int32 x, int32 y);
};


#endif // __PICTURE_SCREEN_H__

