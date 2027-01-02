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
#include "SiberCityLib/AdvertPainter.h"
#include "SiberCityLib/CityMaker.h"
#include "SiberCityLib/CityNumbers.h"
#include "SiberCityLib/AreaPanes.h"
#include "SiberCityLib/BlindPainter.h"
#include "SiberCityLib/PanePainter.h"
#include "StandardLib/Objects.h"
#include "SupportLib/ImageChannel.h"
#include "TestCityHelpers.h"


#define WINDOWS_AREA_WIDE	500
#define WINDOWS_AREA_HIGH	360
#define WINDOWS_FLAT_COLOUR	0x4080c0
#define WINDOWS_NEAR		(1 << 28)
#define WINDOWS_ADVERTS		16
#define WINDOWS_ADVERT_CELLS	64


//Something of one colour over all of an area, as near as it's told to be.
class CTestFlat : public CAreaOver
{
public:
	int32	miDepth;

	void	DrawRows(const SAreaRows* psRows, CAreaGlow* pcGlow) override;
};


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CTestFlat::DrawRows(const SAreaRows* psRows, CAreaGlow* pcGlow)
{
	size	ui;

	for (ui = (size)psRows->iTop * psRows->iWidth; ui < (size)psRows->iEnd * psRows->iWidth; ui++)
	{
		psRows->puiColours[ui] = GetOrderedColour(GetColour(WINDOWS_FLAT_COLOUR), psRows->bBlueFirst);
		psRows->piDepths[ui] = miDepth;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// How many of a storey's pixels are glass.
//
//////////////////////////////////////////////////////////////////////////
static int32 CountGlass(uint8 uiStyle, EWallOpening eOpening, EWallFront eFront, EGlazing eExpected, bool bBandEnd = false)
{
	SGlazing	sGlazing;
	int32		iGlass;
	int32		iLevel;
	int32		i;

	iGlass = 0;
	for (iLevel = 0; iLevel < 2; iLevel++)
	{
		FindGlazing(&sGlazing, uiStyle, eOpening, eFront, iLevel == 1, bBandEnd);
		AssertInt(eExpected, sGlazing.eGlazing);
		for (i = 0; i < GLASS_WIDTH * GLASS_HEIGHT / 2; i++)
		{
			iGlass += sGlazing.IsGlass(i % GLASS_WIDTH, i / GLASS_WIDTH) ? 1 : 0;
		}
	}
	return iGlass;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void TestWindowGlazing(void)
{
	AssertInt(35 * 18, CountGlass(BS_ConcreteSlab, WO_Window, WF_Dark, GZ_Band));
	AssertInt(35 * 18, CountGlass(BS_ConcreteSlab, WO_Window, WF_Blind, GZ_Band));
	AssertInt(30 * 18, CountGlass(BS_ConcreteSlab, WO_Window, WF_Lit, GZ_Band, true));
	AssertInt(20 * 18, CountGlass(BS_RivetedPanels, WO_Window, WF_Lit, GZ_Small, true));		//It's in no band.
	AssertInt(35 * 84, CountGlass(BS_GlassTower, WO_Window, WF_Lit, GZ_Office));
	AssertInt(35 * 84, CountGlass(BS_WorksPanels, WO_Window, WF_Pipe, GZ_Works));
	AssertInt(0, CountGlass(BS_WorksPanels, WO_Window, WF_Fan, GZ_None));		//It's in a panel.
	AssertInt(35 * 84, CountGlass(BS_GlassTower, WO_Window, WF_Fan, GZ_Office));		//Which has none.
	AssertInt(20 * 18, CountGlass(BS_RivetedPanels, WO_Window, WF_Lit, GZ_Small));
	AssertInt(10 * 12, CountGlass(BS_RivetedPanels, WO_Window, WF_SmallLit, GZ_Small));
	AssertInt(2 * 10 * 18, CountGlass(BS_RivetedPanels, WO_Window, WF_Pair, GZ_Small));
	AssertInt(10 * 60, CountGlass(BS_RivetedPanels, WO_Window, WF_TallLit, GZ_Tall));
	AssertInt(30 * 36, CountGlass(BS_RivetedPanels, WO_Shop, WF_Lit, GZ_Shop));
	AssertInt(30 * 36, CountGlass(BS_RivetedPanels, WO_Shop, WF_Dark, GZ_Shop));
	AssertInt(0, CountGlass(BS_RivetedPanels, WO_Window, WF_Boarded, GZ_None));
	AssertInt(0, CountGlass(BS_RivetedPanels, WO_Window, WF_Pipe, GZ_None));
	AssertInt(0, CountGlass(BS_RivetedPanels, WO_Door, WF_Dark, GZ_None));
	AssertInt(0, CountGlass(BS_GlassTower, WO_Blank, WF_Dark, GZ_None));
}


//////////////////////////////////////////////////////////////////////////
//
// How many of a front's painted pixels are as bright as a light, or as a shop's, where nothing's seen through it.  The upper level has to have windows.
//
//////////////////////////////////////////////////////////////////////////
static int32 CountLitPaint(CFacades* pcFacades, uint8 uiStyle, EWallOpening eOpening, EWallFront eFront)
{
	SFinePattern		sPattern;
	SBuildingFeatures	sFeatures;
	const SFacade*		psFacade;
	uint16				auiKinds[PATTERN_SIZE * PATTERN_SIZE];
	ARGB32				sColour;
	int32				iUpper;
	int32				iSheet;
	int32				iLit;
	int32				i;

	iLit = 0;
	for (iUpper = 0; iUpper < 2; iUpper++)
	{
		memset(&sFeatures, 0, sizeof(SBuildingFeatures));
		sFeatures.uiPart = BP_Storey;
		sFeatures.uiStyle = uiStyle;
		sFeatures.uiUpper = (uint8)iUpper;
		sFeatures.uiWalls = 1 << CS_South;
		sFeatures.uiSide = CS_South;
		sFeatures.uiOpening = (uint8)eOpening;
		sFeatures.uiFront = (uint8)eFront;
		MakeBuildingPattern(&sFeatures, &sPattern);
		GetFacadeKinds(&sPattern, CS_South, auiKinds);
		psFacade = pcFacades->Find(auiKinds);
		AssertNotNull((void*)psFacade);
		AssertTrue(((psFacade->sGlazing.uiBoxes == 1) && (psFacade->sGlazing.bLit || (psFacade->sGlazing.eGlazing == GZ_Works))) || (iUpper == 0));		//The lower level may be all wall, and then it's any's.  A works' panes go by its room alone.
		for (i = 0; i < LOOK_SHEETS * FACADE_WIDTH * FACADE_HEIGHT; i++)
		{
			iSheet = i / (FACADE_WIDTH * FACADE_HEIGHT);
			sColour = psFacade->aasPixels[iSheet][i % (FACADE_WIDTH * FACADE_HEIGHT)];
			iLit += (!psFacade->sGlazing.IsGlass(i % FACADE_WIDTH, i / FACADE_WIDTH % FACADE_HEIGHT) && IsLitColour(sColour, 190, 80)) ? 1 : 0;
		}
	}
	return iLit;
}


//////////////////////////////////////////////////////////////////////////
//
// Every style's windows can be found in its painted walls, and nothing of a light that was painted behind one is left round it.
//
//////////////////////////////////////////////////////////////////////////
void TestWindowWalls(void)
{
	CFacades	cFacades;
	int32		iStyle;

	cFacades.Init(TEST_PICTURES);
	AssertTrue(cFacades.NumFacades() > 100);
	for (iStyle = 0; iStyle < BS_Max; iStyle++)
	{
		if ((iStyle != BS_Container) && (iStyle != BS_OldCapsule))		//Whose own paint is as bright.
		{
			AssertInt(0, CountLitPaint(&cFacades, (uint8)iStyle, WO_Window, WF_Lit));
			AssertInt(0, CountLitPaint(&cFacades, (uint8)iStyle, WO_Shop, WF_Lit));
			AssertInt(0, CountLitPaint(&cFacades, (uint8)iStyle, WO_Shop, WF_Blind));
		}
	}
	cFacades.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Behind the glass is the room, or the street if it's seen from inside: further away than the glass, or whatever's behind the picture.  A wall
// without a window has none, and how near it is is the same as when it isn't painted.
//
//////////////////////////////////////////////////////////////////////////
void TestWindowHoles(void)
{
	CFacades			cFacades;
	CColourPicture		cPicture;
	CDepthPicture		cDepths;
	CDepthPicture		cPlain;
	SFinePattern		sPattern;
	SBuildingFeatures	sFeatures;
	SWallGlass			sGlass;
	SGlassPixel*		psPixel;
	size				ui;
	int32				iTurn;
	int32				iNearer;
	int32				iDifferent;
	int32				iOnSide;
	int32				i;
	uint8				uiSides;

	cFacades.Init(TEST_PICTURES);
	cPicture.Init();
	cDepths.Init();
	cPlain.Init();
	memset(&sFeatures, 0, sizeof(SBuildingFeatures));
	sFeatures.uiPart = BP_Storey;
	sFeatures.uiStyle = BS_GlassTower;
	sFeatures.uiWalls = 1 << CS_South;
	sFeatures.uiSide = CS_South;
	MakeBuildingPattern(&sFeatures, &sPattern);
	uiSides = 0;
	for (iTurn = 0; iTurn < 4; iTurn++)
	{
		sGlass.Init();
		DrawGuide(&cPicture, &sPattern, (uint8)iTurn, SLOPE_FLAT, NULL, &cDepths, &cFacades, NULL, RP_Max, NULL, &sGlass);
		DrawGuide(&cPicture, &sPattern, (uint8)iTurn, SLOPE_FLAT, NULL, &cPlain);
		iNearer = 0;
		iOnSide = 0;
		for (ui = 0; ui < sGlass.asPixels.NumElements(); ui++)
		{
			psPixel = sGlass.asPixels.Get(ui);
			iNearer += (cDepths.Get(psPixel->uiX, psPixel->uiY) >= psPixel->uiDepth) ? 1 : 0;
			iOnSide += (psPixel->uiSide == sGlass.asPixels.Get(0)->uiSide) ? 1 : 0;
			cPlain.Set(psPixel->uiX, psPixel->uiY, cDepths.Get(psPixel->uiX, psPixel->uiY));
		}
		AssertInt(0, iNearer);
		AssertTrue(iOnSide > 0);
		AssertSize(iOnSide, sGlass.asPixels.NumElements());
		uiSides |= (uint8)(1 << sGlass.asPixels.Get(0)->uiSide);
		if (!IsSeenSide((ECitySide)sGlass.asPixels.Get(0)->uiSide))
		{
			sGlass.Kill();
			continue;		//It's seen from inside, where its glass was painted bigger.
		}
		AssertInt(35 * 36, iOnSide);		//The lower level of it.
		iDifferent = 0;
		for (i = 0; i < PICTURE_WIDTH * PICTURE_HEIGHT; i++)
		{
			if (((i % PICTURE_WIDTH < CELL_HALF_WIDTH) != (iTurn == 0)) || (i / PICTURE_WIDTH <= CELL_HALF_HEIGHT + Lesser(i % PICTURE_WIDTH, PICTURE_WIDTH - 1 - i % PICTURE_WIDTH) / 2))
			{
				continue;		//The end of a wall is always behind the next cell, and its top under the next level.
			}
			iDifferent += (cDepths.Get(i % PICTURE_WIDTH, i / PICTURE_WIDTH) != cPlain.Get(i % PICTURE_WIDTH, i / PICTURE_WIDTH)) ? 1 : 0;
		}
		AssertInt(0, iDifferent);
		sGlass.Kill();
	}

	AssertInt((1 << CS_Max) - 1, uiSides);

	//Nor has any style's, from inside or out, where another building's against it.
	sFeatures.uiBlank = 1 << CS_South;
	for (i = 0; i < BS_Max * 2 * 4; i++)
	{
		sFeatures.uiStyle = (uint8)(i / 8);
		sFeatures.uiUpper = (uint8)(i / 4 % 2);
		MakeBuildingPattern(&sFeatures, &sPattern);
		sGlass.Init();
		DrawGuide(&cPicture, &sPattern, (uint8)(i % 4), SLOPE_FLAT, NULL, NULL, &cFacades, NULL, RP_Max, NULL, &sGlass);
		AssertSize(0, sGlass.asPixels.NumElements());
		sGlass.Kill();
	}
	cPlain.Kill();
	cDepths.Kill();
	cPicture.Kill();
	cFacades.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// How many pixels of a guide with no paintings are of a kind, on walls that are seen from inside, and how many of those are still that plain
// colour with them.
//
//////////////////////////////////////////////////////////////////////////
static void CountPlain(CFacades* pcFacades, SBuildingFeatures* psFeatures, uint16 uiKind, int32* piAll, int32* piPlain)
{
	CColourPicture	cPlain;
	CColourPicture	cPainted;
	SFinePattern	sPattern;
	SFinePattern	sTurned;
	ARGB32			sColour;
	uint8			uiTurn;
	int32			x;
	int32			y;

	cPlain.Init();
	cPainted.Init();
	MakeBuildingPattern(psFeatures, &sPattern);
	for (uiTurn = 0; uiTurn < CS_Max; uiTurn++)
	{
		TurnPattern(&sTurned, &sPattern, uiTurn);
		if ((psFeatures->uiPart == BP_Storey) && (HasOutsideWall(&sTurned, CS_South) || HasOutsideWall(&sTurned, CS_East)))
		{
			continue;
		}
		DrawGuide(&cPlain, &sTurned, 0, SLOPE_FLAT, NULL);
		DrawGuide(&cPainted, &sTurned, 0, SLOPE_FLAT, NULL, NULL, pcFacades);
		for (y = 0; y < cPlain.GetHeight(); y++)
		{
			for (x = CELL_HALF_WIDTH / PATTERN_SIZE; x < cPlain.GetWidth() - CELL_HALF_WIDTH / PATTERN_SIZE; x++)		//The ends of the walls are behind the next cells.
			{
				sColour = cPlain.Get(x, y);
				if ((sColour == GetSideColour(uiKind, CS_South)) || (sColour == GetSideColour(uiKind, CS_East)))
				{
					(*piAll)++;
					*piPlain += (cPainted.Get(x, y) == sColour) ? 1 : 0;
				}
			}
		}
	}
	cPainted.Kill();
	cPlain.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// From inside, a door, a shutter, a lift's doors and what's over a door outside are never one plain colour.
//
//////////////////////////////////////////////////////////////////////////
static void TestInsidesPainted(void)
{
	static const uint8	auiOpenings[] = {WO_Door, WO_Shutter, WO_Door};
	static const uint16	auiKinds[] = {FK_Door, FK_RollerShutter, FK_FluorescentTube};
	CFacades			cFacades;
	SBuildingFeatures	sFeatures;
	int32				iAll;
	int32				iPlain;
	size				ui;
	int32				i;

	cFacades.Init(TEST_PICTURES);
	for (ui = 0; ui < sizeof(auiKinds) / sizeof(uint16); ui++)
	{
		iAll = 0;
		iPlain = 0;
		for (i = 0; i < BS_Max * 2; i++)
		{
			memset(&sFeatures, 0, sizeof(SBuildingFeatures));
			sFeatures.uiPart = BP_Storey;
			sFeatures.uiStyle = (uint8)(i / 2);
			sFeatures.uiUpper = (uint8)(i % 2);
			sFeatures.uiWalls = 1 << CS_South;
			sFeatures.uiSide = CS_South;
			sFeatures.uiOpening = auiOpenings[ui];
			if (!IsShackStyle(sFeatures.uiStyle))
			{
				CountPlain(&cFacades, &sFeatures, auiKinds[ui], &iAll, &iPlain);
			}
		}
		AssertTrue(iAll > 1000);
		AssertTrue(iPlain < iAll / 50);		//A painting may have a pixel or two of the same colour.
	}

	memset(&sFeatures, 0, sizeof(SBuildingFeatures));
	sFeatures.uiPart = BP_Lift;
	sFeatures.uiSide = CS_South;
	iAll = 0;
	iPlain = 0;
	for (i = 0; i < 4; i++)
	{
		sFeatures.uiUpper = (uint8)(i % 2);
		sFeatures.uiFront = (uint8)((i < 2) ? 0 : LIFT_GOODS);
		CountPlain(&cFacades, &sFeatures, FK_LiftDoor, &iAll, &iPlain);
		CountPlain(&cFacades, &sFeatures, FK_LiftCallPanel, &iAll, &iPlain);
	}
	AssertTrue(iAll > 1000);
	AssertTrue(iPlain < iAll / 50);
	cFacades.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A saw-toothed roof's glass is seen through to what's under the roof, all along it but where the tooth ends, and it's a darker grey than a window's.
//
//////////////////////////////////////////////////////////////////////////
void TestWindowRoofs(void)
{
	static const uint8	auiEnds[4] = {0, 1 << CS_North, 1 << CS_South, (1 << CS_North) | (1 << CS_South)};
	static const int32	aiWide[4] = {35, 35, 30, 30};		//There's a post between each two, on the north.
	CFacades			cFacades;
	CColourPicture		cPicture;
	SFinePattern		sPattern;
	SBuildingFeatures	sFeatures;
	SWallGlass			sGlass;
	SGlassPixel*		psPixel;
	ARGB32				sTint;
	size				ui;
	int32				iClear;
	int32				i;

	cFacades.Init(TEST_PICTURES);
	cPicture.Init();
	memset(&sFeatures, 0, sizeof(SBuildingFeatures));
	sFeatures.uiPart = BP_Roof;
	sFeatures.uiStyle = BS_WorksPanels;
	sFeatures.uiThing = RT_SawHigh;
	for (i = 0; i < 4; i++)
	{
		sFeatures.uiBlank = auiEnds[i];
		MakeBuildingPattern(&sFeatures, &sPattern);
		sGlass.Init();
		DrawGuide(&cPicture, &sPattern, 0, SLOPE_FLAT, NULL, NULL, &cFacades, NULL, RP_Max, NULL, &sGlass);
		AssertInt(GZ_Roof, sGlass.asGlazing[CS_East].eGlazing);
		AssertSize(aiWide[i] * 24, sGlass.asPixels.NumElements());
		iClear = 0;
		for (ui = 0; ui < sGlass.asPixels.NumElements(); ui++)
		{
			psPixel = sGlass.asPixels.Get(ui);
			iClear += (cPicture.Get(psPixel->uiX, psPixel->uiY) == COLOUR_CLEAR) ? 1 : 0;
		}
		AssertBool((auiEnds[i] & (1 << CS_North)) == 0, iClear > (int32)sGlass.asPixels.NumElements() / 2);		//Or its end's what is seen.
		sGlass.Kill();
	}

	sFeatures.uiThing = RT_SawLow;
	MakeBuildingPattern(&sFeatures, &sPattern);
	sGlass.Init();
	DrawGuide(&cPicture, &sPattern, 0, SLOPE_FLAT, NULL, NULL, &cFacades, NULL, RP_Max, NULL, &sGlass);
	AssertSize(0, sGlass.asPixels.NumElements());
	sGlass.Kill();
	cPicture.Kill();
	cFacades.Kill();

	sTint = GetPaneTint(GZ_Roof, PL_Dark);
	AssertTrue(Get8BitAlphaColour(sTint) > Get8BitAlphaColour(GetPaneTint(GZ_Works, PL_Dark)));
	AssertTrue(Get8BitAlphaColour(sTint) < 255);
}


//////////////////////////////////////////////////////////////////////////
//
// How many of a pane's pixels aren't the plain tint.
//
//////////////////////////////////////////////////////////////////////////
static int32 CountMarked(const ARGB32* pasPicture, const SPaneLayout* psLayout, int32 iColumn, int32 iRow, ARGB32 sTint)
{
	int32	iMarked;
	int32	x;
	int32	y;

	iMarked = 0;
	for (y = psLayout->aiRows[iRow]; y < psLayout->aiRows[iRow + 1] - psLayout->iCrossBar; y++)
	{
		for (x = psLayout->aiColumns[iColumn]; x < psLayout->aiColumns[iColumn + 1] - 1; x++)
		{
			iMarked += (pasPicture[y * GLASS_WIDTH + x] != sTint) ? 1 : 0;
		}
	}
	return iMarked;
}


//////////////////////////////////////////////////////////////////////////
//
// Between every two panes of a big window is a bar that nothing's seen through, one pixel wide upright and never thinner across.  Most panes are
// whole, but not all are, and it's the same ones whether the light's on or not.
//
//////////////////////////////////////////////////////////////////////////
static void CheckPanes(EGlazing eGlazing)
{
	const SPaneLayout*	psLayout;
	ARGB32				asLit[GLASS_WIDTH * GLASS_HEIGHT];
	ARGB32				asDark[GLASS_WIDTH * GLASS_HEIGHT];
	CPanePainter		cPainter;
	int32				iKind;
	int32				iOpen;
	int32				iOther;
	int32				iWhole;
	int32				iMarked;
	int32				iPanes;
	int32				iWire;
	int32				i;
	int32				x;
	int32				y;

	psLayout = GetPaneLayout(eGlazing);
	AssertNotNull((void*)psLayout);
	AssertTrue(psLayout->iCrossBar >= 1);
	iOpen = 0;
	iOther = 0;
	iWhole = 0;
	iMarked = 0;
	for (iKind = 0; iKind < PANE_KINDS; iKind++)
	{
		for (i = 0; i < GLASS_WIDTH * GLASS_HEIGHT; i++)
		{
			asLit[i] = GetPaneTint(eGlazing, PL_Lit);
			asDark[i] = GetPaneTint(eGlazing, PL_Dark);
		}
		cPainter.Paint(asLit, eGlazing, (uint32)iKind);
		cPainter.Paint(asDark, eGlazing, (uint32)iKind);
		for (i = 0; i < GLASS_WIDTH * GLASS_HEIGHT; i++)
		{
			iOther += ((Get8BitAlphaColour(asLit[i]) != Get8BitAlphaColour(asDark[i])) || ((Get8BitAlphaColour(asLit[i]) == 255) && (asLit[i] != asDark[i]))) ? 1 : 0;
		}
		for (y = psLayout->aiRows[0]; y < psLayout->aiRows[psLayout->iRows] - psLayout->iCrossBar; y++)
		{
			for (x = 1; x < psLayout->iColumns; x++)
			{
				iOpen += (Get8BitAlphaColour(asLit[y * GLASS_WIDTH + psLayout->aiColumns[x] - 1]) != 255) ? 1 : 0;
			}
		}
		for (x = psLayout->aiColumns[0]; x < psLayout->aiColumns[psLayout->iColumns] - 1; x++)
		{
			for (y = 1; y < psLayout->iRows; y++)
			{
				iOpen += (Get8BitAlphaColour(asLit[(psLayout->aiRows[y] - psLayout->iCrossBar) * GLASS_WIDTH + x]) != 255) ? 1 : 0;
				iOpen += (Get8BitAlphaColour(asLit[(psLayout->aiRows[y] - 1) * GLASS_WIDTH + x]) != 255) ? 1 : 0;
			}
		}
		for (y = 0; y < psLayout->iRows; y++)
		{
			for (x = 0; x < psLayout->iColumns; x++)
			{
				iWire = (eGlazing == GZ_Works) ? 6 : 0;		//As many crossings as there are in one at the least.
				i = CountMarked(asLit, psLayout, x, y, GetPaneTint(eGlazing, PL_Lit));
				iWhole += (i <= 2 * iWire) ? 1 : 0;
				iMarked += (i > 2 * iWire) ? 1 : 0;
			}
		}
	}
	iPanes = PANE_KINDS * psLayout->iColumns * psLayout->iRows;
	AssertInt(0, iOpen);
	AssertInt(0, iOther);
	AssertInt(iPanes, iWhole + iMarked);
	AssertTrue(iMarked > 0);
	AssertTrue(iWhole > iPanes * 3 / 4);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void TestWindowPanes(void)
{
	AssertNull((void*)GetPaneLayout(GZ_Small));
	AssertNull((void*)GetPaneLayout(GZ_Band));
	CheckPanes(GZ_Office);
	CheckPanes(GZ_Works);
	CheckPanes(GZ_Shop);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static void PaintAdvert(ARGB32* pasDest, EGlazing eGlazing, int32 iAdvert, EPaneLight eLight)
{
	CAdvertPainter	cPainter;
	int32			i;

	for (i = 0; i < GLASS_WIDTH * GLASS_HEIGHT; i++)
	{
		pasDest[i] = GetPaneTint(eGlazing, eLight);
	}
	cPainter.Paint(pasDest, eGlazing, iAdvert, (eLight == PL_Lit) ? 100 : 0);
}


//////////////////////////////////////////////////////////////////////////
//
// Each of a kind of window's adverts is like no other, is seen through, is where it is whatever the light, and is far brighter with one behind it.  Some
// are on one pane and some go over several.
//
//////////////////////////////////////////////////////////////////////////
static void CheckAdverts(EGlazing eGlazing)
{
	const SPaneLayout*	psLayout;
	ARGB32				aasLit[WINDOWS_ADVERTS][GLASS_WIDTH * GLASS_HEIGHT];
	ARGB32				asDark[GLASS_WIDTH * GLASS_HEIGHT];
	int64				iBright;
	int64				iUnlit;
	int32				iAdvert;
	int32				iOther;
	int32				iMoved;
	int32				iSolid;
	int32				iPanes;
	int32				iOne;
	int32				i;

	psLayout = GetPaneLayout(eGlazing);
	AssertTrue(GetNumAdverts(eGlazing) <= WINDOWS_ADVERTS);
	iMoved = 0;
	iSolid = 0;
	iOne = 0;
	for (iAdvert = 0; iAdvert < GetNumAdverts(eGlazing); iAdvert++)
	{
		PaintAdvert(aasLit[iAdvert], eGlazing, iAdvert, PL_Lit);
		PaintAdvert(asDark, eGlazing, iAdvert, PL_Dark);
		iBright = 0;
		iUnlit = 0;
		for (i = 0; i < GLASS_WIDTH * GLASS_HEIGHT; i++)
		{
			iMoved += (Get8BitAlphaColour(aasLit[iAdvert][i]) != Get8BitAlphaColour(asDark[i])) ? 1 : 0;
			iSolid += (Get8BitAlphaColour(aasLit[iAdvert][i]) == 255) ? 1 : 0;
			if (aasLit[iAdvert][i] != GetPaneTint(eGlazing, PL_Lit))
			{
				iBright += GetBrightest(aasLit[iAdvert][i]);
				iUnlit += GetBrightest(asDark[i]);
			}
		}
		AssertTrue(iBright > iUnlit * 2);
		for (iOther = 0; iOther < iAdvert; iOther++)
		{
			AssertTrue(memcmp(aasLit[iAdvert], aasLit[iOther], sizeof(asDark)) != 0);
		}
		iPanes = 0;
		for (i = 0; i < psLayout->iColumns * psLayout->iRows; i++)
		{
			iPanes += (CountMarked(aasLit[iAdvert], psLayout, i % psLayout->iColumns, i / psLayout->iColumns, GetPaneTint(eGlazing, PL_Lit)) > 0) ? 1 : 0;
		}
		AssertTrue(iPanes > 0);
		iOne += (iPanes == 1) ? 1 : 0;
	}
	AssertInt(0, iMoved);
	AssertInt(0, iSolid);
	AssertTrue(iOne < GetNumAdverts(eGlazing));
}


//////////////////////////////////////////////////////////////////////////
//
// 1 in 4 of the windows of shops and works have an advert, fewer of offices' and none of homes', and no two next to each other have the same one.
//
//////////////////////////////////////////////////////////////////////////
void TestWindowAdverts(void)
{
	int32	aiHave[GZ_Max];
	int32	iGlazing;
	int32	iWindows;
	int32	iSame;
	uint16	x;
	uint16	y;
	uint16	uiLevel;
	uint32	uiKind;

	memset(aiHave, 0, sizeof(aiHave));
	iWindows = 0;
	iSame = 0;
	for (uiLevel = 0; uiLevel < 4 * LEVELS_IN_STOREY; uiLevel++)
	{
		for (y = 0; y < WINDOWS_ADVERT_CELLS; y++)
		{
			for (x = 0; x < WINDOWS_ADVERT_CELLS; x++)
			{
				uiKind = GetPanesNumber(x, y, uiLevel) % PANE_KINDS;
				AssertInt((int32)uiKind, (int32)(GetPanesNumber(x, y, uiLevel / LEVELS_IN_STOREY * LEVELS_IN_STOREY) % PANE_KINDS));
				iSame += (uiKind == GetPanesNumber(x + 1, y, uiLevel) % PANE_KINDS) ? 1 : 0;
				iSame += (uiKind == GetPanesNumber(x, y + 1, uiLevel) % PANE_KINDS) ? 1 : 0;
				iSame += (uiKind == GetPanesNumber(x, y, uiLevel + LEVELS_IN_STOREY) % PANE_KINDS) ? 1 : 0;
				for (iGlazing = 0; iGlazing < GZ_Max; iGlazing++)
				{
					aiHave[iGlazing] += (GetAdvert((EGlazing)iGlazing, uiKind) != NO_ADVERT) ? 1 : 0;
				}
				iWindows++;
			}
		}
	}
	AssertInt(0, iSame);
	AssertInt(0, aiHave[GZ_Small] + aiHave[GZ_Band] + aiHave[GZ_Tall]);
	AssertTrue((aiHave[GZ_Shop] > iWindows * 23 / 100) && (aiHave[GZ_Shop] < iWindows * 27 / 100));
	AssertInt(aiHave[GZ_Shop], aiHave[GZ_Works]);
	AssertTrue((aiHave[GZ_Office] > 0) && (aiHave[GZ_Office] < aiHave[GZ_Shop] / 2));
	CheckAdverts(GZ_Shop);
	CheckAdverts(GZ_Works);
	CheckAdverts(GZ_Office);
}


//////////////////////////////////////////////////////////////////////////
//
// Nothing's seen through one, it's brighter with a light behind it, and no two kinds are alike.
//
//////////////////////////////////////////////////////////////////////////
static void TestBlindPictures(void)
{
	ARGB32	aasLit[BLIND_KINDS][GLASS_WIDTH * GLASS_HEIGHT];
	ARGB32	asDark[GLASS_WIDTH * GLASS_HEIGHT];
	int32	iBlind;
	int32	iOther;
	int32	iOpen;
	int32	iDarker;
	int32	i;

	iOpen = 0;
	iDarker = 0;
	for (iBlind = 0; iBlind < BLIND_KINDS; iBlind++)
	{
		PaintBlind(aasLit[iBlind], iBlind, 100);
		PaintBlind(asDark, iBlind, 0);
		for (i = 0; i < GLASS_WIDTH * GLASS_HEIGHT; i++)
		{
			iOpen += ((Get8BitAlphaColour(aasLit[iBlind][i]) != 255) || (Get8BitAlphaColour(asDark[i]) != 255)) ? 1 : 0;
			iDarker += (GetBrightest(asDark[i]) < GetBrightest(aasLit[iBlind][i])) ? 1 : 0;
		}
		for (iOther = 0; iOther < iBlind; iOther++)
		{
			AssertTrue(memcmp(aasLit[iBlind], aasLit[iOther], sizeof(asDark)) != 0);
		}
	}
	AssertInt(0, iOpen);
	AssertInt(BLIND_KINDS * GLASS_WIDTH * GLASS_HEIGHT, iDarker);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether anybody who's in a room, and not on their way through it, has little on or is in bed asleep.
//
//////////////////////////////////////////////////////////////////////////
static bool HasPrivate(CCityBehaviour* pcPeople, CCity* pcCity, uint16 uiRoom)
{
	SInt32Vec2	sCell;
	SRoomCell*	psCell;
	uint8		uiDress;
	uint16		uiWho;
	uint8		uiLeg;

	for (uiWho = 0; uiWho < pcPeople->NumWhos(); uiWho++)
	{
		uiDress = pcPeople->GetPerson(uiWho)->uiDress;
		uiLeg = pcPeople->GetWalkers()->Get(uiWho)->uiLeg;
		if (((uiDress != PDR_Bare) && (uiDress != PDR_Wash) && ((uiDress != PDR_Bed) || !pcPeople->IsAsleep(uiWho))) || ((uiLeg != WK_None) && (uiLeg != WK_Waiting) && (uiLeg != WK_Indoors)))
		{
			continue;
		}
		sCell = GetPlaceCell(pcPeople->GetPlace(uiWho));
		psCell = pcCity->GetRooms()->GetCell(sCell.x, sCell.y, GetPlaceStorey(pcPeople->GetPlace(uiWho)));
		if ((psCell != NULL) && (psCell->uiRoom == uiRoom))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Late in the evening blinds are down in every room where somebody wouldn't be seen and up in every other, as they are from the start, and those that
// move are a little further each tick until they're all the way.
//
//////////////////////////////////////////////////////////////////////////
static void TestBlindsMove(void)
{
	CCity					cCity;
	Ptr<CCitySimulation>	pSimulation;
	CCityBehaviour*			pcPeople;
	CArrayTemplate<int32>	aiWas;
	int32					iBlinds;
	int32					iTick;
	int32					iWrong;
	int32					iJumps;
	int32					iMoving;
	int32					iDown;
	uint16					uiRoom;

	cCity.Init();
	MakeCity(&cCity, 9, 128, 96, 40);
	pSimulation = OPMalloc<CCitySimulation>(&cCity, 22 * 60);
	pcPeople = pSimulation->GetBehaviour();
	InitFilled(&aiWas, cCity.GetRooms()->NumRooms(), 0);
	iWrong = 0;
	iDown = 0;
	for (uiRoom = 0; uiRoom < cCity.GetRooms()->NumRooms(); uiRoom++)
	{
		iBlinds = pcPeople->GetRoomsNow()->GetBlinds(uiRoom);
		iWrong += (iBlinds != (HasPrivate(pcPeople, &cCity, uiRoom) ? BLINDS_DOWN : 0)) ? 1 : 0;
		iDown += (iBlinds != 0) ? 1 : 0;
		*aiWas.Get(uiRoom) = iBlinds;
	}
	AssertInt(0, iWrong);
	AssertTrue((iDown > 10) && (iDown < (int32)cCity.GetRooms()->NumRooms() / 2));

	iJumps = 0;
	iMoving = 0;
	for (iTick = 0; iTick < 30 * TICKS_IN_MINUTE; iTick++)
	{
		pSimulation->Tick();
		for (uiRoom = 0; uiRoom < cCity.GetRooms()->NumRooms(); uiRoom++)
		{
			iBlinds = pcPeople->GetRoomsNow()->GetBlinds(uiRoom);
			iMoving += (iBlinds != *aiWas.Get(uiRoom)) ? 1 : 0;
			iJumps += (abs(iBlinds - *aiWas.Get(uiRoom)) > 1) ? 1 : 0;
			*aiWas.Get(uiRoom) = iBlinds;
		}
	}
	AssertInt(0, iJumps);
	AssertTrue(iMoving > 5 * BLINDS_DOWN);
	aiWas.Kill();
	pSimulation = NULL;
	cCity.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void TestWindowBlinds(void)
{
	TestBlindPictures();
	TestBlindsMove();
}


//////////////////////////////////////////////////////////////////////////
//
// How many of the pixels that windows are over aren't the colour that one, or some, of them would make of one that's flat.
//
//////////////////////////////////////////////////////////////////////////
static int32 CountTinted(Ptr<CCityArea> pArea)
{
	CArrayTemplate<uint32>	auiColours;
	size					ui;
	int32					iTinted;

	KeepColours(pArea->GetImage(), &auiColours);
	iTinted = 0;
	for (ui = 0; ui < auiColours.NumElements(); ui++)
	{
		iTinted += (*auiColours.Get(ui) != (GetColour(WINDOWS_FLAT_COLOUR) & 0xffffff)) ? 1 : 0;
	}
	auiColours.Kill();
	return iTinted;
}


//////////////////////////////////////////////////////////////////////////
//
// Glass is over whatever's behind it, whoever's in the room among that, and not over what's in front.  A window's lit if its room is, and a shop's shutter is down if
// its isn't.  It's the same however many threads there are.
//
//////////////////////////////////////////////////////////////////////////
void TestWindowsDrawn(void)
{
	CCity					cCity;
	CPictureStore			cStore;
	CCityThreads			cThreads;
	CAreaPanes				cPanes;
	CTestFlat				cFlat;
	CPanePictures			cPictures;
	Ptr<CCitySimulation>	pSimulation;
	Ptr<CCityArea>			pOne;
	Ptr<CCityArea>			pMany;
	CArrayTemplate<uint32>	auiColours;
	SAreaPane*				psPane;
	const SGlazing*			psGlazing;
	SInt32Vec2				sMiddle;
	size					ui;
	int32					iLit;
	int32					iDark;
	int32					iWrong;
	int32					iSide;
	bool					bLit;

	cCity.Init();
	MakeCity(&cCity, 9, 128, 96, 40);
	cStore.Init(cCity.GetGrid(), cCity.GetPictures(), TEST_PICTURES);
	pSimulation = OPMalloc<CCitySimulation>(&cCity, 20 * 60);
	TickMinutes(&pSimulation, 2);
	cThreads.Init(8);
	cPanes.Init(&cStore, cCity.GetRooms());
	cPictures.Init(&cStore);
	gcObjects.DisableValidation();
	pOne = OTMalloc<CCityArea>(cCity.GetGrid(), &cStore, WINDOWS_AREA_WIDE, WINDOWS_AREA_HIGH);
	pMany = OTMalloc<CCityArea>(cCity.GetGrid(), &cStore, WINDOWS_AREA_WIDE, WINDOWS_AREA_HIGH, &cThreads);
	iLit = 0;
	iDark = 0;
	iWrong = 0;
	for (sMiddle.Init(24, 24); sMiddle.y < 96; sMiddle.y += 24)
	{
		for (sMiddle.x = 24; sMiddle.x < 128; sMiddle.x += 32)
		{
			pOne->Choose(sMiddle, CITY_AREA_ALL_LEVELS, SInt32Vec2(0, 0), CITY_AREA_OWN_GROUND);
			pMany->Choose(sMiddle, CITY_AREA_ALL_LEVELS, SInt32Vec2(0, 0), CITY_AREA_OWN_GROUND);
			cPanes.Find(pMany, &cThreads);
			cPanes.Choose(&pSimulation, 1000, NULL);
			for (ui = 0; ui < cPanes.NumPanes(); ui++)
			{
				psPane = cPanes.GetPane(ui);
				for (iSide = 0; (iSide < CS_Max) && (psPane->uiRoom != CITY_NONE); iSide++)
				{
					psGlazing = &cPanes.GetGlass(psPane->uiPicture)->sGlass.asGlazing[iSide];
					if ((psGlazing->eGlazing == GZ_None) || (psGlazing->eGlazing == GZ_Shop))
					{
						continue;
					}
					bLit = pSimulation->GetBehaviour()->GetRoomsNow()->IsLit(psPane->uiRoom);
					iLit += bLit ? 1 : 0;
					iDark += bLit ? 0 : 1;
					iWrong += ((psPane->auiBlinds[iSide] != 0) != (pSimulation->GetBehaviour()->GetRoomsNow()->GetBlinds(psPane->uiRoom) != 0)) ? 1 : 0;
					iWrong += (memcmp(psPane->apasPictures[iSide], cPictures.Get(psGlazing, !IsSeenSide((ECitySide)iSide) ? PL_Inside : (bLit ? PL_Lit : PL_Dark), psPane->uiPanes + (uint32)iSide * 2), sizeof(ARGB32) * GLASS_WIDTH * GLASS_HEIGHT) != 0) ? 1 : 0;
				}
			}
			pOne->Draw(&cPanes);
			pMany->Draw(&cPanes);
			KeepColours(pOne->GetImage(), &auiColours);
			AssertInt(0, CountChangedColours(pMany->GetImage(), &auiColours));
			auiColours.Kill();
		}
	}
	AssertInt(0, iWrong);
	AssertTrue(iLit > 50);
	AssertTrue(iDark > 50);

	cFlat.miDepth = 0;
	cPanes.Choose(&pSimulation, 1000, &cFlat);
	pMany->Draw(&cPanes);
	AssertTrue(CountTinted(pMany) > 1000);
	cFlat.miDepth = WINDOWS_NEAR;
	pMany->Draw(&cPanes);
	AssertInt(0, CountTinted(pMany));

	gcObjects.EnableValidation();
	pMany = NULL;
	pOne = NULL;
	cPictures.Kill();
	cPanes.Kill();
	cThreads.Kill();
	pSimulation = NULL;
	cStore.Kill();
	cCity.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The glass of one level of a wall, by how it's painted, or NULL.
//
//////////////////////////////////////////////////////////////////////////
static const SGlazing* FindWallGlass(CCityGrid* pcGrid, CFacades* pcFacades, int32 x, int32 y, int32 iLevel, ECitySide eSide)
{
	SFinePattern	sPattern;
	const SFacade*	psFacade;
	uint16			auiKinds[PATTERN_SIZE * PATTERN_SIZE];
	int32			i;

	memset(&sPattern, 0, sizeof(SFinePattern));
	for (i = 0; i < PATTERN_SIZE * PATTERN_SIZE; i++)
	{
		//Only the wall's layer of it.
		sPattern.auiKinds[GetFineIndex((eSide == CS_East) ? PATTERN_SIZE - 1 : i % PATTERN_SIZE, (eSide == CS_East) ? i % PATTERN_SIZE : PATTERN_SIZE - 1, i / PATTERN_SIZE)] =
			pcGrid->GetPatternKind(x * PATTERN_SIZE + ((eSide == CS_East) ? PATTERN_SIZE - 1 : i % PATTERN_SIZE), y * PATTERN_SIZE + ((eSide == CS_East) ? i % PATTERN_SIZE : PATTERN_SIZE - 1), pcGrid->GetBase(x, y) + iLevel * PATTERN_SIZE + i / PATTERN_SIZE);
	}
	GetFacadeKinds(&sPattern, eSide, auiKinds);
	psFacade = pcFacades->Find(auiKinds);
	return ((psFacade != NULL) && (psFacade->sGlazing.uiBoxes != 0)) ? &psFacade->sGlazing : NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// How many of the fine cells of a prop that's on a wall are over that wall's glass, but for those that are only over some of it.
//
//////////////////////////////////////////////////////////////////////////
static int32 CountOverGlass(CCityGrid* pcGrid, CFacades* pcFacades, int32 x, int32 y, SCityProp* psProp)
{
	const SPropShape*	psShape;
	const SGlazing*		psGlazing;
	SInt32Vec3			sPlace;
	ECitySide			eSide;
	uint8				uiTurn;
	int32				iAcross;
	int32				iGlass;
	int32				iOver;
	int32				iUp;
	int32				i;
	int32				j;
	int32				k;
	int32				z;

	uiTurn = (uint8)(psProp->uiPlace >> PROP_TURN_SHIFT);
	eSide = GetOppositeSide((ECitySide)uiTurn);
	psShape = pcGrid->GetPropTable()->Get(psProp->uiProp);
	sPlace = pcGrid->GetPropPlace(x, y, psProp);
	iOver = 0;
	for (z = 0; z < psShape->iHeight; z++)
	{
		iUp = sPlace.z + z - pcGrid->GetBase(x - ((eSide == CS_East) ? 1 : 0), y - ((eSide == CS_South) ? 1 : 0));
		psGlazing = (iUp >= 0) ? FindWallGlass(pcGrid, pcFacades, x - ((eSide == CS_East) ? 1 : 0), y - ((eSide == CS_South) ? 1 : 0), iUp / PATTERN_SIZE, eSide) : NULL;
		for (k = 0; (psGlazing != NULL) && (k < psShape->asSizes[uiTurn].x * psShape->asSizes[uiTurn].y); k++)
		{
			i = k % psShape->asSizes[uiTurn].x;
			j = k / psShape->asSizes[uiTurn].x;
			if (pcGrid->GetPropTable()->GetKind(psProp->uiProp, uiTurn, i, j, z) == FK_Air)
			{
				continue;
			}
			iAcross = (eSide == CS_East) ? (PATTERN_SIZE - 1 - (sPlace.y + j) % PATTERN_SIZE) : ((sPlace.x + i) % PATTERN_SIZE);
			iGlass = 0;
			for (i = 0; i < 30; i++)
			{
				iGlass += psGlazing->IsGlass(iAcross * 5 + i % 5, (PATTERN_SIZE - 1 - iUp % PATTERN_SIZE) * 6 + i / 5) ? 1 : 0;
			}
			iOver += (iGlass > 12) ? 1 : 0;
		}
	}
	return iOver;
}


//////////////////////////////////////////////////////////////////////////
//
// What must never be over a window.
//
//////////////////////////////////////////////////////////////////////////
static bool IsKeptOffGlass(uint16 uiProp)
{
	return ((uiProp >= PR_Posters) && (uiProp <= PR_GraffitiTwo)) || (uiProp == PR_WallDuct) || (uiProp == PR_WallCables) || (uiProp == PR_WallCooler) || ((uiProp >= PR_WallRiser) && (uiProp <= PR_WallLamp)) ||
		((uiProp >= PR_NeonBowlPink) && (uiProp < PR_NeonDoorwayPink)) || ((uiProp >= PR_DeadBowl) && (uiProp <= PR_DeadBladeBars)) || ((uiProp >= PR_BladeSign) && (uiProp < PR_CablesAcross)) || ((uiProp >= PR_PipeRun) && (uiProp <= PR_WallDuctEnd)) || (uiProp == PR_MeterTangle) || IsCarSign(uiProp) || IsShopNeon(uiProp);
}


//////////////////////////////////////////////////////////////////////////
//
// Every tooth of the city's roofs is closed where the next cell isn't some of the same one.  Or its room would be seen from the
// side, and what's hung on a wall beside it would be in it.
//
//////////////////////////////////////////////////////////////////////////
static void TestRoofEnds(CCityGrid* pcGrid)
{
	int32	iTeeth;
	int32	iOpen;
	int32	iLevel;
	int32	iAt;
	int32	x;
	int32	y;

	iTeeth = 0;
	iOpen = 0;
	for (y = 1; y < pcGrid->GetDepth() - 1; y++)
	{
		for (x = 1; x < pcGrid->GetWidth() - 1; x++)
		{
			for (iLevel = pcGrid->GetGroundLevel(x, y); iLevel < pcGrid->GetLevels(x, y); iLevel++)
			{
				iAt = pcGrid->GetBase(x, y) + iLevel * PATTERN_SIZE;
				if ((pcGrid->GetPatternKind(x * PATTERN_SIZE + 7, y * PATTERN_SIZE + 4, iAt + ROOF_GLASS_Z) != FK_WiredGlass) || (pcGrid->GetPatternKind(x * PATTERN_SIZE + 4, y * PATTERN_SIZE + 4, iAt) != FK_Air) ||
					(pcGrid->GetPatternKind(x * PATTERN_SIZE + 4, y * PATTERN_SIZE + 4, iAt + 5) != FK_CorrugatedSteel))
				{
					continue;
				}
				iTeeth++;
				if (pcGrid->GetPatternKind(x * PATTERN_SIZE + 4, y * PATTERN_SIZE + 7, iAt + ROOF_GLASS_Z) == FK_Air)
				{
					iOpen += (pcGrid->GetPatternKind(x * PATTERN_SIZE + 7, (y + 1) * PATTERN_SIZE + 4, iAt + ROOF_GLASS_Z) != FK_WiredGlass) ? 1 : 0;
				}
				if (pcGrid->GetPatternKind(x * PATTERN_SIZE, y * PATTERN_SIZE + 4, iAt + 1) == FK_Air)
				{
					iOpen += (pcGrid->GetPatternKind(x * PATTERN_SIZE - 1, y * PATTERN_SIZE + 4, iAt + 3) != FK_CorrugatedSteel) ? 1 : 0;		//The top of its other half.
				}
			}
		}
	}
	AssertTrue(iTeeth > 300);
	AssertInt(0, iOpen);
}


//////////////////////////////////////////////////////////////////////////
//
// Lamps, machines, signs, posters and pipes are on the wall between the windows, and there are still plenty of them.
//
//////////////////////////////////////////////////////////////////////////
void TestWindowsClear(void)
{
	CCity			cCity;
	CFacades		cFacades;
	SCityProp*		psProp;
	size			uiProps;
	int32			iHung;
	int32			iSigns;
	int32			iOver;
	int32			x;
	int32			y;

	cCity.Init();
	MakeCity(&cCity, 9, 192, 192, 40);
	cFacades.Init(TEST_PICTURES);
	iHung = 0;
	iSigns = 0;
	iOver = 0;
	for (y = 1; y < cCity.GetGrid()->GetDepth(); y++)
	{
		for (x = 1; x < cCity.GetGrid()->GetWidth(); x++)
		{
			for (uiProps = cCity.GetGrid()->GetProps(x, y, &psProp); uiProps > 0; uiProps--)
			{
				if (IsKeptOffGlass(psProp->uiProp) && (((psProp->uiPlace >> PROP_TURN_SHIFT) == CS_North) || ((psProp->uiPlace >> PROP_TURN_SHIFT) == CS_West)))
				{
					iHung++;
					iSigns += IsNeon(psProp->uiProp) ? 1 : 0;
					iOver += (CountOverGlass(cCity.GetGrid(), &cFacades, x, y, psProp) > 0) ? 1 : 0;
				}
				psProp++;
			}
		}
	}
	AssertInt(0, iOver);
	AssertTrue(iHung > 500);
	AssertTrue(iSigns > 100);
	TestRoofEnds(cCity.GetGrid());
	cFacades.Kill();
	cCity.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void TestWindows(void)
{
	BeginTests();

	ObjectsInit();
	ImageChannelDescriptorInit();
	TestWindowGlazing();
	TestWindowWalls();
	TestWindowHoles();
	TestInsidesPainted();
	TestWindowRoofs();
	TestWindowPanes();
	TestWindowAdverts();
	TestWindowBlinds();
	TestWindowsDrawn();
	TestWindowsClear();
	ImageChannelDescriptorKill();
	ObjectsKill(false);

	TestStatistics();
}

