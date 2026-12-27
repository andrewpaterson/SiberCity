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
#include "SupportLib/ImageAccessorCreator.h"
#include "SupportLib/ImageChannel.h"
#include "SupportLib/PNGWriter.h"
#include "TestLib/Assert.h"


//////////////////////////////////////////////////////////////////////////
//
// What's on one level of a prop, the pixels of what's higher than all that
// is shown over it as well.  If nothing's over it it's whole.
//
//////////////////////////////////////////////////////////////////////////
static bool DrawExpectedProp(CCityGrid* pcGrid, CPictureStore* pcStore, Ptr<CCityArea> pArea, CBoardPicture* pcDest, int32 x, int32 y, int32 z, SCityProp* psProp, SInt32Vec2 sNorth)
{
	CDepthPicture*	pcPieces;
	CBoardPicture*	pcPicture;
	SInt32Vec2		sPlace;
	size			uiPicture;
	int32			iHigh;		//The highest level with something in it that any of it's on.
	int32			iTop;
	int32			iPiece;
	int32			i;
	int32			j;

	iTop = psProp->uiLevel * PATTERN_SIZE + (psProp->uiHeight & PROP_HEIGHT_MASK) + pcGrid->GetPropTable()->Get(psProp->uiProp)->iHeight - 1;
	iHigh = psProp->uiLevel;
	for (i = psProp->uiLevel + 1; (i <= iTop / PATTERN_SIZE) && (i < pcGrid->GetGroundLevel(x, y) + pArea->GetLevels()) && (i < pcGrid->GetLevels(x, y)); i++)
	{
		iHigh = (pcGrid->GetPattern(x, y, i).uiPattern != PATTERN_AIR) ? i : iHigh;
	}
	if ((z < psProp->uiLevel) || (z > iHigh))
	{
		return false;
	}
	if (pArea->IsPropCut(x, y, psProp))
	{
		return z == psProp->uiLevel;
	}
	pcStore->FindProp(x, y, psProp, &uiPicture, &sPlace);
	pcPicture = pcStore->Get(uiPicture);
	if (iHigh == psProp->uiLevel)
	{
		pcDest->Draw(pcPicture, sNorth.x + sPlace.x, sNorth.y + sPlace.y);
		return true;
	}
	pcPieces = pcStore->GetPropPictures()->GetPieces(pcStore->GetPropPictures()->FindSplit(uiPicture - pcStore->NumPatternPictures(), (uint8)(psProp->uiHeight & PROP_HEIGHT_MASK)));
	for (j = 0; j < pcPicture->GetHeight(); j++)
	{
		for (i = 0; i < pcPicture->GetWidth(); i++)
		{
			iPiece = psProp->uiLevel + pcPieces->Get(i, j) - 1;
			if ((pcPieces->Get(i, j) != 0) && ((iPiece == z) || ((z == iHigh) && (iPiece > z))))
			{
				pcDest->Set(sNorth.x + sPlace.x + i, sNorth.y + sPlace.y + j, pcPicture->Get(i, j));
			}
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The same area made by drawing the store's pictures one on another,
// every column of the city in turn.
//
//////////////////////////////////////////////////////////////////////////
void DrawExpectedArea(CCityGrid* pcGrid, CPictureStore* pcStore, Ptr<CCityArea> pArea, CBoardPicture* pcDest, uint16 uiBehind)
{
	SInt32Vec2	sNorth;
	SInt32Vec2	sPlace;
	size		uiPicture;
	size		uiPart;
	size		uiProps;
	SCityProp*	psProp;
	bool		bThing;
	bool		bCell;
	bool		bCut;
	int32		x;
	int32		y;
	int32		z;

	pcDest->Init((int32)pArea->GetImage()->GetWidth(), (int32)pArea->GetImage()->GetHeight());
	pcDest->Fill(uiBehind);
	sNorth = pArea->GetPlace(0, 0, 0);
	for (y = 0; y < pcGrid->GetDepth(); y++)
	{
		for (x = 0; x < pcGrid->GetWidth(); x++)
		{
			for (z = 0; z < pcGrid->GetGroundLevel(x, y) + pArea->GetLevels(); z++)
			{
				//A room that's looked down into has its walls cut low, and those that are near go over what's in it.
				bCell = (z < pcGrid->GetLevels(x, y)) && pcStore->FindShownCell(x, y, z, &uiPicture, &sPlace);
				bCut = bCell && ((pArea->GetLevels() & 1) == 1) && (z == pcGrid->GetGroundLevel(x, y) + pArea->GetLevels() - 1) && (z + 1 < pcGrid->GetLevels(x, y)) && (pcGrid->GetPattern(x, y, z + 1).uiPattern != PATTERN_AIR);
				uiPart = uiPicture;
				bCut = bCut && pcStore->FindPart(&uiPart, RP_Cut);
				if (bCell)
				{
					pcDest->Draw(pcStore->Get(bCut ? uiPart : uiPicture), sNorth.x + sPlace.x, sNorth.y + sPlace.y);
				}

				bThing = false;
				for (uiProps = pcGrid->GetProps(x, y, &psProp); uiProps > 0; uiProps--)
				{
					bThing |= DrawExpectedProp(pcGrid, pcStore, pArea, pcDest, x, y, z, psProp, sNorth);
					psProp++;
				}
				if (bCell && bThing && pcStore->FindPart(&uiPicture, bCut ? RP_CutFront : RP_Front))
				{
					pcDest->Draw(pcStore->Get(uiPicture), sNorth.x + sPlace.x, sNorth.y + sPlace.y);
				}
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int32 CountDifferentPixels(Ptr<CImage> pImage, CBoardPicture* pcExpected)
{
	CImageAccessor*	pcColour;
	uint8*			puiColour;
	ARGB32			sColour;
	int32			iWrong;
	int32			x;
	int32			y;

	iWrong = 0;
	pcColour = CImageAccessorCreator::Create(&pImage, PT_uint8, IMAGE_DIFFUSE_RED, IMAGE_DIFFUSE_GREEN, IMAGE_DIFFUSE_BLUE, CHANNEL_STOP);
	for (y = 0; y < pcExpected->GetHeight(); y++)
	{
		for (x = 0; x < pcExpected->GetWidth(); x++)
		{
			puiColour = (uint8*)pcColour->Get(x, y);
			sColour = GetBoardColour((uint8)pcExpected->Get(x, y));
			iWrong += ((puiColour[0] != (sColour & 0xff)) || (puiColour[1] != ((sColour >> 8) & 0xff)) || (puiColour[2] != ((sColour >> 16) & 0xff))) ? 1 : 0;
		}
	}
	pcColour->Kill();
	return iWrong;
}


//////////////////////////////////////////////////////////////////////////
//
// What the sprite map draws is what the whole city's pictures come to,
// in the middle, at a corner of the city, and with its tops cut off.
//
//////////////////////////////////////////////////////////////////////////
void TestCityAreaDrawn(void)
{
	static const int32	aaiPlaces[][3] = {{64, 48, 40}, {64, 48, 1}, {0, 0, 40}, {127, 95, 40}, {90, 20, 3}};
	CCityMaker			cMaker;
	CPictureStore		cStore;
	Ptr<CCityArea>		pArea;
	CBoardPicture		cExpected;
	SInt32Vec2			sMiddle;
	SInt32Vec2			sPlace;
	size				ui;

	cMaker.Init();
	cMaker.Make(4, 128, 96, 40);
	cStore.Init(&cMaker.mcGrid, &cMaker.mcPictures, NULL);
	pArea = OTMalloc<CCityArea>(&cMaker.mcGrid, &cStore, 320, 240);
	for (ui = 0; ui < sizeof(aaiPlaces) / sizeof(aaiPlaces[0]); ui++)
	{
		sMiddle.Init(aaiPlaces[ui][0], aaiPlaces[ui][1]);
		AssertTrue(pArea->Show(sMiddle, aaiPlaces[ui][2]));
		sPlace = pArea->GetPlace(sMiddle.x, sMiddle.y, cMaker.mcGrid.GetGroundHeight(sMiddle.x, sMiddle.y));
		AssertInt(160, sPlace.x);
		AssertInt(100, sPlace.y);
		AssertTrue(pArea->NumSprites() > 10);
		DrawExpectedArea(&cMaker.mcGrid, &cStore, pArea, &cExpected, 0);
		AssertInt(0, CountDifferentPixels(pArea->GetImage(), &cExpected));
		cExpected.Kill();
	}
	pArea = NULL;
	cStore.Kill();
	cMaker.Kill();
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
	CCityMaker			cMaker;
	CPictureStore		cStore;
	Ptr<CCityArea>		pArea;
	CBoardPicture		cExpected;
	SInt32Vec2			sMiddle;
	SInt32Vec2			sOffset;
	SInt32Vec2			sBefore;
	SInt32Vec2			sAfter;
	SInt32Vec2			sFrom;
	size				ui;
	int32				i;

	cMaker.Init();
	cMaker.Make(6, 128, 96, 60);
	cStore.Init(&cMaker.mcGrid, &cMaker.mcPictures, NULL);
	pArea = OTMalloc<CCityArea>(&cMaker.mcGrid, &cStore, 320, 240);
	sMiddle.Init(64, 48);
	sOffset.Init(0, 0);
	for (ui = 0; ui < sizeof(aaiMoves) / sizeof(aaiMoves[0]); ui++)
	{
		sFrom = sMiddle;
		AssertTrue(pArea->Show(sMiddle, 40, sOffset));
		sBefore = pArea->GetPlace(sFrom.x, sFrom.y, 0);
		pArea->Move(&sMiddle, &sOffset, SInt32Vec2(aaiMoves[ui][0], aaiMoves[ui][1]));
		AssertTrue((abs(sOffset.x) <= CELL_HALF_WIDTH) && (abs(sOffset.y) <= LEVEL_HEIGHT));
		AssertTrue(pArea->Show(sMiddle, 40, sOffset));
		AssertTrue((pArea->GetMiddle() == sMiddle) && (pArea->GetOffset() == sOffset));
		sAfter = pArea->GetPlace(sFrom.x, sFrom.y, 0);
		AssertInt(sBefore.x - aaiMoves[ui][0], sAfter.x);
		AssertInt(sBefore.y - aaiMoves[ui][1], sAfter.y);
		DrawExpectedArea(&cMaker.mcGrid, &cStore, pArea, &cExpected, 0);
		AssertInt(0, CountDifferentPixels(pArea->GetImage(), &cExpected));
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
	pArea = NULL;
	cStore.Kill();
	cMaker.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Every pixel of a prop's picture is of one piece, and those of a higher one
// are of fine cells that are higher.
//
//////////////////////////////////////////////////////////////////////////
void TestPropPieces(void)
{
	CCityMaker		cMaker;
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

	cMaker.Init();
	cMaker.Make(4, 64, 64, 0);
	cStore.Init(&cMaker.mcGrid, &cMaker.mcPictures, NULL);
	pcProps = cStore.GetPropPictures();
	cDepths.Init();
	iMissing = 0;
	iWrong = 0;
	iSplit = 0;
	for (ui = 0; ui < pcProps->NumPictures(); ui += 7)
	{
		psPicture = pcProps->Get(ui);
		iHeight = cMaker.mcGrid.GetPropTable()->Get(psPicture->uiProp)->iHeight;
		iUp = (int32)(ui % PATTERN_SIZE);
		pcPieces = pcProps->GetPieces(pcProps->FindSplit(ui, (uint8)iUp));
		AssertPointer(pcPieces, pcProps->GetPieces(pcProps->FindSplit(ui, (uint8)iUp)));
		DrawPropGuide(&psPicture->cColours, &psPicture->sCorner, cMaker.mcGrid.GetPropTable()->Get(psPicture->uiProp), psPicture->uiTurn, &cDepths);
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
	cMaker.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Whatever stands in a room is over the walls behind it, on both of the
// storey's levels: nothing in its own game cell that's farther hides any of
// it, however tall it is.
//
//////////////////////////////////////////////////////////////////////////
void TestTallProps(void)
{
	CCityMaker		cMaker;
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

	cMaker.Init();
	cMaker.Make(4, 128, 96, 0);
	cStore.Init(&cMaker.mcGrid, &cMaker.mcPictures, NULL);
	pArea = OTMalloc<CCityArea>(&cMaker.mcGrid, &cStore, 640, 480);
	cDepths.Init();
	iHidden = 0;
	iTall = 0;
	for (uiPlace = 0; uiPlace < sizeof(asPlaces) / sizeof(asPlaces[0]); uiPlace++)
	{
		for (iLevels = 1; iLevels <= 4; iLevels++)
		{
			AssertTrue(pArea->Show(asPlaces[uiPlace], iLevels));
			for (ui = 0; ui < pArea->NumShown(); ui++)
			{
				psShown = pArea->GetShown(ui);
				if (!cStore.IsProp(psShown->uiPicture))
				{
					continue;
				}
				psProp = cStore.GetPropPictures()->Get(psShown->uiPicture - cStore.NumPatternPictures());
				if (IsFlat(psProp->uiProp) || IsHung(psProp->uiProp) || (cMaker.mcGrid.GetPropTable()->Get(psProp->uiProp)->iHeight <= PATTERN_SIZE - PROP_FOOT) ||
					(psShown->uiLevel + 1 >= iLevels) || (cMaker.mcGrid.GetPattern(psShown->uiX, psShown->uiY, cMaker.mcGrid.GetGroundLevel(psShown->uiX, psShown->uiY) + psShown->uiLevel + 1).uiPattern == PATTERN_AIR))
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
							iHidden += (pArea->GetDepths()->Get(psShown->sPlace.x + x, psShown->sPlace.y + y) < iDepth) ? 1 : 0;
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
	pArea = NULL;
	cStore.Kill();
	cMaker.Kill();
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
	CCityMaker			cMaker;
	CPictureStore		cStore;
	Ptr<CCityArea>		pArea;
	CBoardPicture		cExpected;
	CFileUtil			cFileUtil;
	char				szDirectory[] = "Output" _FS_ "CityArea";
	char				szDrop[] = "Output" _FS_ "CityArea" _FS_ "Drop.png";
	SInt32Vec2			sMiddle;
	int32				iHighest;
	int32				iDrop;
	int32				iHoles;
	int32				x;
	int32				y;

	cMaker.Init();
	cMaker.Make(6, 192, 192, 60);
	iHighest = 0;
	sMiddle.Init(0, 0);
	for (y = 24; y < 168; y++)
	{
		for (x = 24; x < 168; x++)
		{
			iDrop = cMaker.mcGrid.GetGroundHeight(x, y) - cMaker.mcGrid.GetGroundHeight(x, y + 1);
			if (iDrop > iHighest)
			{
				iHighest = iDrop;
				sMiddle.Init(x, y + 1);
			}
		}
	}
	AssertTrue(iHighest > PATTERN_SIZE);

	cStore.Init(&cMaker.mcGrid, &cMaker.mcPictures, NULL);
	pArea = OTMalloc<CCityArea>(&cMaker.mcGrid, &cStore, 640, 480);
	AssertTrue(pArea->Show(sMiddle, 1));
	DrawExpectedArea(&cMaker.mcGrid, &cStore, pArea, &cExpected, 0x1000);
	iHoles = 0;
	for (y = 0; y < cExpected.GetHeight(); y++)
	{
		for (x = 0; x < cExpected.GetWidth(); x++)
		{
			iHoles += (cExpected.Get(x, y) == 0x1000) ? 1 : 0;
		}
	}
	AssertInt(0, iHoles);
	cExpected.Kill();
	cFileUtil.TouchDir(szDirectory);
	AssertTrue(SavePNG(pArea->GetImage(), szDrop));

	pArea = NULL;
	cStore.Kill();
	cMaker.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Neon lights what's round it and is itself as it was painted.  What's drawn
// over the area later is lit where it's near, and nothing is without any.
//
//////////////////////////////////////////////////////////////////////////
void TestAreaGlow(void)
{
	CCityMaker			cMaker;
	CPictureStore		cStore;
	Ptr<CCityArea>		pArea;
	Ptr<CImage>			pImage;
	CImageAccessor*		pcColour;
	SAreaPicture*		psShown;
	SPropPicture*		psProp;
	uint8				auiColour[4];
	uint8				auiLit[4];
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

	cMaker.Init();
	cMaker.Make(4, 128, 96, 0);
	cStore.Init(&cMaker.mcGrid, &cMaker.mcPictures, NULL);
	pArea = OTMalloc<CCityArea>(&cMaker.mcGrid, &cStore, 640, 480, BD_Max);
	bFound = false;
	for (y = 10; (y < 86) && !bFound; y += 12)
	{
		for (x = 10; (x < 118) && !bFound; x += 12)
		{
			AssertTrue(pArea->Show(SInt32Vec2(x, y), 40));
			bFound = pArea->GetGlow()->NumLights() > 12;
		}
	}
	AssertTrue(bFound);

	pImage = pArea->GetImage();
	pcColour = CImageAccessorCreator::Create(&pImage, PT_uint8, IMAGE_DIFFUSE_RED, IMAGE_DIFFUSE_GREEN, IMAGE_DIFFUSE_BLUE, CHANNEL_STOP);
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
			memset(auiColour, 60, sizeof(auiColour));
			memset(auiLit, 255, sizeof(auiLit));
			pArea->GetGlow()->Light(x, y, auiColour);
			pArea->GetGlow()->Light(x, y, auiLit);
			iSeen += (auiColour[0] + auiColour[1] + auiColour[2] > 200) ? 1 : 0;
			iChanged += ((auiColour[0] < 60) || (auiColour[1] < 60) || (auiColour[2] < 60) || (auiLit[0] + auiLit[1] + auiLit[2] != 3 * 255)) ? 1 : 0;
		}
	}
	AssertTrue(iSeen > 500);
	AssertInt(0, iChanged);

	pArea->GetGlow()->Clear();
	AssertSize(0, pArea->GetGlow()->NumLights());
	memset(auiColour, 60, sizeof(auiColour));
	pArea->GetGlow()->Light(320, 240, auiColour);
	AssertInt(60, auiColour[0]);

	pImage = NULL;
	pArea = NULL;
	cStore.Kill();
	cMaker.Kill();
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
	TestCityAreaDrop();
	TestAreaGlow();

	ImageChannelDescriptorKill();
	ObjectsKill(false);
	TestStatistics();
}

