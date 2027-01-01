/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela TestSiberCityLib

Codaphela TestSiberCityLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela TestSiberCityLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela TestSiberCityLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include "BaseLib/FileUtil.h"
#include "BaseLib/IntegerHelper.h"
#include "BaseLib/Logger.h"
#include "BaseLib/StringHelper.h"
#include "SiberCityLib/CityArea.h"
#include "SiberCityLib/CityMaker.h"
#include "StandardLib/Objects.h"
#include "SupportLib/ImageAccessor.h"
#include "SupportLib/ImageChannel.h"
#include "SupportLib/PNGWriter.h"
#include "TestLib/Assert.h"
#include "TestCityHelpers.h"


#define TALL_ROUNDED	(2 * DEPTH_UNITS)	//As much nearer as this and it's really behind.


//////////////////////////////////////////////////////////////////////////
//
// What the area draws is what the whole city's pictures come to,
// in the middle, at a corner of the city, and with its tops cut off.
//
//////////////////////////////////////////////////////////////////////////
void TestCityAreaDrawn(void)
{
	static const int32	aaiPlaces[][3] = {{64, 48, 40}, {64, 48, 1}, {0, 0, 40}, {127, 95, 40}, {90, 20, 3}};
	CCity				cCity;
	CPictureStore		cStore;
	Ptr<CCityArea>		pArea;
	CColourPicture		cExpected;
	SInt32Vec2			sMiddle;
	SInt32Vec2			sPlace;
	size				ui;

	cCity.Init();
	MakeCity(&cCity, 9, 128, 96, 40);
	cStore.Init(cCity.GetGrid(), cCity.GetPictures(), NULL);
	//Every object is checked each time one is added in a debug build, which is too slow for an area's pictures, so they're
	//checked once at the end.
	gcObjects.DisableValidation();
	pArea = OTMalloc<CCityArea>(cCity.GetGrid(), &cStore, 320, 240);
	for (ui = 0; ui < sizeof(aaiPlaces) / sizeof(aaiPlaces[0]); ui++)
	{
		sMiddle.Init(aaiPlaces[ui][0], aaiPlaces[ui][1]);
		pArea->Show(sMiddle, aaiPlaces[ui][2]);
		sPlace = pArea->GetPlace(sMiddle.x, sMiddle.y, cCity.GetGrid()->GetGroundHeight(sMiddle.x, sMiddle.y));
		AssertInt(160, sPlace.x);
		AssertInt(100, sPlace.y);
		AssertTrue(pArea->NumDrawn() > 10);
		DrawExpectedArea(cCity.GetGrid(), &cStore, pArea, &cExpected);
		AssertInt(0, CountDifferentPixels(pArea, &cExpected));
		cExpected.Kill();
	}
	gcObjects.EnableValidation();
	gcObjects.ValidateObjectsConsistency();
	pArea = NULL;
	cStore.Kill();
	cCity.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// An area moved by pixels: the place that was in the middle is that far
// from it, the picture is what the city's come to there, and it stops at
// the city's edges.  Moved all the way back it's as it was.
//
//////////////////////////////////////////////////////////////////////////
void TestCityAreaMoved(void)
{
	static const int32	aaiMoves[][2] = {{1, 0}, {0, 1}, {-39, 17}, {7, -23}, {211, -160}, {-333, 90}, {-5, 401}};
	CCity				cCity;
	CPictureStore		cStore;
	Ptr<CCityArea>		pArea;
	CColourPicture		cExpected;
	SInt32Vec2			sMiddle;
	SInt32Vec2			sOffset;
	SInt32Vec2			sBefore;
	SInt32Vec2			sAfter;
	SInt32Vec2			sFrom;
	size				ui;
	int32				i;

	cCity.Init();
	MakeCity(&cCity, 11, 128, 96, 60);
	cStore.Init(cCity.GetGrid(), cCity.GetPictures(), NULL);
	gcObjects.DisableValidation();
	pArea = OTMalloc<CCityArea>(cCity.GetGrid(), &cStore, 320, 240);
	sMiddle.Init(64, 48);
	sOffset.Init(0, 0);
	for (ui = 0; ui < sizeof(aaiMoves) / sizeof(aaiMoves[0]); ui++)
	{
		sFrom = sMiddle;
		pArea->Show(sMiddle, 40, sOffset);
		sBefore = pArea->GetPlace(sFrom.x, sFrom.y, 0);
		pArea->Move(&sMiddle, &sOffset, SInt32Vec2(aaiMoves[ui][0], aaiMoves[ui][1]));
		AssertTrue((abs(sOffset.x) <= CELL_HALF_WIDTH) && (abs(sOffset.y) <= LEVEL_HEIGHT));
		pArea->Show(sMiddle, 40, sOffset);
		AssertTrue((pArea->GetMiddle() == sMiddle) && (pArea->GetOffset() == sOffset));
		sAfter = pArea->GetPlace(sFrom.x, sFrom.y, 0);
		AssertInt(sBefore.x - aaiMoves[ui][0], sAfter.x);
		AssertInt(sBefore.y - aaiMoves[ui][1], sAfter.y);
		DrawExpectedArea(cCity.GetGrid(), &cStore, pArea, &cExpected);
		AssertInt(0, CountDifferentPixels(pArea, &cExpected));
		cExpected.Kill();
	}

	//Each way until it stops, then no further.
	for (i = 0; i < 4; i++)
	{
		sMiddle.Init(64, 48);
		sOffset.Init(0, 0);
		pArea->Move(&sMiddle, &sOffset, SInt32Vec2((i == 0) ? -20000 : ((i == 1) ? 20000 : 0), (i == 2) ? -20000 : ((i == 3) ? 20000 : 0)));
		AssertInt(((i == 0) || (i == 2)) ? 0 : 127, sMiddle.x);
		AssertInt(((i == 1) || (i == 2)) ? 0 : 95, sMiddle.y);
		AssertTrue((abs(sOffset.x) <= CELL_HALF_WIDTH) && (abs(sOffset.y) <= LEVEL_HEIGHT));
	}
	gcObjects.EnableValidation();
	gcObjects.ValidateObjectsConsistency();
	pArea = NULL;
	cStore.Kill();
	cCity.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Every pixel of a prop's picture is of one piece, and those of a higher one
// are of fine cells that are higher.
//
//////////////////////////////////////////////////////////////////////////
void TestPropPieces(void)
{
	CCity			cCity;
	CPictureStore	cStore;
	CPropPictures*	pcProps;
	SPropPicture*	psPicture;
	CDepthPicture	cDepths;
	CDepthPicture*	pcPieces;
	size			ui;
	int32			iHeight;
	int32			iUp;
	int32			iFineZ;
	int32			iPiece;
	int32			iMissing;
	int32			iWrong;
	int32			iSplit;
	int32			x;
	int32			y;

	cCity.Init();
	MakeCity(&cCity, 9, 64, 64, 0);
	cStore.Init(cCity.GetGrid(), cCity.GetPictures(), NULL);
	pcProps = cStore.GetPropPictures();
	cDepths.Init();
	iMissing = 0;
	iWrong = 0;
	iSplit = 0;
	for (ui = 0; ui < pcProps->NumPictures(); ui += 7)
	{
		psPicture = pcProps->Get(ui);
		iHeight = cCity.GetGrid()->GetPropTable()->Get(psPicture->uiProp)->iHeight;
		iUp = (int32)(ui % PATTERN_SIZE);
		pcPieces = pcProps->GetPieces(pcProps->FindSplit(ui, (uint8)iUp));
		AssertPointer(pcPieces, pcProps->GetPieces(pcProps->FindSplit(ui, (uint8)iUp)));
		DrawPropGuide(&psPicture->cColours, &psPicture->sCorner, cCity.GetGrid()->GetPropTable()->Get(psPicture->uiProp), psPicture->uiTurn, &cDepths);
		for (y = 0; y < pcPieces->GetHeight(); y++)
		{
			for (x = 0; x < pcPieces->GetWidth(); x++)
			{
				iMissing += ((pcPieces->Get(x, y) != 0) == (psPicture->cColours.Get(x, y) != COLOUR_CLEAR)) ? 0 : 1;
				if (cDepths.Get(x, y) == 0)
				{
					continue;
				}
				//How high it is by where it's seen and how near it is, which is within a fine cell of right.
				iFineZ = ((cDepths.Get(x, y) - 1) * CELL_HALF_HEIGHT / (PATTERN_SIZE * DEPTH_UNITS) - (y + psPicture->sCorner.y)) / FINE_HEIGHT + iUp;
				iPiece = pcPieces->Get(x, y) - 1;
				iWrong += ((iFineZ + 1 < iPiece * PATTERN_SIZE) || (iFineZ - 1 >= (iPiece + 1) * PATTERN_SIZE) || (iPiece * PATTERN_SIZE >= iUp + iHeight)) ? 1 : 0;
				iSplit += (iPiece > 0) ? 1 : 0;
			}
		}
		cDepths.Kill();
	}
	AssertInt(0, iMissing);
	AssertInt(0, iWrong);
	AssertTrue(iSplit > 1000);
	cStore.Kill();
	cCity.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Whatever stands in a room is over the walls behind it, on both of the
// storey's levels: nothing in its own game cell that's farther hides any of
// it, however tall it is.  At its edges, where the pictures' depths are
// rounded, what's hardly farther may.
//
//////////////////////////////////////////////////////////////////////////
void TestTallProps(void)
{
	CCity			cCity;
	CPictureStore	cStore;
	Ptr<CCityArea>	pArea;
	SAreaPicture*	psShown;
	SPropPicture*	psProp;
	CDepthPicture	cDepths;
	SInt32Vec2		asPlaces[] = {SInt32Vec2(40, 40), SInt32Vec2(64, 48), SInt32Vec2(90, 30), SInt32Vec2(70, 70)};
	size			uiPlace;
	size			ui;
	int32			iLevels;
	int32			iHidden;
	int32			iTall;
	int32			iDepth;
	int32			x;
	int32			y;

	cCity.Init();
	MakeCity(&cCity, 9, 128, 96, 0);
	cStore.Init(cCity.GetGrid(), cCity.GetPictures(), NULL);
	gcObjects.DisableValidation();
	pArea = OTMalloc<CCityArea>(cCity.GetGrid(), &cStore, 640, 480);
	cDepths.Init();
	iHidden = 0;
	iTall = 0;
	for (uiPlace = 0; uiPlace < sizeof(asPlaces) / sizeof(asPlaces[0]); uiPlace++)
	{
		for (iLevels = 1; iLevels <= 4; iLevels++)
		{
			pArea->Show(asPlaces[uiPlace], iLevels);
			for (ui = 0; ui < pArea->NumShown(); ui++)
			{
				psShown = pArea->GetShown(ui);
				if (!cStore.IsProp(psShown->uiPicture))
				{
					continue;
				}
				psProp = cStore.GetPropPictures()->Get(psShown->uiPicture - cStore.NumPatternPictures());
				if (IsFlat(psProp->uiProp) || IsHung(psProp->uiProp) || (cCity.GetGrid()->GetPropTable()->Get(psProp->uiProp)->iHeight <= PATTERN_SIZE - PROP_FOOT) ||
					(psShown->uiLevel + 1 >= iLevels) || (cCity.GetGrid()->GetPattern(psShown->uiX, psShown->uiY, cCity.GetGrid()->GetGroundLevel(psShown->uiX, psShown->uiY) + psShown->uiLevel + 1).uiPattern == PATTERN_AIR))
				{
					continue;
				}
				iTall++;
				cStore.DrawDepths(&cDepths, psShown->uiPicture);
				for (y = 0; y < cDepths.GetHeight(); y++)
				{
					for (x = 0; x < cDepths.GetWidth(); x++)
					{
						if ((cDepths.Get(x, y) != 0) && (psShown->sPlace.x + x >= 0) && (psShown->sPlace.y + y >= 0) && (psShown->sPlace.x + x < 640) && (psShown->sPlace.y + y < 480))
						{
							iDepth = psShown->iDepth + cDepths.Get(x, y) - 1;
							iHidden += (pArea->GetDepths()->Get(psShown->sPlace.x + x, psShown->sPlace.y + y) <= iDepth - TALL_ROUNDED) ? 1 : 0;
						}
					}
				}
				cDepths.Kill();
			}
		}
	}
	gcLogger.Info2(IntToString(iTall), " tall things in rooms, ", IntToString(iHidden), " of their pixels hidden by what's behind them", NULL);
	AssertTrue(iTall > 20);
	AssertInt(0, iHidden);
	gcObjects.EnableValidation();
	gcObjects.ValidateObjectsConsistency();
	pArea = NULL;
	cStore.Kill();
	cCity.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// How many pixels of what's drawn first are hidden by what's farther, by twice a fine cell or more, and how many it would be if the
// other were first.
//
//////////////////////////////////////////////////////////////////////////
static SInt32Vec2 CountHidden(CPictureStore* pcStore, CCityGrid* pcGrid, SInt32Vec2 sCell, SCityProp* psFirst, SCityProp* psSecond)
{
	CDepthPicture	cFirst;
	CDepthPicture	cSecond;
	SInt32Vec2		sFirst;
	SInt32Vec2		sSecond;
	SInt32Vec2		sHidden;
	SInt32Vec3		sFine;
	SInt32Vec3		sOther;
	size			uiFirst;
	size			uiSecond;
	int32			iDepth;
	int32			x;
	int32			y;

	pcStore->FindProp(sCell.x, sCell.y, psFirst, &uiFirst, &sFirst);
	pcStore->FindProp(sCell.x, sCell.y, psSecond, &uiSecond, &sSecond);
	sFine = pcGrid->GetPropPlace(sCell.x, sCell.y, psFirst);
	sOther = pcGrid->GetPropPlace(sCell.x, sCell.y, psSecond);
	cFirst.Init();
	cSecond.Init();
	pcStore->DrawDepths(&cFirst, uiFirst);
	pcStore->DrawDepths(&cSecond, uiSecond);
	sHidden.Init(0, 0);
	sFirst.Init(sFirst.x - sSecond.x, sFirst.y - sSecond.y);
	for (y = Greater(0, -sFirst.y); y < Lesser(cFirst.GetHeight(), cSecond.GetHeight() - sFirst.y); y++)
	{
		for (x = Greater(0, -sFirst.x); x < Lesser(cFirst.GetWidth(), cSecond.GetWidth() - sFirst.x); x++)
		{
			if ((cFirst.Get(x, y) != 0) && (cSecond.Get(sFirst.x + x, sFirst.y + y) != 0))
			{
				iDepth = cFirst.Get(x, y) - cSecond.Get(sFirst.x + x, sFirst.y + y) + (sFine.x + sFine.y - sOther.x - sOther.y) * DEPTH_UNITS;
				sHidden.x += (iDepth >= TALL_ROUNDED) ? 1 : 0;
				sHidden.y += (iDepth <= -TALL_ROUNDED) ? 1 : 0;
			}
		}
	}
	cSecond.Kill();
	cFirst.Kill();
	return sHidden;
}


//////////////////////////////////////////////////////////////////////////
//
// Of what stands on one level of a game cell, all over a city, hardly any is hidden by what's behind it that wouldn't be hidden as
// much the other way round.
//
//////////////////////////////////////////////////////////////////////////
void TestPropsInOrder(void)
{
	CCity			cCity;
	CPictureStore	cStore;
	SCityProp*		psProps;
	SInt32Vec2		sHidden;
	size			uiProps;
	size			ui;
	size			uiOther;
	int32			iPairs;
	int32			iHidden;
	int32			iLeast;
	int32			x;
	int32			y;

	cCity.Init();
	MakeCity(&cCity, 9, 128, 96, 0);
	cStore.Init(cCity.GetGrid(), cCity.GetPictures(), NULL);
	iPairs = 0;
	iHidden = 0;
	iLeast = 0;
	for (y = 0; y < cCity.GetGrid()->GetDepth(); y++)
	{
		for (x = 0; x < cCity.GetGrid()->GetWidth(); x++)
		{
			uiProps = cCity.GetGrid()->GetProps(x, y, &psProps);
			for (ui = 0; ui < uiProps; ui++)
			{
				for (uiOther = ui + 1; (uiOther < uiProps) && (psProps[uiOther].uiLevel == psProps[ui].uiLevel); uiOther++)
				{
					if (!IsFlat(psProps[ui].uiProp) && !IsFlat(psProps[uiOther].uiProp))
					{
						sHidden = CountHidden(&cStore, cCity.GetGrid(), SInt32Vec2(x, y), &psProps[ui], &psProps[uiOther]);
						iPairs++;
						iHidden += sHidden.x;
						iLeast += Lesser(sHidden.x, sHidden.y);
					}
				}
			}
		}
	}
	gcLogger.Info2(IntToString(iPairs), " pairs of things in the same place, ", IntToString(iHidden), " pixels hidden by what's behind, ", IntToString(iLeast), " at the least", NULL);
	AssertTrue(iPairs > 1000);
	AssertTrue(iHidden <= iLeast + iLeast / 10);
	cStore.Kill();
	cCity.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The highest drop there is in open ground of a hilly city, with all that
// stands on it cut away: the wall under it and the ground below leave
// nothing to be seen between them.
//
//////////////////////////////////////////////////////////////////////////
void TestCityAreaDrop(void)
{
	CCity				cCity;
	CPictureStore		cStore;
	Ptr<CCityArea>		pArea;
	CColourPicture		cExpected;
	CFileUtil			cFileUtil;
	char				szDirectory[] = "Output" _FS_ "CityArea";
	char				szDrop[] = "Output" _FS_ "CityArea" _FS_ "Drop.png";
	SInt32Vec2			sMiddle;
	int32				iHighest;
	int32				iDrop;
	int32				iHoles;
	int32				x;
	int32				y;

	cCity.Init();
	MakeCity(&cCity, 11, 192, 192, 60);
	iHighest = 0;
	sMiddle.Init(0, 0);
	for (y = 24; y < 168; y++)
	{
		for (x = 24; x < 168; x++)
		{
			iDrop = cCity.GetGrid()->GetGroundHeight(x, y) - cCity.GetGrid()->GetGroundHeight(x, y + 1);
			if (iDrop > iHighest)
			{
				iHighest = iDrop;
				sMiddle.Init(x, y + 1);
			}
		}
	}
	AssertTrue(iHighest > PATTERN_SIZE);

	cStore.Init(cCity.GetGrid(), cCity.GetPictures(), NULL);
	gcObjects.DisableValidation();
	pArea = OTMalloc<CCityArea>(cCity.GetGrid(), &cStore, 640, 480);
	pArea->Show(sMiddle, 1);
	DrawExpectedArea(cCity.GetGrid(), &cStore, pArea, &cExpected);
	AssertInt(0, CountDifferentPixels(pArea, &cExpected));
	cExpected.Kill();
	iHoles = 0;
	for (y = 0; y < pArea->GetHeight(); y++)
	{
		for (x = 0; x < pArea->GetWidth(); x++)
		{
			iHoles += (pArea->GetDepths()->Get(x, y) < 0) ? 1 : 0;
		}
	}
	AssertInt(0, iHoles);
	cFileUtil.TouchDir(szDirectory);
	AssertTrue(SavePNG(pArea->GetImage(), szDrop));

	gcObjects.EnableValidation();
	gcObjects.ValidateObjectsConsistency();
	pArea = NULL;
	cStore.Kill();
	cCity.Kill();
}


/** How many signs would be left over a wall that's cut off under them, and how many are over one. **/
static int32 CountFloatingSigns(CCityGrid* pcGrid, Ptr<CCityArea> pArea, int32* piSigns)
{
	SCityProp*	psProps;
	SInt32Vec2	sWall;
	size		uiProps;
	int32		iFloating;
	int32		x;
	int32		y;

	iFloating = 0;
	for (y = 0; y < pcGrid->GetDepth(); y++)
	{
		for (x = 0; x < pcGrid->GetWidth(); x++)
		{
			for (uiProps = pcGrid->GetProps(x, y, &psProps); uiProps > 0; uiProps--, psProps++)
			{
				sWall = GetBeside(x, y, (ECitySide)(psProps->uiPlace >> PROP_TURN_SHIFT));
				if (IsOnWallFace(psProps->uiProp) && pcGrid->IsInside(sWall.x, sWall.y) && (psProps->uiLevel < pcGrid->GetGroundLevel(x, y) + pArea->GetLevelsAt(x, y)) &&
					(pcGrid->GetPropPlace(x, y, psProps).z >= pcGrid->GetGroundHeight(sWall.x, sWall.y) + pArea->GetLevelsAt(sWall.x, sWall.y) * PATTERN_SIZE))
				{
					(*piSigns)++;
					iFloating += pArea->IsPropCut(x, y, psProps) ? 0 : 1;
				}
			}
		}
	}
	return iFloating;
}


//////////////////////////////////////////////////////////////////////////
//
// On ground that isn't all as high the city's cut off at one height: every
// building at whichever of its storeys is nearest that, all of it alike,
// and none under its ground floor.  No sign's left over a wall that's gone.
//
//////////////////////////////////////////////////////////////////////////
void TestCityAreaHeights(void)
{
	CCity			cCity;
	CPictureStore	cStore;
	Ptr<CCityArea>	pArea;
	CCityGrid*		pcGrid;
	SInt32Vec2		sMiddle;
	int32			iLevels;
	int32			iGround;
	int32			iOver;
	int32			iMore;
	int32			iFewer;
	int32			iWrong;
	int32			iSigns;
	int32			iFloating;
	int32			iLow;
	int32			iHigh;
	int32			x;
	int32			y;

	cCity.Init();
	MakeCity(&cCity, 8, 256, 192);
	pcGrid = cCity.GetGrid();
	cStore.Init(pcGrid, cCity.GetPictures(), NULL);
	gcObjects.DisableValidation();
	pArea = OTMalloc<CCityArea>(pcGrid, &cStore, 640, 480);
	iLow = 0;
	iHigh = 0;
	iMore = 0;
	iFewer = 0;
	iWrong = 0;
	iSigns = 0;
	iFloating = 0;
	for (iLevels = 1; iLevels <= 6; iLevels++)
	{
		sMiddle.Init(40 * iLevels, 26 * iLevels);
		pArea->Show(sMiddle, iLevels);
		AssertInt(iLevels, pArea->GetLevelsAt(sMiddle.x, sMiddle.y));
		iGround = pcGrid->GetGroundHeight(sMiddle.x, sMiddle.y);
		for (y = 0; y < pcGrid->GetDepth(); y++)
		{
			for (x = 0; x < pcGrid->GetWidth(); x++)
			{
				iOver = pcGrid->GetGroundHeight(x, y) + pArea->GetLevelsAt(x, y) * PATTERN_SIZE - iGround - iLevels * PATTERN_SIZE;
				iMore += (pArea->GetLevelsAt(x, y) > iLevels) ? 1 : 0;
				iFewer += (pArea->GetLevelsAt(x, y) < iLevels) ? 1 : 0;
				iWrong += (iOver < -PATTERN_SIZE) ? 1 : 0;
				iWrong += ((iOver > PATTERN_SIZE) && (pArea->GetLevelsAt(x, y) != 1)) ? 1 : 0;
				iWrong += (pArea->GetLevelsAt(x, y) < 1) ? 1 : 0;
				iWrong += ((pArea->GetLevelsAt(x, y) != 1) && ((pArea->GetLevelsAt(x, y) - iLevels) % LEVELS_IN_STOREY != 0)) ? 1 : 0;
				iLow = Lesser(iLow, iOver);
				iHigh = Greater(iHigh, iOver);
			}
		}
	}
	for (iLevels = 1; iLevels <= 4; iLevels++)
	{
		for (iGround = 0; iGround < CITY_HEIGHTS_MOST; iGround += PATTERN_SIZE)
		{
			pArea->Show(sMiddle, iLevels, SInt32Vec2(0, 0), iGround);
			iFloating += CountFloatingSigns(pcGrid, pArea, &iSigns);
		}
	}
	gcLogger.Info2("Cut from ", IntToString(iLow), " to ", IntToString(iHigh), " fine cells off the height, ", IntToString(iSigns), " signs over their walls", NULL);
	AssertTrue(iMore > 0);
	AssertTrue(iFewer > 0);
	AssertTrue(iSigns > 0);
	AssertInt(0, iWrong);
	AssertInt(0, iFloating);

	//Over another ground than the middle's, by a storey's height at a time, and all of them wherever it is.
	iGround = pcGrid->GetGroundHeight(sMiddle.x, sMiddle.y);
	pArea->Show(sMiddle, 5, SInt32Vec2(0, 0), iGround + LEVELS_IN_STOREY * PATTERN_SIZE);
	AssertInt(5, pArea->GetLevels());
	AssertInt(5 + LEVELS_IN_STOREY, pArea->GetLevelsAt(sMiddle.x, sMiddle.y));
	pArea->Show(sMiddle, CITY_AREA_ALL_LEVELS, SInt32Vec2(0, 0), 0);
	iFewer = 0;
	for (y = 0; y < pcGrid->GetDepth(); y++)
	{
		for (x = 0; x < pcGrid->GetWidth(); x++)
		{
			iFewer += (pArea->GetLevelsAt(x, y) < CITY_AREA_ALL_LEVELS) ? 1 : 0;
		}
	}
	AssertInt(0, iFewer);

	gcObjects.EnableValidation();
	gcObjects.ValidateObjectsConsistency();
	pArea = NULL;
	cStore.Kill();
	cCity.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A fire escape's flight is cut off with the wall of a storey that's looked
// down into, all but what's no higher than its railing, and is whole when all
// of the storey's shown.
//
//////////////////////////////////////////////////////////////////////////
static void TestAreaFireEscapes(void)
{
	CCity			cCity;
	CPictureStore	cStore;
	Ptr<CCityArea>	pArea;
	CColourPicture	cExpected;
	CCityGrid*		pcGrid;
	CDepthPicture*	pcPieces;
	SCityProp*		psProps;
	SInt32Vec2		sWall;
	SInt32Vec2		sPlace;
	size			uiProps;
	size			uiPicture;
	int32			iStorey;
	int32			iFound;
	int32			iKept;
	int32			iGone;
	int32			i;
	int32			j;
	int32			x;
	int32			y;

	cCity.Init();
	MakeCity(&cCity, 8, 256, 192);
	pcGrid = cCity.GetGrid();
	cStore.Init(pcGrid, cCity.GetPictures(), NULL);
	gcObjects.DisableValidation();
	pArea = OTMalloc<CCityArea>(pcGrid, &cStore, 320, 240);
	iFound = 0;
	for (y = 0; y < pcGrid->GetDepth(); y++)
	{
		for (x = 0; (x < pcGrid->GetWidth()) && (iFound < 4); x++)
		{
			for (uiProps = pcGrid->GetProps(x, y, &psProps); (uiProps > 0) && (psProps->uiProp != PR_FireEscape); uiProps--, psProps++)
			{
			}
			if (uiProps == 0)
			{
				continue;
			}

			iFound++;
			sWall = GetBeside(x, y, (ECitySide)(psProps->uiPlace >> PROP_TURN_SHIFT));
			iStorey = (pcGrid->GetPropPlace(x, y, psProps).z - pcGrid->GetGroundHeight(sWall.x, sWall.y)) / (LEVELS_IN_STOREY * PATTERN_SIZE);
			AssertTrue(iStorey > 0);
			pArea->Show(sWall, iStorey * LEVELS_IN_STOREY + LEVELS_IN_STOREY);
			AssertFalse(pArea->IsFlightCut(x, y, psProps));
			pArea->Show(sWall, iStorey * LEVELS_IN_STOREY + 1);
			AssertTrue(pArea->IsFlightCut(x, y, psProps));
			AssertFalse(pArea->IsPropCut(x, y, psProps));
			DrawExpectedArea(pcGrid, &cStore, pArea, &cExpected);
			AssertInt(0, CountDifferentPixels(pArea, &cExpected));
			cExpected.Kill();

			cStore.FindProp(x, y, psProps, &uiPicture, &sPlace);
			pcPieces = cStore.GetPropPictures()->GetPieces(cStore.GetPropPictures()->FindSplit(uiPicture - cStore.NumPatternPictures(), PATTERN_SIZE - FIRE_ESCAPE_RAIL));
			iKept = 0;
			iGone = 0;
			for (j = 0; j < pcPieces->GetHeight(); j++)
			{
				for (i = 0; i < pcPieces->GetWidth(); i++)
				{
					iKept += (pcPieces->Get(i, j) == 1) ? 1 : 0;
					iGone += (pcPieces->Get(i, j) > 1) ? 1 : 0;
				}
			}
			AssertTrue(iKept > 0);
			AssertTrue(iGone > 0);
		}
	}
	AssertInt(4, iFound);

	gcObjects.EnableValidation();
	gcObjects.ValidateObjectsConsistency();
	pArea = NULL;
	cStore.Kill();
	cCity.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A drop ladder is shown whenever the platform it hangs from is, and never
// hangs from nothing.
//
//////////////////////////////////////////////////////////////////////////
static void TestAreaDropLadders(void)
{
	CCity			cCity;
	CPictureStore	cStore;
	Ptr<CCityArea>	pArea;
	CColourPicture	cExpected;
	CCityGrid*		pcGrid;
	SCityProp*		psProps;
	SInt32Vec2		sWall;
	size			uiProps;
	int32			iFound;
	int32			iLevel;
	int32			iLevels;
	int32			x;
	int32			y;
	bool			bLevel;

	cCity.Init();
	MakeCity(&cCity, 8, 256, 192);
	pcGrid = cCity.GetGrid();
	cStore.Init(pcGrid, cCity.GetPictures(), NULL);
	gcObjects.DisableValidation();
	pArea = OTMalloc<CCityArea>(pcGrid, &cStore, 320, 240);
	iFound = 0;
	iLevel = 0;
	for (y = 0; y < pcGrid->GetDepth(); y++)
	{
		for (x = 0; (x < pcGrid->GetWidth()) && (iFound < 4); x++)
		{
			for (uiProps = pcGrid->GetProps(x, y, &psProps); (uiProps > 0) && (psProps->uiProp != PR_DropLadder); uiProps--, psProps++)
			{
			}
			if (uiProps == 0)
			{
				continue;
			}

			iFound++;
			sWall = GetBeside(x, y, (ECitySide)(psProps->uiPlace >> PROP_TURN_SHIFT));
			bLevel = pcGrid->GetGroundHeight(x, y) == pcGrid->GetGroundHeight(sWall.x, sWall.y);		//On a slope it's by the ground under it.
			iLevel += bLevel ? 1 : 0;
			for (iLevels = 1; iLevels <= LEVELS_IN_STOREY * 2; iLevels++)
			{
				pArea->Show(sWall, iLevels);
				if (bLevel)
				{
					AssertBool(iLevels <= LEVELS_IN_STOREY, pArea->IsPropCut(x, y, psProps));
				}
				DrawExpectedArea(pcGrid, &cStore, pArea, &cExpected);
				AssertInt(0, CountDifferentPixels(pArea, &cExpected));
				cExpected.Kill();
			}
		}
	}
	AssertInt(4, iFound);
	AssertTrue(iLevel > 0);

	gcObjects.EnableValidation();
	gcObjects.ValidateObjectsConsistency();
	pArea = NULL;
	cStore.Kill();
	cCity.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Neon lights what's round it and is itself as it was painted.  What's drawn
// over the area later is lit where it's near, and nothing is without any.
//
//////////////////////////////////////////////////////////////////////////
void TestAreaGlow(void)
{
	CCity				cCity;
	CPictureStore		cStore;
	Ptr<CCityArea>		pArea;
	Ptr<CImage>			pImage;
	CImageAccessor*		pcColour;
	SAreaPicture*		psShown;
	SPropPicture*		psProp;
	ARGB32			sLit;
	uint8*				puiColour;
	ARGB32				sColour;
	size				ui;
	bool				bFound;
	int32				iChanged;
	int32				iSeen;
	int32				x;
	int32				y;

	AssertTrue(IsNeon(PR_Sign));
	AssertTrue(IsNeon(PR_NeonBowlPink));
	AssertTrue(IsNeon(PR_DeadBowl - 1));
	AssertTrue(IsNeon(PR_BigScreen));
	AssertFalse(IsNeon(PR_DeadBowl));
	AssertFalse(IsNeon(PR_OtherColours));
	AssertFalse(IsNeon(PR_LampPost));

	cCity.Init();
	MakeCity(&cCity, 10, 128, 96, 0);
	cStore.Init(cCity.GetGrid(), cCity.GetPictures(), NULL);
	gcObjects.DisableValidation();
	pArea = OTMalloc<CCityArea>(cCity.GetGrid(), &cStore, 640, 480);
	bFound = false;
	for (y = 10; (y < 86) && !bFound; y += 12)
	{
		for (x = 10; (x < 118) && !bFound; x += 12)
		{
			pArea->Show(SInt32Vec2(x, y), 40);
			bFound = pArea->GetGlow()->NumLights() > 12;
		}
	}
	AssertTrue(bFound);

	pImage = pArea->GetImage();
	pcColour = CreateColourAccessor(pImage);
	iChanged = 0;
	iSeen = 0;
	for (ui = 0; ui < pArea->NumShown(); ui++)
	{
		psShown = pArea->GetShown(ui);
		if (!cStore.IsProp(psShown->uiPicture))
		{
			continue;
		}
		psProp = cStore.GetPropPictures()->Get(psShown->uiPicture - cStore.NumPatternPictures());
		for (y = 0; IsNeon(psProp->uiProp) && (y < psProp->cColours.GetHeight()); y++)
		{
			for (x = 0; x < psProp->cColours.GetWidth(); x++)
			{
				sColour = psProp->cColours.Get(x, y);
				if ((Greater((int32)(sColour & 0xff), (int32)((sColour >> 16) & 0xff)) >= 130) && pArea->GetDepths()->IsSeen(psShown->uiPicture, psShown->sPlace.x, psShown->sPlace.y, psShown->iDepth, x, y))
				{
					puiColour = (uint8*)pcColour->Get(psShown->sPlace.x + x, psShown->sPlace.y + y);
					iSeen++;
					iChanged += ((puiColour[0] == (sColour & 0xff)) && (puiColour[1] == ((sColour >> 8) & 0xff)) && (puiColour[2] == ((sColour >> 16) & 0xff))) ? 0 : 1;
				}
			}
		}
	}
	pcColour->Kill();
	AssertTrue(iSeen > 20);
	AssertInt(0, iChanged);

	//Grey is lighter somewhere and darker nowhere, and white never changes.
	iSeen = 0;
	iChanged = 0;
	for (y = 0; y < 480; y++)
	{
		for (x = 0; x < 640; x++)
		{
			sColour = GetColour(0x3c3c3c);
			sLit = COLOUR_WHITE;
			pArea->GetGlow()->Light(x, y, &sColour);
			pArea->GetGlow()->Light(x, y, &sLit);
			iSeen += (Get8BitRedColour(sColour) + Get8BitGreenColour(sColour) + Get8BitBlueColour(sColour) > 200) ? 1 : 0;
			iChanged += ((GetBrightest(sColour) - GetSpread(sColour) < 60) || (sLit != COLOUR_WHITE)) ? 1 : 0;
		}
	}
	AssertTrue(iSeen > 500);
	AssertInt(0, iChanged);

	pArea->GetGlow()->Clear();
	AssertSize(0, pArea->GetGlow()->NumLights());
	sColour = GetColour(0x3c3c3c);
	pArea->GetGlow()->Light(320, 240, &sColour);
	AssertInt(60, GetBrightest(sColour));

	gcObjects.EnableValidation();
	gcObjects.ValidateObjectsConsistency();
	pImage = NULL;
	pArea = NULL;
	cStore.Kill();
	cCity.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// How light grey is at every pixel of an area, and how near what's there is.
//
//////////////////////////////////////////////////////////////////////////
static void FindAreaLight(Ptr<CCityArea> pArea, CArrayTemplate<ARGB32>* pasLit, CArrayTemplate<int32>* paiDepths)
{
	ARGB32	sColour;
	int32	iDepth;
	int32	x;
	int32	y;

	for (y = 0; y < pArea->GetHeight(); y++)
	{
		for (x = 0; x < pArea->GetWidth(); x++)
		{
			sColour = GetColour(0x3c3c3c);
			pArea->GetGlow()->Light(x, y, &sColour);
			iDepth = pArea->GetDepths()->Get(x, y);
			pasLit->Add(&sColour);
			paiDepths->Add(&iDepth);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What's shown with only the ground floor is as lit as it is with every level, by signs that aren't shown themselves.
//
//////////////////////////////////////////////////////////////////////////
static void CountGlowOfHidden(uint32 uiSeed, int32* piLit, int32* piUnlike)
{
	CCity					cCity;
	CPictureStore			cStore;
	Ptr<CCityArea>			pArea;
	CArrayTemplate<ARGB32>	asWhole;
	CArrayTemplate<ARGB32>	asLow;
	CArrayTemplate<int32>	aiWhole;
	CArrayTemplate<int32>	aiLow;
	size					ui;
	int32					x;
	int32					y;

	cCity.Init();
	MakeCity(&cCity, uiSeed, 128, 96, 0);
	cStore.Init(cCity.GetGrid(), cCity.GetPictures(), NULL);
	gcObjects.DisableValidation();
	pArea = OTMalloc<CCityArea>(cCity.GetGrid(), &cStore, 640, 480);
	for (y = 22; y < 80; y += 24)
	{
		for (x = 22; x < 110; x += 24)
		{
			asWhole.Init();
			asLow.Init();
			aiWhole.Init();
			aiLow.Init();
			pArea->Show(SInt32Vec2(x, y), 1);		//First, before any sign that's higher has been drawn.
			FindAreaLight(pArea, &asLow, &aiLow);
			pArea->Show(SInt32Vec2(x, y), 40);
			FindAreaLight(pArea, &asWhole, &aiWhole);
			for (ui = 0; ui < aiWhole.NumElements(); ui++)
			{
				if ((*aiWhole.Get(ui) >= 0) && (*aiWhole.Get(ui) == *aiLow.Get(ui)))
				{
					*piLit += (*asWhole.Get(ui) != GetColour(0x3c3c3c)) ? 1 : 0;
					*piUnlike += (*asWhole.Get(ui) != *asLow.Get(ui)) ? 1 : 0;
				}
			}
			aiLow.Kill();
			aiWhole.Kill();
			asLow.Kill();
			asWhole.Kill();
		}
	}

	gcObjects.EnableValidation();
	gcObjects.ValidateObjectsConsistency();
	pArea = NULL;
	cStore.Kill();
	cCity.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The same in several cities.
//
//////////////////////////////////////////////////////////////////////////
void TestAreaGlowOfHidden(void)
{
	uint32	uiSeed;
	int32	iLit;
	int32	iUnlike;

	iLit = 0;
	iUnlike = 0;
	for (uiSeed = 10; uiSeed < 14; uiSeed++)		//Some have few signs near the ground.
	{
		CountGlowOfHidden(uiSeed, &iLit, &iUnlike);
	}
	gcLogger.Info2(IntToString(iLit), " lit pixels are seen with one level or all of them, ", IntToString(iUnlike), " of what's seen not as light", NULL);
	AssertTrue(iLit > 5000);
	AssertInt(0, iUnlike);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestCityArea(void)
{
	BeginTests();
	ObjectsInit();
	ImageChannelDescriptorInit();

	TestCityAreaDrawn();
	TestCityAreaMoved();
	TestPropPieces();
	TestTallProps();
	TestPropsInOrder();
	TestCityAreaHeights();
	TestAreaFireEscapes();
	TestAreaDropLadders();
	TestCityAreaDrop();
	TestAreaGlow();
	TestAreaGlowOfHidden();

	ImageChannelDescriptorKill();
	ObjectsKill(false);
	TestStatistics();
}

