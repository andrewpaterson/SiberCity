/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela TestSiberCityLib

Codaphela TestSiberCityLib is free software: you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela TestSiberCityLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with Codaphela TestSiberCityLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include <string.h>
#include "BaseLib/FileUtil.h"
#include "BaseLib/TextFile.h"
#include "SiberCityLib/PictureStore.h"
#include "SiberCityLib/StreetBuilder.h"
#include "StandardLib/Objects.h"
#include "SupportLib/ImageChannel.h"
#include "TestLib/Assert.h"


void MakeTestCity(CCityLayout* pcLayout, uint32 uiSeed);


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestBoardColours(void)
{
	ARGB32	sColour;
	CChars	szPalette;
	int32	i;

	for (i = 0; i < BOARD_COLOURS; i++)
	{
		sColour = GetBoardColour((uint8)i);
		AssertInt(i, GetNearestBoardColour(sColour & 0xff, (sColour >> 8) & 0xff, (sColour >> 16) & 0xff));
	}
	AssertInt(0xff, GetNearestBoardColour(250, 240, 230));
	AssertInt(0x07, GetNearestBoardColour(255, 10, 20));
	AssertInt(0x38, GetNearestBoardColour(10, 255, 20));
	AssertInt(0xc0, GetNearestBoardColour(10, 0, 255));

	szPalette.Init();
	WriteBoardPalette(&szPalette);
	AssertTrue(szPalette.StartsWith("GIMP Palette\n"));
	AssertTrue(szPalette.Contains("\n255 255 255\tColour 255\n"));
	szPalette.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestBoardPictureFile(void)
{
	CBoardPicture	cPicture;
	CBoardPicture	cLoaded;
	int32			iOthers;
	int32			i;
	int32			iWrong;

	cPicture.Init(32, 9);
	for (i = 0; i < 256; i++)
	{
		cPicture.Set(i % 32, i / 32, (uint16)i);
	}
	AssertSize(256, cPicture.NumDrawn());
	AssertTrue(cPicture.Save("Output" _FS_ "Pictures" _FS_ "Colours.png"));
	cLoaded.Init();
	AssertTrue(cLoaded.Load("Output" _FS_ "Pictures" _FS_ "Colours.png", &iOthers));
	AssertInt(0, iOthers);
	AssertInt(32, cLoaded.GetWidth());
	AssertInt(9, cLoaded.GetHeight());
	iWrong = 0;
	for (i = 0; i < 32 * 9; i++)
	{
		iWrong += (cLoaded.Get(i % 32, i / 32) != cPicture.Get(i % 32, i / 32)) ? 1 : 0;
	}
	AssertInt(0, iWrong);
	AssertFalse(cLoaded.Load("Output" _FS_ "Pictures" _FS_ "None.png", &iOthers));
	cLoaded.Kill();
	cPicture.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The outline of a flat tile and of a full one, and which face is where.
//
//////////////////////////////////////////////////////////////////////////
void TestGuideShape(void)
{
	SFinePattern		sPattern;
	CBoardPicture		cGuide;
	uint8				uiTop;
	uint8				uiRight;
	uint8				uiLeft;
	const SFineKind*	psKind;

	cGuide.Init();
	ClearPattern(&sPattern);
	DrawGuide(&cGuide, &sPattern, 0, 0, NULL);
	AssertInt(PICTURE_WIDTH, cGuide.GetWidth());
	AssertInt(PICTURE_HEIGHT, cGuide.GetHeight());
	AssertSize(0, cGuide.NumDrawn());

	//A block fills the diamond's area and 48 rows more of its width.
	FillPattern(&sPattern, 0, 0, 0, 8, 8, 8, FK_Brick);
	DrawGuide(&cGuide, &sPattern, 0, 0, NULL);
	AssertSize(80 * 40 / 2 + 80 * 48, cGuide.NumDrawn());
	psKind = GetFineKind(FK_Brick);
	uiTop = GetNearestBoardColour(psKind->uiRed, psKind->uiGreen, psKind->uiBlue);
	uiRight = GetNearestBoardColour(psKind->uiRed * 58 / 100, psKind->uiGreen * 58 / 100, psKind->uiBlue * 58 / 100);
	uiLeft = GetNearestBoardColour(psKind->uiRed * 78 / 100, psKind->uiGreen * 78 / 100, psKind->uiBlue * 78 / 100);
	AssertInt(uiTop, cGuide.Get(40, 20));
	AssertInt(uiTop, cGuide.Get(40, 38));
	AssertInt(uiLeft, cGuide.Get(38, 60));
	AssertInt(uiRight, cGuide.Get(42, 60));
	AssertInt(PICTURE_CLEAR, cGuide.Get(0, 0));
	AssertInt(PICTURE_CLEAR, cGuide.Get(79, 87));

	//One fine cell on the ground at the north: 10 by 5 and 6 high, to the nearest pixel, its top 42 pixels down.
	ClearPattern(&sPattern);
	sPattern.auiKinds[GetFineIndex(0, 0, 0)] = FK_Brick;
	DrawGuide(&cGuide, &sPattern, 0, 0, NULL);
	AssertSize(10 * 5 / 2 + 10 * 6 + 1, cGuide.NumDrawn());
	AssertInt(uiTop, cGuide.Get(40, 44));
	AssertInt(PICTURE_CLEAR, cGuide.Get(40, 41));
	AssertInt(PICTURE_CLEAR, cGuide.Get(40, 53));

	//Turned once it's at the east, the right of the picture.
	DrawGuide(&cGuide, &sPattern, 1, 0, NULL);
	AssertInt(uiTop, cGuide.Get(75, 62));
	AssertInt(PICTURE_CLEAR, cGuide.Get(40, 44));
	cGuide.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Ground up to the north is seen to end higher at the back, and as before
// at the front.
//
//////////////////////////////////////////////////////////////////////////
void TestGuideSlope(void)
{
	SFinePattern	sPattern;
	CBoardPicture	cGuide;

	cGuide.Init();
	ClearPattern(&sPattern);
	FillPattern(&sPattern, 0, 0, 0, 8, 8, 1, FK_PavingSlab);
	DrawGuide(&cGuide, &sPattern, 0, SLOPE_NORTH_WEST | SLOPE_NORTH_EAST, NULL);
	AssertInt(PICTURE_HEIGHT + PICTURE_SLOPE, cGuide.GetHeight());

	//Raised, the back corner's top is 42 down; level it would be 48.  The left corner isn't raised, the right one is.
	AssertInt(PICTURE_CLEAR, cGuide.Get(40, 41));
	AssertTrue(cGuide.Get(40, 43) != PICTURE_CLEAR);
	AssertInt(PICTURE_CLEAR, cGuide.Get(1, 66));
	AssertTrue(cGuide.Get(1, 69) != PICTURE_CLEAR);
	AssertInt(PICTURE_CLEAR, cGuide.Get(78, 60));
	AssertTrue(cGuide.Get(78, 63) != PICTURE_CLEAR);
	AssertTrue(cGuide.Get(40, 92) != PICTURE_CLEAR);
	cGuide.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestGuideWords(void)
{
	SFinePattern				sPattern;
	CBoardPicture				cGuide;
	CArrayTemplate<SSeenKind>	asSeen;
	CChars						szWords;

	cGuide.Init();
	asSeen.Init();
	ClearPattern(&sPattern);
	FillPattern(&sPattern, 0, 0, 0, 8, 8, 1, FK_Concrete);
	FillPattern(&sPattern, 0, 0, 1, 8, 8, 2, FK_PavingSlab);
	FillSide(&sPattern, CS_North, 0, 8, 0, 1, 1, 2, FK_ConcreteKerb);
	FillSide(&sPattern, CS_North, 1, 2, 1, 2, 2, 8, FK_Pole);
	DrawGuide(&cGuide, &sPattern, 1, 0, &asSeen);
	szWords.Init();
	DescribeSeen(&szWords, &asSeen, 0);
	AssertString("isometric pixel art game tile, city of the 1970s' future, lit from the upper left: paving slab over most of the tile, concrete along both lower edges, "
		"concrete kerb along the lower right edge, pole standing at the right corner", szWords.Text());
	szWords.Kill();
	asSeen.Kill();
	cGuide.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Level ground among level ground is masked as a diamond, its sides being
// behind the ground in front.  What's in the mask on the sheet is what the
// tile's picture has there.
//
//////////////////////////////////////////////////////////////////////////
void CheckSheet(CPictureStore* pcStore, CCityGrid* pcGrid, SCityPicture* psPicture, int32* piLevel, int32* piWrong)
{
	CBoardPicture	cSheet;
	CBoardPicture	cMask;
	CBoardPicture*	pcTile;
	SInt32Vec3		sPlace;
	bool			bLevel;
	int32			iWhite;
	int32			iPixel;
	int32			i;
	int32			x;
	int32			y;

	cSheet.Init();
	cMask.Init();
	pcStore->DrawSheet(&cSheet, pcStore->GetIndex(psPicture));
	pcStore->DrawMask(&cMask, pcStore->GetIndex(psPicture));
	pcTile = pcStore->Get(pcStore->GetIndex(psPicture));
	iWhite = 0;
	for (y = 0; y < SHEET_HEIGHT; y++)
	{
		for (x = 0; x < SHEET_WIDTH; x++)
		{
			if (cMask.Get(x, y) != 0)
			{
				iWhite++;
				iPixel = pcTile->Get(x - SHEET_CORNER_X + CELL_HALF_WIDTH, y - SHEET_CORNER_Y - 2 * CELL_HALF_HEIGHT + pcTile->GetHeight());
				(*piWrong) += ((iPixel == PICTURE_CLEAR) || (iPixel != cSheet.Get(x, y))) ? 1 : 0;
			}
		}
	}

	sPlace = psPicture->sPlace;
	bLevel = psPicture->uiSlope == SLOPE_FLAT;
	for (i = 0; i < 9; i++)
	{
		x = sPlace.x + i % 3 - 1;
		y = sPlace.y + i / 3 - 1;
		bLevel = bLevel && (pcGrid->GetSlope(x, y) == SLOPE_FLAT) && (pcGrid->GetGroundHeight(x, y) == pcGrid->GetGroundHeight(sPlace.x, sPlace.y));
	}
	if (bLevel && (pcStore->Get(pcStore->GetIndex(psPicture))->NumDrawn() == 80 * 40 / 2 + 80 * 2 * FINE_HEIGHT))
	{
		(*piLevel)++;
		(*piWrong) += ((iWhite < 80 * 40 / 2) || (iWhite >= 80 * 40 / 2 + 80 * 2 * FINE_HEIGHT)) ? 1 : 0;
	}
	cMask.Kill();
	cSheet.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The streets round a junction, drawn from their pictures, to be looked
// at; what's written for painting; and finished pictures read back.
//
//////////////////////////////////////////////////////////////////////////
void TestPictureStore(void)
{
	char				szDirectory[] = "Output" _FS_ "Pictures" _FS_ "Store";
	CFileUtil			cFileUtil;
	CTextFile			cFile;
	CCityLayout			cLayout;
	CCityGrid			cGrid;
	CPatternTable		cTable;
	CStreetBuilder		cBuilder;
	CPictureList		cList;
	CPictureStore		cStore;
	CBoardPicture		cView;
	CBoardPicture		cSheet;
	CBoardPicture		cTile;
	CChars				szName;
	SInt32Vec2			sPlace;
	SLayoutCell*		psCell;
	size				ui;
	size				uiPicture;
	int32				iWrong;
	int32				iLevel;
	int32				x;
	int32				y;
	int32				z;

	AssertTrue(cFileUtil.TouchDir(szDirectory));
	MakeTestCity(&cLayout, 1);
	cTable.Init();
	cGrid.Init(cLayout.GetWidth(), cLayout.GetDepth(), &cTable);
	cBuilder.Init(&cLayout, &cGrid);
	cBuilder.Build();
	cList.Init();
	cList.Gather(&cGrid);
	cStore.Init(&cGrid, &cList, szDirectory);
	AssertSize(0, cStore.NumFinished());

	//Where an arterial and a street cross, the nearest to the middle.
	sPlace.Init(0, 0);
	for (ui = 0; ui < (size)cLayout.GetWidth() * cLayout.GetDepth(); ui++)
	{
		x = (int32)(ui % cLayout.GetWidth());
		y = (int32)(ui / cLayout.GetWidth());
		psCell = cLayout.GetCell(x, y);
		if ((psCell->uiGround == CG_Arterial) && ((psCell->uiMarks & 3) == 3) && (abs(x - 288) + abs(y - 288) < abs(sPlace.x - 288) + abs(sPlace.y - 288)))
		{
			sPlace.Init(x, y);
		}
	}
	cView.Init(960, 720);
	cView.Fill(0);
	for (y = sPlace.y - 24; y < sPlace.y + 24; y++)
	{
		for (x = sPlace.x - 24; x < sPlace.x + 24; x++)
		{
			for (z = 0; z < cGrid.GetLevels(x, y); z++)
			{
				cStore.DrawCell(&cView, 480 - GetScreenPlace(sPlace.x, sPlace.y, 0).x, 360 - GetScreenPlace(sPlace.x, sPlace.y, 0).y, x, y, z);
			}
		}
	}
	AssertTrue(cView.Save("Output" _FS_ "Pictures" _FS_ "Junction.png"));
	cView.Kill();

	AssertTrue((SHEET_WIDTH <= 256) && (SHEET_HEIGHT <= 256) && (SHEET_WIDTH % 4 == 0) && (SHEET_HEIGHT % 4 == 0));
	iWrong = 0;
	iLevel = 0;
	for (ui = 0; ui < cList.NumPictures(); ui++)
	{
		if (cList.Get(ui)->sPlace.z == cGrid.GetGroundLevel(cList.Get(ui)->sPlace.x, cList.Get(ui)->sPlace.y))
		{
			CheckSheet(&cStore, &cGrid, cList.Get(ui), &iLevel, &iWrong);
		}
	}
	AssertInt(0, iWrong);
	AssertTrue(iLevel > 10);

	AssertTrue(cStore.WriteForPainting(8));
	AssertTrue(cFile.Init()->Read("Output" _FS_ "Pictures" _FS_ "Store" _FS_ "Pictures.txt"));
	AssertTrue(cFile.Length() > 1000);
	cFile.Kill();

	//Two finished: one as its whole sheet, repainted white all over, and one as the tile.  One is the wrong size.
	cSheet.Init(SHEET_WIDTH, SHEET_HEIGHT);
	cSheet.Fill(255);
	szName.Init(szDirectory);
	szName.Append(_FS_ "Finished" _FS_)->AppendHexLower(cList.Get(3)->uiHash, 16);
	szName.Append(".png");
	AssertTrue(cSheet.Save(szName.Text()));
	szName.Kill();
	cSheet.Kill();
	cTile.Init(PICTURE_WIDTH, PICTURE_HEIGHT);
	cTile.Set(40, 60, 7);
	szName.Init(szDirectory);
	szName.Append(_FS_ "Finished" _FS_)->AppendHexLower(cList.Get(5)->uiHash, 16);
	szName.Append(".png");
	AssertTrue(cTile.Save(szName.Text()));
	szName.Kill();
	cTile.Kill();
	cTile.Init(10, 10);
	szName.Init(szDirectory);
	szName.Append(_FS_ "Finished" _FS_)->AppendHexLower(cList.Get(6)->uiHash, 16);
	szName.Append(".png");
	AssertTrue(cTile.Save(szName.Text()));
	szName.Kill();
	cTile.Kill();

	uiPicture = cStore.Get(3)->NumDrawn();
	cStore.Kill();
	cStore.Init(&cGrid, &cList, szDirectory);
	AssertSize(2, cStore.NumFinished());
	AssertTrue(cStore.IsFinished(3));
	AssertTrue(cStore.IsFinished(5));
	AssertSize(uiPicture, cStore.Get(3)->NumDrawn());

	//Where the sheet's mask is white it's as painted, and the rest is still the guide.
	cSheet.Init();
	cStore.DrawMask(&cSheet, 3);
	cTile.Init();
	DrawGuide(&cTile, cTable.Get(cList.Get(3)->uiPattern), cList.Get(3)->uiTurn, cList.Get(3)->uiSlope, NULL);
	iWrong = 0;
	for (ui = 0; ui < PICTURE_WIDTH * PICTURE_HEIGHT; ui++)
	{
		x = (int32)ui % PICTURE_WIDTH;
		y = (int32)ui / PICTURE_WIDTH;
		z = cSheet.Get(SHEET_CORNER_X - CELL_HALF_WIDTH + x, SHEET_CORNER_Y + 2 * CELL_HALF_HEIGHT - cStore.Get(3)->GetHeight() + y);
		iWrong += (cStore.Get(3)->Get(x, y) != ((z != 0) ? 255 : cTile.Get(x, y))) ? 1 : 0;
	}
	AssertInt(0, iWrong);
	cTile.Kill();
	cSheet.Kill();
	AssertSize(1, cStore.Get(5)->NumDrawn());
	AssertInt(7, cStore.Get(5)->Get(40, 60));
	AssertTrue(strstr(cStore.GetProblems(), "neither the tile's size") != NULL);

	//What's finished needs no guide any more.
	AssertTrue(cStore.WriteForPainting(8));
	szName.Init(szDirectory);
	szName.Append(_FS_ "Guides" _FS_)->AppendHexLower(cList.Get(3)->uiHash, 16);
	szName.Append(".png");
	AssertFalse(cFileUtil.Exists(szName.Text()));
	szName.Kill();

	cStore.Kill();
	cList.Kill();
	cBuilder.Kill();
	cGrid.Kill();
	cTable.Kill();
	cLayout.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestPictures(void)
{
	CFileUtil	cFileUtil;

	BeginTests();
	ObjectsInit();
	ImageChannelDescriptorInit();
	AssertTrue(cFileUtil.RemoveDir("Output" _FS_ "Pictures"));
	AssertTrue(cFileUtil.TouchDir("Output" _FS_ "Pictures"));

	TestBoardColours();
	TestBoardPictureFile();
	TestGuideShape();
	TestGuideSlope();
	TestGuideWords();
	TestPictureStore();

	ImageChannelDescriptorKill();
	ObjectsKill(false);
	TestStatistics();
}

