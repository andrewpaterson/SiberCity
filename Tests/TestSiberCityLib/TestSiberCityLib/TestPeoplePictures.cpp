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
#define TEST_PEOPLE				3000


//////////////////////////////////////////////////////////////////////////
//
// Every set colour is told from the others however bright it is, and what
// isn't one is nothing.
//
//////////////////////////////////////////////////////////////////////////
void TestPartPixels(void)
{
	static const uint8	aauiColours[PT_Max][3] = {{2, 1, 0}, {2, 0, 0}, {0, 2, 0}, {0, 2, 2}, {2, 2, 2}, {0, 0, 2}, {2, 0, 2}, {0, 1, 2}, {2, 2, 0}};
	SPartPixel			sPixel;
	uint32				uiPercent;
	uint32				uiHalf;
	int32				i;

	for (i = 0; i < PT_Max; i++)
	{
		for (uiPercent = 16; uiPercent <= 130; uiPercent += 6)
		{
			uiHalf = uiPercent * PERSON_FULL_COLOUR / 200;
			sPixel = GetPartPixel(Set32BitColour(aauiColours[i][0] * uiHalf, aauiColours[i][1] * uiHalf, aauiColours[i][2] * uiHalf, (uint32)255), Set32BitColour((uint32)133, (uint32)133, (uint32)133, (uint32)255));
			AssertInt(i, sPixel.uiTag);
			AssertTrue(abs((int32)sPixel.uiPercent - (int32)uiPercent) <= 2);
			AssertInt(133, sPixel.uiNear);
		}
	}
	sPixel = GetPartPixel(COLOUR_CLEAR, COLOUR_CLEAR);
	AssertInt(PT_Max, sPixel.uiTag);
	sPixel = GetPartPixel(Set32BitColour((uint32)60, (uint32)0, (uint32)120, (uint32)255), COLOUR_BLACK);
	AssertInt(PT_Max, sPixel.uiTag);
}


