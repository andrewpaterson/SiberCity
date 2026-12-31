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
#include "BaseLib/GlobalMemory.h"
#include "SiberCityLib/ChangingPictures.h"
#include "SiberCityLib/CityArea.h"
#include "SiberCityLib/CityMaker.h"
#include "StandardLib/Objects.h"
#include "SupportLib/ImageChannel.h"
#include "TestLib/Assert.h"
#include "TestCityHelpers.h"


#define TEST_RUNS_WIDTH		24		//Of what a picture's drawn on, and
#define TEST_RUNS_HEIGHT	18
#define TEST_RUNS_PICTURE	13		//how big that is, each way.


//////////////////////////////////////////////////////////////////////////
//
// Some of it clear, and some of the rest without a depth.
//
//////////////////////////////////////////////////////////////////////////
static void MakeTestPicture(CColourPicture* pcColours, CDepthPicture* pcDepths, CDepthPicture* pcPieces)
{
	uint32	uiRandom;
	int32	x;
	int32	y;

	pcColours->Init(TEST_RUNS_PICTURE, TEST_RUNS_PICTURE);
	pcDepths->Init(TEST_RUNS_PICTURE, TEST_RUNS_PICTURE);
	pcPieces->Init(TEST_RUNS_PICTURE, TEST_RUNS_PICTURE);
	uiRandom = 5;
	for (y = 0; y < TEST_RUNS_PICTURE; y++)
	{
		for (x = 0; x < TEST_RUNS_PICTURE; x++)
		{
			uiRandom = uiRandom * 1664525 + 1013904223;
			if (((uiRandom >> 13) % 4 != 0) && (y != 6))		//A row of it's empty.
			{
				pcColours->Set(x, y, GetColour((uiRandom >> 7) & 0xffffff));
				pcDepths->Set(x, y, (uint16)(((uiRandom >> 17) % 5 != 0) ? 1 + (uiRandom >> 20) % 900 : 0));
				pcPieces->Set(x, y, (uint16)(1 + (uiRandom >> 10) % 3));
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// How many pixels of what it was drawn on aren't as a picture drawn a pixel at a time leaves them.
//
//////////////////////////////////////////////////////////////////////////
static int32 CountWrongRuns(SAreaRows* psRows, CColourPicture* pcColours, CDepthPicture* pcDepths, CDepthPicture* pcPieces, int32 iPiece, SInt32Vec2 sPlace, bool bBlueFirst)
{
	SInt32Vec2	sAt;
	uint32		uiColour;
	int32		iDepth;
	int32		iWrong;
	int32		x;
	int32		y;

	iWrong = 0;
	for (y = 0; y < TEST_RUNS_HEIGHT; y++)
	{
		for (x = 0; x < TEST_RUNS_WIDTH; x++)
		{
			sAt.Init(x - sPlace.x, y - sPlace.y);
			uiColour = 7;
			iDepth = -1;
			if ((y >= psRows->iTop) && (y < psRows->iEnd) && (pcColours->Get(sAt.x, sAt.y) != COLOUR_CLEAR) && ((pcPieces == NULL) || (pcPieces->Get(sAt.x, sAt.y) == iPiece + 1)))
			{
				uiColour = GetOrderedColour(pcColours->Get(sAt.x, sAt.y), bBlueFirst);
				iDepth = ((pcDepths != NULL) && (pcDepths->Get(sAt.x, sAt.y) != 0)) ? 5000 + pcDepths->Get(sAt.x, sAt.y) - 1 : -1;
			}
			iWrong += ((psRows->puiColours[y * TEST_RUNS_WIDTH + x] != uiColour) || (psRows->piDepths[y * TEST_RUNS_WIDTH + x] != iDepth)) ? 1 : 0;
		}
	}
	return iWrong;
}


//////////////////////////////////////////////////////////////////////////
//
// All of it, a piece of it and without its depths, on what it's drawn on and partly off each of its sides, and only on the rows it's told.
//
//////////////////////////////////////////////////////////////////////////
void TestAreaDrawerRuns(void)
{
	static const int32	aaiPlaces[][2] = {{4, 2}, {0, 0}, {-5, 3}, {17, 3}, {6, -4}, {6, 11}, {-12, -12}, {-13, 2}, {24, 2}, {3, 18}};
	CColourPicture		cColours;
	CDepthPicture		cDepths;
	CDepthPicture		cPieces;
	CRunPicture			cRuns;
	SAreaRows			sRows;
	SInt32Vec2			sPlace;
	uint32				auiColours[TEST_RUNS_WIDTH * TEST_RUNS_HEIGHT];
	int32				aiDepths[TEST_RUNS_WIDTH * TEST_RUNS_HEIGHT];
	size				ui;
	int32				iCase;
	int32				i;

	MakeTestPicture(&cColours, &cDepths, &cPieces);
	sRows.puiColours = auiColours;
	sRows.piDepths = aiDepths;
	sRows.piMoved = NULL;
	sRows.iWidth = TEST_RUNS_WIDTH;
	for (iCase = 0; iCase < 4; iCase++)
	{
		cRuns.Init();
		cRuns.Make(&cColours, (iCase == 2) ? NULL : &cDepths, (iCase == 1) ? &cPieces : NULL, 1, iCase == 3);
		AssertInt(TEST_RUNS_PICTURE, cRuns.GetHeight());
		AssertFalse(cRuns.IsEmpty());
		for (ui = 0; ui < sizeof(aaiPlaces) / sizeof(aaiPlaces[0]); ui++)
		{
			for (i = 0; i < TEST_RUNS_WIDTH * TEST_RUNS_HEIGHT; i++)
			{
				auiColours[i] = 7;
				aiDepths[i] = -1;
			}
			sPlace.Init(aaiPlaces[ui][0], aaiPlaces[ui][1]);
			sRows.iTop = ((ui & 1) != 0) ? 4 : 0;
			sRows.iEnd = ((ui & 1) != 0) ? 15 : TEST_RUNS_HEIGHT;
			cRuns.DrawRows(&sRows, sPlace, 5000);
			AssertInt(0, CountWrongRuns(&sRows, &cColours, (iCase == 2) ? NULL : &cDepths, (iCase == 1) ? &cPieces : NULL, 1, sPlace, iCase == 3));
		}
		cRuns.Kill();
	}

	cRuns.Init();
	cRuns.Make(&cColours, &cDepths, &cPieces, 3, false);		//There's none of that piece.
	AssertTrue(cRuns.IsEmpty());
	cRuns.Kill();
	cPieces.Kill();
	cDepths.Kill();
	cColours.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Each of its looks is it with that frame's colours, where there's any of it, and the first is it as it was.
//
//////////////////////////////////////////////////////////////////////////
void TestAreaDrawerFrames(void)
{
	CColourPicture		acFrames[3];
	CColourPicture		cGot;
	CDepthPicture		cDepths;
	CDepthPicture		cPieces;
	CRunPicture			cRuns;
	SChangingPicture	sChanging;
	SChangingPixel		sPixel;
	SAreaRows			sRows;
	ARGB32				sColour;
	uint32				auiColours[TEST_RUNS_WIDTH * TEST_RUNS_HEIGHT];
	int32				aiDepths[TEST_RUNS_WIDTH * TEST_RUNS_HEIGHT];
	int32				iFrame;
	int32				iUnlike;
	int32				i;

	MakeTestPicture(&acFrames[0], &cDepths, &cPieces);
	sChanging.asPixels.Init();
	sChanging.asColours.Init();
	sChanging.iFrames = 2;
	for (iFrame = 0; iFrame < sChanging.iFrames; iFrame++)
	{
		acFrames[iFrame + 1].Init();
		acFrames[iFrame + 1].Copy(&acFrames[0]);
		for (i = 0; i < TEST_RUNS_PICTURE * TEST_RUNS_PICTURE; i += 3)
		{
			sPixel.uiX = (uint8)(i % TEST_RUNS_PICTURE);
			sPixel.uiY = (uint8)(i / TEST_RUNS_PICTURE);
			sColour = GetColour(0x102030 + iFrame * 0x400000 + i);
			sChanging.asColours.Add(&sColour);
			if (iFrame == 0)
			{
				sChanging.asPixels.Add(&sPixel);
			}
			if (acFrames[0].Get(sPixel.uiX, sPixel.uiY) != COLOUR_CLEAR)
			{
				acFrames[iFrame + 1].Set(sPixel.uiX, sPixel.uiY, sColour);
			}
		}
	}
	cRuns.Init();
	cRuns.Make(&acFrames[0], &cDepths, NULL, 0, true);
	AssertSize(1, cRuns.NumLooks());
	cRuns.AddFrames(&sChanging, true);
	AssertSize(3, cRuns.NumLooks());

	sRows.puiColours = auiColours;
	sRows.piDepths = aiDepths;
	sRows.piMoved = NULL;
	sRows.iWidth = TEST_RUNS_WIDTH;
	sRows.iTop = 0;
	sRows.iEnd = TEST_RUNS_HEIGHT;
	sRows.bBlueFirst = true;
	for (iFrame = 0; iFrame < 3; iFrame++)
	{
		for (i = 0; i < TEST_RUNS_WIDTH * TEST_RUNS_HEIGHT; i++)
		{
			auiColours[i] = 7;
			aiDepths[i] = -1;
		}
		cRuns.DrawRows(&sRows, SInt32Vec2(3, 2), 5000, (size)iFrame);
		AssertInt(0, CountWrongRuns(&sRows, &acFrames[iFrame], &cDepths, NULL, 0, SInt32Vec2(3, 2), true));
		cGot.Init(TEST_RUNS_PICTURE, TEST_RUNS_PICTURE);
		cRuns.GetColours(&cGot, (size)iFrame, true);
		iUnlike = 0;
		for (i = 0; i < TEST_RUNS_PICTURE * TEST_RUNS_PICTURE; i++)
		{
			iUnlike += (cGot.Get(i % TEST_RUNS_PICTURE, i / TEST_RUNS_PICTURE) != acFrames[iFrame].Get(i % TEST_RUNS_PICTURE, i / TEST_RUNS_PICTURE)) ? 1 : 0;
		}
		AssertInt(0, iUnlike);
		cGot.Kill();
	}

	cRuns.Kill();
	sChanging.asColours.Kill();
	sChanging.asPixels.Kill();
	for (iFrame = 0; iFrame < 3; iFrame++)
	{
		acFrames[iFrame].Kill();
	}
	cPieces.Kill();
	cDepths.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// An area with the signs' light is the same drawn by one thread and by eight, and with its colours either way round.
//
//////////////////////////////////////////////////////////////////////////
void TestAreaDrawerThreads(void)
{
	CCity					cCity;
	CPictureStore			cStore;
	CCityThreads			cThreads;
	Ptr<CCityArea>			pOne;
	Ptr<CCityArea>			pMany;
	CArrayTemplate<uint32>	auiColours;
	SInt32Vec2				sMiddle;
	size					uiLights;
	int32					iDepths;
	int32					x;
	int32					y;

	cCity.Init();
	MakeCity(&cCity, 4, 128, 96, 40);
	cStore.Init(cCity.GetGrid(), cCity.GetPictures(), NULL);
	cThreads.Init(8);
	gcObjects.DisableValidation();
	pOne = OTMalloc<CCityArea>(cCity.GetGrid(), &cStore, 430, 333);
	pMany = OTMalloc<CCityArea>(cCity.GetGrid(), &cStore, 430, 333, &cThreads, CCO_BGR);
	AssertInt(CCO_RGB, pOne->GetImage()->GetColourOrder());
	AssertInt(CCO_BGR, pMany->GetImage()->GetColourOrder());
	uiLights = 0;
	iDepths = 0;
	for (sMiddle.Init(20, 20); sMiddle.y < 96; sMiddle.y += 28)
	{
		for (sMiddle.x = 20; sMiddle.x < 128; sMiddle.x += 28)
		{
			pOne->Show(sMiddle, (sMiddle.x > 60) ? CITY_AREA_ALL_LEVELS : 1);
			pMany->Show(sMiddle, (sMiddle.x > 60) ? CITY_AREA_ALL_LEVELS : 1);
			uiLights += pOne->GetGlow()->NumLights();
			KeepColours(pOne->GetImage(), &auiColours);
			AssertInt(0, CountChangedColours(pMany->GetImage(), &auiColours));
			auiColours.Kill();
			for (y = 0; y < 333; y++)
			{
				for (x = 0; x < 430; x++)
				{
					iDepths += (pOne->GetDepths()->Get(x, y) != pMany->GetDepths()->Get(x, y)) ? 1 : 0;
				}
			}
		}
	}
	AssertInt(0, iDepths);
	AssertTrue(uiLights > 20);
	gcObjects.EnableValidation();
	gcObjects.ValidateObjectsConsistency();
	pMany = NULL;
	pOne = NULL;
	cThreads.Kill();
	cStore.Kill();
	cCity.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// How many of two stores' pictures aren't the same, of those that both have drawn and in all of their frames.
//
//////////////////////////////////////////////////////////////////////////
static int32 CountDifferentFrames(CChangingPictures* pcLeft, CChangingPictures* pcRight, size uiPictures)
{
	SChangingPicture*	psLeft;
	SChangingPicture*	psRight;
	size				ui;
	int32				iDifferent;

	iDifferent = 0;
	for (ui = 0; ui < uiPictures; ui++)
	{
		psLeft = pcLeft->Get(ui);
		psRight = pcRight->Get(ui);
		if ((psLeft == NULL) || (psRight == NULL))
		{
			iDifferent += (psLeft != psRight) ? 1 : 0;
			continue;
		}
		iDifferent += ((psLeft->eChange == psRight->eChange) && (psLeft->iFrames == psRight->iFrames) && (psLeft->asPixels.NumElements() == psRight->asPixels.NumElements()) &&
			(memcmp(psLeft->asPixels.GetData(), psRight->asPixels.GetData(), psLeft->asPixels.ByteSize()) == 0) && (memcmp(psLeft->asColours.GetData(), psRight->asColours.GetData(), psLeft->asColours.ByteSize()) == 0)) ? 0 : 1;
	}
	return iDifferent;
}


//////////////////////////////////////////////////////////////////////////
//
// Pictures that eight threads make at once are the same as those that are made one after another: each area has a store of its
// own, with nothing in it yet.
//
//////////////////////////////////////////////////////////////////////////
void TestAreaDrawerMaking(void)
{
	static const int32	aaiPlaces[][3] = {{40, 40, 1}, {60, 52, 3}, {100, 90, CITY_AREA_ALL_LEVELS}, {90, 30, 1}};
	CCity				cCity;
	CCityThreads		cThreads;
	CPictureStore		cOneStore;
	CPictureStore		cManyStore;
	CChangingPictures	cOneChanging;
	CChangingPictures	cManyChanging;
	Ptr<CCityArea>		pOne;
	Ptr<CCityArea>		pMany;
	size				ui;

	cCity.Init();
	MakeCity(&cCity, 4, 128, 128, 40);
	cOneStore.Init(cCity.GetGrid(), cCity.GetPictures(), NULL);
	cManyStore.Init(cCity.GetGrid(), cCity.GetPictures(), NULL);
	cOneChanging.Init(&cOneStore, cCity.GetGrid()->GetPropTable());
	cManyChanging.Init(&cManyStore, cCity.GetGrid()->GetPropTable());
	cThreads.Init(8);
	gcObjects.DisableValidation();
	pOne = OTMalloc<CCityArea>(cCity.GetGrid(), &cOneStore, 640, 400);
	pMany = OTMalloc<CCityArea>(cCity.GetGrid(), &cManyStore, 640, 400, &cThreads);
	for (ui = 0; ui < sizeof(aaiPlaces) / sizeof(aaiPlaces[0]); ui++)
	{
		pOne->Choose(SInt32Vec2(aaiPlaces[ui][0], aaiPlaces[ui][1]), aaiPlaces[ui][2], SInt32Vec2(0, 0), CITY_AREA_OWN_GROUND);
		pMany->Choose(SInt32Vec2(aaiPlaces[ui][0], aaiPlaces[ui][1]), aaiPlaces[ui][2], SInt32Vec2(0, 0), CITY_AREA_OWN_GROUND);
		pOne->GetDrawer()->MakeFrames(&cOneChanging);
		pMany->GetDrawer()->MakeFrames(&cManyChanging);
		pOne->Draw();
		pMany->Draw();
		AssertSize(pOne->NumDrawn(), pMany->NumDrawn());
		AssertInt(0, memcmp(pOne->GetImage()->GetData(), pMany->GetImage()->GetData(), (size)pOne->GetWidth() * pOne->GetHeight() * sizeof(uint32)));
		AssertInt(0, memcmp(pOne->GetDepths()->GetRow(0), pMany->GetDepths()->GetRow(0), (size)pOne->GetWidth() * pOne->GetHeight() * sizeof(int32)));
	}
	AssertSize(cOneStore.NumPictures(), cManyStore.NumPictures());
	AssertInt(0, CountDifferentFrames(&cOneChanging, &cManyChanging, cOneStore.NumPictures()));
	gcObjects.EnableValidation();
	gcObjects.ValidateObjectsConsistency();
	pOne = NULL;
	pMany = NULL;
	cThreads.Kill();
	cManyChanging.Kill();
	cOneChanging.Kill();
	cManyStore.Kill();
	cOneStore.Kill();
	cCity.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestAreaDrawer(void)
{
	BeginTests();

	ObjectsInit();
	ImageChannelDescriptorInit();
	TestAreaDrawerRuns();
	TestAreaDrawerFrames();
	TestAreaDrawerThreads();
	TestAreaDrawerMaking();
	ImageChannelDescriptorKill();
	ObjectsKill(false);

	TestStatistics();
}
