/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2027 Andrew Paterson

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
#include "SiberCityLib/AreaMovers.h"
#include "SiberCityLib/CityMaker.h"
#include "SiberCityLib/CityUnits.h"
#include "SiberCityLib/DepthView.h"
#include "StandardLib/Objects.h"
#include "TestLib/Assert.h"
#include "TestCityHelpers.h"


#define TEST_DEPTH_CELLS	128
#define TEST_DEPTH_WIDTH	800
#define TEST_DEPTH_HEIGHT	600
#define TEST_DEPTH_TICKS	100


//Something that goes about: a block in the upper left, nearer than anything else.
class CTestBlock : public CAreaOver
{
public:
	void DrawRows(const SAreaRows* psRows, CAreaGlow* pcGlow) override;
};


#define TEST_BLOCK_SIZE		50
#define TEST_BLOCK_NEAR		(2 * TEST_DEPTH_CELLS * TRAFFIC_CELL)


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CTestBlock::DrawRows(const SAreaRows* psRows, CAreaGlow* pcGlow)
{
	int32	x;
	int32	y;

	for (y = psRows->iTop; y < Lesser(psRows->iEnd, TEST_BLOCK_SIZE); y++)
	{
		for (x = 0; x < TEST_BLOCK_SIZE; x++)
		{
			psRows->piMoved[(size)y * psRows->iWidth + x] = TEST_BLOCK_NEAR;
		}
	}
	psRows->Settle();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static int32 GetRed(uint32 uiColour) { return (int32)Get8BitRedColour(uiColour); }
static int32 GetBlue(uint32 uiColour) { return (int32)Get8BitBlueColour(uiColour); }


//////////////////////////////////////////////////////////////////////////
//
// Far is blue and near is red, nothing is black, and a game cell's near side is lighter than its far one.
//
//////////////////////////////////////////////////////////////////////////
static void CheckColours(CDepthView* pcView)
{
	int32	iFar;
	int32	iNear;

	iFar = pcView->GetFar() / TRAFFIC_CELL * TRAFFIC_CELL;
	iNear = pcView->GetNear() / TRAFFIC_CELL * TRAFFIC_CELL;
	AssertTrue(iFar < iNear);
	AssertInt((int32)COLOUR_BLACK, (int32)pcView->GetColourAt(-1));
	AssertTrue(GetBlue(pcView->GetColourAt(iFar)) > 2 * GetRed(pcView->GetColourAt(iFar)));
	AssertTrue(GetRed(pcView->GetColourAt(iNear)) > 2 * GetBlue(pcView->GetColourAt(iNear)));
	AssertTrue(GetBlue(pcView->GetColourAt(iFar + TRAFFIC_CELL - 1)) > 2 * GetBlue(pcView->GetColourAt(iFar)));
	AssertTrue(GetRed(pcView->GetColourAt(iNear + TRAFFIC_CELL - 1)) > 2 * GetRed(pcView->GetColourAt(iNear)));
	AssertInt((int32)pcView->GetColourAt(iNear + 10 * TRAFFIC_CELL), (int32)pcView->GetColourAt(iNear + 20 * TRAFFIC_CELL));
}


//////////////////////////////////////////////////////////////////////////
//
// How many pixels aren't the colour of how near they are, and how many of them are as far or as near as the hues go.
//
//////////////////////////////////////////////////////////////////////////
static int32 CountWrong(CDepthView* pcView, CCityArea* pcArea, int32* piPast)
{
	uint32*	puiColours;
	int32	iDepth;
	int32	iWrong;
	int32	x;
	int32	y;

	puiColours = (uint32*)pcArea->GetImage()->GetData();
	iWrong = 0;
	*piPast = 0;
	for (y = 0; y < pcArea->GetHeight(); y++)
	{
		for (x = 0; x < pcArea->GetWidth(); x++)
		{
			iDepth = pcArea->GetDepths()->Get(x, y);
			iWrong += (puiColours[(size)y * pcArea->GetWidth() + x] == pcView->GetColourAt(iDepth)) ? 0 : 1;
			*piPast += ((iDepth >= 0) && ((iDepth < pcView->GetFar()) || (iDepth > pcView->GetNear()))) ? 1 : 0;
		}
	}
	return iWrong;
}


//////////////////////////////////////////////////////////////////////////
//
// Over an area of a city: every pixel's the colour of its depth, what goes about among them, the same by many threads as by one, and nothing's left behind.
//
//////////////////////////////////////////////////////////////////////////
static void TestDepthsOverArea(void)
{
	CCity					cCity;
	CPictureStore			cStore;
	CCityThreads			cThreads;
	Ptr<CCityArea>			pOne;
	Ptr<CCityArea>			pMany;
	CDepthView				cView;
	CTestBlock				cBlock;
	CArrayTemplate<uint32>	auiPlain;
	CArrayTemplate<uint32>	auiDepths;
	SInt32Vec2				sMiddle;
	int32					iLevels;
	int32					iPast;

	cCity.Init();
	MakeCity(&cCity, 4, TEST_DEPTH_CELLS, TEST_DEPTH_CELLS, 40);
	cStore.Init(cCity.GetGrid(), cCity.GetPictures(), NULL);
	cThreads.Init(4);
	gcObjects.DisableValidation();
	pOne = OTMalloc<CCityArea>(cCity.GetGrid(), &cStore, TEST_DEPTH_WIDTH, TEST_DEPTH_HEIGHT);
	pMany = OTMalloc<CCityArea>(cCity.GetGrid(), &cStore, TEST_DEPTH_WIDTH, TEST_DEPTH_HEIGHT, &cThreads);
	sMiddle.Init(TEST_DEPTH_CELLS / 2, TEST_DEPTH_CELLS / 2);
	cView.Init();
	for (iLevels = 1; iLevels <= 9; iLevels += 4)
	{
		pOne->Show(sMiddle, iLevels);
		pMany->Show(sMiddle, iLevels);
		KeepColours(pOne->GetImage(), &auiPlain);

		cView.Find(&pOne, NULL);
		CheckColours(&cView);
		pOne->Draw(&cView);
		AssertInt(0, CountWrong(&cView, &pOne, &iPast));
		AssertTrue(iPast < TEST_DEPTH_WIDTH * TEST_DEPTH_HEIGHT / 10);
		AssertTrue(CountChangedColours(pOne->GetImage(), &auiPlain) > TEST_DEPTH_WIDTH * TEST_DEPTH_HEIGHT * 9 / 10);

		cView.Find(&pOne, &cBlock);
		pOne->Draw(&cView);
		AssertInt(0, CountWrong(&cView, &pOne, &iPast));
		AssertInt((int32)cView.GetColourAt(TEST_BLOCK_NEAR), (int32)((uint32*)pOne->GetImage()->GetData())[0]);
		KeepColours(pOne->GetImage(), &auiDepths);
		pMany->Draw(&cView);
		AssertInt(0, CountChangedColours(pMany->GetImage(), &auiDepths));
		auiDepths.Kill();

		pOne->Draw();
		AssertInt(0, CountChangedColours(pOne->GetImage(), &auiPlain));
		auiPlain.Kill();
	}

	cView.Kill();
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
//
//
//////////////////////////////////////////////////////////////////////////
void TestDepthView(void)
{
	BeginTests();

	ObjectsInit();
	TestDepthsOverArea();
	ObjectsKill(false);

	TestStatistics();
}

