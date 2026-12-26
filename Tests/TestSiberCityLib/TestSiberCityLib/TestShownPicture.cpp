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
#include "StandardLib/Objects.h"
#include "SiberCityLib/ShownPicture.h"
#include "TestLib/Assert.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static Ptr<CImage> MakeShownTestPicture(int32 iWidth, int32 iHeight)
{
	Ptr<CImage>	pImage;

	pImage = OLMalloc<CImage>(LT_Transient, (uint32)iWidth, (uint32)iHeight, PT_uint8, IMAGE_DIFFUSE_RED, IMAGE_DIFFUSE_GREEN, IMAGE_DIFFUSE_BLUE, IMAGE_OPACITY, CHANNEL_STOP);
	memset(pImage->GetData(), 0, (size)iWidth * iHeight * sizeof(uint32));
	return pImage;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool IsInParts(CArrayTemplate<CInt32Rect>* pacParts, int32 x, int32 y)
{
	CInt32Rect*	pcPart;
	size		ui;

	for (ui = 0; ui < pacParts->NumElements(); ui++)
	{
		pcPart = pacParts->Get(ui);
		if ((x >= pcPart->GetLeft()) && (x < pcPart->GetRight()) && (y >= pcPart->GetTop()) && (y < pcPart->GetBottom()))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// All of it the first time and once it's forgotten, nothing while it's the same, and then only the squares with a change.
//
//////////////////////////////////////////////////////////////////////////
void TestShownPictureParts(void)
{
	CShownPicture				cShown;
	CArrayTemplate<CInt32Rect>	acParts;
	Ptr<CImage>					pImage;
	uint32*						puiPixels;

	pImage = MakeShownTestPicture(100, 70);
	puiPixels = (uint32*)pImage->GetData();
	cShown.Init();
	acParts.Init();
	cShown.FindChanged(pImage, &acParts);
	AssertSize(1, acParts.NumElements());
	AssertInt(100, acParts.Get(0)->GetWidth());
	AssertInt(70, acParts.Get(0)->GetHeight());

	acParts.ReInit();
	cShown.FindChanged(pImage, &acParts);
	AssertSize(0, acParts.NumElements());

	//The last pixel's square is cut short by the picture's edges.
	puiPixels[69 * 100 + 99] = 1;
	cShown.FindChanged(pImage, &acParts);
	AssertSize(1, acParts.NumElements());
	AssertInt(96, acParts.Get(0)->GetLeft());
	AssertInt(64, acParts.Get(0)->GetTop());
	AssertInt(100, acParts.Get(0)->GetRight());
	AssertInt(70, acParts.Get(0)->GetBottom());
	acParts.ReInit();
	cShown.FindChanged(pImage, &acParts);
	AssertSize(0, acParts.NumElements());

	//Four squares side by side are one part, and one that's far from them another.
	puiPixels[15 * 100 + 15] = 2;
	puiPixels[15 * 100 + 16] = 2;
	puiPixels[16 * 100 + 15] = 2;
	puiPixels[16 * 100 + 16] = 2;
	puiPixels[50 * 100 + 70] = 2;
	cShown.FindChanged(pImage, &acParts);
	AssertSize(2, acParts.NumElements());
	AssertInt(0, acParts.Get(0)->GetLeft());
	AssertInt(0, acParts.Get(0)->GetTop());
	AssertInt(32, acParts.Get(0)->GetRight());
	AssertInt(32, acParts.Get(0)->GetBottom());
	AssertInt(64, acParts.Get(1)->GetLeft());
	AssertInt(48, acParts.Get(1)->GetTop());

	acParts.ReInit();
	cShown.Forget();
	cShown.FindChanged(pImage, &acParts);
	AssertSize(1, acParts.NumElements());
	AssertInt(100, acParts.Get(0)->GetWidth());

	//Another size is another picture.
	acParts.ReInit();
	pImage = MakeShownTestPicture(40, 30);
	cShown.FindChanged(pImage, &acParts);
	AssertSize(1, acParts.NumElements());
	AssertInt(40, acParts.Get(0)->GetWidth());
	acParts.Kill();
	cShown.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// However many changes there are and wherever they are, there are never too many parts and every change is in one of them.
//
//////////////////////////////////////////////////////////////////////////
void TestShownPictureEveryChange(void)
{
	CShownPicture				cShown;
	CArrayTemplate<CInt32Rect>	acParts;
	CArrayTemplate<SInt32Vec2>	asChanges;
	Ptr<CImage>					pImage;
	uint32*						puiPixels;
	SInt32Vec2					sChange;
	uint32						uiRandom;
	int32						iTooMany;
	int32						iMissed;
	int32						iTime;
	int32						i;
	size						ui;

	pImage = MakeShownTestPicture(320, 200);
	puiPixels = (uint32*)pImage->GetData();
	cShown.Init();
	acParts.Init();
	asChanges.Init();
	cShown.FindChanged(pImage, &acParts);
	uiRandom = 1;
	iTooMany = 0;
	iMissed = 0;
	for (iTime = 0; iTime < 300; iTime++)
	{
		acParts.ReInit();
		asChanges.ReInit();
		for (i = 0; i < iTime % 60; i++)
		{
			uiRandom = uiRandom * 1664525 + 1013904223;
			sChange.Init((int32)((uiRandom >> 8) % 320), (int32)((uiRandom >> 18) % 200));
			puiPixels[sChange.y * 320 + sChange.x] += 1;
			asChanges.Add(&sChange);
		}
		cShown.FindChanged(pImage, &acParts);
		iTooMany += (acParts.NumElements() > SHOWN_MOST_PARTS) ? 1 : 0;
		for (ui = 0; ui < asChanges.NumElements(); ui++)
		{
			iMissed += IsInParts(&acParts, asChanges.Get(ui)->x, asChanges.Get(ui)->y) ? 0 : 1;
		}
	}
	AssertInt(0, iTooMany);
	AssertInt(0, iMissed);
	asChanges.Kill();
	acParts.Kill();
	cShown.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestShownPicture(void)
{
	BeginTests();

	ObjectsInit();
	ImageChannelDescriptorInit();
	TestShownPictureParts();
	TestShownPictureEveryChange();
	ImageChannelDescriptorKill();
	ObjectsKill(false);

	TestStatistics();
}

