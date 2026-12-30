/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela SiberCity

Codaphela SiberCity is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela SiberCity is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela SiberCity.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include "PanePictures.h"


#define PANE_ALPHA			115			//Of 255: 45%.
#define PANE_LIT_COLOUR		0xee903a
#define PANE_DARK_COLOUR	0x101218


//Of 100 of how bright a lit window is.
static const int32	gaiLightPercents[PL_Max] = {100, 82, 45, 0};


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CPanePictures::Init(CPictureStore* pcStore)
{
	ARGB32	sColour;
	int32	iLight;
	int32	i;

	mpcStore = pcStore;
	for (iLight = 0; iLight < PL_Max; iLight++)
	{
		sColour = (iLight == PL_Dark) ? GetColour(PANE_DARK_COLOUR) : ScaleColour(GetColour(PANE_LIT_COLOUR), gaiLightPercents[iLight], 100);
		sColour = Set32BitColour(Get8BitRedColour(sColour), Get8BitGreenColour(sColour), Get8BitBlueColour(sColour), PANE_ALPHA);
		for (i = 0; i < GLASS_WIDTH * GLASS_HEIGHT; i++)
		{
			maasTints[iLight][i] = sColour;
		}
	}
}
void CPanePictures::Kill(void) { mpcStore = NULL; }


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
const ARGB32* CPanePictures::Get(const SGlazing* psGlazing, EPaneLight eLight) { return maasTints[eLight]; }


//////////////////////////////////////////////////////////////////////////
//
// A shop's when it's shut, which nothing's seen through.  It's only dark glass if its style's shutter isn't painted.
//
//////////////////////////////////////////////////////////////////////////
const ARGB32* CPanePictures::GetShutter(const SGlazing* psGlazing, uint8 uiLook)
{
	const ARGB32*	pasShutter;

	pasShutter = mpcStore->GetShutter(psGlazing->uiStyle, uiLook);
	return (pasShutter != NULL) ? pasShutter : maasTints[PL_Dark];
}