//////////////////////////////////////////////////////////////////////////
//
// A sheet with one pixel in each frame, at another place in each.
//
//////////////////////////////////////////////////////////////////////////
void DrawPartSheet(CColourPicture* pcDest, EPersonSlot eSlot)
{
	const SPersonSlot*	psSlot;
	int32				iRow;
	int32				iFrame;
	int32				iLeft;
	int32				iTop;

	psSlot = &gasPersonSlots[eSlot];
	pcDest->Init(psSlot->uiFrames * psSlot->uiWidth * 2, psSlot->uiHeight * PB_Max * PERSON_FACES);
	for (iRow = 0; iRow < PB_Max * PERSON_FACES; iRow++)
	{
		for (iFrame = 0; iFrame < psSlot->uiFrames; iFrame++)
		{
			iLeft = iFrame * psSlot->uiWidth + 2 + iFrame % 20;
			iTop = iRow * psSlot->uiHeight + 3 + iRow;
			pcDest->Set(iLeft, iTop, Set32BitColour((uint32)0, (uint32)PERSON_FULL_COLOUR, (uint32)0, (uint32)255));
			pcDest->Set(iLeft + psSlot->uiFrames * psSlot->uiWidth, iTop, Set32BitColour((uint32)(100 + iFrame), (uint32)(100 + iFrame), (uint32)(100 + iFrame), (uint32)255));
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A part is what's on its sheet at its frame, and one whose sheet is missing
// or the wrong size is a plain one and is told of.
//
//////////////////////////////////////////////////////////////////////////
void TestPersonParts(void)
{
	CFileUtil		cFileUtil;
	CPersonParts	cParts;
	CColourPicture	cSheet;
	CColourPicture	cSmall;
	CChars			szFileName;
	SPersonPart*	psPart;
	SPartPixel*		psPixel;
	size			uiParts;
	int32			iSlot;
	int32			iWrong;
	uint8			uiBuild;
	uint8			uiFace;
	uint8			uiFrame;

	uiParts = 0;
	for (iSlot = 0; iSlot < PS_Max; iSlot++)
	{
		uiParts += (size)gasPersonSlots[iSlot].uiStyles * gasPersonSlots[iSlot].uiFrames * PB_Max * PERSON_FACES;
	}
	cParts.Init(NULL);
	AssertString("", cParts.GetProblems());
	AssertSize(uiParts, cParts.NumParts());
	AssertTrue(cParts.Get(PS_Head, WH_Bob, PB_Woman, 1, 0)->uiWidth > 4);
	cParts.Kill();

	AssertTrue(cFileUtil.RemoveDir(TEST_PEOPLE_PICTURES));
	AssertTrue(cFileUtil.TouchDir(TEST_PEOPLE_PICTURES _FS_ "People" _FS_ "Top"));
	DrawPartSheet(&cSheet, PS_Top);
	GetPartFileName(&szFileName, TEST_PEOPLE_PICTURES, PS_Top, WT_Vest);
	AssertTrue(cSheet.Save(szFileName.Text()));
	szFileName.Kill();
	cSmall.Init(20, 20);
	GetPartFileName(&szFileName, TEST_PEOPLE_PICTURES, PS_Top, WT_Blouse);
	AssertTrue(cSmall.Save(szFileName.Text()));
	szFileName.Kill();

	cParts.Init(TEST_PEOPLE_PICTURES);
	AssertSize(uiParts, cParts.NumParts());
	AssertTrue(strstr(cParts.GetProblems(), "blouse.png: isn't the size") != NULL);
	AssertTrue(strstr(cParts.GetProblems(), "coat.png: can't be read") != NULL);
	AssertTrue(strstr(cParts.GetProblems(), "vest.png") == NULL);
	iWrong = 0;
	for (uiBuild = 0; uiBuild < PB_Max; uiBuild++)
	{
		for (uiFace = 0; uiFace < PERSON_FACES; uiFace++)
		{
			for (uiFrame = 0; uiFrame < gasPersonSlots[PS_Top].uiFrames; uiFrame++)
			{
				psPart = cParts.Get(PS_Top, WT_Vest, uiBuild, uiFace, uiFrame);
				psPixel = cParts.GetPixels(psPart);
				iWrong += ((psPart->uiWidth == 1) && (psPart->uiHeight == 1)) ? 0 : 1;
				iWrong += (psPart->iLeft == 2 + uiFrame % 20 - gasPersonSlots[PS_Top].uiLeft) ? 0 : 1;
				iWrong += (psPart->iTop == 3 + uiBuild * PERSON_FACES + uiFace - gasPersonSlots[PS_Top].uiUp) ? 0 : 1;
				iWrong += ((psPixel->uiTag == PT_Cloth) && (psPixel->uiPercent == 100) && (psPixel->uiNear == 100 + uiFrame)) ? 0 : 1;
			}
		}
	}
	AssertInt(0, iWrong);
	cParts.Kill();
	cSmall.Kill();
	cSheet.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Everybody's clothes go together whatever they're dressed for, and are the
// same when they're asked for again.  Nobody who isn't grown is ever without.
//
//////////////////////////////////////////////////////////////////////////
void TestPersonWear(void)
{
	SPersonWear	sWear;
	SPersonWear	sAgain;
	int32		aaiWorn[PS_Max][32];
	uint32		uiPerson;
	int32		iAge;
	int32		iDress;
	int32		iWrong;
	int32		iBare;
	int32		iUnlike;
	int32		i;
	int32		j;

	memset(aaiWorn, 0, sizeof(aaiWorn));
	iWrong = 0;
	iBare = 0;
	iUnlike = 0;
	for (uiPerson = 0; uiPerson < TEST_PEOPLE; uiPerson++)
	{
		iAge = (int32)(uiPerson % AG_Max);
		MakePersonWear(&sWear, uiPerson, (EPersonAge)iAge, (uiPerson & 8) != 0);
		MakePersonWear(&sAgain, uiPerson, (EPersonAge)iAge, (uiPerson & 8) != 0);
		iWrong += (memcmp(&sWear, &sAgain, sizeof(SPersonWear)) == 0) ? 0 : 1;
		iWrong += ((sWear.uiBuild == PB_Child) == (iAge == AG_Child)) ? 0 : 1;
		for (iDress = 0; iDress < PDR_Num; iDress++)
		{
			DressPerson(&sWear, uiPerson, (EPersonAge)iAge, (EPersonDress)iDress);
			iWrong += IsWearRight(&sWear) ? 0 : 1;
			iWrong += (sWear.uiSkin == sAgain.uiSkin) ? 0 : 1;
			iWrong += ((iDress != PDR_Bed) || (sWear.auiStyles[PS_Pack] == WP_Blanket)) ? 0 : 1;
			if ((sWear.auiStyles[PS_Top] == WT_Bare) || (sWear.auiStyles[PS_Middle] == WM_Bare) || (sWear.auiStyles[PS_Middle] == WM_Towel))
			{
				iBare++;
				iWrong += ((iAge == AG_Grown) || (iAge == AG_Old)) ? 0 : 1;
				iWrong += ((iDress == PDR_Wash) || (iDress == PDR_Bare)) ? 0 : 1;
			}
			for (i = 0; i < PS_Max; i++)
			{
				if (sWear.auiStyles[i] != PERSON_NO_PACK)
				{
					aaiWorn[i][sWear.auiStyles[i]]++;
				}
			}
		}
		DressPerson(&sWear, uiPerson, (EPersonAge)iAge, PDR_Street);
		iWrong += (memcmp(&sWear, &sAgain, sizeof(SPersonWear)) == 0) ? 0 : 1;
		MakePersonWear(&sAgain, uiPerson + AG_Max, (EPersonAge)iAge, (uiPerson & 8) != 0);
		iUnlike += (memcmp(&sWear, &sAgain, sizeof(SPersonWear)) == 0) ? 0 : 1;
	}
	AssertInt(0, iWrong);
	AssertTrue(iBare > 0);
	AssertInt(TEST_PEOPLE, iUnlike);

	//Somebody wears each thing there is, but for a baby's sling.
	for (i = 0; i < PS_Max; i++)
	{
		for (j = 0; j < gasPersonSlots[i].uiStyles; j++)
		{
			AssertBool((i != PS_Pack) || (j != WP_BabySling), aaiWorn[i][j] > 0);
		}
	}

	//A top that's half of something can't be worn with another's other half.
	MakePersonWear(&sWear, 5, AG_Grown, false);
	sWear.auiStyles[PS_Top] = WT_Coat;
	sWear.auiStyles[PS_Middle] = WM_Coat;
	AssertTrue(IsWearRight(&sWear));
	sWear.auiStyles[PS_Middle] = WM_Robe;
	AssertFalse(IsWearRight(&sWear));
	sWear.auiStyles[PS_Middle] = WM_Shorts;
	AssertFalse(IsWearRight(&sWear));
	sWear.auiStyles[PS_Top] = WT_Vest;
	AssertTrue(IsWearRight(&sWear));

	//Shins are bare under shorts and trousers' own colour under those.
	AssertInt((int32)GetWearColour(&sWear, PS_Head, PT_Skin), (int32)GetWearColour(&sWear, PS_Legs, PT_Shin));
	sWear.auiStyles[PS_Middle] = WM_CargoTrousers;
	AssertInt((int32)GetWearColour(&sWear, PS_Middle, PT_Cloth), (int32)GetWearColour(&sWear, PS_Legs, PT_Shin));
}


//////////////////////////////////////////////////////////////////////////
//
// Every pose has a picture, facing south is facing east mirrored, and each
// pixel is somewhere near the person's feet.
//
//////////////////////////////////////////////////////////////////////////
void TestPersonPoses(void)
{
	CPeoplePictures	cPeople;
	SPersonWear		sWear;
	SPersonPicture*	psEast;
	SPersonPicture*	psSouth;
	int32			iPose;
	int32			iWrong;
	int32			x;
	int32			y;
	uint32			uiFrame;

	cPeople.Init(NULL);
	AssertString("", cPeople.GetProblems());
	iWrong = 0;
	for (iPose = 0; iPose < PO_Max; iPose++)
	{
		MakePersonWear(&sWear, (uint32)iPose, (EPersonAge)(iPose % AG_Max), (iPose & 4) != 0);
		for (uiFrame = 0; uiFrame < PERSON_FRAMES + 1; uiFrame++)
		{
			cPeople.Restart();
			psEast = cPeople.Draw(&sWear, (EPersonPose)iPose, CS_East, uiFrame);
			psSouth = cPeople.Draw(&sWear, (EPersonPose)iPose, CS_South, uiFrame);
			AssertTrue(psEast != psSouth);
			AssertTrue(psEast->cColours.NumDrawn() > 200);
			for (y = 0; y < PERSON_PICTURE_HEIGHT; y++)
			{
				for (x = 0; x < PERSON_PICTURE_WIDTH; x++)
				{
					iWrong += (psEast->cColours.Get(x, y) == psSouth->cColours.Get(PERSON_PICTURE_WIDTH - 1 - x, y)) ? 0 : 1;
					iWrong += ((psEast->cColours.Get(x, y) != COLOUR_CLEAR) == (psEast->cDepths.Get(x, y) != 0)) ? 0 : 1;
					iWrong += ((psEast->cDepths.Get(x, y) == 0) || (abs((int32)psEast->cDepths.Get(x, y) - PERSON_DEPTH_MIDDLE) < 6 * DEPTH_UNITS)) ? 0 : 1;
				}
			}
		}
	}
	AssertInt(0, iWrong);

	//More than there can be at once are drawn over the last.
	cPeople.Restart();
	for (uiFrame = 0; uiFrame < PEOPLE_PICTURES_MOST - 1; uiFrame++)
	{
		psEast = cPeople.Draw(&sWear, PO_Standing, CS_East, 0);
	}
	psEast = cPeople.Draw(&sWear, PO_Standing, CS_East, 0);
	psSouth = cPeople.Draw(&sWear, PO_Standing, CS_South, 0);
	AssertTrue(psEast == psSouth);
	cPeople.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Without its sheet there's nothing of any thing.  With it each is where someone's feet would be, and someone who carries
// one is drawn with it in front of them, or behind them if it's their back that's seen.
//
//////////////////////////////////////////////////////////////////////////
void TestPersonThings(void)
{
	CFileUtil		cFileUtil;
	CPeoplePictures	cPeople;
	CColourPicture	cSheet;
	SPersonWear		sWear;
	SPersonPicture*	psWithout;
	SPersonPicture*	psWith;
	int32			aiMore[2];
	int32			iSide;
	int32			x;
	int32			y;

	cPeople.Init(NULL);
	AssertString("", cPeople.GetThingProblems());
	AssertInt(0, (int32)cPeople.DrawThing(TH_Meal, CS_East)->cColours.NumDrawn());
	cPeople.Kill();

	//Only the meal has anything, 10 by 6 pixels.
	cSheet.Init(THING_WIDTH * TH_Max * 2, THING_HEIGHT * PERSON_FACES);
	cSheet.Fill(COLOUR_CLEAR);
	for (iSide = 0; iSide < PERSON_FACES; iSide++)
	{
		for (y = -3; y < 3; y++)
		{
			for (x = -5; x < 5; x++)
			{
				cSheet.Set(TH_Meal * THING_WIDTH + THING_X + x, iSide * THING_HEIGHT + THING_Y + y, 0xff10e0f0);
				cSheet.Set((TH_Max + TH_Meal) * THING_WIDTH + THING_X + x, iSide * THING_HEIGHT + THING_Y + y, 0xff808080);
			}
		}
	}
	AssertTrue(cFileUtil.RemoveDir(TEST_PEOPLE_PICTURES));
	AssertTrue(cFileUtil.TouchDir(TEST_PEOPLE_PICTURES _FS_ "People"));
	AssertTrue(cSheet.Save(TEST_PEOPLE_PICTURES _FS_ "People" _FS_ "Things.png"));
	cSheet.Kill();

	cPeople.Init(TEST_PEOPLE_PICTURES);
	AssertString("", cPeople.GetThingProblems());
	AssertInt(0, (int32)cPeople.DrawThing(TH_Sack, CS_East)->cColours.NumDrawn());
	psWith = cPeople.DrawThing(TH_Meal, CS_South);
	AssertInt(60 + 32, (int32)psWith->cColours.NumDrawn());	//With its outline.
	AssertInt((int32)0xff10e0f0, (int32)psWith->cColours.Get(PERSON_FEET_X, PERSON_FEET_Y));
	AssertInt(PERSON_DEPTH_MIDDLE, psWith->cDepths.Get(PERSON_FEET_X, PERSON_FEET_Y));

	MakePersonWear(&sWear, 11, AG_Grown, false);
	sWear.auiStyles[PS_Pack] = PERSON_NO_PACK;
	for (iSide = 0; iSide < 2; iSide++)
	{
		cPeople.Restart();
		psWithout = cPeople.Draw(&sWear, PO_StandingForward, (iSide == 0) ? CS_East : CS_West, 0);
		psWith = cPeople.Draw(&sWear, PO_StandingForward, (iSide == 0) ? CS_East : CS_West, 0, TH_Meal);
		aiMore[iSide] = 0;
		for (y = 0; y < PERSON_PICTURE_HEIGHT; y++)
		{
			for (x = 0; x < PERSON_PICTURE_WIDTH; x++)
			{
				aiMore[iSide] += (psWith->cColours.Get(x, y) == (ARGB32)0xff10e0f0) ? 1 : 0;
				aiMore[iSide] -= (psWithout->cColours.Get(x, y) == (ARGB32)0xff10e0f0) ? 1 : 0;
			}
		}
	}
	AssertInt(60, aiMore[0]);
	AssertTrue(aiMore[1] < 50);
	cPeople.Kill();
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

	TestPartPixels();
	TestPersonParts();
	TestPersonWear();
	TestPersonPoses();
	TestPersonThings();

	ImageChannelDescriptorKill();
	ObjectsKill(false);
	TestStatistics();
}

