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
#ifndef __COLOUR_PICTURE_H__
#define __COLOUR_PICTURE_H__
#include "BaseLib/Chars.h"
#include "SupportLib/ColourARGB32.h"
#include "SupportLib/Image.h"
#include "SupportLib/ImageAccessor.h"
#include "PixelPicture.h"


#define COLOUR_CLEAR	0			//A pixel with nothing in it: every other one is opaque.
#define COLOUR_OPAQUE	0xff000000	//What every other one has in it.
#define COLOUR_BLACK	COLOUR_OPAQUE
#define COLOUR_WHITE	0xffffffff

#define ONCE_ROUND		6.2831853f	//In radians.


//A picture in full colour, as pictures are painted and kept.
class CColourPicture : public CPixelPicture<ARGB32, COLOUR_CLEAR>
{
public:
	Ptr<CImage>		MakeImage(ELifetime eLifetime);
	void			SetFromImage(Ptr<CImage> pImage);
	bool			Save(const char* szFileName);
	bool			Load(const char* szFileName);
	bool			LoadSized(const char* szFileName, int32 iWidth, int32 iHeight, CChars* pszProblems = NULL);
	bool			KeepSized(bool bRead, const char* szFileName, int32 iWidth, int32 iHeight, CChars* pszProblems);
};


//What a colour is like, whatever its shade.
struct SColourHue
{
	int32		iHue;			//0 to 359, from red.
	int32		iStrength;		//0 to 100: 0 is grey, which has no hue.
	int32		iBrightness;	//0 to 255.
};


SColourHue	GetColourHue(ARGB32 sColour);
ARGB32		GetColour(uint32 uiRGB);
int32		GetBrightest(ARGB32 sColour);
int32		GetSpread(ARGB32 sColour);
int32		GetLightness(ARGB32 sColour);
int32		GetUnlikeness(ARGB32 sColour, ARGB32 sOther);
bool		IsLitColour(ARGB32 sColour, int32 iBright, int32 iColoured);
ARGB32		SetAlpha(ARGB32 sColour, int32 iAlpha);
ARGB32		ScaleColour(ARGB32 sColour, int32 iBrightness, int32 iOf);
ARGB32		MixColour(ARGB32 sOver, ARGB32 sUnder);
Ptr<CImage>	MakeColourImage(ELifetime eLifetime, int32 iWidth, int32 iHeight, bool bBlueFirst = false);
CImageAccessor*	CreateColourAccessor(Ptr<CImage> pImage);
void		GetSheetBox(CInt32Rect* pcDest, int32 iBox, int32 iAcross, int32 iWidth, int32 iHeight);
void		GetPaintedFileName(CChars* pszDest, const char* szDirectory, const char* szFolder, const char* szName);


#endif // __COLOUR_PICTURE_H__

