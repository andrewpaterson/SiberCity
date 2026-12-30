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
#include "WindowOpening.h"


//////////////////////////////////////////////////////////////////////////
//
// None of it.
//
//////////////////////////////////////////////////////////////////////////
void SWindowOpening::Init(void)
{
	memset(this, 0, sizeof(SWindowOpening));
}


//////////////////////////////////////////////////////////////////////////
//
// All of its pane, but the left half of one that slides.
//
//////////////////////////////////////////////////////////////////////////
SGlassBox SWindowOpening::GetOpen(void) const
{
	SGlassBox	sOpen;

	sOpen.uiLeft = (uint8)sPane.iLeft;
	sOpen.uiTop = (uint8)sPane.iTop;
	sOpen.uiRight = (uint8)((eOpens == WN_Slides) ? (sPane.iLeft + sPane.iRight) / 2 : sPane.iRight);
	sOpen.uiEnd = (uint8)sPane.iEnd;
	return sOpen;
}


//////////////////////////////////////////////////////////////////////////
//
// The number that says which panes one side of a game cell has, from that of the cell (GetPanesNumber).
//
//////////////////////////////////////////////////////////////////////////
uint32 GetSidePanes(uint32 uiPanes, ECitySide eSide) { return uiPanes + (uint32)eSide * 2; }


//////////////////////////////////////////////////////////////////////////
//
// How a window opens.  A shop's front doesn't, nor does one with an advert, or the glass in a roof.  uiPanes is GetSidePanes' of it.
//
//////////////////////////////////////////////////////////////////////////
void FindOpening(SWindowOpening* psDest, const SGlazing* psGlazing, uint32 uiPanes)
{
	const SGlassBox*	psBox;

	psDest->Init();
	switch (psGlazing->eGlazing)
	{
	case GZ_Small:
	case GZ_Tall:	psDest->eOpens = WN_Swings;	break;
	case GZ_Band:	psDest->eOpens = WN_Slides;	break;
	case GZ_Office:
	case GZ_Works:
		if (GetAdvert(psGlazing->eGlazing, uiPanes % PANE_KINDS) == NO_ADVERT)
		{
			psDest->eOpens = WN_Tilts;
			GetTiltingPane(&psDest->sPane, psGlazing->eGlazing, uiPanes % PANE_KINDS);
		}
		return;
	default:
		return;
	}

	psBox = &psGlazing->asBoxes[(psGlazing->uiBoxes > 1) ? MixNumber(uiPanes) % psGlazing->uiBoxes : 0];
	psDest->sPane.iLeft = psBox->uiLeft;
	psDest->sPane.iTop = psBox->uiTop;
	psDest->sPane.iRight = psBox->uiRight;
	psDest->sPane.iEnd = psBox->uiEnd;
	if (psGlazing->eGlazing == GZ_Tall)
	{
		psDest->sPane.iEnd = psDest->sPane.iTop + (psDest->sPane.iEnd - psDest->sPane.iTop) / 2;		//Its upper half.
	}
}

