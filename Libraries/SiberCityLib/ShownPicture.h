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
#ifndef __SHOWN_PICTURE_H__
#define __SHOWN_PICTURE_H__
#include "BaseLib/ArrayTemplate.h"
#include "BaseLib/Int32Vec2.h"
#include "StandardLib/Pointer.h"
#include "SupportLib/Image.h"
#include "SupportLib/Int32Rect.h"


#define SHOWN_TILE			16	//Pixels.  What's changed is looked for in squares this big.
#define SHOWN_MOST_PARTS	6	//The window merges more than eight into one, and other things in it change too.


//A picture as it was when it was last shown, to find which parts of it aren't the same now and have to be shown again.
//It's all looked at, whatever drew on it, which takes much less time than showing it all does.  Each of its pixels has to
//be four bytes.
class CShownPicture
{
protected:
	CArrayTemplate<uint32>	mauiShown;	//Its pixels, or none if it's all to be shown.
	SInt32Vec2				msSize;

public:
	void	Init(void);
	void	Kill(void);

	void	Forget(void);
	void	FindChanged(Ptr<CImage> pPicture, CArrayTemplate<CInt32Rect>* pacParts);

protected:
	void	FindInTiles(const uint32* puiPicture, int32 iTop, int32 iBottom, CArrayTemplate<CInt32Rect>* pacParts);
	bool	IsTileChanged(const uint32* puiPicture, int32 iLeft, int32 iRight, int32 iTop, int32 iBottom);
	void	AddPart(CInt32Rect* pcPart, CArrayTemplate<CInt32Rect>* pacParts);
};


#endif // __SHOWN_PICTURE_H__

