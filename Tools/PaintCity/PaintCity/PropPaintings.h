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
#ifndef __PROP_PAINTINGS_H__
#define __PROP_PAINTINGS_H__
#include "BaseLib/JSONDocument.h"
#include "Sheet.h"


//What PixelLab made of one turn of a prop.
struct SPropPainting
{
	CChars	szName;
	int32	iTurn;
	bool	bAgain;		//It's been painted over again.
	int32	iLeft;		//Where the picture's upper left is in the prop's view.
	int32	iTop;
	CSheet	cPicture;
};


//Everything that's been painted: the sheets in PAINTED_FOLDER, each "<sheet> painted.png" with what's on it in "<sheet> where.json".
//A sheet that's called "again ..." is of what's painted already, and is taken over that.  It may have been painted a few times,
//"<sheet> painted 2.png" and so on, and better.json says which is used for each prop that isn't in its first: 0 is none of them.
class CPropPaintings
{
protected:
	CArrayTemplate<SPropPainting>	masPaintings;
	CJSONDocument					mcBetter;

public:
	bool			Init(const char* szSheets = "");		//Only the sheets whose names start so.  False if one can't be read, and it says which.
	void			Kill(void);

	SPropPainting*	Get(const char* szName, int32 iTurn);	//NULL if it's not been painted.
	void			CopyTurn(const char* szFrom, const char* szTo, int32 iTurn);

protected:
	bool			ReadJSON(CJSONDocument* pcDest, const char* szFileName);
	int32			GetBetter(const char* szName, int32 iTurn);
	bool			AddSheet(const char* szSheet);
	bool			AddTake(CJSONDocument* pcWhere, const char* szPicture, bool bAgain, int32 iTake);
	void			AddPainting(CSheet* pcSheet, const char* szName, const int32* aiPlaces, bool bAgain);
	SPropPainting*	Use(const char* szName, int32 iTurn);
};


#endif // __PROP_PAINTINGS_H__

