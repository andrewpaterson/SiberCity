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
#include "SiberCityLib/CityArea.h"
#include "SiberCityLib/PictureStore.h"
#include "SiberCityLib/PropBoxes.h"
#include "StandardLib/Objects.h"
#include "SupportLib/ImageChannel.h"
#include "TestLib/Assert.h"
#include "TestCityHelpers.h"


#define TEST_PROP_PICTURES	"Output" _FS_ "PropPictures"


//////////////////////////////////////////////////////////////////////////
//
// A prop's guide is what the pattern with its cells in it would be drawn
// as, to a pixel, and leaves clear pixels all round it.
//
//////////////////////////////////////////////////////////////////////////
void TestPropGuides(void)
{
	CPropTable			cProps;
	const SPropShape*	psShape;
	CColourPicture		cPattern;
	CColourPicture		cProp;
	CDepthPicture		cDepths;
	SInt32Vec2			sCorner;
	uint16				uiProp;
	uint8				uiTurn;
	int32				iWrong;
	int32				iTouches;
	int32				i;

	cProps.Init();
	cPattern.Init();
	cProp.Init();
	cDepths.Init();
	iWrong = 0;
	iTouches = 0;
	for (uiProp = 0; uiProp < PR_Max; uiProp++)
	{
		psShape = cProps.Get(uiProp);
		for (uiTurn = 0; uiTurn < PATTERN_TURNS; uiTurn++)
		{
			DrawPropGuide(&cProp, &sCorner, psShape, uiTurn, &cDepths);
			if ((psShape->iLevels == 1) && (uiProp != PR_Mug))
			{
				DrawGuide(&cPattern, &psShape->asCells[0], uiTurn, SLOPE_FLAT, NULL);
				iWrong += (cPattern.NumDrawn() == cProp.NumDrawn()) ? 0 : 1;
			}
			iWrong += ((uiProp == PR_Mug) || (cDepths.NumDrawn() == cProp.NumDrawn())) ? 0 : 1;
			iWrong += (cProp.NumDrawn() > 0) ? 0 : 1;
			for (i = 0; i < cProp.GetHeight(); i++)
			{
				iTouches += ((cProp.Get(PROP_PICTURE_SIDE - 1, i) != COLOUR_CLEAR) || (cProp.Get(cProp.GetWidth() - PROP_PICTURE_SIDE, i) != COLOUR_CLEAR)) ? 1 : 0;
			}
			for (i = 0; i < cProp.GetWidth(); i++)
			{
				iTouches += ((cProp.Get(i, PROP_PICTURE_TOP - 2) != COLOUR_CLEAR) || (cProp.Get(i, cProp.GetHeight() - 1) != COLOUR_CLEAR)) ? 1 : 0;
			}
		}
	}
	AssertInt(0, iWrong);
	AssertInt(0, iTouches);

	//A bin's front corner is nearest, two fine cells along each way.
	DrawPropGuide(&cProp, &sCorner, cProps.Get(PR_Bin), 0, &cDepths);
	AssertInt(-2 * 5 - PROP_PICTURE_SIDE, sCorner.x);
	AssertInt(-4 * 6 - PROP_PICTURE_TOP, sCorner.y);
	AssertInt(28, cProp.GetWidth());
	AssertInt(44, cProp.GetHeight());
	AssertTrue(cDepths.Get(14, 41) > 3 * DEPTH_UNITS);
	AssertTrue(cDepths.Get(14, 41) <= 4 * DEPTH_UNITS + 1);
	AssertTrue(cDepths.Get(14, 10) < DEPTH_UNITS);
	cDepths.Kill();
	cProp.Kill();
	cPattern.Kill();
	cProps.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Every sheet is of a size PixelLab takes, but for those of boxes which
// aren't painted as they are, and one saved as it's painted is each turn's
// picture when it's read back.
//
//////////////////////////////////////////////////////////////////////////
void TestPropSheets(void)
{
	CPropTable		cProps;
	CPropPictures	cGuides;
	CPropPictures	cPictures;
	CColourPicture	cSheet;
	CColourPicture	cAgain;
	CColourPicture*	pcGuide;
	CColourPicture*	pcPicture;
	CChars			szFileName;
	SPropSheet		sSheet;
	ARGB32			sPixel;
	size			uiThing;
	size			uiCar;
	size			uiBin;
	size			ui;
	int32			iWrong;
	int32			iPainted;
	int32			x;
	int32			y;

	cProps.Init();
	cGuides.Init(&cProps, TEST_PROP_PICTURES);
	AssertSize(PR_Max - VEHICLE_KINDS - VEHICLE_KINDS * 2 * (VEHICLE_COLOURS - 1) - (PR_Sign - PR_PoliceCarNose) / 2, cGuides.NumThings());
	AssertSize(1, cGuides.Find(PR_Tree, 3) - cGuides.Find(PR_Tree, 0) + 1);
	AssertInt(PR_Tree, cGuides.Get(cGuides.Find(PR_Tree, 2))->uiProp);
	AssertInt(3, cGuides.Get(cGuides.Find(PR_LampPost, 3))->uiTurn);
	iWrong = 0;
	uiCar = 0;
	uiBin = 0;
	cSheet.Init();
	for (uiThing = 0; uiThing < cGuides.NumThings(); uiThing++)
	{
		cGuides.PlanSheet(&sSheet, uiThing);
		iWrong += (((sSheet.sSize.x > PROP_SHEET_MOST) || (sSheet.sSize.y > PROP_SHEET_MOST)) && !IsBoxed(cGuides.GetThing(uiThing)->uiProp)) ? 1 : 0;
		iWrong += ((sSheet.sSize.x % 4 != 0) || (sSheet.sSize.y % 4 != 0)) ? 1 : 0;
		cGuides.GetFileName(&szFileName, "Props", uiThing);
		uiCar = (cGuides.GetThing(uiThing)->uiProp == PR_CarNose) ? uiThing : uiCar;
		uiBin = (cGuides.GetThing(uiThing)->uiProp == PR_Bin) ? uiThing : uiBin;

		//Its red is made a mark of where it's from, and so is a halo of one pixel.
		cGuides.DrawSheet(&cSheet, uiThing);
		for (y = 0; y < cSheet.GetHeight(); y++)
		{
			for (x = 0; x < cSheet.GetWidth(); x++)
			{
				if (cSheet.Get(x, y) != COLOUR_CLEAR)
				{
					cSheet.Set(x, y, Set32BitColour((uint32)(x & 0xff), (uint32)(y & 0xff), (uint32)77, (uint32)255));
				}
			}
		}
		iWrong += cSheet.Save(szFileName.Text()) ? 0 : 1;
		szFileName.Kill();
	}
	AssertInt(0, iWrong);
	AssertTrue(uiCar != 0);

	cPictures.Init(&cProps, TEST_PROP_PICTURES);
	AssertString("", cPictures.GetProblems());
	AssertSize(cGuides.NumPictures(), cPictures.NumPictures());
	iPainted = 0;
	for (ui = 0; ui < cPictures.NumPictures(); ui++)
	{
		pcGuide = &cGuides.Get(ui)->cColours;
		pcPicture = &cPictures.Get(ui)->cColours;
		if (IsOwnVehicle(cGuides.Get(ui)->uiProp))
		{
			continue;	//Painted for when they're driving.
		}
		iWrong += cPictures.Get(ui)->bFinished ? 0 : 1;
		if (IsVehicle(cGuides.Get(ui)->uiProp) && (GetVehicleColour(cGuides.Get(ui)->uiProp) != 0))
		{
			continue;
		}
		for (y = 0; y < pcGuide->GetHeight(); y++)
		{
			for (x = 0; x < pcGuide->GetWidth(); x++)
			{
				sPixel = pcPicture->Get(x, y);
				iWrong += ((sPixel == COLOUR_CLEAR) != (pcGuide->Get(x, y) == COLOUR_CLEAR)) ? 1 : 0;
				if (sPixel != pcGuide->Get(x, y))
				{
					iPainted++;
					iWrong += (((sPixel >> 16) & 0xff) == 77) ? 0 : 1;
				}
				else if (sPixel != COLOUR_CLEAR)
				{
					//Only half a vehicle has something in front of it.
					iWrong += IsVehicle(cGuides.Get(ui)->uiProp) ? 0 : 1;
				}
			}
		}
	}
	AssertInt(0, iWrong);
	AssertTrue(iPainted > 10000);

	//All drawn again they're the sheet that was read, the two halves of a car as one.
	cAgain.Init();
	cPictures.GetFileName(&szFileName, "Props", uiCar);
	AssertTrue(cSheet.Load(szFileName.Text()));
	szFileName.Kill();
	cPictures.DrawSheet(&cAgain, uiCar);
	for (y = 0; y < cSheet.GetHeight(); y++)
	{
		for (x = 0; x < cSheet.GetWidth(); x++)
		{
			iWrong += (cSheet.Get(x, y) == cAgain.Get(x, y)) ? 0 : 1;
		}
	}
	AssertInt(0, iWrong);
	cPictures.Kill();

	//One of the wrong size is said to be.
	cSheet.Kill();
	cSheet.Init(20, 20);
	cGuides.GetFileName(&szFileName, "Props", uiBin);
	AssertTrue(cSheet.Save(szFileName.Text()));
	szFileName.Kill();
	cPictures.Init(&cProps, TEST_PROP_PICTURES);
	AssertTrue(strstr(cPictures.GetProblems(), "isn't the size it should be") != NULL);
	AssertFalse(cPictures.Get(cPictures.Find(PR_Bin, 0))->bFinished);
	AssertTrue(cPictures.Get(cPictures.Find(PR_Tree, 0))->bFinished);
	cPictures.Kill();
	cAgain.Kill();
	cSheet.Kill();
	cGuides.Kill();
	cProps.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Every prop, in every turn, on open ground and on slopes: an area is what
// its pictures come to one on another, and is as near as they are.
//
//////////////////////////////////////////////////////////////////////////
void TestPropsDrawn(void)
{
	CPatternTable	cPatterns;
	CCityGrid		cGrid;
	CPictureList	cList;
	CPictureStore	cStore;
	Ptr<CCityArea>	pArea;
	CColourPicture	cExpected;
	SInt32Vec2		sMiddle;
	SInt32Vec2		sPlace;
	SCityProp*		psProp;
	size			uiPicture;
	size			uiDrawn;
	int32			i;
	int32			x;
	int32			y;

	cPatterns.Init();
	AssertTrue(PR_Max * PATTERN_TURNS <= 14 * 800);		//As many as there's room for on the ground.
	cGrid.Init(320, 64, &cPatterns);
	FillTestGround(&cGrid);
	cList.Init();
	cList.Gather(&cGrid);
	cStore.Init(&cGrid, &cList, NULL);
	AssertSize(1, cStore.NumPatternPictures());
	AssertSize(1 + cStore.GetPropPictures()->NumPictures(), cStore.NumPictures());
	pArea = OTMalloc<CCityArea>(&cGrid, &cStore, 640, 480);
	sMiddle.Init(24, 24);
	pArea->Show(sMiddle, 1);
	uiDrawn = pArea->NumDrawn();

	for (i = 0; i < PR_Max * PATTERN_TURNS; i++)
	{
		x = 17 + i % 20 + i / 800 * 20;
		y = 17 + i / 20 % 40;
		if ((abs(x - y) > 1) || (x + y <= 48))		//Nothing stands before the one that's looked at below: the others of its turns are drawn.
		{
			cGrid.PutProp(x, y, 0, (uint16)(((x == 24) && (y == 24)) ? PR_Machine : (i / PATTERN_TURNS)), (uint8)(i % PATTERN_TURNS));
		}
	}
	pArea->Show(sMiddle, 1);
	AssertTrue(pArea->NumDrawn() > uiDrawn + 80);
	DrawExpectedArea(&cGrid, &cStore, pArea, &cExpected);
	AssertInt(0, CountDifferentPixels(pArea, &cExpected));
	AssertTrue(cExpected.Save(TEST_PROP_PICTURES _FS_ "All.png"));
	cExpected.Kill();

	//In front of its own ground, and behind what's nearer.
	AssertSize(1, cGrid.GetProps(24, 24, &psProp));
	cStore.FindProp(24, 24, psProp, &uiPicture, &sPlace);
	AssertTrue(uiPicture >= cStore.NumPatternPictures());
	sPlace.x += pArea->GetPlace(0, 0, 0).x + cStore.GetColours(uiPicture)->GetWidth() / 2;
	sPlace.y += pArea->GetPlace(0, 0, 0).y + cStore.GetColours(uiPicture)->GetHeight() - PROP_PICTURE_BOTTOM - 8;
	AssertTrue(pArea->GetDepths()->Get(sPlace.x, sPlace.y) >= 48 * PATTERN_SIZE * DEPTH_UNITS);
	AssertTrue(pArea->GetDepths()->Get(sPlace.x, sPlace.y) <= 50 * PATTERN_SIZE * DEPTH_UNITS);

	pArea = NULL;
	cStore.Kill();
	cList.Kill();
	cGrid.Kill();
	cPatterns.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Each guide of those that are drawn together is what it is by itself.
//
//////////////////////////////////////////////////////////////////////////
static void TestPropGuidesTogether(void)
{
	CPropTable		cProps;
	CPropPictures	cPictures;
	CColourPicture	cAlone;
	SPropPicture*	psPicture;
	SInt32Vec2		sCorner;
	size			ui;
	int32			iWrong;
	int32			i;

	cProps.Init();
	cPictures.Init(&cProps, NULL);
	AssertTrue(cPictures.NumPictures() > PR_OtherColours);
	cAlone.Init();
	iWrong = 0;
	for (ui = 0; ui < cPictures.NumPictures(); ui += 7)
	{
		psPicture = cPictures.Get(ui);
		if ((psPicture->uiProp >= PR_OtherColours) && (psPicture->uiProp < PR_PoliceCarNose))
		{
			continue;	//They're coloured from another's.
		}
		DrawPropGuide(&cAlone, &sCorner, cProps.Get(psPicture->uiProp), psPicture->uiTurn, NULL);
		iWrong += ((sCorner.x != psPicture->sCorner.x) || (sCorner.y != psPicture->sCorner.y)) ? 1 : 0;
		iWrong += ((cAlone.GetWidth() != psPicture->cColours.GetWidth()) || (cAlone.GetHeight() != psPicture->cColours.GetHeight())) ? 1 : 0;
		for (i = 0; (iWrong == 0) && (i < cAlone.GetWidth() * cAlone.GetHeight()); i++)
		{
			iWrong += (cAlone.Get(i % cAlone.GetWidth(), i / cAlone.GetWidth()) != psPicture->cColours.Get(i % cAlone.GetWidth(), i / cAlone.GetWidth())) ? 1 : 0;
		}
	}
	AssertInt(0, iWrong);
	cAlone.Kill();
	cPictures.Kill();
	cProps.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// What has a front has a picture for each of its turns, though its cells
// are the same turned half round.  Without one it shares them.
//
//////////////////////////////////////////////////////////////////////////
static void TestPropSides(void)
{
	CPropTable		cProps;
	CPropPictures	cPictures;
	uint16			uiProp;
	uint8			uiTurn;
	int32			iSided;
	int32			iWrong;

	cProps.Init();
	cPictures.Init(&cProps, NULL);
	AssertTrue(IsSided(PR_ControlCabinet));
	AssertTrue(IsSided(PR_BunkBed));
	AssertFalse(IsSided(PR_GasBottle));
	AssertFalse(IsSided(PR_Tree));
	AssertTrue(cPictures.Find(PR_GasBottle, CS_North) == cPictures.Find(PR_GasBottle, CS_South));

	iSided = 0;
	iWrong = 0;
	for (uiProp = 0; uiProp < PR_Max; uiProp++)
	{
		if (IsSided(uiProp))
		{
			iSided++;
			for (uiTurn = 0; uiTurn < PATTERN_TURNS; uiTurn++)
			{
				iWrong += (cPictures.Get(cPictures.Find(uiProp, uiTurn))->uiTurn == uiTurn) ? 0 : 1;
			}
		}
	}
	AssertTrue(iSided > 100);
	AssertInt(0, iWrong);
	cPictures.Kill();
	cProps.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestPropPictures(void)
{
	CFileUtil	cFileUtil;

	BeginTests();
	ObjectsInit();
	ImageChannelDescriptorInit();
	AssertTrue(cFileUtil.RemoveDir(TEST_PROP_PICTURES));
	AssertTrue(cFileUtil.TouchDir(TEST_PROP_PICTURES _FS_ "Props"));

	TestPropGuides();
	TestPropGuidesTogether();
	TestPropSides();
	TestPropSheets();
	TestPropsDrawn();

	ImageChannelDescriptorKill();
	ObjectsKill(false);
	TestStatistics();
}

