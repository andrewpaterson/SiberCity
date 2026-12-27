/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela SiberCityLib

Codaphela SiberCityLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela SiberCityLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela SiberCityLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include "BaseLib/FileUtil.h"
#include "StandardLib/Objects.h"
#include "SupportLib/ImageChannel.h"
#include "SiberCityLib/PictureReader.h"
#include "TestLib/Assert.h"


#define TEST_PICTURE_READER		"Output" _FS_ "PictureReader"
#define TEST_READER_PICTURES	(PICTURES_AT_ONCE * 2 + 3)
#define TEST_READER_MISSING		(PICTURES_AT_ONCE + 1)


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static void GetTestPictureName(CChars* pszDest, size uiPicture)
{
	pszDest->Init(TEST_PICTURE_READER _FS_);
	pszDest->Append((int32)uiPicture)->Append(".png");
}


//////////////////////////////////////////////////////////////////////////
//
// Each is a size and a colour of its own.
//
//////////////////////////////////////////////////////////////////////////
static ARGB32 GetTestPictureColour(size uiPicture, int32 x)
{
	return (x == 0) ? COLOUR_CLEAR : Set32BitColour((uint32)(uiPicture * 10), (uint32)(x * 20), (uint32)77, (uint32)255);
}


//////////////////////////////////////////////////////////////////////////
//
// They come back in order, whatever order they were read in, and one that is missing stops none of the others.
//
//////////////////////////////////////////////////////////////////////////
static void ReadTestPictures(void)
{
	CPictureReader	cReader;
	CColourPicture*	pcPicture;
	CChars			szFileName;
	size			ui;
	int32			iWrong;
	int32			x;
	int32			y;

	cReader.Init();
	for (ui = 0; ui < TEST_READER_PICTURES; ui++)
	{
		GetTestPictureName(&szFileName, ui);
		cReader.Add(szFileName.Text());
		szFileName.Kill();
	}
	for (ui = 0; ui < TEST_READER_PICTURES; ui++)
	{
		GetTestPictureName(&szFileName, ui);
		AssertString(szFileName.Text(), cReader.GetFileName(ui));
		szFileName.Kill();
		pcPicture = cReader.Get(ui);
		if (ui == TEST_READER_MISSING)
		{
			AssertTrue(pcPicture == NULL);
			continue;
		}
		AssertTrue(pcPicture != NULL);
		AssertInt((int32)ui + 3, pcPicture->GetWidth());
		AssertInt((int32)ui + 1, pcPicture->GetHeight());
		iWrong = 0;
		for (y = 0; y < pcPicture->GetHeight(); y++)
		{
			for (x = 0; x < pcPicture->GetWidth(); x++)
			{
				iWrong += (pcPicture->Get(x, y) == GetTestPictureColour(ui, x)) ? 0 : 1;
			}
		}
		AssertInt(0, iWrong);
	}
	cReader.Kill();
	AssertSize(0, ObjectsNumThreads());
}


//////////////////////////////////////////////////////////////////////////
//
// Objects are left locked or not, as they were.
//
//////////////////////////////////////////////////////////////////////////
void TestPictureReaderThreads(void)
{
	CFileUtil		cFileUtil;
	CPictureReader	cReader;
	CColourPicture	cPicture;
	CChars			szFileName;
	size			ui;
	int32			x;
	int32			y;

	AssertTrue(cFileUtil.RemoveDir(TEST_PICTURE_READER));
	AssertTrue(cFileUtil.TouchDir(TEST_PICTURE_READER));
	for (ui = 0; ui < TEST_READER_PICTURES; ui++)
	{
		if (ui != TEST_READER_MISSING)
		{
			cPicture.Init((int32)ui + 3, (int32)ui + 1);
			for (y = 0; y < cPicture.GetHeight(); y++)
			{
				for (x = 0; x < cPicture.GetWidth(); x++)
				{
					cPicture.Set(x, y, GetTestPictureColour(ui, x));
				}
			}
			GetTestPictureName(&szFileName, ui);
			AssertTrue(cPicture.Save(szFileName.Text()));
			szFileName.Kill();
			cPicture.Kill();
		}
	}

	ReadTestPictures();
	AssertFalse(IsObjectsLocking());

	AssertTrue(ObjectsLocking(true));
	ReadTestPictures();
	AssertTrue(IsObjectsLocking());
	AssertTrue(ObjectsLocking(false));

	//None got, and none at all.
	cReader.Init();
	cReader.Add("Nothing.png");
	cReader.Kill();
	cReader.Init();
	cReader.Kill();
	AssertFalse(IsObjectsLocking());
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void TestPictureReader(void)
{
	BeginTests();
	ObjectsInit();
	ImageChannelDescriptorInit();

	TestPictureReaderThreads();

	ImageChannelDescriptorKill();
	ObjectsKill(false);
	TestStatistics();
}

