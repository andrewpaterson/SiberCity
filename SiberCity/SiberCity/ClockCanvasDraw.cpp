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
#include <stdlib.h>
#include "BaseLib/StringHelper.h"
#include "StandardLib/ClassDefines.h"
#include "WindowLib/Canvas.h"
#include "ClockCanvasDraw.h"


#define CLOCK_THICK			5		//Pixels.  Odd, so that a segment comes to a point.
#define CLOCK_LONG			17		//A segment, from the middle of the one at one of its ends to that of the one at the other.
#define CLOCK_DIGIT_WIDTH	(CLOCK_LONG + CLOCK_THICK)
#define CLOCK_HEIGHT		(CLOCK_LONG * 2 + CLOCK_THICK)
#define CLOCK_COLON_WIDTH	CLOCK_THICK
#define CLOCK_GAP			6		//Between one and the next.
#define CLOCK_SEGMENTS		7


//Where one is in a digit, in CLOCK_LONGs.
struct SClockSegment
{
	int32	iAcross;
	int32	iDown;
	bool	bUpright;
};


static const SClockSegment	gasSegments[CLOCK_SEGMENTS] =
{
	{0, 0, false},	//The top, and on round it clockwise,
	{1, 0, true},
	{1, 1, true},
	{0, 2, false},
	{0, 1, true},
	{0, 0, true},
	{0, 1, false},	//and the middle.
};


//Which of them are lit for each digit, the first the lowest bit.
static const uint8	gauiDigits[10] = {0x3f, 0x06, 0x5b, 0x4f, 0x66, 0x6d, 0x7d, 0x07, 0x7f, 0x6f};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CClockCanvasDraw::Init(ARGB32 sBackground)
{
	PreInit();

	CCanvasDraw::Init();
	mszTime.Init();
	msBackground = sBackground;
	msLit = Set32BitColour((uint32)112, (uint32)246, (uint32)216, (uint32)255);
	msDark = Set32BitColour((uint32)40, (uint32)54, (uint32)56, (uint32)255);

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CClockCanvasDraw::Class(void)
{
	CCanvasDraw::Class();

	U_String(mszTime);
	U_UInt32(msBackground);
	U_UInt32(msLit);
	U_UInt32(msDark);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CClockCanvasDraw::Free(void)
{
	mszTime.Kill();
	CCanvasDraw::Free();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CClockCanvasDraw::Draw(Ptr<CCanvas> pCanvas)
{
	CInt32Rect	cRect;
	SInt32Vec2	sSize;
	int32		iX;
	int32		i;
	char		c;

	if (!pCanvas->IsValid())
	{
		return true;
	}
	sSize = pCanvas->GetActualSize();
	if ((sSize.x <= 0) || (sSize.y <= 0))
	{
		return true;
	}
	cRect.Init(0, 0, sSize.x - 1, sSize.y - 1);
	pCanvas->DrawBox(&cRect, true, msBackground);
	iX = 0;
	for (i = 0; i < (int32)mszTime.Length(); i++)
	{
		c = mszTime.Text()[i];
		if ((c >= '0') && (c <= '9'))
		{
			DrawDigit(pCanvas, iX, gauiDigits[c - '0']);
			iX += CLOCK_DIGIT_WIDTH + CLOCK_GAP;
		}
		else
		{
			DrawColon(pCanvas, iX);
			iX += CLOCK_COLON_WIDTH + CLOCK_GAP;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The lit ones last, so that no dark one's over any of their ends.
//
//////////////////////////////////////////////////////////////////////////
void CClockCanvasDraw::DrawDigit(Ptr<CCanvas> pCanvas, int32 iX, uint8 uiSegments)
{
	int32	iLit;
	int32	i;

	for (iLit = 0; iLit < 2; iLit++)
	{
		for (i = 0; i < CLOCK_SEGMENTS; i++)
		{
			if (((uiSegments >> i) & 1) == iLit)
			{
				DrawSegment(pCanvas, iX + gasSegments[i].iAcross * CLOCK_LONG, gasSegments[i].iDown * CLOCK_LONG, gasSegments[i].bUpright, iLit == 1);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A bar that comes to a point at each end, a pixel short of the one that it meets there.  DrawBox includes its rectangle's right and bottom.
//
//////////////////////////////////////////////////////////////////////////
void CClockCanvasDraw::DrawSegment(Ptr<CCanvas> pCanvas, int32 iX, int32 iY, bool bUpright, bool bLit)
{
	CInt32Rect	cRect;
	int32		iFrom;
	int32		iTo;
	int32		i;

	for (i = 0; i < CLOCK_THICK; i++)
	{
		iFrom = CLOCK_THICK / 2 + 1 + abs(i - CLOCK_THICK / 2);
		iTo = CLOCK_LONG + CLOCK_THICK - 1 - iFrom;
		if (bUpright)
		{
			cRect.Init(iX + i, iY + iFrom, iX + i, iY + iTo);
		}
		else
		{
			cRect.Init(iX + iFrom, iY + i, iX + iTo, iY + i);
		}
		pCanvas->DrawBox(&cRect, true, bLit ? msLit : msDark);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Each of its dots is in the middle of one of a digit's halves.
//
//////////////////////////////////////////////////////////////////////////
void CClockCanvasDraw::DrawColon(Ptr<CCanvas> pCanvas, int32 iX)
{
	CInt32Rect	cRect;
	int32		iY;
	int32		i;

	for (i = 0; i < 2; i++)
	{
		iY = CLOCK_LONG / 2 + i * CLOCK_LONG;
		cRect.Init(iX, iY, iX + CLOCK_COLON_WIDTH - 1, iY + CLOCK_THICK - 1);
		pCanvas->DrawBox(&cRect, true, msLit);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CClockCanvasDraw::SetTime(const char* szTime)
{
	if (StringCompare(mszTime.Text(), szTime) == 0)
	{
		return false;
	}
	mszTime.Set(szTime);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// That of hours and minutes, whatever they are.
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec2 CClockCanvasDraw::GetTimeSize(void) { return SInt32Vec2(4 * (CLOCK_DIGIT_WIDTH + CLOCK_GAP) + CLOCK_COLON_WIDTH, CLOCK_HEIGHT); }

