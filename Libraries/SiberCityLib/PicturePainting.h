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
#ifndef __PICTURE_PAINTING_H__
#define __PICTURE_PAINTING_H__
#include "ColourPicture.h"


class CChars;
class CPictureStore;


#define SHEET_WIDTH			240		//A tile and all that touches it, and no more than PixelLab's 256 pixels each way.
#define SHEET_HEIGHT		256
#define SHEET_CORNER_X		120		//Where the tile's ground's northern corner is on it.
#define SHEET_CORNER_Y		128


//What's written of a store's pictures for somebody to paint: a guide, a sheet with all that touches it and a mask of what's its own.  A finished one is saved in
//the folder Finished.
class CPicturePainting
{
protected:
	CPictureStore*	mpcStore;	//Whose it is.  It has this.

public:
	void	Init(CPictureStore* pcStore);

	bool	WriteForPainting(size uiMost);
	bool	SaveFinished(size uiPicture, CColourPicture* pcColours);

	size	NumToPaint(void);
	size	NumFinished(void);

	void	DrawSheet(CColourPicture* pcDest, size uiPicture);
	void	DrawMask(CColourPicture* pcDest, size uiPicture);

	void	GetFileName(CChars* pszDest, const char* szFolder, size uiPicture, const char* szEnd);
	void	AppendName(CChars* pszDest, size uiPicture);

protected:
	bool	MakeFolders(void);
	bool	WriteText(const char* szName, CChars* psz);
	bool	SavePainting(const char* szFolder, size uiPicture, CColourPicture* pcPicture);
	bool	DeletePainting(size uiPicture);
};


SInt32Vec2	GetTileOnSheet(CColourPicture* pcTile);


#endif // __PICTURE_PAINTING_H__

