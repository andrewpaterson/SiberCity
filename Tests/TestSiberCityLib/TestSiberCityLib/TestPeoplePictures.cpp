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
#include "SiberCityLib/PeoplePictures.h"
#include "StandardLib/Objects.h"
#include "SupportLib/ImageChannel.h"
#include "TestLib/Assert.h"


#define TEST_PEOPLE_PICTURES	"Output" _FS_ "People"
#define TEST_PERSON_PARTS		5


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
// The first of each body is as it's painted.  In the others' colours the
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
	asParts[0] = MakePersonColour(0x2f5154);
	asParts[1] = MakePersonColour(0x3ce9cf);
	asParts[2] = MakePersonColour(0xf1852a);
	asParts[3] = MakePersonColour(0xe9b18d);
	asParts[4] = MakePersonColour(0x542b19);
	sGrey = MakePersonColour(0x4a4349);

	for (i = 0; i < TEST_PERSON_PARTS; i++)
	{
		AssertTrue(GetPersonPixel(asParts[i], 0, true) == asParts[i]);
	}
	for (uiLook = 2; uiLook < PERSON_LOOKS; uiLook += 2)
	{
		AssertInt(PB_ArmouredCoat, GetPersonBody(uiLook));
		for (i = 0; i < TEST_PERSON_PARTS; i++)
		{
			sChanged = GetPersonPixel(asParts[i], uiLook, true);
			AssertTrue(sChanged != asParts[i]);
			AssertInt(255, Get8BitAlphaColour(sChanged));
		}
		AssertTrue(GetPersonPixel(sGrey, uiLook, true) == sGrey);
		AssertTrue(GetPersonPixel(asParts[4], uiLook, false) == asParts[4]);
		AssertTrue(GetPersonPixel(COLOUR_CLEAR, uiLook, true) == COLOUR_CLEAR);
		AssertTrue(GetPersonPixel(COLOUR_BLACK, uiLook, true) == COLOUR_BLACK);
	}

	//The commonest of the cloth is the look's own colour, and half as bright is half of it.
	AssertTrue(GetPersonPixel(asParts[0], 2, false) == MakePersonColour(0x4a4d55));
	AssertTrue(GetPersonPixel(MakePersonColour(0x17282a), 2, false) == MakePersonColour(0x25262a));

	//The other's cloth is plum, and the coat's teal is nothing of theirs.
	AssertTrue(GetPersonPixel(MakePersonColour(0x521b39), 5, false) == MakePersonColour(0x2c4668));
	AssertTrue(GetPersonPixel(asParts[0], 5, false) == asParts[0]);
	AssertTrue(GetPersonPixel(MakePersonColour(0x00f0e6), 5, false) == MakePersonColour(0xf060b0));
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

	ImageChannelDescriptorKill();
	ObjectsKill(false);
	TestStatistics();
}

