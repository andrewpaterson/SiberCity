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
#include "SiberCityLib/PeoplePictures.h"
#include "StandardLib/Objects.h"
#include "SupportLib/ImageChannel.h"
#include "TestLib/Assert.h"


#define TEST_PEOPLE_PICTURES	"Output" _FS_ "People"
#define TEST_PERSON_PARTS		5
#define TEST_HEAD_ROW			4
#define TEST_BODY_ROW			30


//////////////////////////////////////////////////////////////////////////
//
// A sheet of greyish pixels, that no look recolours, each different from
// those near it and from the same place on another frame.
//
//////////////////////////////////////////////////////////////////////////
void DrawPeopleSheet(CColourPicture* pcDest)
{
	uint32	uiFrame;
	uint32	uiRow;
	int32	x;
	int32	y;

	pcDest->Init(PERSON_FRAMES * PERSON_SHEET_FRAME, 2 * PERSON_SHEET_FRAME);
	for (y = 0; y < pcDest->GetHeight(); y++)
	{
		for (x = 0; x < pcDest->GetWidth(); x++)
		{
			if (((x + y) & 3) != 0)
			{
				uiFrame = (uint32)(x / PERSON_SHEET_FRAME);
				uiRow = (uint32)(y / PERSON_SHEET_FRAME);
				pcDest->Set(x, y, Set32BitColour(160 + uiFrame, 160 + uiRow, (uint32)(155 + (x * 3 + y) % 8), (uint32)255));
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// How many pixels of a picture aren't those of the sheet they should be
// from.
//
//////////////////////////////////////////////////////////////////////////
int32 CountWrongPersonPixels(CPeoplePictures* pcPeople, CColourPicture* pcSheet, uint8 uiLook, ECitySide eFacing, uint32 uiFrame, int32 iRow, bool bMirror)
{
	CColourPicture*	pcPicture;
	int32			iWrong;
	int32			iFrom;
	int32			x;
	int32			y;

	pcPicture = pcPeople->Get(uiLook, (uint8)eFacing, uiFrame);
	iWrong = ((pcPicture->GetWidth() == PERSON_PICTURE_WIDTH) && (pcPicture->GetHeight() == PERSON_PICTURE_HEIGHT)) ? 0 : 1;
	for (y = 0; y < PERSON_PICTURE_HEIGHT; y++)
	{
		for (x = 0; x < PERSON_PICTURE_WIDTH; x++)
		{
			iFrom = PERSON_SHEET_LEFT + (bMirror ? PERSON_PICTURE_WIDTH - 1 - x : x) + (int32)(uiFrame % PERSON_FRAMES) * PERSON_SHEET_FRAME;
			iWrong += (pcPicture->Get(x, y) == pcSheet->Get(iFrom, iRow * PERSON_SHEET_FRAME + PERSON_SHEET_TOP + y)) ? 0 : 1;
		}
	}
	return iWrong;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int32 CountDifferentPersonPixels(CColourPicture* pcOne, CColourPicture* pcOther)
{
	int32	iDifferent;
	int32	x;
	int32	y;

	iDifferent = 0;
	for (y = 0; y < PERSON_PICTURE_HEIGHT; y++)
	{
		for (x = 0; x < PERSON_PICTURE_WIDTH; x++)
		{
			iDifferent += (pcOne->Get(x, y) == pcOther->Get(x, y)) ? 0 : 1;
		}
	}
	return iDifferent;
}


//////////////////////////////////////////////////////////////////////////
//
// Each look has its body's sheet if there is one and is drawn plainly if
// there isn't.  Two ways are the sheet's rows and two are those mirrored.
//
//////////////////////////////////////////////////////////////////////////
void TestPeoplePicturesSheets(void)
{
	CFileUtil		cFileUtil;
	CPeoplePictures	cPlain;
	CPeoplePictures	cPeople;
	CColourPicture	cSheet;
	CColourPicture	cSmall;
	CChars			szFileName;
	uint32			uiFrame;
	int32			iWrong;
	int32			iPainted;
	uint8			uiLook;

	AssertTrue(cFileUtil.RemoveDir(TEST_PEOPLE_PICTURES));
	AssertTrue(cFileUtil.TouchDir(TEST_PEOPLE_PICTURES _FS_ "People"));
	cPlain.Init(NULL);
	AssertString("", cPlain.GetProblems());
	cPeople.Init(TEST_PEOPLE_PICTURES);
	AssertString("", cPeople.GetProblems());
	for (uiLook = 0; uiLook < PERSON_LOOKS; uiLook++)
	{
		AssertFalse(cPlain.IsPainted(uiLook));
		AssertFalse(cPeople.IsPainted(uiLook));
		AssertTrue(cPlain.Get(uiLook, CS_East, 0)->NumDrawn() > 300);
	}
	cPeople.Kill();

	DrawPeopleSheet(&cSheet);
	GetPersonFileName(&szFileName, TEST_PEOPLE_PICTURES, PB_BomberJacket);
	AssertTrue(cSheet.Save(szFileName.Text()));
	cPeople.Init(TEST_PEOPLE_PICTURES);
	AssertString("", cPeople.GetProblems());
	iWrong = 0;
	iPainted = 0;
	for (uiLook = 0; uiLook < PERSON_LOOKS; uiLook++)
	{
		AssertBool(GetPersonBody(uiLook) == PB_BomberJacket, cPeople.IsPainted(uiLook));
		iPainted += cPeople.IsPainted(uiLook) ? 1 : 0;
		for (uiFrame = 0; uiFrame < PERSON_FRAMES + 2; uiFrame++)
		{
			if (cPeople.IsPainted(uiLook))
			{
				iWrong += CountWrongPersonPixels(&cPeople, &cSheet, uiLook, CS_East, uiFrame, 0, false);
				iWrong += CountWrongPersonPixels(&cPeople, &cSheet, uiLook, CS_South, uiFrame, 0, true);
				iWrong += CountWrongPersonPixels(&cPeople, &cSheet, uiLook, CS_West, uiFrame, 1, false);
				iWrong += CountWrongPersonPixels(&cPeople, &cSheet, uiLook, CS_North, uiFrame, 1, true);
			}
			else
			{
				iWrong += CountDifferentPersonPixels(cPeople.Get(uiLook, CS_West, uiFrame), cPlain.Get(uiLook, CS_West, uiFrame));
			}
		}
	}
	AssertInt(0, iWrong);
	AssertTrue((iPainted > 0) && (iPainted < PERSON_LOOKS));
	cPeople.Kill();

	//One of the wrong size is said to be, and isn't used.
	cSmall.Init(20, 20);
	AssertTrue(cSmall.Save(szFileName.Text()));
	cPeople.Init(TEST_PEOPLE_PICTURES);
	AssertTrue(strstr(cPeople.GetProblems(), "bomber jacket, walking.png: isn't the size") != NULL);
	AssertFalse(cPeople.IsPainted(1));
	cPeople.Kill();

	szFileName.Kill();
	cSmall.Kill();
	cSheet.Kill();
	cPlain.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ARGB32 MakePersonColour(uint32 uiRGB)
{
	return Set32BitColour((uiRGB >> 16) & 0xff, (uiRGB >> 8) & 0xff, uiRGB & 0xff, (uint32)255);
}


//////////////////////////////////////////////////////////////////////////
//
// The first two are as they're painted.  In the others' colours the
// clothes, the lights, the lenses, the skin and the hair change, each as
// bright beside its look's colour as it was, and nothing else does.
//
//////////////////////////////////////////////////////////////////////////
void TestPeoplePicturesLooks(void)
{
	ARGB32	asParts[TEST_PERSON_PARTS];
	ARGB32	sGrey;
	ARGB32	sChanged;
	uint8	uiLook;
	int32	i;

	AssertInt(PB_ArmouredCoat, GetPersonBody(0));
	AssertInt(PB_BomberJacket, GetPersonBody(1));
	AssertInt(PB_CroppedJacket, GetPersonBody(12));
	AssertInt(PB_Worker, GetPersonBody(13));
	AssertInt(PB_ArmourSuit, GetPersonBody(14));
	asParts[0] = MakePersonColour(0x2f5154);
	asParts[1] = MakePersonColour(0x3ce9cf);
	asParts[2] = MakePersonColour(0xf1852a);
	asParts[3] = MakePersonColour(0xe9b18d);
	asParts[4] = MakePersonColour(0x542b19);
	sGrey = MakePersonColour(0x4a4349);

	for (i = 0; i < TEST_PERSON_PARTS; i++)
	{
		AssertTrue(GetPersonPixel(asParts[i], 0, TEST_HEAD_ROW) == asParts[i]);
	}
	for (uiLook = 2; uiLook < 12; uiLook += 2)
	{
		AssertInt(PB_ArmouredCoat, GetPersonBody(uiLook));
		for (i = 0; i < TEST_PERSON_PARTS; i++)
		{
			sChanged = GetPersonPixel(asParts[i], uiLook, TEST_HEAD_ROW);
			AssertTrue(sChanged != asParts[i]);
			AssertInt(255, Get8BitAlphaColour(sChanged));
		}
		AssertTrue(GetPersonPixel(sGrey, uiLook, TEST_HEAD_ROW) == sGrey);
		AssertTrue(GetPersonPixel(asParts[4], uiLook, TEST_BODY_ROW) == asParts[4]);
		AssertTrue(GetPersonPixel(COLOUR_CLEAR, uiLook, TEST_HEAD_ROW) == COLOUR_CLEAR);
		AssertTrue(GetPersonPixel(COLOUR_BLACK, uiLook, TEST_HEAD_ROW) == COLOUR_BLACK);
	}

	//The commonest of the cloth is the look's own colour, and half as bright is half of it.
	AssertTrue(GetPersonPixel(asParts[0], 2, TEST_BODY_ROW) == MakePersonColour(0x4a5058));
	AssertTrue(GetPersonPixel(MakePersonColour(0x17282a), 2, TEST_BODY_ROW) == MakePersonColour(0x25282c));

	//The other's cloth is plum, and the coat's teal is nothing of theirs.
	AssertTrue(GetPersonPixel(MakePersonColour(0x521b39), 5, TEST_BODY_ROW) == MakePersonColour(0x3e5468));
	AssertTrue(GetPersonPixel(asParts[0], 5, TEST_BODY_ROW) == asParts[0]);
	AssertTrue(GetPersonPixel(MakePersonColour(0x00f0e6), 5, TEST_BODY_ROW) == MakePersonColour(0xe0aa62));

	//The suit's red is lenses at the head and lights below it, whichever side of 0 its hue is.
	AssertTrue(GetPersonPixel(MakePersonColour(0xe11000), 14, TEST_HEAD_ROW) == MakePersonColour(0xd0584c));
	AssertTrue(GetPersonPixel(MakePersonColour(0xe11000), 17, TEST_HEAD_ROW) == MakePersonColour(0x6fd0d4));
	AssertTrue(GetPersonPixel(MakePersonColour(0xe10010), 17, TEST_BODY_ROW) == MakePersonColour(0x6fd0d4));

	//Their pack is painted far lighter than their suit, and isn't made as much lighter than a look's own colour.
	AssertTrue(GetPersonPixel(MakePersonColour(0x3c4a5c), 17, TEST_BODY_ROW) == MakePersonColour(0x4a5056));
	AssertTrue(GetPersonPixel(MakePersonColour(0x86a4e1), 17, TEST_BODY_ROW) == MakePersonColour(0x6f7881));

	//The worker's hat is theirs only at the top, and the lamp on the other's back stays orange.
	AssertTrue(GetPersonPixel(MakePersonColour(0xeb9614), 16, TEST_HEAD_ROW) == MakePersonColour(0x9a9584));
	AssertTrue(GetPersonPixel(MakePersonColour(0xeb9614), 16, TEST_BODY_ROW) == MakePersonColour(0xeb9614));
	AssertTrue(GetPersonPixel(MakePersonColour(0xfe8b11), 15, TEST_BODY_ROW) == MakePersonColour(0xfe8b11));
	AssertTrue(GetPersonPixel(MakePersonColour(0xcd8327), 15, TEST_BODY_ROW) == MakePersonColour(0x8a4e48));
}


//////////////////////////////////////////////////////////////////////////
//
// Every body has a sheet of another name, and as many looks as any other.
//
//////////////////////////////////////////////////////////////////////////
void TestPeoplePicturesBodies(void)
{
	CChars	aszNames[PB_Max];
	int32	aiLooks[PB_Max];
	int32	i;
	int32	j;
	uint8	uiLook;

	for (i = 0; i < PB_Max; i++)
	{
		aiLooks[i] = 0;
		GetPersonFileName(&aszNames[i], TEST_PEOPLE_PICTURES, (EPersonBody)i);
		for (j = 0; j < i; j++)
		{
			AssertFalse(aszNames[i].Equals(aszNames[j].Text()));
		}
	}
	for (uiLook = 0; uiLook < PERSON_LOOKS; uiLook++)
	{
		aiLooks[GetPersonBody(uiLook)]++;
	}
	for (i = 0; i < PB_Max; i++)
	{
		AssertInt(PERSON_LOOKS / PB_Max, aiLooks[i]);
		aszNames[i].Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestPeoplePictures(void)
{
	BeginTests();
	ObjectsInit();
	ImageChannelDescriptorInit();

	TestPeoplePicturesSheets();
	TestPeoplePicturesLooks();
	TestPeoplePicturesBodies();

	ImageChannelDescriptorKill();
	ObjectsKill(false);
	TestStatistics();
}

