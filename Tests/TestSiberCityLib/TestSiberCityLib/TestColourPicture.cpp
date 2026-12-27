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
#include "StandardLib/Objects.h"
#include "SupportLib/ImageChannel.h"
#include "SiberCityLib/ColourPicture.h"
#include "TestLib/Assert.h"


#define TEST_COLOUR_PICTURES	"Output" _FS_ "ColourPicture"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void TestColourSums(void)
{
	ARGB32	sColour;

	sColour = GetColour(0xff8020);
	AssertInt(0xff, Get8BitRedColour(sColour));
	AssertInt(0x80, Get8BitGreenColour(sColour));
	AssertInt(0x20, Get8BitBlueColour(sColour));
	AssertInt(0xff, Get8BitAlphaColour(sColour));
	AssertTrue(GetColour(0xffffff) == COLOUR_WHITE);
	AssertTrue(GetColour(0) == COLOUR_BLACK);

	AssertInt(0xff, GetBrightest(sColour));
	AssertInt(0xff - 0x20, GetSpread(sColour));
	AssertInt(0, GetSpread(GetColour(0x505050)));
	AssertTrue(IsLitColour(sColour, 0xff, 0xdf));
	AssertFalse(IsLitColour(sColour, 0xff, 0xe0));
	AssertFalse(IsLitColour(GetColour(0xfe0000), 0xff, 0));
	AssertFalse(IsLitColour(COLOUR_CLEAR, 0, 0));

	//What would be brighter than it can be is as bright as it can.
	AssertTrue(ScaleColour(sColour, 100, 100) == sColour);
	AssertTrue(ScaleColour(sColour, 1, 2) == GetColour(0x7f4010));
	AssertTrue(ScaleColour(sColour, 3, 1) == GetColour(0xffff60));

	AssertTrue(MixColour(sColour, COLOUR_WHITE) == sColour);
	AssertTrue(MixColour(COLOUR_CLEAR, sColour) == sColour);
	AssertTrue(MixColour(Set32BitColour((uint32)255, (uint32)0, (uint32)0, (uint32)51), GetColour(0x00ff00)) == GetColour(0x33cc00));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void TestCopyAndDrawBox(void)
{
	CColourPicture	cFrom;
	CColourPicture	cTo;
	CInt32Rect		cBox;
	int32			i;

	cFrom.Init(6, 4);
	for (i = 0; i < 24; i++)
	{
		cFrom.Set(i % 6, i / 6, (i % 5 == 0) ? COLOUR_CLEAR : GetColour((uint32)i));
	}
	cTo.Init(2, 9);
	cTo.Copy(&cFrom);
	AssertInt(6, cTo.GetWidth());
	AssertInt(4, cTo.GetHeight());
	AssertInt(0, memcmp(cTo.GetRow(0), cFrom.GetRow(0), 24 * sizeof(ARGB32)));

	//Two across and one down of it, partly off the edge, over white.
	cTo.Kill();
	cTo.Init(3, 3);
	cTo.Fill(COLOUR_WHITE);
	GetSheetBox(&cBox, 4, 3, 2, 2);
	AssertInt(2, cBox.GetLeft());
	AssertInt(2, cBox.GetTop());
	AssertInt(4, cBox.GetRight());
	AssertInt(4, cBox.GetBottom());
	cTo.Draw(&cFrom, &cBox, 2, 1);
	AssertTrue(cTo.Get(2, 1) == GetColour(14));
	AssertTrue(cTo.Get(2, 2) == COLOUR_WHITE);	//It's clear there.
	AssertTrue(cTo.Get(1, 1) == COLOUR_WHITE);
	AssertTrue(cTo.Get(2, 0) == COLOUR_WHITE);
	cTo.Kill();
	cFrom.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void TestFindDrawn(void)
{
	CColourPicture	cPicture;
	CInt32Rect		cAll;
	CInt32Rect		cBox;
	CInt32Rect		cDrawn;

	cPicture.Init(10, 8);
	cAll.Init(10, 8);
	AssertFalse(cPicture.FindDrawn(&cDrawn, &cAll));
	AssertInt(0, cDrawn.GetWidth());
	AssertInt(0, cDrawn.GetHeight());

	cPicture.Set(7, 2, COLOUR_BLACK);
	cPicture.Set(4, 6, COLOUR_BLACK);
	AssertTrue(cPicture.FindDrawn(&cDrawn, &cAll));
	AssertInt(4, cDrawn.GetLeft());
	AssertInt(2, cDrawn.GetTop());
	AssertInt(8, cDrawn.GetRight());
	AssertInt(7, cDrawn.GetBottom());

	//What's outside the box doesn't matter.
	cBox.Init(5, 0, 10, 8);
	AssertTrue(cPicture.FindDrawn(&cDrawn, &cBox));
	AssertInt(7, cDrawn.GetLeft());
	AssertInt(1, cDrawn.GetWidth());
	AssertInt(1, cDrawn.GetHeight());
	cBox.Init(0, 0, 4, 8);
	AssertFalse(cPicture.FindDrawn(&cDrawn, &cBox));
	cPicture.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void TestLoadSized(void)
{
	CFileUtil		cFileUtil;
	CColourPicture	cPicture;
	CChars			szFileName;
	CChars			szProblems;

	cFileUtil.RemoveDir(TEST_COLOUR_PICTURES);
	cFileUtil.TouchDir(TEST_COLOUR_PICTURES _FS_ "Signs");
	GetPaintedFileName(&szFileName, TEST_COLOUR_PICTURES, "Signs", "neon");
	AssertString(TEST_COLOUR_PICTURES _FS_ "Signs" _FS_ "neon.png", szFileName.Text());

	szProblems.Init();
	cPicture.Init(3, 3);
	AssertFalse(cPicture.LoadSized(szFileName.Text(), 5, 2, &szProblems));
	AssertInt(0, cPicture.GetWidth());
	AssertTrue(strstr(szProblems.Text(), "neon.png: can't be read") != NULL);
	szProblems.Kill();

	cPicture.Kill();
	cPicture.Init(5, 2);
	cPicture.Set(1, 1, GetColour(0x123456));
	AssertTrue(cPicture.Save(szFileName.Text()));
	szProblems.Init();
	AssertTrue(cPicture.LoadSized(szFileName.Text(), 5, 2, &szProblems));
	AssertInt(5, cPicture.GetWidth());
	AssertTrue(cPicture.Get(1, 1) == GetColour(0x123456));
	AssertTrue(cPicture.Get(0, 0) == COLOUR_CLEAR);
	AssertTrue(szProblems.Empty());

	AssertFalse(cPicture.LoadSized(szFileName.Text(), 5, 3));
	AssertFalse(cPicture.LoadSized(szFileName.Text(), 5, 3, &szProblems));
	AssertInt(0, cPicture.GetWidth());
	AssertTrue(strstr(szProblems.Text(), "isn't the size it should be, 5 by 3") != NULL);
	szProblems.Kill();
	szFileName.Kill();
	cPicture.Kill();
	cFileUtil.RemoveDir(TEST_COLOUR_PICTURES);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestColourPicture(void)
{
	BeginTests();

	ObjectsInit();
	ImageChannelDescriptorInit();
	TestColourSums();
	TestCopyAndDrawBox();
	TestFindDrawn();
	TestLoadSized();
	ImageChannelDescriptorKill();
	ObjectsKill(false);

	TestStatistics();
}

