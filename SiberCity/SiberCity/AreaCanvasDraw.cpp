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
#include "SiberCityLib/AreaEnlarger.h"
#include "SiberCityLib/CityNumbers.h"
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
	mpcThreads = NULL;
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

	U_Pointer(mpcThreads);
	U_Int32(miTimes);
}


void CAreaCanvasDraw::SetTimes(int32 iTimes) { miTimes = iTimes; }
void CAreaCanvasDraw::SetThreads(CCityThreads* pcThreads) { mpcThreads = pcThreads; }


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
	return DrawEnlarged(pCanvas, sCorner, sSize) || pCanvas->DrawCel(sCorner.x, sCorner.y, sSize.x, sSize.y, mpCel);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether both have their colours in the same bytes of four, so that a pixel of one is a pixel of the other.  Nothing's
// looked at of an opaque canvas's fourth.
//
//////////////////////////////////////////////////////////////////////////
static bool IsLaidOutAlike(Ptr<CImage> pSource, Ptr<CImage> pDest)
{
	static const EChannel	aeColours[3] = {IMAGE_DIFFUSE_RED, IMAGE_DIFFUSE_GREEN, IMAGE_DIFFUSE_BLUE};
	CChannel*				pcSource;
	CChannel*				pcDest;
	int32					i;

	if ((pSource->GetByteSize() != (lsize)pSource->GetWidth() * pSource->GetHeight() * sizeof(uint32)) || (pDest->GetByteSize() != (lsize)pDest->GetWidth() * pDest->GetHeight() * sizeof(uint32)) || pDest->HasChannel(IMAGE_OPACITY))
	{
		return false;
	}
	for (i = 0; i < 3; i++)
	{
		pcSource = pSource->GetChannel(aeColours[i]);
		pcDest = pDest->GetChannel(aeColours[i]);
		if ((pcSource == NULL) || (pcDest == NULL) || (pcSource->eType != PT_uint8) || (pcDest->eType != PT_uint8) || (pcSource->miByteOffset != pcDest->miByteOffset))
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// A whole number of times its size, on a canvas whose pixels are laid out as the area's are, it's drawn straight onto them.
// False if it isn't so.
//
//////////////////////////////////////////////////////////////////////////
bool CAreaCanvasDraw::DrawEnlarged(Ptr<CCanvas> pCanvas, SInt32Vec2 sCorner, SInt32Vec2 sSize)
{
	CAreaEnlarger	cEnlarger;
	CInt32Rect		cPart;
	Ptr<CImage>		pDest;
	Ptr<CImage>		pSource;
	SInt32Vec2		sArea;
	SInt32Vec2		sOrigin;
	bool			bAlike;

	sArea = GetDesiredSize();
	pSource = mpCel->GetSourceImage();
	if ((sSize.x < sArea.x) || (sSize.x % sArea.x != 0) || ((int32)pSource->GetWidth() != sArea.x) || ((int32)pSource->GetHeight() != sArea.y))
	{
		return false;
	}
	pDest = pCanvas->BeginPixels(&cPart);
	if (pDest.IsNull())
	{
		return true;
	}
	bAlike = IsLaidOutAlike(pSource, pDest);
	if (bAlike)
	{
		sOrigin = pCanvas->GetNativeOrigin();
		cEnlarger.Init((uint32*)pSource->GetData(), sArea, (uint32*)pDest->GetData(), SInt32Vec2((int32)pDest->GetWidth(), (int32)pDest->GetHeight()));
		cEnlarger.Draw(SInt32Vec2(sCorner.x - sOrigin.x, sCorner.y - sOrigin.y), sSize.x / sArea.x, &cPart, mpcThreads);
	}
	pCanvas->EndPixels();
	return bAlike;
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

