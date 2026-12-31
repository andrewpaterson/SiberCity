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
#include "CityNumbers.h"
#include "PanePainter.h"
#include "PanePictures.h"


#define PANE_BAR_COLOUR		0x31444c
#define PANE_EDGE_COLOUR	0x4d656e		//Of a thick bar, on its upper side.
#define PANE_WIRE_COLOUR	0x1a2226
#define PANE_WIRE_ALPHA		150
#define PANE_WIRE_EVERY		4
#define PANE_CRACK_COLOUR	0x9fb2b8
#define PANE_CRACK_ALPHA	110


static const SPaneLayout	gsOfficeLayout = {2, 2, {0, 18, 36}, {0, 26, 86}, 2, 25, 8, 40};
static const SPaneLayout	gsWorksLayout = {4, 7, {0, 9, 18, 27, 36}, {0, 12, 24, 36, 49, 61, 73, 86}, 2, 30, 35, 60};
static const SPaneLayout	gsRoofLayout = {3, 2, {0, 12, 24, 36}, {12, 24, 37}, 1, 25, 25, 0};
static const SPaneLayout	gsShopLayout = {2, 2, {5, 20, 35}, {36, 44, 73}, 1, 20, 12, 0};


//What's put over a hole: each has a darker line every so often.
struct SPanePatch
{
	uint32	uiColour;
	uint32	uiLine;
	int32	iEvery;
	bool	bAcross;		//Its lines go across.
};

static const SPanePatch		gasPatches[] =
{
	{0x5a4630, 0x3c2e20, 4, true},		//Boards.
	{0x566066, 0x3e484e, 2, false},		//Corrugated tin.
	{0x7a6648, 0x6a583e, 9, true},		//Cardboard.
};

