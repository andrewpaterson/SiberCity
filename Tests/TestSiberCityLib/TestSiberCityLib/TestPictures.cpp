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
#include <string.h>
#include "BaseLib/FileUtil.h"
#include "BaseLib/TextFile.h"
#include "SiberCityLib/PictureStore.h"
#include "SiberCityLib/StreetBuilder.h"
#include "StandardLib/Objects.h"
#include "SupportLib/ImageChannel.h"
#include "TestLib/Assert.h"


void MakeTestCity(CCityLayout* pcLayout, uint32 uiSeed);


//Looks at every weave there is, to compare what's found by looking at a few.
class CTestWeaver : public CBoardWeaver
{
public:
	int64	GetLeast(ARGB32 sColour, SBoardWeave* psDest);
};


//////////////////////////////////////////////////////////////////////////
//
// How far a colour is from the nearest weave, and the first made of those that are as near.
//
//////////////////////////////////////////////////////////////////////////
int64 CTestWeaver::GetLeast(ARGB32 sColour, SBoardWeave* psDest)
{
	SEyeColour		sWanted;
	SWeaveChoice*	psChoice;
	int64			iLeast;
	int64			iOff;
	uint32			uiOrder;
	size			ui;

	GetEyeColour(sColour, &sWanted);
	iLeast = INT64_MAX;
	uiOrder = 0;
	for (ui = 0; ui < masChoices.NumElements(); ui++)
	{
		psChoice = masChoices.Get(ui);
		iOff = GetDifference(&psChoice->sColour, &sWanted, WEAVE_TINT_WEIGHT) + psChoice->iShows;
		if ((iOff < iLeast) || ((iOff == iLeast) && (psChoice->uiOrder < uiOrder)))
		{
			iLeast = iOff;
			uiOrder = psChoice->uiOrder;
			psDest->uiMain = psChoice->uiMain;
			psDest->uiOther = psChoice->uiOther;
			psDest->uiQuarters = psChoice->uiQuarters;
		}
	}
	return iLeast;
}


