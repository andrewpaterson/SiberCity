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
#ifndef __COLOUR_PICTURE_H__
#define __COLOUR_PICTURE_H__
#include "SupportLib/ColourARGB32.h"
#include "SupportLib/Image.h"
#include "PixelPicture.h"


#define COLOUR_CLEAR	0			//A pixel with nothing in it: every other one is opaque.
#define COLOUR_BLACK	0xff000000
#define COLOUR_WHITE	0xffffffff


//A picture in full colour, as pictures are painted and kept.
class CColourPicture : public CPixelPicture<ARGB32, COLOUR_CLEAR>
{
public:
	Ptr<CImage>		MakeImage(ELifetime eLifetime);
	void			SetFromImage(Ptr<CImage> pImage);
	bool			Save(const char* szFileName);
	bool			Load(const char* szFileName);
};


#endif // __COLOUR_PICTURE_H__