static const uint32			gauiNewGlass[] = {0x3a5a4c, 0x34506a, 0x6a6248};		//Greener, bluer and browner than the rest.


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
const SPaneLayout* GetPaneLayout(EGlazing eGlazing)
{
	switch (eGlazing)
	{
	case GZ_Office:	return &gsOfficeLayout;
	case GZ_Works:	return &gsWorksLayout;
	case GZ_Shop:	return &gsShopLayout;
	case GZ_Roof:	return &gsRoofLayout;
	default:		return NULL;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void GetPane(SPaneBox* psDest, const SPaneLayout* psLayout, int32 iPane)
{
	int32	x;
	int32	y;

	x = iPane % psLayout->iColumns;
	y = iPane / psLayout->iColumns;
	psDest->iLeft = psLayout->aiColumns[x];
	psDest->iRight = psLayout->aiColumns[x + 1] - 1;
	psDest->iTop = psLayout->aiRows[y];
	psDest->iEnd = psLayout->aiRows[y + 1] - psLayout->iCrossBar;
}


//////////////////////////////////////////////////////////////////////////
//
// Which one pane of a big window opens, or -1 if none does.  It's over the heads of those in the room.
//
//////////////////////////////////////////////////////////////////////////
static int32 GetTiltingPane(EGlazing eGlazing, uint32 uiKind)
{
	switch (eGlazing)
	{
	case GZ_Office:	return (int32)(MixNumber(uiKind) % (uint32)gsOfficeLayout.iColumns);
	case GZ_Works:	return gsWorksLayout.iColumns + (int32)(MixNumber(uiKind) % (uint32)(gsWorksLayout.iColumns * 2));
	default:		return -1;
	}
}
bool GetTiltingPane(SPaneBox* psDest, EGlazing eGlazing, uint32 uiKind)
{
	int32	iPane;

	iPane = GetTiltingPane(eGlazing, uiKind);
	if (iPane < 0)
	{
		return false;
	}
	GetPane(psDest, GetPaneLayout(eGlazing), iPane);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
int32 CPanePainter::GetPick(int32 iMost)
{
	muiChance = MixNumber(muiChance + 1);
	return (int32)(muiChance % (uint32)iMost);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CPanePainter::SetPixel(const SPaneBox* psBox, int32 x, int32 y, ARGB32 sColour)
{
	if ((x >= psBox->iLeft) && (x < psBox->iRight) && (y >= psBox->iTop) && (y < psBox->iEnd))
	{
		mpasDest[y * GLASS_WIDTH + x] = sColour;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CPanePainter::Fill(const SPaneBox* psBox, ARGB32 sColour)
{
	int32	x;
	int32	y;

	for (y = psBox->iTop; y < psBox->iEnd; y++)
	{
		for (x = psBox->iLeft; x < psBox->iRight; x++)
		{
			SetPixel(psBox, x, y, sColour);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Those across are thicker, and paler on top.
//
//////////////////////////////////////////////////////////////////////////
void CPanePainter::PaintBars(const SPaneLayout* psLayout)
{
	SPaneBox	sBar;
	int32		i;

	for (i = 1; i < psLayout->iColumns; i++)
	{
		sBar.iLeft = psLayout->aiColumns[i] - 1;
		sBar.iRight = psLayout->aiColumns[i];
		sBar.iTop = psLayout->aiRows[0];
		sBar.iEnd = psLayout->aiRows[psLayout->iRows];
		Fill(&sBar, GetColour(PANE_BAR_COLOUR));
	}
	for (i = 1; i < psLayout->iRows; i++)
	{
		sBar.iLeft = psLayout->aiColumns[0];
		sBar.iRight = psLayout->aiColumns[psLayout->iColumns];
		sBar.iTop = psLayout->aiRows[i] - psLayout->iCrossBar;
		sBar.iEnd = psLayout->aiRows[i];
		Fill(&sBar, GetColour(PANE_BAR_COLOUR));
		if (psLayout->iCrossBar > 1)
		{
			sBar.iEnd = sBar.iTop + 1;
			Fill(&sBar, GetColour(PANE_EDGE_COLOUR));
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Crossed wires, so thin that they're only some of a pixel.  They're not seen over an advert, that light comes through less.
//
//////////////////////////////////////////////////////////////////////////
void CPanePainter::PaintWire(const SPaneBox* psPane)
{
	int32	x;
	int32	y;

	for (y = psPane->iTop; y < psPane->iEnd; y++)
	{
		for (x = psPane->iLeft; x < psPane->iRight; x++)
		{
			if (((x + y) % PANE_WIRE_EVERY == 0) && ((x - y + GLASS_HEIGHT) % PANE_WIRE_EVERY == 0) && (Get8BitAlphaColour(mpasDest[y * GLASS_WIDTH + x]) <= Get8BitAlphaColour(GetPaneTint(GZ_Works, PL_Lit))))
			{
				SetPixel(psPane, x, y, SetAlpha(GetColour(PANE_WIRE_COLOUR), PANE_WIRE_ALPHA));
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CPanePainter::PaintCrack(const SPaneBox* psPane, SInt32Vec2 sFrom, SInt32Vec2 sTo)
{
	int32	iSteps;
	int32	i;

	iSteps = Greater(1, Greater(abs(sTo.x - sFrom.x), abs(sTo.y - sFrom.y)));
	for (i = 0; i <= iSteps; i++)
	{
		SetPixel(psPane, sFrom.x + (sTo.x - sFrom.x) * i / iSteps, sFrom.y + (sTo.y - sFrom.y) * i / iSteps, SetAlpha(GetColour(PANE_CRACK_COLOUR), PANE_CRACK_ALPHA));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// One from side to side, bent where the pane was hit, and another from there to the top or bottom.
//
//////////////////////////////////////////////////////////////////////////
void CPanePainter::PaintCracks(const SPaneBox* psPane)
{
	SInt32Vec2	sHit;
	SInt32Vec2	sLeft;
	SInt32Vec2	sRight;
	SInt32Vec2	sEnd;
	int32		iWide;
	int32		iHigh;

	iWide = psPane->iRight - psPane->iLeft;
	iHigh = psPane->iEnd - psPane->iTop;
	sHit.Init(psPane->iLeft + iWide / 4 + GetPick(iWide / 2 + 1), psPane->iTop + iHigh / 4 + GetPick(iHigh / 2 + 1));
	sLeft.Init(psPane->iLeft, sHit.y - iWide / 2 + GetPick(iWide / 2));
	sRight.Init(psPane->iRight - 1, sHit.y + GetPick(iWide));
	sEnd.y = (GetPick(2) == 0) ? psPane->iTop : (psPane->iEnd - 1);
	sEnd.x = sHit.x + (GetPick(3) - 1) * abs(sEnd.y - sHit.y) / 3;
	PaintCrack(psPane, sHit, sLeft);
	PaintCrack(psPane, sHit, sRight);
	PaintCrack(psPane, sHit, sEnd);
}


//////////////////////////////////////////////////////////////////////////
//
// All of a small pane, and the lower part of a tall one.
//
//////////////////////////////////////////////////////////////////////////
void CPanePainter::PaintPatch(const SPaneBox* psPane)
{
	const SPanePatch*	psPatch;
	SPaneBox			sPatch;
	int32				x;
	int32				y;

	psPatch = &gasPatches[GetPick(sizeof(gasPatches) / sizeof(SPanePatch))];
	sPatch = *psPane;
	sPatch.iTop = Greater(sPatch.iTop, sPatch.iEnd - 2 * (sPatch.iRight - sPatch.iLeft));
	for (y = sPatch.iTop; y < sPatch.iEnd; y++)
	{
		for (x = sPatch.iLeft; x < sPatch.iRight; x++)
		{
			SetPixel(&sPatch, x, y, GetColour((((psPatch->bAcross ? (y - sPatch.iTop) : (x - sPatch.iLeft)) % psPatch->iEvery) == psPatch->iEvery - 1) ? psPatch->uiLine : psPatch->uiColour));
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// With glass that isn't what the rest have.  It's as see-through.
//
//////////////////////////////////////////////////////////////////////////
void CPanePainter::PaintReplaced(const SPaneBox* psPane)
{
	ARGB32*	psPixel;
	ARGB32	sNew;
	int32	x;
	int32	y;

	sNew = SetAlpha(GetColour(gauiNewGlass[GetPick(sizeof(gauiNewGlass) / sizeof(uint32))]), 128);
	for (y = psPane->iTop; y < psPane->iEnd; y++)
	{
		for (x = psPane->iLeft; x < psPane->iRight; x++)
		{
			psPixel = &mpasDest[y * GLASS_WIDTH + x];
			*psPixel = SetAlpha(MixColour(sNew, *psPixel), Get8BitAlphaColour(*psPixel));
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Over what's there already, which is the glass's tint.  Nothing if it isn't a big window.
//
//////////////////////////////////////////////////////////////////////////
void CPanePainter::Paint(ARGB32* pasDest, EGlazing eGlazing, uint32 uiKind)
{
	const SPaneLayout*	psLayout;
	SPaneBox			sPane;
	int32				iPick;
	int32				iPane;

	psLayout = GetPaneLayout(eGlazing);
	if (psLayout == NULL)
	{
		return;
	}
	mpasDest = pasDest;
	muiChance = MixNumber(uiKind * GZ_Max + eGlazing);
	for (iPane = 0; iPane < psLayout->iRows * psLayout->iColumns; iPane++)
	{
		GetPane(&sPane, psLayout, iPane);
		iPick = GetPick(1000);
		iPick = (iPane == GetTiltingPane(eGlazing, uiKind)) ? 1000 : iPick;		//It's always whole.
		if (iPick < psLayout->iPatched)
		{
			PaintPatch(&sPane);
			continue;
		}
		iPick -= psLayout->iPatched;
		if (iPick < psLayout->iReplaced)
		{
			PaintReplaced(&sPane);
			continue;
		}
		if (eGlazing == GZ_Works)
		{
			PaintWire(&sPane);
		}
		if (iPick - psLayout->iReplaced < psLayout->iCracked)
		{
			PaintCracks(&sPane);
		}
	}
	PaintBars(psLayout);
}

