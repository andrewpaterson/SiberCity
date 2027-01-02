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
#include "BaseLib/IntegerHelper.h"
#include "SiberCityLib/ViewFit.h"
#include "StandardLib/ClassDefines.h"
#include "StandardLib/Objects.h"
#include "WindowLib/Canvas.h"
#include "WindowLib/ClearCanvasDraw.h"
#include "MapCanvasDraw.h"


//////////////////////////////////////////////////////////////////////////
//
// sBackground is what's round the map where there's more room than it needs.
//
//////////////////////////////////////////////////////////////////////////
void CMapCanvasDraw::Init(ARGB32 sBackground)
{
	PreInit();

	CImageCanvasDraw::Init(NULL);
	SetBacking(OTMalloc<CClearCanvasDraw>(sBackground));
	msMark.Init(-1, -1);
	msReach.Init(0, 0);
	msScroll.Init(0, 0);
	mbHeld = false;
	mbPulled = false;
	mbNew = true;
	masWay.Init();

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
	U_Data(SInt32Vec2, msReach);
	U_Data(SInt32Vec2, msScroll);
	U_Bool(mbHeld);
	U_Bool(mbPulled);
	U_Bool(mbNew);
	U_Unknown(CArrayTemplate<SMapWay>, masWay);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CMapCanvasDraw::Free(void)
{
	masWay.Kill();
	CImageCanvasDraw::Free();
}


SInt32Vec2 CMapCanvasDraw::GetScroll(void) const { return msScroll; }


//////////////////////////////////////////////////////////////////////////
//
// The mark's sides go along the map's diagonals.  The canvas may be another size than when the map was last scrolled, and
// is all being drawn then.
//
//////////////////////////////////////////////////////////////////////////
bool CMapCanvasDraw::Draw(Ptr<CCanvas> pCanvas)
{
	int32	i;

	if (!pCanvas->IsValid())
	{
		return true;
	}
	Scroll(pCanvas);
	if (!mpBacking->Draw(pCanvas))
	{
		return false;
	}
	if (mpCel.IsNull())
	{
		return true;
	}
	mbNew = mbNew && (msMark.x == -1);		//Until it's drawn the canvas may not have its size.
	if (!pCanvas->DrawCel(-msScroll.x, -msScroll.y, mpCel))
	{
		return false;
	}
	DrawWay(pCanvas);
	if (msMark.x == -1)
	{
		return true;
	}
	for (i = -msReach.y; i <= msReach.y; i++)
	{
		DrawMarkAt(pCanvas, -msReach.x, i);
		DrawMarkAt(pCanvas, msReach.x, i);
	}
	for (i = -msReach.x; i <= msReach.x; i++)
	{
		DrawMarkAt(pCanvas, i, -msReach.y);
		DrawMarkAt(pCanvas, i, msReach.y);
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The pictures, and the boxes and pixels that the mark and the way are drawn with, keep to the canvas's paint clip.
//
//////////////////////////////////////////////////////////////////////////
bool CMapCanvasDraw::CanDrawPart(Ptr<CCanvas> pCanvas) { return true; }


//////////////////////////////////////////////////////////////////////////
//
// So many game cells from the mark's middle, along the diagonal that goes across the screen and the one that goes down it,
// if that's on the map.  One step along a diagonal is a cell along each side.
//
//////////////////////////////////////////////////////////////////////////
void CMapCanvasDraw::DrawMarkAt(Ptr<CCanvas> pCanvas, int32 iAcross, int32 iDown)
{
	CInt32Rect	cPixel;
	SInt32Vec2	sSize;
	int32		x;
	int32		y;

	sSize = GetDesiredSize();
	x = msMark.x + iAcross + iDown;
	y = msMark.y - iAcross + iDown;
	if ((x >= 0) && (y >= 0) && (x < sSize.x) && (y < sSize.y))
	{
		cPixel.Init(x - msScroll.x, y - msScroll.y, x - msScroll.x, y - msScroll.y);
		pCanvas->DrawBox(&cPixel, true, Set32BitColour((uint32)255, (uint32)255, (uint32)255, (uint32)255));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A pixel for each game cell of it.
//
//////////////////////////////////////////////////////////////////////////
void CMapCanvasDraw::DrawWay(Ptr<CCanvas> pCanvas)
{
	SMapWay*	psFrom;
	SMapWay*	psTo;
	size		ui;
	int32		iSteps;
	int32		i;

	for (ui = 1; ui < masWay.NumElements(); ui++)
	{
		psFrom = masWay.Get(ui - 1);
		psTo = masWay.Get(ui);
		iSteps = Greater(1, Greater(abs(psTo->sCell.x - psFrom->sCell.x), abs(psTo->sCell.y - psFrom->sCell.y)));
		for (i = psTo->bAway ? iSteps : 0; i <= iSteps; i++)
		{
			pCanvas->DrawPixel(psFrom->sCell.x + (psTo->sCell.x - psFrom->sCell.x) * i / iSteps - msScroll.x, psFrom->sCell.y + (psTo->sCell.y - psFrom->sCell.y) * i / iSteps - msScroll.y, psTo->sColour);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Puts the map where it should be for the mark.  Whether that's somewhere else.
//
//////////////////////////////////////////////////////////////////////////
bool CMapCanvasDraw::Scroll(Ptr<CCanvas> pCanvas)
{
	SInt32Vec2	sMap;
	SInt32Vec2	sSpace;
	SInt32Vec2	sScroll;
	bool		bMoved;

	if (mpCel.IsNull() || (msMark.x == -1))
	{
		return false;
	}
	sMap = GetDesiredSize();
	sSpace = pCanvas->GetActualSize();
	if (mbNew)
	{
		sScroll.Init(GetMapScroll(msMark.x, sMap.x, sSpace.x), GetMapScroll(msMark.y, sMap.y, sSpace.y));
	}
	else if (mbPulled)
	{
		sScroll.Init(PullMapScroll(msScroll.x, sMap.x, sSpace.x), PullMapScroll(msScroll.y, sMap.y, sSpace.y));	//The canvas may be another size.
	}
	else if (mbHeld)
	{
		sScroll.Init(KeepMapScroll(msScroll.x, msMark.x, sMap.x, sSpace.x), KeepMapScroll(msScroll.y, msMark.y, sMap.y, sSpace.y));
	}
	else
	{
		sScroll.Init(StayMapScroll(msScroll.x, msMark.x, sMap.x, sSpace.x), StayMapScroll(msScroll.y, msMark.y, sMap.y, sSpace.y));
	}
	bMoved = (sScroll.x != msScroll.x) || (sScroll.y != msScroll.y);
	msScroll = sScroll;
	return bMoved;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMapCanvasDraw::InvalidateMark(Ptr<CCanvas> pCanvas)
{
	CInt32Rect	cMark;
	int32		iReach;

	if (msMark.x != -1)
	{
		iReach = msReach.x + msReach.y;
		cMark.Init(msMark.x - msScroll.x - iReach, msMark.y - msScroll.y - iReach, msMark.x - msScroll.x + iReach + 1, msMark.y - msScroll.y + iReach + 1);
		pCanvas->InvalidateArea(&cMark);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// pCanvas is the one it's drawn in.  Somebody who's followed takes the mark along (not bByHand), and a map that's been pulled stays as it is.
//
//////////////////////////////////////////////////////////////////////////
void CMapCanvasDraw::SetMark(Ptr<CCanvas> pCanvas, SInt32Vec2 sMark, SInt32Vec2 sReach, bool bByHand)
{
	mbPulled = mbPulled && (!bByHand || ((sMark.x == msMark.x) && (sMark.y == msMark.y)));
	if ((sMark.x != msMark.x) || (sMark.y != msMark.y) || (sReach.x != msReach.x) || (sReach.y != msReach.y))
	{
		InvalidateMark(pCanvas);
		msMark = sMark;
		msReach = sReach;
		if (Scroll(pCanvas))
		{
			pCanvas->Invalidate();
		}
		InvalidateMark(pCanvas);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// All that it's within.
//
//////////////////////////////////////////////////////////////////////////
void CMapCanvasDraw::InvalidateWay(Ptr<CCanvas> pCanvas)
{
	CInt32Rect	cWay;
	SInt32Vec2	sLeast;
	SInt32Vec2	sMost;
	size		ui;

	if (masWay.IsEmpty())
	{
		return;
	}
	sLeast = masWay.Get(0)->sCell;
	sMost = sLeast;
	for (ui = 1; ui < masWay.NumElements(); ui++)
	{
		sLeast.Init(Lesser(sLeast.x, masWay.Get(ui)->sCell.x), Lesser(sLeast.y, masWay.Get(ui)->sCell.y));
		sMost.Init(Greater(sMost.x, masWay.Get(ui)->sCell.x), Greater(sMost.y, masWay.Get(ui)->sCell.y));
	}
	cWay.Init(sLeast.x - msScroll.x, sLeast.y - msScroll.y, sMost.x - msScroll.x + 1, sMost.y - msScroll.y + 1);
	pCanvas->InvalidateArea(&cWay);
}


//////////////////////////////////////////////////////////////////////////
//
// Nothing's drawn again if it's the one that there is.
//
//////////////////////////////////////////////////////////////////////////
void CMapCanvasDraw::SetWay(Ptr<CCanvas> pCanvas, CArrayTemplate<SMapWay>* pasWay)
{
	size	ui;

	for (ui = 0; (ui < masWay.NumElements()) && (ui < pasWay->NumElements()); ui++)
	{
		if ((masWay.Get(ui)->sCell.x != pasWay->Get(ui)->sCell.x) || (masWay.Get(ui)->sCell.y != pasWay->Get(ui)->sCell.y) || (masWay.Get(ui)->sColour != pasWay->Get(ui)->sColour))
		{
			break;
		}
	}
	if ((ui == masWay.NumElements()) && (ui == pasWay->NumElements()))
	{
		return;
	}
	InvalidateWay(pCanvas);
	masWay.ReInit();
	for (ui = 0; ui < pasWay->NumElements(); ui++)
	{
		masWay.Add(pasWay->Get(ui));
	}
	InvalidateWay(pCanvas);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CMapCanvasDraw::SetHeld(bool bHeld)
{
	mbHeld = bHeld;
	mbPulled = mbPulled && !bHeld;
}
void CMapCanvasDraw::Forget(void)
{
	msMark.Init(-1, -1);
	mbNew = true;
	mbPulled = false;
}


//////////////////////////////////////////////////////////////////////////
//
// Has a cell of the map at the canvas's upper left, or as near to it as the map's edges let it.
//
//////////////////////////////////////////////////////////////////////////
void CMapCanvasDraw::Pull(Ptr<CCanvas> pCanvas, SInt32Vec2 sScroll)
{
	mbPulled = true;
	if ((sScroll.x != msScroll.x) || (sScroll.y != msScroll.y))
	{
		msScroll = sScroll;
		Scroll(pCanvas);
		pCanvas->Invalidate();
	}
}

