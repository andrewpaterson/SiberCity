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
#include "SiberCityLib/CityLayout.h"
#include "StandardLib/ClassDefines.h"
#include "StandardLib/Objects.h"
#include "WindowLib/Canvas.h"
#include "WindowLib/ClearCanvasDraw.h"
#include "AreaCanvasDraw.h"


//////////////////////////////////////////////////////////////////////////
//
// sBackground is what's round the area.
//
//////////////////////////////////////////////////////////////////////////
void CAreaCanvasDraw::Init(ARGB32 sBackground)
{
	PreInit();

	CImageCanvasDraw::Init(NULL);
	miTimes = 0;
	SetBacking(OTMalloc<CClearCanvasDraw>(sBackground));

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CAreaCanvasDraw::Class(void)
{
	CImageCanvasDraw::Class();

	U_Int32(miTimes);
}


void CAreaCanvasDraw::SetTimes(int32 iTimes) { miTimes = iTimes; }


//////////////////////////////////////////////////////////////////////////
//
// The area's opaque, so what's round it is only drawn where there's any of it.
//
//////////////////////////////////////////////////////////////////////////
bool CAreaCanvasDraw::Draw(Ptr<CCanvas> pCanvas)
{
	SInt32Vec2	sCorner;
	SInt32Vec2	sSize;

	if (!pCanvas->IsValid())
	{
		return true;
	}
	if (mpCel.IsNull())
	{
		return mpBacking->Draw(pCanvas);
	}
	GetDrawn(pCanvas, &sCorner, &sSize);
	if (!IsCovering(pCanvas, sCorner, sSize) && !mpBacking->Draw(pCanvas))
	{
		return false;
	}
	return pCanvas->DrawCel(sCorner.x, sCorner.y, sSize.x, sSize.y, mpCel);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether it's over all of its canvas, drawn that large with its top left corner there.
//
//////////////////////////////////////////////////////////////////////////
bool CAreaCanvasDraw::IsCovering(Ptr<CCanvas> pCanvas, SInt32Vec2 sCorner, SInt32Vec2 sSize)
{
	SInt32Vec2	sSpace;

	sSpace = pCanvas->GetActualSize();
	return (sCorner.x <= 0) && (sCorner.y <= 0) && (sCorner.x + sSize.x >= sSpace.x) && (sCorner.y + sSize.y >= sSpace.y);
}


//////////////////////////////////////////////////////////////////////////
//
// What's round the area and the area both keep to the canvas's paint clip.
//
//////////////////////////////////////////////////////////////////////////
bool CAreaCanvasDraw::CanDrawPart(Ptr<CCanvas> pCanvas) { return true; }


//////////////////////////////////////////////////////////////////////////
//
// Part of the area, right and bottom exclusive, is drawn again in pCanvas, which it's drawn in.  Where the area isn't a
// whole number of times its size the edges may be a pixel further out.
//
//////////////////////////////////////////////////////////////////////////
void CAreaCanvasDraw::InvalidatePart(Ptr<CCanvas> pCanvas, CInt32Rect* pcPart)
{
	CInt32Rect	cDrawn;
	SInt32Vec2	sArea;
	SInt32Vec2	sSize;
	SInt32Vec2	sCorner;
	int32		iMore;

	sArea = GetDesiredSize();
	GetDrawn(pCanvas, &sCorner, &sSize);
	iMore = (sSize.x % sArea.x == 0) ? 0 : 2;
	cDrawn.Init(sCorner.x + pcPart->GetLeft() * sSize.x / sArea.x - iMore, sCorner.y + pcPart->GetTop() * sSize.y / sArea.y - iMore,
		sCorner.x + pcPart->GetRight() * sSize.x / sArea.x + iMore, sCorner.y + pcPart->GetBottom() * sSize.y / sArea.y + iMore);
	pCanvas->InvalidateArea(&cDrawn);
}


//////////////////////////////////////////////////////////////////////////
//
// Which of the area's pixels is at a point on its canvas, though the area may not reach that far.  False if there isn't room
// for the area, or it isn't there yet.
//
//////////////////////////////////////////////////////////////////////////
bool CAreaCanvasDraw::GetAreaPoint(Ptr<CCanvas> pCanvas, int32 x, int32 y, SInt32Vec2* psPoint)
{
	SInt32Vec2	sArea;
	SInt32Vec2	sSize;
	SInt32Vec2	sCorner;

	if (mpCel.IsNull())
	{
		return false;
	}
	sArea = GetDesiredSize();
	GetDrawn(pCanvas, &sCorner, &sSize);
	if ((sSize.x <= 0) || (sSize.y <= 0))
	{
		return false;
	}
	psPoint->Init((x - sCorner.x) * sArea.x / sSize.x, (y - sCorner.y) * sArea.y / sSize.y);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Where in the canvas the area's top left corner is and how large it's drawn there.
//
//////////////////////////////////////////////////////////////////////////
void CAreaCanvasDraw::GetDrawn(Ptr<CCanvas> pCanvas, SInt32Vec2* psCorner, SInt32Vec2* psSize)
{
	SInt32Vec2	sArea;
	SInt32Vec2	sSpace;
	int32		iTimes;

	sArea = GetDesiredSize();
	sSpace = pCanvas->GetActualSize();
	iTimes = (miTimes != 0) ? miTimes : Lesser(sSpace.x / sArea.x, sSpace.y / sArea.y);
	if (iTimes >= 1)
	{
		psSize->Init(sArea.x * iTimes, sArea.y * iTimes);
	}
	else if (sSpace.x * sArea.y < sSpace.y * sArea.x)
	{
		psSize->Init(sSpace.x, sSpace.x * sArea.y / sArea.x);
	}
	else
	{
		psSize->Init(sSpace.y * sArea.x / sArea.y, sSpace.y);
	}
	psCorner->Init((sSpace.x - psSize->x) / 2, (sSpace.y - psSize->y) / 2);
}

