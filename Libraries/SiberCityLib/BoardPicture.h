/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela SiberCityLib

Codaphela SiberCityLib is free software: you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela SiberCityLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with Codaphela SiberCityLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#ifndef __BOARD_PICTURE_H__
#define __BOARD_PICTURE_H__
#include "BaseLib/Chars.h"
#include "ColourPicture.h"
#include "FineKind.h"


#define BOARD_COLOURS		256
#define PICTURE_CLEAR		0x100	//A pixel with nothing in it.


//The colours of the SFT65's and the HCP65's screens, a byte each: red in bits 0 to 2, green in 3 to 5, blue in 6 and 7.
ARGB32		GetBoardColour(uint8 uiColour);
uint8		GetNearestBoardColour(int32 iRed, int32 iGreen, int32 iBlue);
uint8		GetNearestBoardGrey(int32 iRed, int32 iGreen, int32 iBlue);
void		WriteBoardPalette(CChars* pszDest);


//Which kind of fine cell, EFineKind, is seen at each pixel of a pattern's picture.
typedef CPixelPicture<uint16, FK_Air>	CKindPicture;


//A picture in the boards' colours, each pixel one of them or clear.
class CBoardPicture : public CPixelPicture<uint16, PICTURE_CLEAR>
{
public:
	void			SetFromColours(CColourPicture* pcColours, CKindPicture* pcKinds);
	Ptr<CImage>		MakeImage(ELifetime eLifetime);
	bool			Save(const char* szFileName);
};


#endif // __BOARD_PICTURE_H__

