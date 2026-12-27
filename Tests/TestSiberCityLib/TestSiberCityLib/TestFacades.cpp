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
#include "SiberCityLib/BoardWeaver.h"
#include "SiberCityLib/BuildingLooks.h"
#include "SiberCityLib/CityMaker.h"
#include "SiberCityLib/Facades.h"
#include "SiberCityLib/Guide.h"
#include "SiberCityLib/PictureStore.h"
#include "StandardLib/Objects.h"
#include "SupportLib/ImageChannel.h"
#include "TestLib/Assert.h"


#define TEST_FACADE_PICTURES	"Output" _FS_ "Facades"
#define TEST_FACADE_BLUE		77


//////////////////////////////////////////////////////////////////////////
//
// Each pixel says where it is.
//
//////////////////////////////////////////////////////////////////////////
void SavePlacesPicture(int32 iWidth, int32 iHeight, const char* szFolder, const char* szName)
{
	CFileUtil		cFileUtil;
	CColourPicture	cPicture;
	CChars			szFileName;
	int32			x;
	int32			y;

	cPicture.Init(iWidth, iHeight);
	for (y = 0; y < iHeight; y++)
	{
		for (x = 0; x < iWidth; x++)
		{
			cPicture.Set(x, y, Set32BitColour((uint32)x, (uint32)y, (uint32)TEST_FACADE_BLUE, (uint32)255));
		}
	}
	szFileName.Init(TEST_FACADE_PICTURES _FS_);
	szFileName.Append(szFolder);
	cFileUtil.TouchDir(szFileName.Text());
	szFileName.Append(_FS_)->Append(szName)->Append(".png");
	AssertTrue(cPicture.Save(szFileName.Text()));
	szFileName.Kill();
	cPicture.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Each test has only the sheets that it saves itself.
//
//////////////////////////////////////////////////////////////////////////
static void EmptyFacadePictures(void)
{
	CFileUtil	cFileUtil;

	AssertTrue(cFileUtil.RemoveDir(TEST_FACADE_PICTURES));
	AssertTrue(cFileUtil.TouchDir(TEST_FACADE_PICTURES));
}


//////////////////////////////////////////////////////////////////////////
//
// Every pixel of a flat wall is on the screen once and in its own column,
// each column so much lower than the last, whichever way the wall faces.
// The wall's end is painted too, in the shade, and nothing else changes.
//
//////////////////////////////////////////////////////////////////////////
void TestFacadeWalls(void)
{
	CFacades			cFacades;
	CColourPicture		cPlain;
	CColourPicture		cPainted;
	SFinePattern		sPattern;
	SBuildingFeatures	sFeatures;
	const SFacade*		psFacade;
	uint16				auiKinds[PATTERN_SIZE * PATTERN_SIZE];
	bool				abSeen[FACADE_WIDTH * FACADE_HEIGHT];
	ARGB32				sColour;
	int32				iWall;
	int32				iWrong;
	int32				iAcross;
	int32				iDown;
	int32				x;
	int32				y;

	EmptyFacadePictures();
	cFacades.Init(NULL);
	AssertSize(0, cFacades.NumFacades());
	AssertSize(0, cFacades.NumGrounds());
	cFacades.Kill();

	SavePlacesPicture(FACADE_SHEET_SIZE, FACADE_SHEET_SIZE, "Facades", gasBuildingStyles[0].szName);
	SavePlacesPicture(FACADE_SHEET_SIZE - 1, FACADE_SHEET_SIZE, "Facades", gasBuildingStyles[1].szName);
	cFacades.Init(TEST_FACADE_PICTURES);

	memset(&sFeatures, 0, sizeof(SBuildingFeatures));
	sFeatures.uiPart = BP_Storey;
	sFeatures.uiWalls = 1 << CS_South;
	sFeatures.uiSide = CS_South;
	MakeBuildingPattern(&sFeatures, &sPattern);
	GetFacadeKinds(&sPattern, CS_South, auiKinds);
	AssertNotNull((void*)cFacades.Find(auiKinds));
	AssertNotNull((void*)cFacades.FindWall(gasBuildingStyles[0].uiWall));
	AssertNull((void*)cFacades.FindWall(FK_Asphalt));

	//A sheet that isn't the size of one is no wall's.
	AssertTrue(gasBuildingStyles[1].uiWall != gasBuildingStyles[0].uiWall);
	AssertNull((void*)cFacades.FindWall(gasBuildingStyles[1].uiWall));

	//At a corner the end is the other wall's, and it's the same picture; a difference further in is another side.
	psFacade = cFacades.Find(auiKinds);
	auiKinds[3 * PATTERN_SIZE] = FK_Asphalt;
	auiKinds[5 * PATTERN_SIZE + 7] = FK_Asphalt;
	AssertPointer((void*)psFacade, (void*)cFacades.Find(auiKinds));
	auiKinds[3 * PATTERN_SIZE + 1] = FK_Asphalt;
	AssertNull((void*)cFacades.Find(auiKinds));

	//The first of the sheet's storeys, its lower level.
	cPlain.Init();
	cPainted.Init();
	DrawGuide(&cPlain, &sPattern, 0, 0, NULL);
	DrawGuide(&cPainted, &sPattern, 0, 0, NULL, NULL, &cFacades);
	memset(abSeen, 0, sizeof(abSeen));
	iWall = 0;
	iWrong = 0;
	for (y = 0; y < cPainted.GetHeight(); y++)
	{
		for (x = 0; x < cPainted.GetWidth(); x++)
		{
			sColour = cPainted.Get(x, y);
			if ((sColour != COLOUR_CLEAR) && (((sColour >> 16) & 0xff) == TEST_FACADE_BLUE))
			{
				iAcross = (int32)(sColour & 0xff) - FACADE_SHEET_LEFT;
				iDown = (int32)((sColour >> 8) & 0xff) - FACADE_SHEET_TOP - FACADE_HEIGHT;
				if ((iAcross != x) || (iDown < 0) || (iDown >= FACADE_HEIGHT) || abSeen[iDown * FACADE_WIDTH + iAcross])
				{
					iWrong++;
				}
				else
				{
					abSeen[iDown * FACADE_WIDTH + iAcross] = true;
				}
				iWall++;
			}
			else if ((x < FACADE_WIDTH) || (((sColour >> 16) & 0xff) != TEST_FACADE_BLUE * 74 / 100))
			{
				iWrong += (sColour != cPlain.Get(x, y)) ? 1 : 0;
			}
		}
	}
	AssertInt(0, iWrong);
	AssertInt(FACADE_WIDTH * FACADE_HEIGHT, iWall);

	//A quarter turn from facing south it faces another way, and on one of them it's seen in the shade.
	iWall = 0;
	for (iAcross = 1; iAcross < 4; iAcross++)
	{
		DrawGuide(&cPainted, &sPattern, (uint8)iAcross, 0, NULL, NULL, &cFacades);
		for (y = 0; y < cPainted.GetHeight(); y++)
		{
			for (x = 0; x < cPainted.GetWidth(); x++)
			{
				sColour = cPainted.Get(x, y);
				if (((sColour >> 16) & 0xff) == TEST_FACADE_BLUE * 74 / 100)
				{
					iWall += ((x >= FACADE_WIDTH) && ((int32)(sColour & 0xff) == (x - FACADE_WIDTH + FACADE_SHEET_LEFT) * 74 / 100)) ? 1 : 0;
				}
			}
		}
	}
	AssertInt(FACADE_WIDTH * FACADE_HEIGHT, iWall);
	cPainted.Kill();
	cPlain.Kill();
	cFacades.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Every level of every height of both kinds of cliff is another place on
// its sheet, whichever way it faces, and one higher than any on the sheet
// has the highest's middle again.
//
//////////////////////////////////////////////////////////////////////////
void TestCliffWalls(void)
{
	CFacades		cFacades;
	SFinePattern	sPattern;
	SFinePattern	sTurned;
	const SFacade*	apsSeen[CK_Max * 6];
	const SFacade*	psFacade;
	uint16			auiKinds[PATTERN_SIZE * PATTERN_SIZE];
	size			uiSeen;
	size			ui;
	int32			iKind;
	int32			iLevels;
	int32			iFromTop;
	int32			iTurn;
	int32			iWrong;

	EmptyFacadePictures();
	for (iKind = 0; iKind < CK_Max; iKind++)
	{
		SavePlacesPicture(FACADE_SHEET_SIZE, FACADE_SHEET_SIZE, "Facades", gaszCliffNames[iKind]);
	}
	cFacades.Init(TEST_FACADE_PICTURES);
	uiSeen = 0;
	iWrong = 0;
	for (iKind = 0; iKind < CK_Max; iKind++)
	{
		for (iLevels = 1; iLevels <= CLIFF_HEIGHTS; iLevels++)
		{
			for (iFromTop = 0; iFromTop < iLevels; iFromTop++)
			{
				MakeCliffPattern(&sPattern, (ECliffKind)iKind, iLevels, iFromTop);
				GetFacadeKinds(&sPattern, CS_South, auiKinds);
				psFacade = cFacades.Find(auiKinds);
				AssertNotNull((void*)psFacade);
				for (ui = 0; ui < uiSeen; ui++)
				{
					iWrong += (apsSeen[ui] == psFacade) ? 1 : 0;
				}
				apsSeen[uiSeen] = psFacade;
				uiSeen++;
				AssertIntHex(Set32BitColour((uint32)(FACADE_SHEET_LEFT + (CLIFF_HEIGHTS - iLevels) * 2 * FACADE_WIDTH), (uint32)(FACADE_SHEET_TOP + (CLIFF_HEIGHTS - iLevels + iFromTop) * FACADE_HEIGHT), (uint32)TEST_FACADE_BLUE, (uint32)255), psFacade->aasPixels[0][0]);
				for (iTurn = 0; iTurn < PATTERN_TURNS; iTurn++)
				{
					TurnPattern(&sTurned, &sPattern, (uint8)iTurn);
					GetFacadeKinds(&sTurned, CS_South, auiKinds);
					iWrong += (cFacades.Find(auiKinds) != psFacade) ? 1 : 0;
					GetFacadeKinds(&sTurned, CS_East, auiKinds);
					iWrong += (cFacades.Find(auiKinds) != psFacade) ? 1 : 0;
				}
			}
		}

		MakeCliffPattern(&sPattern, (ECliffKind)iKind, 6, 3);
		MakeCliffPattern(&sTurned, (ECliffKind)iKind, CLIFF_HEIGHTS, 1);
		AssertInt(0, memcmp(&sPattern, &sTurned, sizeof(SFinePattern)));
		MakeCliffPattern(&sPattern, (ECliffKind)iKind, 6, 5);
		MakeCliffPattern(&sTurned, (ECliffKind)iKind, CLIFF_HEIGHTS, 2);
		AssertInt(0, memcmp(&sPattern, &sTurned, sizeof(SFinePattern)));
	}
	AssertInt(0, iWrong);
	cFacades.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Under ground that slopes a painted wall is the same but that its columns
// are as much higher as the ground is there.
//
//////////////////////////////////////////////////////////////////////////
void TestCliffOnSlope(void)
{
	CFacades		cFacades;
	CColourPicture	cPicture;
	SFinePattern	sPattern;
	ARGB32			sColour;
	int32			iPainted;
	int32			iWrong;
	int32			iAcross;
	int32			iDown;
	int32			iTop;
	int32			x;
	int32			y;

	EmptyFacadePictures();
	SavePlacesPicture(FACADE_SHEET_SIZE, FACADE_SHEET_SIZE, "Facades", gaszCliffNames[CK_Wall]);
	cFacades.Init(TEST_FACADE_PICTURES);
	MakeCliffPattern(&sPattern, CK_Wall, 1, 0);
	cPicture.Init();
	DrawGuide(&cPicture, &sPattern, 0, SLOPE_SOUTH_EAST | SLOPE_NORTH_EAST, NULL, NULL, &cFacades);

	//The south side, going up towards the east.
	iPainted = 0;
	iWrong = 0;
	for (x = 0; x < FACADE_WIDTH; x++)
	{
		iTop = -1;
		for (y = 0; y < cPicture.GetHeight(); y++)
		{
			sColour = cPicture.Get(x, y);
			if (((sColour >> 16) & 0xff) != TEST_FACADE_BLUE)
			{
				continue;
			}
			iAcross = (int32)(sColour & 0xff) - FACADE_SHEET_LEFT - 4 * FACADE_WIDTH;
			iDown = (int32)((sColour >> 8) & 0xff) - FACADE_SHEET_TOP - 2 * FACADE_HEIGHT;
			iTop = (iTop == -1) ? y : iTop;
			iPainted++;
			iWrong += ((iAcross != x) || (Absolute(iDown - (y - iTop)) > 1)) ? 1 : 0;
		}
	}
	AssertInt(0, iWrong);
	AssertTrue(iPainted >= FACADE_WIDTH * (FACADE_HEIGHT - 1));
	cPicture.Kill();
	cFacades.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A kind's ground is each pixel of the tile's, whatever the turn.
//
//////////////////////////////////////////////////////////////////////////
void TestPaintedGround(void)
{
	CFacades		cFacades;
	CColourPicture	cPainted;
	SFinePattern	sPattern;
	ARGB32			sColour;
	int32			iGround;
	int32			iWrong;
	int32			iTurn;
	int32			x;
	int32			y;

	EmptyFacadePictures();
	SavePlacesPicture(GROUND_WIDTH, GROUND_HEIGHT, "Grounds", GetFineKind(FK_Asphalt)->szWords);
	cFacades.Init(TEST_FACADE_PICTURES);
	AssertSize(1, cFacades.NumGrounds());
	AssertTrue(cFacades.GetGround(FK_Asphalt, 7, 9, &sColour));
	AssertIntHex(Set32BitColour((uint32)7, (uint32)9, (uint32)TEST_FACADE_BLUE, (uint32)255), sColour);
	AssertFalse(cFacades.GetGround(FK_Grass, 7, 9, &sColour));

	memset(&sPattern, 0, sizeof(SFinePattern));
	FillPattern(&sPattern, 0, 0, 0, PATTERN_SIZE, PATTERN_SIZE, 2, FK_Asphalt);
	cPainted.Init();
	for (iTurn = 0; iTurn < 4; iTurn++)
	{
		DrawGuide(&cPainted, &sPattern, (uint8)iTurn, 0, NULL, NULL, &cFacades);
		iGround = 0;
		iWrong = 0;
		for (y = 0; y < cPainted.GetHeight(); y++)
		{
			for (x = 0; x < cPainted.GetWidth(); x++)
			{
				sColour = cPainted.Get(x, y);
				if (((sColour >> 16) & 0xff) == TEST_FACADE_BLUE)
				{
					iGround++;
					iWrong += (((int32)(sColour & 0xff) != x) || ((int32)((sColour >> 8) & 0xff) != y - (PICTURE_HEIGHT - GROUND_HEIGHT - 2 * FINE_HEIGHT))) ? 1 : 0;
				}
			}
		}
		AssertInt(GROUND_WIDTH * GROUND_HEIGHT / 2, iGround);
		AssertInt(0, iWrong);
	}
	cPainted.Kill();
	cFacades.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A wall between rooms is painted on the side that's seen from the room,
// from the lower or the upper half of its picture, and an outside wall is
// its style's lining there.
//
//////////////////////////////////////////////////////////////////////////
void TestPaintedInsides(void)
{
	CFacades			cFacades;
	CColourPicture		cPainted;
	SFinePattern		sPattern;
	SBuildingFeatures	sFeatures;
	ARGB32				sColour;
	int32				iUpper;
	int32				iLined;
	int32				aiPainted[2];
	int32				iWrong;
	int32				i;
	int32				x;
	int32				y;

	EmptyFacadePictures();
	SavePlacesPicture(FACADE_WIDTH, FACADE_HEIGHT * 2, "Insides", GetFineKind(FK_InsidePlaster)->szWords);
	SavePlacesPicture(FACADE_WIDTH - 1, FACADE_HEIGHT * 2, "Insides", GetFineKind(FK_InsideTile)->szWords);
	cFacades.Init(TEST_FACADE_PICTURES);
	AssertSize(1, cFacades.NumInsides());
	AssertTrue(cFacades.GetInside(FK_InsidePlaster, true, 7, 9, &sColour));
	AssertIntHex(Set32BitColour((uint32)7, (uint32)9, (uint32)TEST_FACADE_BLUE, (uint32)255), sColour);
	AssertTrue(cFacades.GetInside(FK_InsidePlaster, false, 7, 9, &sColour));
	AssertIntHex(Set32BitColour((uint32)7, (uint32)(9 + FACADE_HEIGHT), (uint32)TEST_FACADE_BLUE, (uint32)255), sColour);
	AssertFalse(cFacades.GetInside(FK_InsideTile, false, 7, 9, &sColour));

	cPainted.Init();
	for (iLined = 0; iLined < 2; iLined++)
	{
		for (iUpper = 0; iUpper < 2; iUpper++)
		{
			memset(&sFeatures, 0, sizeof(SBuildingFeatures));
			sFeatures.uiPart = BP_Storey;
			sFeatures.uiStyle = BS_ConcreteSlab;
			sFeatures.uiUpper = (uint8)iUpper;
			sFeatures.uiFinish = IF_Plaster;
			sFeatures.uiInside = (iLined == 0) ? (1 << CS_North) : 0;
			sFeatures.uiWalls = (iLined == 0) ? 0 : (1 << CS_North);
			sFeatures.uiBlank = sFeatures.uiWalls;
			MakeBuildingPattern(&sFeatures, &sPattern);
			DrawGuide(&cPainted, &sPattern, 0, 0, NULL, NULL, &cFacades);
			aiPainted[iUpper] = 0;
			iWrong = 0;
			for (i = 0; i < cPainted.GetWidth() * cPainted.GetHeight(); i++)
			{
				x = i % cPainted.GetWidth();
				y = i / cPainted.GetWidth();
				sColour = cPainted.Get(x, y);
				if (((sColour >> 16) & 0xff) == TEST_FACADE_BLUE)
				{
					aiPainted[iUpper]++;
					iWrong += ((((sColour >> 8) & 0xff) < FACADE_HEIGHT) != (iUpper == 1)) ? 1 : 0;
				}
			}
			AssertInt(0, iWrong);
		}
		//The lower one's floor hides the bottom of it.
		AssertTrue(aiPainted[0] > FACADE_WIDTH * FACADE_HEIGHT / 2);
		AssertTrue(aiPainted[1] > aiPainted[0]);
	}
	cPainted.Kill();
	cFacades.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A fence is rails and wire with what's behind it seen between them.
//
//////////////////////////////////////////////////////////////////////////
void TestFenceSeenThrough(void)
{
	CColourPicture	cWall;
	CColourPicture	cFence;
	SFinePattern	sPattern;
	int32			iBehind;
	int32			iFence;
	int32			iClear;
	int32			x;
	int32			y;

	memset(&sPattern, 0, sizeof(SFinePattern));
	FillPattern(&sPattern, 0, 0, 0, PATTERN_SIZE, 1, PATTERN_SIZE, FK_Asphalt);
	cWall.Init();
	DrawGuide(&cWall, &sPattern, 0, 0, NULL);
	FillPattern(&sPattern, 0, PATTERN_SIZE - 1, 0, PATTERN_SIZE, PATTERN_SIZE, PATTERN_SIZE, FK_ChainLinkFence);
	cFence.Init();
	DrawGuide(&cFence, &sPattern, 0, 0, NULL);

	iBehind = 0;
	iFence = 0;
	iClear = 0;
	for (y = 0; y < cFence.GetHeight(); y++)
	{
		for (x = 0; x < cFence.GetWidth(); x++)
		{
			if (cFence.Get(x, y) == COLOUR_CLEAR)
			{
				iClear += (cWall.Get(x, y) != COLOUR_CLEAR) ? 1 : 0;
			}
			else if (cFence.Get(x, y) == cWall.Get(x, y))
			{
				iBehind++;
			}
			else
			{
				iFence++;
			}
		}
	}
	AssertInt(0, iClear);
	AssertTrue(iFence > FACADE_WIDTH * FACADE_HEIGHT / 4);
	AssertTrue(iFence < FACADE_WIDTH * FACADE_HEIGHT * 3 / 4);
	AssertTrue(iBehind > FACADE_WIDTH * FACADE_HEIGHT / 4);
	cFence.Kill();
	cWall.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The sheets to be painted, one to a style, and what's on one.
//
//////////////////////////////////////////////////////////////////////////
void TestFacadeSheets(void)
{
	CFileUtil		cFileUtil;
	CColourPicture	cSheet;
	CChars			szFileName;
	size			ui;

	EmptyFacadePictures();
	AssertTrue(WriteFacadeSheets(TEST_FACADE_PICTURES));
	for (ui = 0; ui < NumBuildingStyles(); ui++)
	{
		szFileName.Init(TEST_FACADE_PICTURES _FS_ "FacadeGuides" _FS_);
		szFileName.Append(gasBuildingStyles[ui].szName)->Append(".png");
		AssertTrue(cFileUtil.Exists(szFileName.Text()));
		szFileName.Kill();
		szFileName.Init(TEST_FACADE_PICTURES _FS_ "FacadeGuides" _FS_);
		szFileName.Append(gasBuildingStyles[ui].szName)->Append(" doors.png");
		AssertTrue(cFileUtil.Exists(szFileName.Text()));
		szFileName.Kill();
	}

	cSheet.Init();
	DrawFacadeSheet(&cSheet, 0);
	AssertInt(FACADE_SHEET_SIZE, cSheet.GetWidth());
	AssertInt(FACADE_SHEET_SIZE, cSheet.GetHeight());
	AssertIntHex(COLOUR_BLACK, cSheet.Get(0, 0));
	AssertIntHex(GetSideColour(gasBuildingStyles[0].uiWall, CS_South), cSheet.Get(FACADE_SHEET_LEFT + 5 * FACADE_WIDTH + 2, FACADE_SHEET_TOP + 2));
	cSheet.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The palette has every colour if there's room, the commonest first, and
// otherwise colours that are all used.
//
//////////////////////////////////////////////////////////////////////////
void TestPaletteChosen(void)
{
	CPaletteChooser	cChooser;
	CColourPicture	cPicture;
	SBoardPalette	sPalette;
	CBoardWeaver	cWeaver;
	ARGB32			sPink;
	ARGB32			sGrey;
	int32			iWrong;
	int32			i;

	sPink = Set32BitColour((uint32)214, (uint32)158, (uint32)208, (uint32)255);
	sGrey = Set32BitColour((uint32)47, (uint32)53, (uint32)58, (uint32)255);
	cPicture.Init(64, 64);
	for (i = 0; i < 40; i++)
	{
		cPicture.Set(i, 0, sGrey);
	}
	cPicture.Set(3, 5, sPink);
	cChooser.Init();
	cChooser.Add(&cPicture);
	cChooser.Choose(&sPalette);
	AssertIntHex(sGrey, sPalette.asColours[0]);
	AssertIntHex(sPink, sPalette.asColours[1]);
	AssertIntHex(COLOUR_BLACK, sPalette.asColours[2]);
	AssertIntHex(COLOUR_BLACK, sPalette.asColours[255]);
	cChooser.Kill();

	//4096 colours, all as common: each that's chosen is one of them, and no two are the same.
	for (i = 0; i < 64 * 64; i++)
	{
		cPicture.Set(i % 64, i / 64, Set32BitColour((uint32)((i & 15) * 17), (uint32)((i >> 4 & 15) * 17), (uint32)((i >> 8 & 15) * 17), (uint32)255));
	}
	cChooser.Init();
	cChooser.Add(&cPicture);
	cChooser.Choose(&sPalette);
	cChooser.Kill();
	cWeaver.Init(&sPalette);
	iWrong = 0;
	for (i = 0; i < BOARD_COLOURS; i++)
	{
		iWrong += (((sPalette.asColours[i] & 0xff) % 17 != 0) || (((sPalette.asColours[i] >> 8) & 0xff) % 17 != 0) || (((sPalette.asColours[i] >> 16) & 0xff) % 17 != 0)) ? 1 : 0;
		iWrong += ((cWeaver.Get(sPalette.asColours[i])->uiMain != i) || (cWeaver.Get(sPalette.asColours[i])->uiQuarters != 0)) ? 1 : 0;
	}
	AssertInt(0, iWrong);
	cWeaver.Kill();
	cPicture.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// How far a picture's pixels are in a board's colours from what they were,
// added up.
//
//////////////////////////////////////////////////////////////////////////
int64 GetBoardError(CPictureStore* pcStore, size uiPicture, EBoard eBoard)
{
	SBoardPalette	sSFT65;
	CColourPicture*	pcColours;
	CBoardPicture*	pcBoard;
	ARGB32			sWas;
	ARGB32			sIs;
	int64			iError;
	int32			iShift;
	int32			iOff;
	int32			x;
	int32			y;

	GetSFT65Palette(&sSFT65);
	pcColours = pcStore->GetColours(uiPicture);
	pcBoard = pcStore->Get(uiPicture, eBoard);
	iError = 0;
	for (y = 0; y < pcColours->GetHeight(); y++)
	{
		for (x = 0; x < pcColours->GetWidth(); x++)
		{
			sWas = pcColours->Get(x, y);
			if (sWas != COLOUR_CLEAR)
			{
				sIs = ((eBoard == BD_HCP65) ? pcStore->GetPalette(BD_HCP65) : &sSFT65)->asColours[pcBoard->Get(x, y)];
				for (iShift = 0; iShift < 24; iShift += 8)
				{
					iOff = (int32)((sWas >> iShift) & 0xff) - (int32)((sIs >> iShift) & 0xff);
					iError += iOff * iOff;
				}
			}
		}
	}
	return iError;
}


//////////////////////////////////////////////////////////////////////////
//
// The HCP65's own colours are far nearer the pictures' than the SFT65's.
//
//////////////////////////////////////////////////////////////////////////
void TestBoardPalettes(void)
{
	CCityMaker		cMaker;
	CPictureStore	cStore;
	int64			iSFT65;
	int64			iHCP65;
	size			ui;

	cMaker.Init();
	cMaker.Make(6, 64, 64, 0);
	cStore.Init(&cMaker.mcGrid, &cMaker.mcPictures, NULL);
	AssertNull((void*)cStore.GetPalette(BD_SFT65));
	AssertNotNull((void*)cStore.GetPalette(BD_HCP65));
	iSFT65 = 0;
	iHCP65 = 0;
	for (ui = 0; ui < cStore.NumPictures(); ui++)
	{
		iSFT65 += GetBoardError(&cStore, ui, BD_SFT65);
		iHCP65 += GetBoardError(&cStore, ui, BD_HCP65);
	}
	AssertTrue(iHCP65 * 20 < iSFT65);
	cStore.Kill();
	cMaker.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A quarter of a turn takes what was above a fan's middle to its right, on
// both of its levels, and nothing off its blades is touched.  Turned back
// it's as it was painted.
//
//////////////////////////////////////////////////////////////////////////
void TestPaintedFans(void)
{
	CFacades			cFacades;
	SFinePattern		sPattern;
	SBuildingFeatures	sFeatures;
	const SFacade*		psFacade;
	SFacade				sBefore;
	uint16				auiKinds[PATTERN_SIZE * PATTERN_SIZE];
	int32				iChanged;
	int32				i;

	EmptyFacadePictures();
	SavePlacesPicture(FACADE_SHEET_SIZE, FACADE_SHEET_SIZE, "Facades", gasBuildingStyles[0].szName);
	cFacades.Init(TEST_FACADE_PICTURES);
	memset(&sFeatures, 0, sizeof(SBuildingFeatures));
	sFeatures.uiPart = BP_Storey;
	sFeatures.uiWalls = 1 << CS_South;
	sFeatures.uiSide = CS_South;
	sFeatures.uiFront = WF_Dark;
	MakeBuildingPattern(&sFeatures, &sPattern);
	GetFacadeKinds(&sPattern, CS_South, auiKinds);
	AssertFalse(cFacades.HasFan(auiKinds));

	sFeatures.uiFront = WF_Fan;
	MakeBuildingPattern(&sFeatures, &sPattern);
	GetFacadeKinds(&sPattern, CS_South, auiKinds);
	AssertTrue(cFacades.HasFan(auiKinds));
	psFacade = cFacades.Find(auiKinds);
	memcpy(&sBefore, psFacade, sizeof(SFacade));

	//The lower level's upper row is the fan's middle: what's there was on the upper one, or straight below.
	cFacades.TurnFans(FAN_TURNS / 4);
	iChanged = 0;
	for (i = 0; i < FACADE_WIDTH * FACADE_HEIGHT; i++)
	{
		iChanged += (psFacade->aasPixels[0][i] != sBefore.aasPixels[0][i]) ? 1 : 0;
	}
	AssertTrue((iChanged > 200) && (iChanged < 400));
	AssertTrue(psFacade->aasPixels[0][(FACADE_HEIGHT - 1) * FACADE_WIDTH + 20] == sBefore.aasPixels[0][(FACADE_HEIGHT - 1) * FACADE_WIDTH + 20]);
	AssertInt((int32)(sBefore.aasPixels[0][23] & 0xff), (int32)(psFacade->aasPixels[0][32] & 0xff));
	AssertInt((int32)((sBefore.aasPixels[0][23] >> 8) & 0xff) - 10, (int32)((psFacade->aasPixels[0][32] >> 8) & 0xff));
	cFacades.TurnFans(0);
	AssertInt(0, memcmp(&sBefore, psFacade, sizeof(SFacade)));
	cFacades.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A look is a sheet and a colour.  What's dull is turned to the colour and
// about as light as it was, and what's lit isn't.
//
//////////////////////////////////////////////////////////////////////////
void TestWallTints(void)
{
	ARGB32	sGrey;
	ARGB32	sLit;
	ARGB32	sTinted;
	uint8	uiLook;
	int32	iSheet;
	int32	iTint;
	int32	iDifferent;
	int32	iLight;

	sGrey = Set32BitColour((uint32)70, (uint32)74, (uint32)76, (uint32)255);
	sLit = Set32BitColour((uint32)250, (uint32)150, (uint32)60, (uint32)255);
	AssertTrue(TintWall(sGrey, LOOK_NONE) == sGrey);
	iDifferent = 0;
	for (iSheet = 0; iSheet < LOOK_SHEETS; iSheet++)
	{
		for (iTint = 0; iTint < LOOK_TINTS; iTint++)
		{
			uiLook = MakeLook(iSheet, iTint);
			AssertTrue((uiLook != LOOK_NONE) && (uiLook < BUILDING_LOOKS));
			AssertInt(iSheet, GetLookSheet(uiLook));
			AssertInt(iTint, GetLookTint(uiLook));
			AssertTrue(TintWall(sLit, uiLook) == sLit);
			sTinted = TintWall(sGrey, uiLook);
			iDifferent += (sTinted != sGrey) ? 1 : 0;
			iLight = (int32)((sTinted & 0xff) * 30 + ((sTinted >> 8) & 0xff) * 59 + ((sTinted >> 16) & 0xff) * 11) / 100;
			AssertTrue((iLight > 45) && (iLight < 105));
		}
	}
	AssertTrue(iDifferent >= (LOOK_TINTS - 1) * LOOK_SHEETS);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestFacades(void)
{
	BeginTests();
	ObjectsInit();
	ImageChannelDescriptorInit();

	TestFacadeWalls();
	TestCliffWalls();
	TestCliffOnSlope();
	TestPaintedGround();
	TestPaintedInsides();
	TestPaintedFans();
	TestFenceSeenThrough();
	TestFacadeSheets();
	TestPaletteChosen();
	TestBoardPalettes();
	TestWallTints();

	ImageChannelDescriptorKill();
	ObjectsKill(false);
	TestStatistics();
}

