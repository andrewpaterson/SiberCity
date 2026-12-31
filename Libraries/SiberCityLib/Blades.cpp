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
#include <string.h>
#include "BaseLib/IntegerHelper.h"
#include "Blades.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CBlades::Init(void)
{
	masBlades.Init();
	masPixels.Init();
	masLists.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CBlades::Kill(void)
{
	masLists.Kill();
	masPixels.Kill();
	masBlades.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A list's blades, the farthest first, and one blade's pixels.
//
//////////////////////////////////////////////////////////////////////////
int32 CBlades::NumBlades(size uiList) { return (uiList < masLists.NumElements()) ? (int32)masLists.Get(uiList)->uiBlades : 0; }
SGroundBlade* CBlades::GetBlades(size uiList) { return masBlades.Get(masLists.Get(uiList)->uiFirst); }
const SBladePixel* CBlades::GetPixels(const SGroundBlade* psBlade) { return masPixels.Get(psBlade->uiFirst); }


//////////////////////////////////////////////////////////////////////////
//
// The blades of a picture that's sSize, from so far across the sheet.  pasPlaces is given one for every pixel of the picture, most of them with nothing in them.
// The pixels are found by their feet: first how many each foot has, and then what they are.
//
//////////////////////////////////////////////////////////////////////////
void CBlades::ReadBlades(CArrayTemplate<SGroundBlade>* pasPlaces, CColourPicture* pcSheet, int32 iLeft, SInt32Vec2 sSize, bool bMirrored)
{
	SGroundBlade*	psBlade;
	SBladePixel*	psPixel;
	uint32			uiRed;		//Of what says where the foot is.
	uint32			uiGreen;
	uint32			uiBlue;
	uint32			uiAlpha;
	size			uiPixels;
	int32			iPass;
	int32			iAcross;
	int32			iUp;
	int32			iX;
	int32			iY;
	int32			x;
	int32			y;
	int32			iHigh;
	int32			i;

	iHigh = sSize.y + BLADES_ABOVE;
	pasPlaces->ReInit();
	pasPlaces->AddNum((size)sSize.x * sSize.y);
	memset(pasPlaces->GetData(), 0, pasPlaces->NumElements() * sizeof(SGroundBlade));
	for (iPass = 0; iPass < 2; iPass++)
	{
		for (y = 0; y < iHigh; y++)
		{
			for (x = 0; x < sSize.x + 2 * BLADES_BESIDE; x++)
			{
				if ((pcSheet->Get(iLeft + x, y) == COLOUR_CLEAR) || (pcSheet->Get(iLeft + x, y + iHigh) == COLOUR_CLEAR))
				{
					continue;
				}
				Get32BitColour(&uiRed, &uiGreen, &uiBlue, &uiAlpha, pcSheet->Get(iLeft + x, y + iHigh));
				iAcross = BLADE_FOOT_MIDDLE - (int32)uiRed;
				iUp = Lesser((int32)uiGreen, BLADE_LONGEST - 1);
				iX = Lesser(Greater(x - BLADES_BESIDE - iAcross, 0), sSize.x - 1);
				iY = Lesser(Greater(y - BLADES_ABOVE + iUp, 0), sSize.y - 1);
				iX = bMirrored ? (sSize.x - 1 - iX) : iX;
				psBlade = pasPlaces->Get((size)iY * sSize.x + iX);
				if (iPass == 1)
				{
					psPixel = masPixels.Get((size)psBlade->uiFirst + psBlade->uiPixels);
					psPixel->iAcross = (int8)(bMirrored ? -iAcross : iAcross);
					psPixel->uiUp = (uint8)iUp;
					psPixel->sColour = pcSheet->Get(iLeft + x, y) | COLOUR_OPAQUE;
				}
				psBlade->iX = (int16)iX;
				psBlade->iY = (int16)iY;
				psBlade->uiPixels++;
				psBlade->uiUp = (uint8)Greater((int32)psBlade->uiUp, iUp);
				psBlade->uiLong = (uint8)Lesser(Greater((int32)uiBlue, 1), BLADE_LONGEST);
			}
		}
		if (iPass == 0)
		{
			uiPixels = masPixels.NumElements();
			for (i = 0; i < sSize.x * sSize.y; i++)
			{
				pasPlaces->Get(i)->uiFirst = (uint32)uiPixels;
				uiPixels += pasPlaces->Get(i)->uiPixels;
				pasPlaces->Get(i)->uiPixels = 0;
			}
			masPixels.Resize(uiPixels);
		}
	}
}

