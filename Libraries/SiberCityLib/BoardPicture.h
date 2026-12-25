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
#ifndef __BOARD_PICTURE_H__
#define __BOARD_PICTURE_H__
#include "BaseLib/Chars.h"
#include "BoardWeaver.h"
#include "ColourPicture.h"


#define PICTURE_CLEAR		0x100	//A pixel with nothing in it.


void	WriteBoardPalette(CChars* pszDest);


//A picture in a board's colours, each pixel one of them or clear.  It's shown in the SFT65's unless it's given the palette
//it was made with.
class CBoardPicture : public CPixelPicture<uint16, PICTURE_CLEAR>
{
public:
	void			SetFromColours(CColourPicture* pcColours, CBoardWeaver* pcWeaver);
	Ptr<CImage>		MakeImage(ELifetime eLifetime, const SBoardPalette* psPalette = NULL);
	bool			Save(const char* szFileName);
};


#endif // __BOARD_PICTURE_H__

