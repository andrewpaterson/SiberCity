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
#include "SiberCityLib/CityGrid.h"
#include "SiberCityLib/LevelGauge.h"
#include "StandardLib/ClassDefines.h"
#include "WindowLib/Canvas.h"
#include "LevelsCanvasDraw.h"


#define LEVELS_MARK_WIDTH		4		//Of a fifth storey's mark, at the left.
#define LEVELS_IN_FIVE_STOREYS	(5 * LEVELS_IN_STOREY)


//////////////////////////////////////////////////////////////////////////
//
// Lit bars are the colour of the city's lit windows.
//
//////////////////////////////////////////////////////////////////////////
void CLevelsCanvasDraw::Init(int32 iLowest, int32 iAll, ARGB32 sBackground, ARGB32 sDark, ARGB32 sMark)
{
	PreInit();

	CCanvasDraw::Init();
	miLowest = iLowest;
	miAll = iAll;
	miShown = iAll;
	msBackground = sBackground;
	msLit = Set32BitColour((uint32)176, (uint32)108, (uint32)48, (uint32)255);
	msTop = Set32BitColour((uint32)255, (uint32)178, (uint32)84, (uint32)255);
	msDark = sDark;
	msMark = sMark;

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CLevelsCanvasDraw::Class(void)
{
	CCanvasDraw::Class();

	U_Int32(miLowest);
	U_Int32(miAll);
	U_Int32(miShown);
	U_UInt32(msBackground);
	U_UInt32(msLit);
	U_UInt32(msTop);
	U_UInt32(msDark);
	U_UInt32(msMark);
}


//////////////////////////////////////////////////////////////////////////
//
// A storey's two levels have a row of pixels between them, and storeys two.  The ground has a line under it all the way across.  Those under
// the ground are only lit while the lowest that's shown is down there, and then nothing over it is.
// DrawBox includes its rectangle's right and bottom.
//
//////////////////////////////////////////////////////////////////////////
bool CLevelsCanvasDraw::Draw(Ptr<CCanvas> pCanvas)
{
	CInt32Rect	cRect;
	SInt32Vec2	sSize;
	int32		iLevel;
	int32		iTop;
	int32		iBottom;
	bool		bLit;

	if (!pCanvas->IsValid())
	{
		return true;
	}
	sSize = pCanvas->GetActualSize();
	if ((sSize.x <= LEVELS_MARK_WIDTH + 2) || (sSize.y <= 0))
	{
		return true;
	}
	cRect.Init(0, 0, sSize.x - 1, sSize.y - 1);
	pCanvas->DrawBox(&cRect, true, msBackground);
	for (iLevel = miLowest; iLevel < miAll; iLevel++)
	{
		GetGaugeLevel(iLevel, miLowest, miAll, sSize.y, &iTop, &iBottom);
		if ((iLevel != 0) && (iLevel % LEVELS_IN_FIVE_STOREYS == 0))
		{
			cRect.Init(0, iBottom - 1, LEVELS_MARK_WIDTH - 1, iBottom - 1);
			pCanvas->DrawBox(&cRect, true, msMark);
		}
		if (iLevel == 0)
		{
			cRect.Init(0, iBottom - 1, sSize.x - 1, iBottom - 1);
			pCanvas->DrawBox(&cRect, true, msMark);
			iBottom--;
		}
		iTop += 1 + (iLevel & (LEVELS_IN_STOREY - 1));
		bLit = (iLevel < miShown) && ((iLevel >= 0) || (miShown < 1));
		if (iTop < iBottom)
		{
			cRect.Init(LEVELS_MARK_WIDTH + 2, iTop, sSize.x - 1, iBottom - 1);
			pCanvas->DrawBox(&cRect, true, (iLevel == miShown - 1) ? msTop : (bLit ? msLit : msDark));
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CLevelsCanvasDraw::SetShown(int32 iShown)
{
	miShown = iShown;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int32 CLevelsCanvasDraw::GetShown(void) const { return miShown; }

