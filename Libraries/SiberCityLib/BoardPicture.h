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
#include "BaseLib/ArrayTemplate.h"
#include "BaseLib/Chars.h"
#include "SupportLib/ColourARGB32.h"
#include "SupportLib/Image.h"


#define BOARD_COLOURS		256
#define PICTURE_CLEAR		0x100	//A pixel with nothing in it.


//The colours of the SFT65's and the HCP65's screens, a byte each: red in bits 0 to 2, green in 3 to 5, blue in 6 and 7.
ARGB32		GetBoardColour(uint8 uiColour);
uint8		GetNearestBoardColour(int32 iRed, int32 iGreen, int32 iBlue);
void		WriteBoardPalette(CChars* pszDest);


//A picture in the boards' colours, each pixel one of them or clear.
class CBoardPicture
{
protected:
	CArrayTemplate<uint16>	mauiPixels;
	int32					miWidth;
	int32					miHeight;

public:
	void			Init(void);
	void			Init(int32 iWidth, int32 iHeight);
	void			Kill(void);

	int32			GetWidth(void) const;
	int32			GetHeight(void) const;
	uint16			Get(int32 x, int32 y);
	void			Set(int32 x, int32 y, uint16 uiPixel);
	uint16*			GetRow(int32 y);
	void			Fill(uint16 uiPixel);
	void			Recolour(uint16 uiPixel);
	void			Draw(CBoardPicture* pcSource, int32 iLeft, int32 iTop);
	size			NumDrawn(void);

	Ptr<CImage>		MakeImage(ELifetime eLifetime);
	int32			SetFromImage(Ptr<CImage> pImage);
	bool			Save(const char* szFileName);
	bool			Load(const char* szFileName, int32* piOtherColours);
};


#endif // __BOARD_PICTURE_H__

