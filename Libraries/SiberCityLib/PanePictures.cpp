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
#include "AdvertPainter.h"
#include "AreaChanges.h"
#include "PanePictures.h"


#define PANE_ALPHA			115			//Of 255: 45%.
#define PANE_INSIDE_ALPHA	50			//The street's dark enough by itself.
#define PANE_ROOF_ALPHA		165			//Years of dirt: 65%.
#define PANE_ROOF_COLOUR	0x23292d
#define PANE_LIT_COLOUR		0xee903a
#define PANE_DARK_COLOUR	0x101218


//Of 100 of how bright a lit window is.
static const int32	gaiLightPercents[PL_Max] = {100, 82, 45, 0, 30};


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CPanePictures::Init(CPictureStore* pcStore)
{
	mpcStore = pcStore;
	memset(maapasPictures, 0, sizeof(maapasPictures));
	memset(maapasBlinds, 0, sizeof(maapasBlinds));
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CPanePictures::Kill(void)
{
	int32	iGlazing;
	int32	iLight;
	int32	iKind;

	for (iGlazing = 0; iGlazing < GZ_Max; iGlazing++)
	{
		for (iLight = 0; iLight < PL_Max; iLight++)
		{
			for (iKind = 0; iKind < PANE_KINDS; iKind++)
			{
				SafeFree(maapasPictures[iGlazing][iLight][iKind]);
				SafeFree(maapasBlinds[iGlazing][iLight][iKind]);
			}
		}
	}
	mpcStore = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
ARGB32 GetPaneTint(EGlazing eGlazing, EPaneLight eLight)
{
	if (eGlazing == GZ_Roof)
	{
		return SetAlpha(GetColour((eLight == PL_Dark) ? PANE_ROOF_COLOUR : PANE_LIT_COLOUR), PANE_ROOF_ALPHA);
	}
	switch (eLight)
	{
	case PL_Dark:	return SetAlpha(GetColour(PANE_DARK_COLOUR), PANE_ALPHA);
	case PL_Inside:	return SetAlpha(GetColour(PANE_DARK_COLOUR), PANE_INSIDE_ALPHA);
	default:		return SetAlpha(ScaleColour(GetColour(PANE_LIT_COLOUR), gaiLightPercents[eLight], 100), PANE_ALPHA);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What uiOwn is for a storey of a game cell's wall, and a few more for another side of it.  It's odd in one and even in the next, along a wall
// and up it, so that no two next to each other are of the same kind, or have the same advert.
//
//////////////////////////////////////////////////////////////////////////
uint32 GetPanesNumber(uint16 uiX, uint16 uiY, uint16 uiLevel)
{
	return GetOwnNumber(uiX, uiY, uiLevel) * 2 + ((uint32)(uiX + uiY + uiLevel / LEVELS_IN_STOREY) & 1);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CPanePictures::PaintPanes(ARGB32* pasDest, EGlazing eGlazing, EPaneLight eLight, uint32 uiKind)
{
	CPanePainter	cPainter;
	CAdvertPainter	cAdverts;

	cAdverts.Paint(pasDest, eGlazing, GetAdvert(eGlazing, uiKind), gaiLightPercents[eLight]);
	cPainter.Paint(pasDest, eGlazing, uiKind);
}


//////////////////////////////////////////////////////////////////////////
//
// uiOwn is the place's own number, and any place with the same one has the same panes, whatever the light.  Only one thread may ask.
//
//////////////////////////////////////////////////////////////////////////
const ARGB32* CPanePictures::Get(const SGlazing* psGlazing, EPaneLight eLight, uint32 uiOwn)
{
	ARGB32**	ppasPicture;
	uint32		uiKind;
	int32		i;

	uiKind = (GetPaneLayout(psGlazing->eGlazing) != NULL) ? uiOwn % PANE_KINDS : 0;
	ppasPicture = &maapasPictures[psGlazing->eGlazing][eLight][uiKind];
	if (*ppasPicture == NULL)
	{
		*ppasPicture = (ARGB32*)malloc(GLASS_WIDTH * GLASS_HEIGHT * sizeof(ARGB32));
		for (i = 0; i < GLASS_WIDTH * GLASS_HEIGHT; i++)
		{
			(*ppasPicture)[i] = GetPaneTint(psGlazing->eGlazing, eLight);
		}
		PaintPanes(*ppasPicture, psGlazing->eGlazing, eLight, uiKind);
	}
	return *ppasPicture;
}


//////////////////////////////////////////////////////////////////////////
//
// With its blind down, behind its panes.  All of a home's room are alike, by uiRoom, and those of big windows are all of steel slats.
//
//////////////////////////////////////////////////////////////////////////
const ARGB32* CPanePictures::GetBlind(const SGlazing* psGlazing, EPaneLight eLight, uint32 uiOwn, uint32 uiRoom)
{
	ARGB32**	ppasPicture;
	uint32		uiKind;
	bool		bBig;

	bBig = GetPaneLayout(psGlazing->eGlazing) != NULL;
	uiKind = bBig ? uiOwn % PANE_KINDS : MixNumber(uiRoom) % BLIND_KINDS;
	ppasPicture = &maapasBlinds[psGlazing->eGlazing][eLight][uiKind];
	if (*ppasPicture == NULL)
	{
		*ppasPicture = (ARGB32*)malloc(GLASS_WIDTH * GLASS_HEIGHT * sizeof(ARGB32));
		PaintBlind(*ppasPicture, bBig ? 0 : (int32)uiKind, gaiLightPercents[eLight]);
		PaintPanes(*ppasPicture, psGlazing->eGlazing, eLight, uiKind);
	}
	return *ppasPicture;
}


//////////////////////////////////////////////////////////////////////////
//
// A shop's when it's shut, which nothing's seen through.  It's only dark glass if its style's shutter isn't painted.
//
//////////////////////////////////////////////////////////////////////////
const ARGB32* CPanePictures::GetShutter(const SGlazing* psGlazing, uint8 uiLook, uint32 uiOwn)
{
	const ARGB32*	pasShutter;

	pasShutter = mpcStore->GetWalls()->GetShutter(psGlazing->uiStyle, uiLook);
	return (pasShutter != NULL) ? pasShutter : Get(psGlazing, PL_Dark, uiOwn);
}