//////////////////////////////////////////////////////////////////////////
//
// The nearest weave is found, whatever the colour.
//
//////////////////////////////////////////////////////////////////////////
void TestWeavesFound(void)
{
	CTestWeaver			cWeaver;
	const SBoardWeave*	psWeave;
	SBoardWeave			sExpected;
	ARGB32				sColour;
	int32				iWoven;
	int32				iWrong;
	int32				i;

	cWeaver.Init();
	iWoven = 0;
	iWrong = 0;
	for (i = 0; i < 300; i++)
	{
		sColour = Set32BitColour((uint32)(i * 37 % 256), (uint32)(i * 101 % 256), (uint32)(i * 53 % 256), (uint32)255);
		psWeave = cWeaver.Get(sColour);
		if (psWeave->uiQuarters != 0)
		{
			cWeaver.GetLeast(sColour, &sExpected);
			iWoven++;
			iWrong += ((psWeave->uiMain == sExpected.uiMain) && (psWeave->uiOther == sExpected.uiOther) && (psWeave->uiQuarters == sExpected.uiQuarters)) ? 0 : 1;
		}
	}
	AssertTrue(iWoven > 100);
	AssertInt(0, iWrong);
	cWeaver.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestBoardColours(void)
{
	CBoardWeaver		cWeaver;
	const SBoardWeave*	psWeave;
	CChars				szPalette;
	int32				i;
	int32				iWoven;

	//One of the board's own is itself.
	cWeaver.Init();
	for (i = 0; i < BOARD_COLOURS; i++)
	{
		psWeave = cWeaver.Get(GetBoardColour((uint8)i));
		AssertInt(i, psWeave->uiMain);
		AssertInt(0, psWeave->uiQuarters);
	}

	//Black and white are solid; most greys between the board's are woven of two, neither far from it in lightness.
	AssertInt(0x00, cWeaver.Get(COLOUR_BLACK)->uiMain);
	AssertInt(0, cWeaver.Get(COLOUR_BLACK)->iLight);
	AssertInt(0xff, cWeaver.Get(COLOUR_WHITE)->uiMain);
	iWoven = 0;
	for (i = 0; i < 256; i++)
	{
		psWeave = cWeaver.Get(Set32BitColour((uint32)i, (uint32)i, (uint32)i, (uint32)255));
		iWoven += (psWeave->uiQuarters != 0) ? 1 : 0;
		AssertTrue(psWeave->uiQuarters <= 2);
		AssertTrue((psWeave->uiQuarters == 0) == (psWeave->uiMain == psWeave->uiOther));
	}
	AssertTrue((iWoven > 64) && (iWoven < 256));

	//The user's own trial: the wall and the road are solid, the darkest shadow and the signs' cyan and pink are not.
	AssertInt(0x52, cWeaver.Get(Set32BitColour((uint32)0x48, (uint32)0x4c, (uint32)0x4e, (uint32)255))->uiMain);
	AssertInt(0, cWeaver.Get(Set32BitColour((uint32)0x48, (uint32)0x4c, (uint32)0x4e, (uint32)255))->uiQuarters);
	AssertInt(0, cWeaver.Get(Set32BitColour((uint32)0x32, (uint32)0x46, (uint32)0x4e, (uint32)255))->uiQuarters);

	//The plain road, the most of any one thing on the screen, is solid.
	AssertInt(0x52, cWeaver.Get(GetGuideColour(FK_Asphalt, 100))->uiMain);
	AssertInt(0, cWeaver.Get(GetGuideColour(FK_Asphalt, 100))->uiQuarters);
	AssertTrue(cWeaver.Get(Set32BitColour((uint32)0x1e, (uint32)0x21, (uint32)0x26, (uint32)255))->uiQuarters != 0);
	AssertTrue(cWeaver.Get(Set32BitColour((uint32)0x84, (uint32)0xd5, (uint32)0xd9, (uint32)255))->uiQuarters != 0);
	AssertTrue(cWeaver.Get(Set32BitColour((uint32)0xd6, (uint32)0x9e, (uint32)0xd0, (uint32)255))->uiQuarters != 0);
	cWeaver.Kill();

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
	CBoardPicture	cAgain;
	CBoardWeaver	cWeaver;
	CColourPicture	cLoaded;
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
	AssertTrue(cLoaded.Load("Output" _FS_ "Pictures" _FS_ "Colours.png"));
	AssertInt(32, cLoaded.GetWidth());
	AssertInt(9, cLoaded.GetHeight());
	cAgain.Init();
	cWeaver.Init();
	cAgain.SetFromColours(&cLoaded, &cWeaver);
	cWeaver.Kill();
	iWrong = 0;
	for (i = 0; i < 32 * 9; i++)
	{
		iWrong += (cAgain.Get(i % 32, i / 32) != cPicture.Get(i % 32, i / 32)) ? 1 : 0;
	}
	AssertInt(0, iWrong);
	AssertFalse(cLoaded.Load("Output" _FS_ "Pictures" _FS_ "None.png"));
	cAgain.Kill();
	cLoaded.Kill();
	cPicture.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Every colour is kept in a file, and what's half clear is all or nothing.
//
//////////////////////////////////////////////////////////////////////////
void TestColourPictureFile(void)
{
	CColourPicture	cPicture;
	CColourPicture	cLoaded;
	int32			i;
	int32			iWrong;

	cPicture.Init(64, 64);
	for (i = 0; i < 64 * 63; i++)
	{
		cPicture.Set(i % 64, i / 64, Set32BitColour((uint32)(i * 7 & 0xff), (uint32)(i * 13 & 0xff), (uint32)(i >> 4 & 0xff), (uint32)255));
	}
	cPicture.Set(0, 63, Set32BitColour((uint32)10, (uint32)20, (uint32)30, (uint32)127));
	cPicture.Set(1, 63, Set32BitColour((uint32)10, (uint32)20, (uint32)30, (uint32)128));
	AssertTrue(cPicture.Save("Output" _FS_ "Pictures" _FS_ "AllColours.png"));
	cLoaded.Init();
	AssertTrue(cLoaded.Load("Output" _FS_ "Pictures" _FS_ "AllColours.png"));
	iWrong = 0;
	for (i = 0; i < 64 * 63; i++)
	{
		iWrong += (cLoaded.Get(i % 64, i / 64) != cPicture.Get(i % 64, i / 64)) ? 1 : 0;
	}
	AssertInt(0, iWrong);
	AssertIntHex(COLOUR_CLEAR, cLoaded.Get(0, 63));
	AssertIntHex(Set32BitColour((uint32)10, (uint32)20, (uint32)30, (uint32)255), cLoaded.Get(1, 63));
	AssertIntHex(COLOUR_CLEAR, cLoaded.Get(2, 63));
	cLoaded.Kill();
	cPicture.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A woven colour is in a pattern of 2 by 2 that runs on from one picture to
// another an even number of pixels away; a line of it and a speck are solid.
//
//////////////////////////////////////////////////////////////////////////
void TestBoardFromColours(void)
{
	CColourPicture		cColours;
	CBoardPicture		cBoard;
	CBoardWeaver		cWeaver;
	SBoardWeave			sWeave;
	ARGB32				sDark;
	int32				aiSeen[2];
	int32				iWrong;
	int32				x;
	int32				y;

	cWeaver.Init();
	sDark = Set32BitColour((uint32)0x1e, (uint32)0x21, (uint32)0x26, (uint32)255);
	sWeave = *cWeaver.Get(sDark);
	cColours.Init(40, 40);
	for (y = 0; y < 16; y++)
	{
		for (x = 0; x < 16; x++)
		{
			cColours.Set(x, y, sDark);
		}
	}
	for (x = 0; x < 40; x++)
	{
		cColours.Set(x, 20, COLOUR_WHITE);
		cColours.Set(x, 30, COLOUR_WHITE);
		cColours.Set(x, 32, COLOUR_WHITE);
	}
	cColours.Set(20, 20, sDark);
	cColours.Set(21, 31, sDark);
	cBoard.Init();
	cBoard.SetFromColours(&cColours, &cWeaver);

	memset(aiSeen, 0, sizeof(aiSeen));
	iWrong = 0;
	for (y = 0; y < 16; y++)
	{
		for (x = 0; x < 16; x++)
		{
			aiSeen[(cBoard.Get(x, y) == sWeave.uiOther) ? 1 : 0]++;
			iWrong += ((cBoard.Get(x, y) != sWeave.uiMain) && (cBoard.Get(x, y) != sWeave.uiOther)) ? 1 : 0;
			iWrong += (cBoard.Get(x, y) != cBoard.Get(x & 1, y & 1)) ? 1 : 0;
		}
	}
	AssertInt(0, iWrong);
	AssertInt(64 * sWeave.uiQuarters, aiSeen[1]);
	AssertInt(256 - 64 * sWeave.uiQuarters, aiSeen[0]);
	AssertInt(sWeave.uiSolid, cBoard.Get(20, 20));
	AssertInt(sWeave.uiSolid, cBoard.Get(21, 31));
	AssertInt(0xff, cBoard.Get(19, 20));
	AssertInt(PICTURE_CLEAR, cBoard.Get(16, 0));
	AssertInt(PICTURE_CLEAR, cBoard.Get(20, 31));
	cBoard.Kill();
	cColours.Kill();
	cWeaver.Kill();

	//Game cells are an even number of pixels apart on the screen, whichever way.
	AssertInt(0, CELL_HALF_WIDTH % 2 + CELL_HALF_HEIGHT % 2 + FINE_HEIGHT % 2 + LEVEL_HEIGHT % 2 + PICTURE_HEIGHT % 2 + PICTURE_SLOPE % 2);
}


//////////////////////////////////////////////////////////////////////////
//
// The outline of a flat tile and of a full one, and which face is where.
//
//////////////////////////////////////////////////////////////////////////
void TestGuideShape(void)
{
	SFinePattern	sPattern;
	CColourPicture	cGuide;
	ARGB32			sTop;
	ARGB32			sRight;
	ARGB32			sLeft;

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
	sTop = GetGuideColour(FK_Brick, 100);
	sRight = GetGuideColour(FK_Brick, 58);
	sLeft = GetGuideColour(FK_Brick, 78);
	AssertIntHex(sTop, cGuide.Get(40, 20));
	AssertIntHex(sTop, cGuide.Get(40, 38));
	AssertIntHex(sLeft, cGuide.Get(38, 60));
	AssertIntHex(sRight, cGuide.Get(42, 60));
	AssertIntHex(COLOUR_CLEAR, cGuide.Get(0, 0));
	AssertIntHex(COLOUR_CLEAR, cGuide.Get(79, 87));

	//One fine cell on the ground at the north: 10 by 5 and 6 high, to the nearest pixel, its top 42 pixels down.
	ClearPattern(&sPattern);
	sPattern.auiKinds[GetFineIndex(0, 0, 0)] = FK_Brick;
	DrawGuide(&cGuide, &sPattern, 0, 0, NULL);
	AssertSize(10 * 5 / 2 + 10 * 6 + 1, cGuide.NumDrawn());
	AssertIntHex(sTop, cGuide.Get(40, 44));
	AssertIntHex(COLOUR_CLEAR, cGuide.Get(40, 41));
	AssertIntHex(COLOUR_CLEAR, cGuide.Get(40, 53));

	//Turned once it's at the east, the right of the picture.
	DrawGuide(&cGuide, &sPattern, 1, 0, NULL);
	AssertIntHex(sTop, cGuide.Get(75, 62));
	AssertIntHex(COLOUR_CLEAR, cGuide.Get(40, 44));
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
	CColourPicture	cGuide;

	cGuide.Init();
	ClearPattern(&sPattern);
	FillPattern(&sPattern, 0, 0, 0, 8, 8, 1, FK_PavingSlab);
	DrawGuide(&cGuide, &sPattern, 0, SLOPE_NORTH_WEST | SLOPE_NORTH_EAST, NULL);
	AssertInt(PICTURE_HEIGHT + PICTURE_SLOPE, cGuide.GetHeight());

	//Raised, the back corner's top is 42 down; level it would be 48.  The left corner isn't raised, the right one is.
	AssertIntHex(COLOUR_CLEAR, cGuide.Get(40, 41));
	AssertTrue(cGuide.Get(40, 43) != COLOUR_CLEAR);
	AssertIntHex(COLOUR_CLEAR, cGuide.Get(1, 66));
	AssertTrue(cGuide.Get(1, 69) != COLOUR_CLEAR);
	AssertIntHex(COLOUR_CLEAR, cGuide.Get(78, 60));
	AssertTrue(cGuide.Get(78, 63) != COLOUR_CLEAR);
	AssertTrue(cGuide.Get(40, 92) != COLOUR_CLEAR);
	cGuide.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Slabs 4 fine cells long have joints on the city's lines, a kerb only
// across it, and asphalt none.
//
//////////////////////////////////////////////////////////////////////////
void TestGuideJoints(void)
{
	SFinePattern	sPattern;
	CColourPicture	cGuide;
	int32			aiJoints[2];
	int32			iTurn;
	int32			iWrong;
	int32			i;
	int32			x;
	int32			y;
	ARGB32			sColour;
	bool			bKerb;
	bool			bJoint;

	//The top of the slabs, 6 pixels up from the ground, is the diamond from 42 down.  Joints run along its two upper edges,
	//and through its middle at 62.
	cGuide.Init();
	ClearPattern(&sPattern);
	FillPattern(&sPattern, 0, 0, 0, 8, 8, 1, FK_PavingSlab);
	DrawGuide(&cGuide, &sPattern, 0, 0, NULL);
	AssertIntHex(GetGuideColour(FK_PavingSlab, 66), cGuide.Get(40, 42));
	AssertIntHex(GetGuideColour(FK_PavingSlab, 66), cGuide.Get(40, 62));
	AssertIntHex(GetGuideColour(FK_PavingSlab, 66), cGuide.Get(20, 52));
	AssertIntHex(GetGuideColour(FK_PavingSlab, 66), cGuide.Get(60, 52));
	AssertIntHex(GetGuideColour(FK_PavingSlab, 100), cGuide.Get(40, 52));
	AssertIntHex(GetGuideColour(FK_PavingSlab, 100), cGuide.Get(20, 62));
	AssertIntHex(GetGuideColour(FK_PavingSlab, 100), cGuide.Get(60, 62));
	AssertIntHex(GetGuideColour(FK_PavingSlab, 100), cGuide.Get(40, 72));

	//A kerb along each side in turn, with asphalt inside it.
	ClearPattern(&sPattern);
	FillPattern(&sPattern, 0, 0, 0, 8, 8, 1, FK_Asphalt);
	FillSide(&sPattern, CS_North, 0, 8, 0, 1, 0, 1, FK_ConcreteKerb);
	for (iTurn = 0; iTurn < 4; iTurn++)
	{
		DrawGuide(&cGuide, &sPattern, (uint8)iTurn, 0, NULL);
		memset(aiJoints, 0, sizeof(aiJoints));
		iWrong = 0;
		for (i = 0; i < PICTURE_WIDTH * PICTURE_HEIGHT; i++)
		{
			x = i % PICTURE_WIDTH;
			y = i / PICTURE_WIDTH;
			sColour = cGuide.Get(x, y);
			bKerb = (sColour == GetGuideColour(FK_ConcreteKerb, 100)) || (sColour == GetGuideColour(FK_ConcreteKerb, 78)) || (sColour == GetGuideColour(FK_ConcreteKerb, 58));
			bJoint = (sColour == GetGuideColour(FK_ConcreteKerb, 66)) || (sColour == GetGuideColour(FK_ConcreteKerb, 78 * 66 / 100)) || (sColour == GetGuideColour(FK_ConcreteKerb, 58 * 66 / 100));
			aiJoints[0] += bKerb ? 1 : 0;
			aiJoints[1] += bJoint ? 1 : 0;
			iWrong += (!bKerb && !bJoint && (sColour != COLOUR_CLEAR) && (sColour != GetGuideColour(FK_Asphalt, 100)) && (sColour != GetGuideColour(FK_Asphalt, 58)) && (sColour != GetGuideColour(FK_Asphalt, 78))) ? 1 : 0;
		}
		AssertInt(0, iWrong);
		AssertTrue(aiJoints[1] > 0);
		AssertTrue(aiJoints[1] < aiJoints[0] / 8);
	}
	cGuide.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestGuideWords(void)
{
	SFinePattern				sPattern;
	CColourPicture				cGuide;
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
	CColourPicture	cSheet;
	CColourPicture	cMask;
	CColourPicture*	pcTile;
	SInt32Vec3		sPlace;
	bool			bLevel;
	int32			iWhite;
	ARGB32			sPixel;
	int32			i;
	int32			x;
	int32			y;

	cSheet.Init();
	cMask.Init();
	pcStore->DrawSheet(&cSheet, pcStore->GetIndex(psPicture));
	pcStore->DrawMask(&cMask, pcStore->GetIndex(psPicture));
	pcTile = pcStore->GetColours(pcStore->GetIndex(psPicture));
	iWhite = 0;
	for (y = 0; y < SHEET_HEIGHT; y++)
	{
		for (x = 0; x < SHEET_WIDTH; x++)
		{
			if (cMask.Get(x, y) == COLOUR_WHITE)
			{
				iWhite++;
				sPixel = pcTile->Get(x - SHEET_CORNER_X + CELL_HALF_WIDTH, y - SHEET_CORNER_Y - 2 * CELL_HALF_HEIGHT + pcTile->GetHeight());
				(*piWrong) += ((sPixel == COLOUR_CLEAR) || (sPixel != cSheet.Get(x, y))) ? 1 : 0;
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
	CColourPicture		cSheet;
	CColourPicture		cTile;
	CColourPicture*		pcDrawn;
	CChars				szName;
	SInt32Vec2			sPlace;
	SLayoutCell*		psCell;
	size				ui;
	size				uiPicture;
	ARGB32				sPainted;
	int32				iWrong;
	int32				iLevel;
	int32				x;
	int32				y;
	int32				z;
	bool				bMasked;

	sPainted = Set32BitColour((uint32)150, (uint32)90, (uint32)61, (uint32)255);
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

	//Each one's size is known before it's drawn, and then it's its guide.
	iWrong = 0;
	cTile.Init();
	for (ui = cList.NumPictures(); ui > 0; ui--)
	{
		sPlace = cStore.GetSize(ui - 1);
		DrawGuide(&cTile, cTable.Get(cList.Get(ui - 1)->uiPattern), cList.Get(ui - 1)->uiTurn, cList.Get(ui - 1)->uiSlope, NULL);
		pcDrawn = cStore.GetColours(ui - 1);
		iWrong += ((sPlace.x != pcDrawn->GetWidth()) || (sPlace.y != pcDrawn->GetHeight())) ? 1 : 0;
		iWrong += ((pcDrawn->GetWidth() != cTile.GetWidth()) || (pcDrawn->GetHeight() != cTile.GetHeight()) || (pcDrawn->NumDrawn() != cTile.NumDrawn())) ? 1 : 0;
	}
	AssertInt(0, iWrong);
	cTile.Kill();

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
				cStore.DrawProps(&cView, 480 - GetScreenPlace(sPlace.x, sPlace.y, 0).x, 360 - GetScreenPlace(sPlace.x, sPlace.y, 0).y, x, y, z);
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

	//Two finished: one as its whole sheet, repainted all over in a colour the boards haven't, and one as the tile.  One is
	//the wrong size.
	cSheet.Init(SHEET_WIDTH, SHEET_HEIGHT);
	cSheet.Fill(sPainted);
	szName.Init(szDirectory);
	szName.Append(_FS_ "Finished" _FS_)->AppendHexLower(cList.Get(3)->uiHash, 16);
	szName.Append(".png");
	AssertTrue(cSheet.Save(szName.Text()));
	szName.Kill();
	cSheet.Kill();
	cTile.Init(PICTURE_WIDTH, PICTURE_HEIGHT);
	cTile.Set(40, 60, sPainted);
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
		bMasked = cSheet.Get(SHEET_CORNER_X - CELL_HALF_WIDTH + x, SHEET_CORNER_Y + 2 * CELL_HALF_HEIGHT - cStore.Get(3)->GetHeight() + y) == COLOUR_WHITE;
		iWrong += (cStore.GetColours(3)->Get(x, y) != (bMasked ? sPainted : cTile.Get(x, y))) ? 1 : 0;
		iWrong += ((cStore.Get(3)->Get(x, y) == PICTURE_CLEAR) != (cTile.Get(x, y) == COLOUR_CLEAR)) ? 1 : 0;
	}
	AssertInt(0, iWrong);
	cTile.Kill();
	cSheet.Kill();
	AssertSize(1, cStore.Get(5)->NumDrawn());
	AssertIntHex(sPainted, cStore.GetColours(5)->Get(40, 60));
	AssertTrue(cStore.Get(5)->Get(40, 60) != PICTURE_CLEAR);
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
	TestWeavesFound();
	TestBoardPictureFile();
	TestColourPictureFile();
	TestBoardFromColours();
	TestGuideShape();
	TestGuideSlope();
	TestGuideJoints();
	TestGuideWords();
	TestPictureStore();

	ImageChannelDescriptorKill();
	ObjectsKill(false);
	TestStatistics();
}

