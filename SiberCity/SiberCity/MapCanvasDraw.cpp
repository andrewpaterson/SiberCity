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
#include "StandardLib/ClassDefines.h"
#include "StandardLib/Objects.h"
#include "WindowLib/Canvas.h"
#include "MapCanvasDraw.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMapCanvasDraw::Init(void)
{
	PreInit();

	CImageCanvasDraw::Init(NULL);
	msMark.Init(-1, -1);

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMapCanvasDraw::Class(void)
{
	CImageCanvasDraw::Class();

	U_Data(SInt32Vec2, msMark);
}


//////////////////////////////////////////////////////////////////////////
//
// The map's upper left is the canvas's.
//
//////////////////////////////////////////////////////////////////////////
bool CMapCanvasDraw::Draw(Ptr<CCanvas> pCanvas)
{
	int32	iDown;
	int32	i;

	if (!CImageCanvasDraw::Draw(pCanvas))
	{
		return false;
	}
	if (!pCanvas->IsValid() || mpCel.IsNull() || (msMark.x == -1))
	{
		return true;
	}
	for (i = -MAP_MARK_REACH; i <= MAP_MARK_REACH; i++)
	{
		iDown = MAP_MARK_REACH - abs(i);
		DrawMarkAt(pCanvas, msMark.x + i, msMark.y - iDown);
		DrawMarkAt(pCanvas, msMark.x + i, msMark.y + iDown);
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The picture and the boxes that the mark's drawn with keep to the canvas's paint clip.
//
//////////////////////////////////////////////////////////////////////////
bool CMapCanvasDraw::CanDrawPart(Ptr<CCanvas> pCanvas) { return true; }


//////////////////////////////////////////////////////////////////////////
//
// One pixel, if it's on the map.
//
//////////////////////////////////////////////////////////////////////////
void CMapCanvasDraw::DrawMarkAt(Ptr<CCanvas> pCanvas, int32 x, int32 y)
{
	CInt32Rect	cPixel;
	SInt32Vec2	sSize;

	sSize = GetDesiredSize();
	if ((x >= 0) && (y >= 0) && (x < sSize.x) && (y < sSize.y))
	{
		cPixel.Init(x, y, x, y);
		pCanvas->DrawBox(&cPixel, true, Set32BitColour((uint32)255, (uint32)255, (uint32)255, (uint32)255));
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMapCanvasDraw::InvalidateMark(Ptr<CCanvas> pCanvas)
{
	CInt32Rect	cMark;

	if (msMark.x != -1)
	{
		cMark.Init(msMark.x - MAP_MARK_REACH, msMark.y - MAP_MARK_REACH, msMark.x + MAP_MARK_REACH + 1, msMark.y + MAP_MARK_REACH + 1);
		pCanvas->InvalidateArea(&cMark);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// pCanvas is the one it's drawn in.
//
//////////////////////////////////////////////////////////////////////////
void CMapCanvasDraw::SetMark(Ptr<CCanvas> pCanvas, SInt32Vec2 sMark)
{
	if ((sMark.x != msMark.x) || (sMark.y != msMark.y))
	{
		InvalidateMark(pCanvas);
		msMark = sMark;
		InvalidateMark(pCanvas);
	}
}

