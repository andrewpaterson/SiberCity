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
#include "BaseLib/StringHelper.h"
#include "SiberCityLib/PeoplePictures.h"
#include "SiberCityLib/PersonClothes.h"
#include "StandardLib/Objects.h"
#include "SupportLib/ImageChannel.h"
#include "TestLib/Assert.h"
#include "TestCityHelpers.h"
#include "SiberCityLib/GangNames.h"


#define TEST_PEOPLE_PICTURES	"Output" _FS_ "People"
#define TEST_PEOPLE				3000
#define TEST_WARDROBES			600
#define TEST_WATER				22		//Rows over their feet.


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
// Everything of a gang's jacket that's its colour is another gang's in another's, and nothing else is.
//
//////////////////////////////////////////////////////////////////////////
void TestGangJackets(CPeoplePictures* pcPictures)
{
	SPersonWear			sWear;
	SPersonPicture*		psPicture;
	ARGB32				asFirst[PERSON_PICTURE_WIDTH * PERSON_PICTURE_HEIGHT];
	ARGB32				sColour;
	uint8				uiFacing;
	uint8				uiGang;
	int32				iSame;
	int32				iOther;
	int32				iWoman;
	int32				i;

	pcPictures->Restart();
	for (iWoman = 0; iWoman < 2; iWoman++)
	{
		MakePersonWear(&sWear, 5, AG_Grown, iWoman == 1);
		DressPerson(&sWear, 5, AG_Grown, PDR_Gang);
		AssertInt(WT_GangJacket, sWear.auiStyles[PS_Top]);
		AssertTrue((sWear.auiCloths[PS_Top] >= PERSON_CLOTH_GANGS) && (sWear.auiCloths[PS_Top] < PERSON_CLOTH_GANGS + GANG_NAMES));
		for (uiFacing = 0; uiFacing < CS_Max; uiFacing++)
		{
			//Every second one has the same jacket.
			for (uiGang = 0; uiGang < GANG_NAMES; uiGang += 2)
			{
				sWear.auiCloths[PS_Top] = (uint8)(PERSON_CLOTH_GANGS + uiGang);
				MatchCloths(&sWear);
				psPicture = pcPictures->Draw(&sWear, PO_Standing, uiFacing, 0);
				iSame = 0;
				iOther = 0;
				for (i = 0; i < PERSON_PICTURE_WIDTH * PERSON_PICTURE_HEIGHT; i++)
				{
					sColour = psPicture->cColours.Get(i % PERSON_PICTURE_WIDTH, i / PERSON_PICTURE_WIDTH);
					asFirst[i] = (uiGang == 0) ? sColour : asFirst[i];
					iSame += ((sColour != COLOUR_CLEAR) && (sColour == asFirst[i])) ? 1 : 0;
					iOther += (sColour != asFirst[i]) ? 1 : 0;
				}
				if (uiGang == 0)
				{
					continue;
				}
				AssertTrue(iOther >= 40);
				AssertTrue(iSame > iOther);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether two pictures have the same colours all over.
//
//////////////////////////////////////////////////////////////////////////
static bool IsSamePerson(SPersonPicture* psPicture, SPersonPicture* psOther)
{
	int32	x;
	int32	y;

	for (y = 0; y < PERSON_PICTURE_HEIGHT; y++)
	{
		for (x = 0; x < PERSON_PICTURE_WIDTH; x++)
		{
			if (psPicture->cColours.Get(x, y) != psOther->cColours.Get(x, y))
			{
				return false;
			}
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Everybody who's painted is drawn otherwise 30 degrees to either side, however they walk, carry or run.  Whoever has their hands in their
// pockets or dawdles is as they are with their arms down there, and there's nothing between for what isn't painted.
//
//////////////////////////////////////////////////////////////////////////
void TestPeopleTurned(CPeoplePictures* pcPictures)
{
	static const EPersonPose	aePoses[] = {PO_Standing, PO_StandingForward, PO_Walking, PO_WalkingForward, PO_WalkingInPockets, PO_Dawdling, PO_DawdlingInPockets, PO_Running, PO_RunningForward, PO_WalkingBowed};
	SPersonWear			sWear;
	SPersonPicture*		apsPictures[3];
	SPersonPicture*		psDown;
	uint32				uiWho;
	size				uiPose;
	uint8				uiFacing;
	int32				iTwist;

	pcPictures->Restart();
	for (uiWho = 0; uiWho < 12; uiWho++)
	{
		MakePersonWear(&sWear, uiWho * 7919, (uiWho % 4 == 0) ? AG_Child : AG_Grown, (uiWho & 1) != 0);
		for (uiPose = 0; uiPose < sizeof(aePoses) / sizeof(EPersonPose); uiPose++)
		{
			for (uiFacing = 0; uiFacing < CS_Max; uiFacing++)
			{
				pcPictures->Restart();
				for (iTwist = -1; iTwist <= 1; iTwist++)
				{
					apsPictures[iTwist + 1] = pcPictures->Draw(&sWear, aePoses[uiPose], uiFacing, 3, TH_None, iTwist);
				}
				AssertBool(aePoses[uiPose] == PO_WalkingBowed, IsSamePerson(apsPictures[0], apsPictures[1]));
				AssertBool(aePoses[uiPose] == PO_WalkingBowed, IsSamePerson(apsPictures[2], apsPictures[1]));
				AssertBool(aePoses[uiPose] == PO_WalkingBowed, IsSamePerson(apsPictures[0], apsPictures[2]));
				if (aePoses[uiPose] == PO_WalkingInPockets)
				{
					psDown = pcPictures->Draw(&sWear, PO_Dawdling, uiFacing, 3, TH_None, 1);
					AssertTrue(IsSamePerson(apsPictures[2], psDown));
				}
			}
		}
	}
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
	int32		iTight;
	int32		iUnlike;
	int32		iTied;			//Men with their hair tied.
	int32		i;
	int32		j;

	memset(aaiWorn, 0, sizeof(aaiWorn));
	iWrong = 0;
	iBare = 0;
	iTight = 0;
	iUnlike = 0;
	iTied = 0;
	for (uiPerson = 0; uiPerson < TEST_PEOPLE; uiPerson++)
	{
		iAge = (int32)(uiPerson % AG_Max);
		MakePersonWear(&sWear, uiPerson, (EPersonAge)iAge, (uiPerson & 8) != 0);
		MakePersonWear(&sAgain, uiPerson, (EPersonAge)iAge, (uiPerson & 8) != 0);
		iWrong += (memcmp(&sWear, &sAgain, sizeof(SPersonWear)) == 0) ? 0 : 1;
		iWrong += ((sWear.uiBuild == PB_Child) == (iAge == AG_Child)) ? 0 : 1;
		iWrong += ((sWear.uiHair == PERSON_HAIR_GREY) ? (iAge == AG_Old) : ((iAge != AG_Old) || (sWear.uiBuild == PB_Man))) ? 0 : 1;
		iTied += (((uiPerson & 8) == 0) && (sWear.uiOwnHair == WH_TiedHair)) ? 1 : 0;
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
			if ((sWear.auiStyles[PS_Top] == WT_TightSuit) || (sWear.auiStyles[PS_Top] == WT_MeshTop) || (sWear.auiStyles[PS_Top] == WT_GangJacket) || (sWear.auiStyles[PS_Middle] == WM_TightTrousers) || (sWear.auiStyles[PS_Middle] == WM_MeshLeggings))
			{
				iTight++;
				iWrong += (iAge == AG_Grown) ? 0 : 1;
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
	AssertTrue(iTight > 0);
	AssertTrue((iTied > TEST_PEOPLE / 12) && (iTied < TEST_PEOPLE / 6));
	AssertInt(TEST_PEOPLE, iUnlike);

	//Somebody wears each thing there is, but for a baby's sling.
	for (i = 0; i < PS_Max; i++)
	{
		for (j = 0; j < gasPersonSlots[i].uiStyles; j++)
		{
			AssertBool((i != PS_Pack) || (j != WP_BabySling), aaiWorn[i][j] > 0);
		}
	}

	//A prison's clothes are the same for everybody in it, and a warder's cap is of the same cloth.
	for (uiPerson = 0; uiPerson < 40; uiPerson++)
	{
		MakePersonWear(&sWear, uiPerson, AG_Grown, (uiPerson & 1) != 0);
		DressPerson(&sWear, uiPerson, AG_Grown, PDR_Prisoner);
		AssertInt(WT_PrisonOveralls, sWear.auiStyles[PS_Top]);
		AssertInt(PERSON_CLOTH_PRISONER, sWear.auiCloths[PS_Top]);
		AssertInt(PERSON_CLOTH_PRISONER, sWear.auiCloths[PS_Middle]);
		DressPerson(&sWear, uiPerson, AG_Grown, PDR_Warder);
		AssertInt(WT_WarderUniform, sWear.auiStyles[PS_Top]);
		AssertInt(WH_PeakedCap, sWear.auiStyles[PS_Head]);
		AssertInt(PERSON_CLOTH_WARDER, sWear.auiCloths[PS_Top]);
		AssertInt(PERSON_CLOTH_WARDER, sWear.auiCloths[PS_Head]);
	}

	//Enforcers all look the same, and it can't be told who's in the armour, which is only painted once.
	for (uiPerson = 0; uiPerson < 40; uiPerson++)
	{
		MakePersonWear(&sWear, uiPerson, AG_Grown, (uiPerson & 1) != 0);
		DressPerson(&sWear, uiPerson, AG_Grown, PDR_Enforcer);
		AssertInt(WT_EnforcerArmour, sWear.auiStyles[PS_Top]);
		AssertInt(WM_EnforcerArmour, sWear.auiStyles[PS_Middle]);
		AssertInt(WH_EnforcerHelmet, sWear.auiStyles[PS_Head]);
		AssertInt(PERSON_NO_PACK, sWear.auiStyles[PS_Pack]);
		AssertTrue(IsWearRight(&sWear));
		DressPerson(&sWear, uiPerson, AG_Grown, PDR_Police);
		AssertInt(WT_Armour, sWear.auiStyles[PS_Top]);
	}

	//A street medic's jacket is red, with the trousers that were painted for it, and whoever's in mourning is in black all over, a child as well.
	for (uiPerson = 0; uiPerson < 40; uiPerson++)
	{
		MakePersonWear(&sWear, uiPerson, AG_Grown, (uiPerson & 1) != 0);
		DressPerson(&sWear, uiPerson, AG_Grown, PDR_StreetMedic);
		AssertInt(WT_MedicJacket, sWear.auiStyles[PS_Top]);
		AssertInt(PERSON_CLOTH_STREET_MEDIC, sWear.auiCloths[PS_Top]);
		AssertInt(PERSON_CLOTH_STREET_MEDIC, sWear.auiCloths[PS_Middle]);
		AssertInt((sWear.uiBuild == PB_Woman) ? WM_SlimTrousers : WM_WorkTrousers, sWear.auiStyles[PS_Middle]);
		AssertInt(WL_HeavyBoots, sWear.auiStyles[PS_Legs]);
		AssertTrue(IsWearRight(&sWear));
		DressPerson(&sWear, uiPerson, AG_Grown, PDR_Mourning);
		AssertInt(PERSON_CLOTH_MOURNING, sWear.auiCloths[PS_Top]);
		AssertInt(PERSON_CLOTH_MOURNING, sWear.auiCloths[PS_Middle]);
		AssertInt(PERSON_CLOTH_MOURNING, sWear.auiCloths[PS_Head]);
		MakePersonWear(&sWear, uiPerson, AG_Child, (uiPerson & 1) != 0);
		DressPerson(&sWear, uiPerson, AG_Child, PDR_Mourning);
		AssertInt(PERSON_CLOTH_MOURNING, sWear.auiCloths[PS_Top]);
		AssertInt(PERSON_CLOTH_MOURNING, sWear.auiCloths[PS_Middle]);
		AssertTrue(IsWearRight(&sWear));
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
// What someone's seen in is what they have on of their own, all of it goes together, and a wardrobe without half of every
// outfit keeps the rest of it.
//
//////////////////////////////////////////////////////////////////////////
void TestWardrobes(void)
{
	Ptr<CItemStore>	pItems;
	SPersonWear		sWear;
	SPlace			sNowhere;
	EPersonAge		eAge;
	EPersonSlot		eSlot;
	uint32			uiPerson;
	uint32			uiWardrobe;
	uint32			uiWorn;
	uint32			uiItem;
	uint32			uiNext;
	int32			iDress;
	int32			iWorn;
	int32			iArmour;
	int32			iWrong;
	bool			bHalf;

	sNowhere.Init(0, 0);
	pItems = OPMalloc<CItemStore>(4, 4, 4);
	iWorn = 0;
	iArmour = 0;
	iWrong = 0;
	for (uiPerson = 0; uiPerson < TEST_WARDROBES; uiPerson++)
	{
		eAge = (EPersonAge)(uiPerson % AG_Max);
		bHalf = uiPerson % 5 == 0;
		MakePersonWear(&sWear, uiPerson, eAge, (uiPerson & 8) != 0);
		uiWardrobe = pItems->AddHolder(sNowhere, 1, CLOTHES_ROOM);
		uiWorn = pItems->AddHolder(sNowhere, 2, PS_Max);
		FillWardrobe(&pItems, uiWardrobe, &sWear, uiPerson, eAge, PDR_Police);
		for (uiItem = pItems->GetFirstHeld(uiWardrobe); bHalf && (uiItem != ITEM_NONE); uiItem = uiNext)
		{
			uiNext = pItems->GetNext(uiItem);
			if (GetClothesSlot(pItems->GetKind(uiItem)) == PS_Middle)
			{
				pItems->Remove(uiItem);
			}
		}
		for (iDress = PDR_Street; iDress <= PDR_Home; iDress++)
		{
			DressFromWardrobe(&pItems, uiWardrobe, uiWorn, &sWear, uiPerson, eAge, (uint8)iDress, uiPerson * 7919u + (uint32)iDress);
			for (uiItem = pItems->GetFirstHeld(uiWorn); uiItem != ITEM_NONE; uiItem = pItems->GetNext(uiItem))
			{
				eSlot = GetClothesSlot(pItems->GetKind(uiItem));
				iWrong += (bHalf || (sWear.auiStyles[eSlot] != GetClothesStyle(pItems->GetKind(uiItem)))) ? 1 : 0;
				iWorn++;
			}
			iWrong += IsWearRight(&sWear) ? 0 : 1;
			if (sWear.auiStyles[PS_Top] == WT_Armour)
			{
				iArmour++;
				iWrong += (sWear.auiCloths[PS_Head] == sWear.auiCloths[PS_Top]) ? 0 : 1;
			}
		}
	}
	AssertInt(0, iWrong);
	AssertTrue(iWorn > TEST_WARDROBES * 3);
	AssertTrue(iArmour > 0);
	pItems = NULL;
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
					iWrong += ((psEast->cDepths.Get(x, y) == 0) || (abs((int32)psEast->cDepths.Get(x, y) - MOVER_DEPTH_MIDDLE) < 6 * DEPTH_UNITS)) ? 0 : 1;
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
// Only the pistol has one, 12 by 10 pixels, 20 to the right of the hand that has it.  It's in front of whoever fires it towards us.
//
//////////////////////////////////////////////////////////////////////////
static void MakeTestFlashes(CColourPicture* pcSheet)
{
	int32	iFace;
	int32	x;
	int32	y;

	pcSheet->Init(FLASH_WIDTH * (TH_Max - TH_Weapons) * 2, FLASH_HEIGHT * WEAPON_FACES);
	pcSheet->Fill(COLOUR_CLEAR);
	for (iFace = 0; iFace < WEAPON_FACES; iFace++)
	{
		for (y = 0; y < 10; y++)
		{
			for (x = 0; x < 12; x++)
			{
				pcSheet->Set(FLASH_X + 20 + x, iFace * FLASH_HEIGHT + FLASH_Y + y, 0xff20f0ff);
				pcSheet->Set((TH_Max - TH_Weapons) * FLASH_WIDTH + FLASH_X + 20 + x, iFace * FLASH_HEIGHT + FLASH_Y + y, (iFace == 0) ? 0xffff8080 : 0xff808080);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// It's by the hand that has the gun, whichever way they face, and a knife has none.  No more are drawn than there can be, until the next time.
//
//////////////////////////////////////////////////////////////////////////
static void CheckFlash(CPeoplePictures* pcPeople, const SPersonWear* psWear)
{
	SPersonPicture*	psWho;
	SFlashPicture*	psFlash;
	int32			i;

	pcPeople->Restart();
	psWho = pcPeople->Draw(psWear, PO_StandingAiming, CS_East, 0, TH_Pistol);
	psFlash = pcPeople->DrawFlash(psWho, TH_Pistol);
	AssertTrue(psFlash != NULL);
	AssertInt(120, (int32)psFlash->cColours.NumDrawn());
	AssertTrue(psFlash->cColours.Get(FLASH_X + 20, FLASH_Y) != COLOUR_CLEAR);
	AssertInt(psWho->sHands.iX, psFlash->sCorner.x + FLASH_X);
	AssertInt(psWho->sHands.iY, psFlash->sCorner.y + FLASH_Y);
	AssertTrue(pcPeople->DrawFlash(psWho, TH_Knife) == NULL);

	psWho = pcPeople->Draw(psWear, PO_StandingAiming, CS_South, 0, TH_Pistol);
	psFlash = pcPeople->DrawFlash(psWho, TH_Pistol);
	AssertInt(120, (int32)psFlash->cColours.NumDrawn());
	AssertInt(-1 - psWho->sHands.iX - 20, psFlash->sCorner.x + FLASH_WIDTH - 1 - FLASH_X - 20);		//In a mirror.
	AssertTrue(psFlash->cColours.Get(FLASH_WIDTH - 1 - FLASH_X - 20, FLASH_Y) != COLOUR_CLEAR);
	for (i = 2; i < FLASHES_MOST; i++)
	{
		AssertTrue(pcPeople->DrawFlash(psWho, TH_Pistol) != NULL);
	}
	AssertTrue(pcPeople->DrawFlash(psWho, TH_Pistol) == NULL);
	pcPeople->Restart();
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
	cSheet.Init(THING_WIDTH * TH_Weapons * 2, THING_HEIGHT * PERSON_FACES);
	cSheet.Fill(COLOUR_CLEAR);
	for (iSide = 0; iSide < PERSON_FACES; iSide++)
	{
		for (y = -3; y < 3; y++)
		{
			for (x = -5; x < 5; x++)
			{
				cSheet.Set(TH_Meal * THING_WIDTH + THING_X + x, iSide * THING_HEIGHT + THING_Y + y, 0xff10e0f0);
				cSheet.Set((TH_Weapons + TH_Meal) * THING_WIDTH + THING_X + x, iSide * THING_HEIGHT + THING_Y + y, 0xff808080);
			}
		}
	}
	AssertTrue(cFileUtil.RemoveDir(TEST_PEOPLE_PICTURES));
	AssertTrue(cFileUtil.TouchDir(TEST_PEOPLE_PICTURES _FS_ "People"));
	AssertTrue(cSheet.Save(TEST_PEOPLE_PICTURES _FS_ "People" _FS_ "Things.png"));
	cSheet.Kill();
	cSheet.Init(WEAPON_WIDTH * (TH_Max - TH_Weapons) * 2, WEAPON_HEIGHT * WEAPON_FACES);
	cSheet.Fill(COLOUR_CLEAR);
	AssertTrue(cSheet.Save(TEST_PEOPLE_PICTURES _FS_ "People" _FS_ "Weapons.png"));
	cSheet.Kill();
	MakeTestFlashes(&cSheet);
	AssertTrue(cSheet.Save(TEST_PEOPLE_PICTURES _FS_ "People" _FS_ "Flashes.png"));
	cSheet.Kill();

	cPeople.Init(TEST_PEOPLE_PICTURES);
	AssertString("", cPeople.GetThingProblems());
	AssertInt(0, (int32)cPeople.DrawThing(TH_Sack, CS_East)->cColours.NumDrawn());
	psWith = cPeople.DrawThing(TH_Meal, CS_South);
	AssertInt(60 + 32, (int32)psWith->cColours.NumDrawn());	//With its outline.
	AssertInt((int32)0xff10e0f0, (int32)psWith->cColours.Get(PERSON_FEET_X, PERSON_FEET_Y));
	AssertInt(MOVER_DEPTH_MIDDLE, psWith->cDepths.Get(PERSON_FEET_X, PERSON_FEET_Y));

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
	CheckFlash(&cPeople, &sWear);
	cPeople.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// One pixel in each frame, at its joint: legs in their own colour, a top of skin, a head of hair and a pack.  The first of them has uiRed.
//
//////////////////////////////////////////////////////////////////////////
void DrawPaintingSheet(CColourPicture* pcDest, SInt32Vec2 sSize, int32 iFaces, uint32 uiRed)
{
	static const uint32		auiWhose[PP_Max] = {0, 128, 0, 255};
	const SPaintingCell*	psCell;
	int32					iPart;
	int32					iFace;
	int32					iFrame;
	int32					iTop;
	int32					iX;
	int32					iY;

	pcDest->Init(sSize.x, sSize.y);
	iTop = 0;
	for (iPart = 0; iPart < PP_Max; iPart++)
	{
		psCell = &gasPaintingCells[iPart];
		for (iFace = 0; iFace < iFaces; iFace++)
		{
			for (iFrame = 0; iFrame < psCell->uiFrames; iFrame++)
			{
				iX = iFrame * psCell->uiWidth + psCell->uiLeft;
				iY = iTop + psCell->uiUp;
				pcDest->Set(iX, iY, Set32BitColour(uiRed + (uint32)iPart, (uint32)20, (uint32)30, (uint32)255));
				pcDest->Set(iX + sSize.x / 2, iY, Set32BitColour((uint32)(PERSON_NEAR_MIDDLE + iPart), auiWhose[iPart], (uint32)100, (uint32)255));
			}
			iTop += psCell->uiHeight;
		}
	}
	AssertInt(GetPaintingSheetSize(iFaces).y, iTop);
}


//////////////////////////////////////////////////////////////////////////
//
// What each painting's worn as is something there is, and whoever's worn whole is painted whole.  One that's only a pack has
// nothing else, and nor has one that's only a head.
//
//////////////////////////////////////////////////////////////////////////
void TestPaintingTables(void)
{
	const SPersonPainting*	psPainting;
	int32					iWrong;
	int32					iPose;
	uint8					ui;
	uint8					uiStyle;
	bool					bPart;
	bool					bBare;

	iWrong = 0;
	for (ui = 0; ui < PERSON_PAINTINGS; ui++)
	{
		psPainting = &gasPersonPaintings[ui];
		bPart = ((psPainting->uiPacks != 0) != (psPainting->uiHeads != 0)) && (psPainting->uiTops == 0);
		iWrong += (psPainting->bGrey && (psPainting->uiHeads == 0)) ? 1 : 0;
		iWrong += (psPainting->uiHeads < PAINTING_BIT(WH_Max)) ? 0 : 1;
		iWrong += (psPainting->uiCloth <= PERSON_CLOTHS) ? 0 : 1;
		iWrong += (((psPainting->uiTops == 0) == bPart) && (psPainting->uiTops < PAINTING_BIT(WT_Max))) ? 0 : 1;
		iWrong += (((psPainting->uiMiddles == 0) == bPart) && (psPainting->uiMiddles < PAINTING_BIT(WM_Max))) ? 0 : 1;
		iWrong += (((psPainting->uiLegs == 0) == bPart) && (psPainting->uiLegs < PAINTING_BIT(WL_Max))) ? 0 : 1;
		iWrong += (psPainting->uiPacks < PAINTING_BIT(WP_Max)) ? 0 : 1;
		for (uiStyle = 0; uiStyle < WT_Max - WT_Coat; uiStyle++)
		{
			iWrong += (((psPainting->uiTops >> (WT_Coat + uiStyle)) & 1) == ((psPainting->uiMiddles >> (WM_Coat + uiStyle)) & 1)) ? 0 : 1;
		}
		//No child's painted with nothing on, nor in a towel, and nobody's in only half of it.
		bBare = (psPainting->uiTops & PAINTING_BIT(WT_Bare)) != 0;
		iWrong += (bBare && (psPainting->uiBuild == PB_Child)) ? 1 : 0;
		iWrong += (bBare == ((psPainting->uiMiddles & (PAINTING_BIT(WM_Bare) | PAINTING_BIT(WM_Towel))) != 0)) ? 0 : 1;
	}
	for (iPose = 0; iPose < PO_Max; iPose++)
	{
		iWrong += (gasPaintingPoses[iPose].uiLegs + gasPaintingPoses[iPose].uiLegFrames <= PAINTING_FRAMES) ? 0 : 1;
		iWrong += (gasPaintingPoses[iPose].uiArms + gasPaintingPoses[iPose].uiArmFrames <= PAINTING_FRAMES) ? 0 : 1;
		iWrong += (gasPaintingPoses[iPose].uiLegFrames == gasPersonPoses[iPose].uiLegFrames) ? 0 : 1;
	}
	AssertInt(0, iWrong);
}


//////////////////////////////////////////////////////////////////////////
//
// Which of the paintings there is by a name.
//
//////////////////////////////////////////////////////////////////////////
static uint8 FindPaintingNamed(const char* szName)
{
	uint8	ui;

	for (ui = 0; ui < PERSON_PAINTINGS; ui++)
	{
		if (StringCompare(gasPersonPaintings[ui].szName, szName) == 0)
		{
			return ui;
		}
	}
	return PAINTING_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// A sheet as the one of the painting that has a name, and which that is.
//
//////////////////////////////////////////////////////////////////////////
static uint8 SavePaintingNamed(CColourPicture* pcSheet, const char* szName)
{
	CChars	szFileName;
	uint8	uiPainting;

	uiPainting = FindPaintingNamed(szName);
	AssertTrue(uiPainting != PAINTING_NONE);
	if (uiPainting != PAINTING_NONE)
	{
		GetPaintingFileName(&szFileName, TEST_PEOPLE_PICTURES, uiPainting);
		AssertTrue(pcSheet->Save(szFileName.Text()));
		szFileName.Kill();
	}
	return uiPainting;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool IsAnyPaintedAs(const SPersonWear* psWear, EPersonSlot eSlot)
{
	uint8	ui;

	for (ui = 0; ui < PERSON_PAINTINGS; ui++)
	{
		if (IsPaintedAs(ui, psWear, eSlot))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever's dressed for anything has all they wear painted, and what's on their back.  Only the grown wear nothing.
//
//////////////////////////////////////////////////////////////////////////
void TestEveryonePainted(void)
{
	SPersonWear	sWear;
	uint32		uiPerson;
	int32		iDress;
	int32		iNot;

	iNot = 0;
	for (uiPerson = 0; uiPerson < TEST_PEOPLE; uiPerson++)
	{
		MakePersonWear(&sWear, uiPerson, (EPersonAge)(uiPerson % AG_Max), (uiPerson & 8) != 0);
		for (iDress = 0; iDress < PDR_Num; iDress++)
		{
			if ((iDress == PDR_Bare) && ((uiPerson % AG_Max == AG_Child) || (uiPerson % AG_Max == AG_Teen)))
			{
				continue;
			}
			DressPerson(&sWear, uiPerson, (EPersonAge)(uiPerson % AG_Max), (EPersonDress)iDress);
			iNot += (IsAnyPaintedAs(&sWear, PS_Top) && IsAnyPaintedAs(&sWear, PS_Middle) && IsAnyPaintedAs(&sWear, PS_Head)) ? 0 : 1;
			iNot += ((sWear.auiStyles[PS_Pack] == PERSON_NO_PACK) || IsAnyPaintedAs(&sWear, PS_Pack)) ? 0 : 1;
		}
	}
	AssertInt(0, iNot);
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever has on only what's painted is put together from paintings, in their own skin and hair, and nobody else is.  A
// head that's only worn with its own top is never worn with another.
//
//////////////////////////////////////////////////////////////////////////
void TestPersonPaintings(void)
{
	CFileUtil			cFileUtil;
	CPersonPaintings	cPaintings;
	CPeoplePictures		cPeople;
	CColourPicture		cSheet;
	SPersonWear			sWear;
	SPaintedWear		sPainted;
	SPersonPicture*		psEast;
	SPersonPicture*		psSouth;
	SPersonJoint		sHips;
	SPersonJoint		sHead;
	const SPersonPose*	psPose;
	uint8				uiPunk;
	uint8				uiGuard;
	uint8				uiMedic;
	uint8				uiHead;
	uint8				uiCloth;
	uint8				uiIndoors;
	uint8				uiOutdoors;
	uint8				uiSuit;
	uint8				uiMesh;
	uint8				uiTowel;
	uint8				uiBare;
	uint8				uiOldHead;
	uint8				uiYoungHead;
	uint32				uiFrame;
	int32				iWrong;
	int32				iPose;

	MakePersonWear(&sWear, 3, AG_Grown, false);
	sWear.auiStyles[PS_Top] = WT_Vest;
	sWear.auiStyles[PS_Middle] = WM_CargoTrousers;
	sWear.auiStyles[PS_Legs] = WL_StrappedBoots;
	sWear.auiStyles[PS_Head] = WH_Mohawk;
	sWear.auiStyles[PS_Pack] = PERSON_NO_PACK;
	cPaintings.Init(NULL);
	AssertString("", cPaintings.GetProblems());
	AssertFalse(cPaintings.Find(&sWear, &sPainted));
	cPaintings.Kill();

	AssertTrue(cFileUtil.RemoveDir(TEST_PEOPLE_PICTURES));
	AssertTrue(cFileUtil.TouchDir(TEST_PEOPLE_PICTURES _FS_ "People" _FS_ "Painted"));
	DrawPaintingSheet(&cSheet, GetPaintingSheetSize(), PERSON_FACES, 10);
	uiPunk = SavePaintingNamed(&cSheet, "punk");
	uiGuard = SavePaintingNamed(&cSheet, "guard");
	uiMedic = SavePaintingNamed(&cSheet, "medicwoman");
	uiHead = SavePaintingNamed(&cSheet, "singer");
	uiIndoors = SavePaintingNamed(&cSheet, "robewoman");
	uiOutdoors = SavePaintingNamed(&cSheet, "seer");
	uiSuit = SavePaintingNamed(&cSheet, "suitwoman");
	uiMesh = SavePaintingNamed(&cSheet, "meshwoman");
	uiTowel = SavePaintingNamed(&cSheet, "towelwoman");
	uiBare = SavePaintingNamed(&cSheet, "barewoman");
	uiOldHead = SavePaintingNamed(&cSheet, "grandmother");
	uiYoungHead = SavePaintingNamed(&cSheet, "tiedwoman");
	cSheet.Kill();

	cPaintings.Init(TEST_PEOPLE_PICTURES);
	AssertTrue(strstr(cPaintings.GetProblems(), "worker.png: can't be read") != NULL);
	AssertTrue(strstr(cPaintings.GetProblems(), "punk.png") == NULL);
	AssertTrue(cPaintings.Find(&sWear, &sPainted));
	AssertInt(uiPunk, sPainted.auiPaintings[PP_Legs]);
	AssertInt(uiPunk, sPainted.auiPaintings[PP_Top]);
	AssertInt(uiPunk, sPainted.auiPaintings[PP_Head]);
	AssertInt(PAINTING_NONE, sPainted.auiPaintings[PP_Pack]);
	sWear.auiStyles[PS_Head] = WH_Helmet;
	AssertFalse(cPaintings.Find(&sWear, &sPainted));
	sWear.auiStyles[PS_Top] = WT_Armour;
	sWear.auiStyles[PS_Middle] = WM_Armour;
	sWear.auiStyles[PS_Legs] = WL_Armour;
	AssertTrue(cPaintings.Find(&sWear, &sPainted));
	AssertInt(uiGuard, sPainted.auiPaintings[PP_Head]);
	sWear.uiBuild = PB_Woman;
	AssertFalse(cPaintings.Find(&sWear, &sPainted));

	//A medic's coat is only a medic's.
	sWear.auiStyles[PS_Top] = WT_Coat;
	sWear.auiStyles[PS_Middle] = WM_Coat;
	sWear.auiStyles[PS_Legs] = WL_HeavyBoots;
	sWear.auiStyles[PS_Head] = WH_LongHair;
	sWear.auiCloths[PS_Top] = PERSON_CLOTH_MEDICAL;
	sWear.auiCloths[PS_Middle] = PERSON_CLOTH_MEDICAL;
	AssertTrue(cPaintings.Find(&sWear, &sPainted));
	AssertInt(uiMedic, sPainted.auiPaintings[PP_Top]);
	AssertInt(uiMedic, sPainted.auiPaintings[PP_Legs]);
	AssertInt(uiHead, sPainted.auiPaintings[PP_Head]);

	//Whoever's grey has the head that's only for them, and nobody else has it.
	sWear.auiStyles[PS_Head] = WH_TiedHair;
	for (uiCloth = 0; uiCloth < 4; uiCloth++)
	{
		sWear.uiLight = uiCloth;
		sWear.uiHair = PERSON_HAIR_GREY;
		AssertTrue(cPaintings.Find(&sWear, &sPainted));
		AssertInt(uiOldHead, sPainted.auiPaintings[PP_Head]);
		sWear.uiHair = uiCloth;
		AssertTrue(cPaintings.Find(&sWear, &sPainted));
		AssertInt(uiYoungHead, sPainted.auiPaintings[PP_Head]);
	}
	sWear.auiStyles[PS_Head] = WH_LongHair;
	sWear.auiCloths[PS_Top] = 3;
	sWear.auiCloths[PS_Middle] = 3;
	AssertFalse(cPaintings.Find(&sWear, &sPainted));

	//A robe is all one painting's, whatever its cloth: the one with their feet.
	sWear.auiStyles[PS_Top] = WT_Robe;
	sWear.auiStyles[PS_Middle] = WM_Robe;
	for (uiCloth = 0; uiCloth < 4; uiCloth++)
	{
		sWear.auiCloths[PS_Top] = uiCloth;
		sWear.auiCloths[PS_Middle] = uiCloth;
		sWear.auiStyles[PS_Legs] = WL_Bare;
		AssertTrue(cPaintings.Find(&sWear, &sPainted));
		AssertInt(uiIndoors, sPainted.auiPaintings[PP_Top]);
		AssertInt(uiIndoors, sPainted.auiPaintings[PP_Legs]);
		sWear.auiStyles[PS_Legs] = WL_StrappedBoots;
		AssertTrue(cPaintings.Find(&sWear, &sPainted));
		AssertInt(uiOutdoors, sPainted.auiPaintings[PP_Top]);
		AssertInt(uiOutdoors, sPainted.auiPaintings[PP_Legs]);
	}

	//A tight suit's legs are the suit's, though others have tight trousers.
	sWear.auiStyles[PS_Top] = WT_TightSuit;
	sWear.auiStyles[PS_Middle] = WM_TightTrousers;
	for (uiCloth = 0; uiCloth < 4; uiCloth++)
	{
		sWear.auiCloths[PS_Top] = uiCloth;
		sWear.auiCloths[PS_Middle] = uiCloth;
		AssertTrue(cPaintings.Find(&sWear, &sPainted));
		AssertInt(uiSuit, sPainted.auiPaintings[PP_Top]);
		AssertInt(uiSuit, sPainted.auiPaintings[PP_Legs]);
	}
	sWear.auiStyles[PS_Top] = WT_MeshTop;
	AssertTrue(cPaintings.Find(&sWear, &sPainted));
	AssertInt(uiMesh, sPainted.auiPaintings[PP_Top]);

	//A towel's all one painting's, and so is nothing at all.
	sWear.auiStyles[PS_Top] = WT_Bare;
	sWear.auiStyles[PS_Legs] = WL_Bare;
	for (uiCloth = 0; uiCloth < 4; uiCloth++)
	{
		sWear.auiCloths[PS_Top] = uiCloth;
		sWear.auiCloths[PS_Middle] = uiCloth;
		sWear.auiStyles[PS_Middle] = WM_Towel;
		AssertTrue(cPaintings.Find(&sWear, &sPainted));
		AssertInt(uiTowel, sPainted.auiPaintings[PP_Top]);
		AssertInt(uiTowel, sPainted.auiPaintings[PP_Legs]);
		sWear.auiStyles[PS_Middle] = WM_Bare;
		AssertTrue(cPaintings.Find(&sWear, &sPainted));
		AssertInt(uiBare, sPainted.auiPaintings[PP_Top]);
		AssertInt(uiBare, sPainted.auiPaintings[PP_Legs]);
	}

	sWear.uiBuild = PB_Man;
	sWear.auiStyles[PS_Top] = WT_Vest;
	sWear.auiStyles[PS_Middle] = WM_CargoTrousers;
	sWear.auiStyles[PS_Legs] = WL_Bare;
	sWear.auiStyles[PS_Head] = WH_Mohawk;
	AssertFalse(cPaintings.Find(&sWear, &sPainted));
	sWear.auiStyles[PS_Legs] = WL_StrappedBoots;
	cPaintings.Kill();

	//Each part is hung from its joint in every pose, and is mirrored as the modelled ones are.
	cPeople.Init(TEST_PEOPLE_PICTURES);
	iWrong = 0;
	for (iPose = 0; iPose < PO_Max; iPose++)
	{
		psPose = &gasPaintingPoses[iPose];
		for (uiFrame = 0; uiFrame < PERSON_FRAMES + 1; uiFrame++)
		{
			cPeople.Restart();
			psEast = cPeople.Draw(&sWear, (EPersonPose)iPose, CS_East, uiFrame);
			psSouth = cPeople.Draw(&sWear, (EPersonPose)iPose, CS_South, uiFrame);
			sHips = gaaasPaintingJoints[uiPunk][0][psPose->uiLegs + uiFrame % psPose->uiLegFrames].sHips;
			sHead = AddPersonJoints(sHips, gaaasPaintingJoints[uiPunk][0][psPose->uiArms + uiFrame % psPose->uiArmFrames].sHead);
			iWrong += (psEast->cColours.Get(PERSON_FEET_X, PERSON_FEET_Y) == Set32BitColour((uint32)10, (uint32)20, (uint32)30, (uint32)255)) ? 0 : 1;
			iWrong += (psEast->cColours.Get(PERSON_FEET_X + sHips.iX, PERSON_FEET_Y + sHips.iY) == GetColour(GetWearColour(&sWear, PS_Head, PT_Skin))) ? 0 : 1;
			iWrong += (psEast->cColours.Get(PERSON_FEET_X + sHead.iX, PERSON_FEET_Y + sHead.iY) == GetColour(GetWearColour(&sWear, PS_Head, PT_Hair))) ? 0 : 1;
			iWrong += (psSouth->cColours.Get(PERSON_FEET_X - 1 - sHead.iX, PERSON_FEET_Y + sHead.iY) == psEast->cColours.Get(PERSON_FEET_X + sHead.iX, PERSON_FEET_Y + sHead.iY)) ? 0 : 1;
		}
	}
	AssertInt(0, iWrong);

	//A pack that nobody's painted with is the modelled one: plain here, as it has no sheet.
	cPeople.Restart();
	psEast = cPeople.Draw(&sWear, PO_Standing, CS_East, 0);
	AssertTrue(psEast->cColours.NumDrawn() < 20);
	sWear.auiStyles[PS_Pack] = WP_ToolRoll;
	psEast = cPeople.Draw(&sWear, PO_Standing, CS_East, 0);
	AssertTrue(psEast->cColours.NumDrawn() > 40);

	//Whoever's barefoot isn't painted.
	sWear.auiStyles[PS_Pack] = PERSON_NO_PACK;
	sWear.auiStyles[PS_Legs] = WL_Bare;
	psEast = cPeople.Draw(&sWear, PO_Standing, CS_East, 0);
	AssertTrue(psEast->cColours.NumDrawn() > 200);
	cPeople.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever's painted facing the ways between is drawn from that, mirrored for those either side of south and north.  Anybody else, and a pose that isn't
// painted so, is drawn as they are the nearest way.  Its files are those that TestPersonPaintings made.
//
//////////////////////////////////////////////////////////////////////////
void TestTurnedPaintings(void)
{
	static const uint8	aauiRows[CS_Max][2] = {{3, 2}, {0, 1}, {1, 0}, {2, 3}};		//Which of the TURNED_FACES is left of each side, and right of it.
	CPeoplePictures		cPeople;
	CColourPicture		cSheet;
	CChars				szFileName;
	SPersonWear			sWear;
	SPersonPicture*		psPicture;
	SInt32Vec2			sSize;
	uint8				uiPunk;
	uint8				uiSide;
	int32				iTwist;
	int32				iTop;
	int32				iFace;
	int32				iFrame;
	int32				iRow;
	int32				iX;
	int32				iWrong;

	uiPunk = FindPaintingNamed("punk");
	sSize = GetTurnedSheetSize();
	DrawPaintingSheet(&cSheet, sSize, TURNED_FACES, 50);
	iTop = GetPaintingSheetSize(TURNED_FACES).y;
	for (iFace = 0; iFace < TURNED_FACES; iFace++)
	{
		for (iFrame = 0; iFrame < PAINTING_FRAMES; iFrame++)
		{
			cSheet.Set(iFrame, iTop + iFace * 2, Set32BitColour((uint32)(129 + iFace), (uint32)(128 - 14), (uint32)130, (uint32)255));
			cSheet.Set(iFrame, iTop + iFace * 2 + 1, Set32BitColour((uint32)128, (uint32)(128 - 15), (uint32)128, (uint32)255));
		}
	}

	//Nobody's painted leaning so.
	for (iFace = 0; iFace < TURNED_FACES; iFace++)
	{
		cSheet.Set(gasPaintingPoses[PO_Leaning].uiLegs * gasPaintingCells[PP_Legs].uiWidth + gasPaintingCells[PP_Legs].uiLeft, iFace * gasPaintingCells[PP_Legs].uiHeight + gasPaintingCells[PP_Legs].uiUp, COLOUR_CLEAR);
	}
	GetPaintingFileName(&szFileName, TEST_PEOPLE_PICTURES, uiPunk, true);
	AssertTrue(szFileName.Contains("punk turned.png"));
	AssertTrue(cSheet.Save(szFileName.Text()));
	szFileName.Kill();
	cSheet.Kill();

	MakePersonWear(&sWear, 3, AG_Grown, false);
	sWear.auiStyles[PS_Top] = WT_Vest;
	sWear.auiStyles[PS_Middle] = WM_CargoTrousers;
	sWear.auiStyles[PS_Legs] = WL_StrappedBoots;
	sWear.auiStyles[PS_Head] = WH_Mohawk;
	sWear.auiStyles[PS_Pack] = PERSON_NO_PACK;
	cPeople.Init(TEST_PEOPLE_PICTURES);
	iWrong = 0;
	for (uiSide = 0; uiSide < CS_Max; uiSide++)
	{
		iX = IsAlongX(uiSide) ? 0 : -1;
		for (iTwist = -1; iTwist <= 1; iTwist++)
		{
			cPeople.Restart();
			psPicture = cPeople.Draw(&sWear, PO_Sitting, uiSide, 0, TH_None, iTwist);
			iWrong += (Get8BitRedColour(psPicture->cColours.Get(PERSON_FEET_X + iX, PERSON_FEET_Y)) == ((iTwist == 0) ? 10 : 50)) ? 0 : 1;
			if (iTwist != 0)
			{
				iRow = aauiRows[uiSide][(iTwist > 0) ? 1 : 0];
				iWrong += (psPicture->sHead.iX == iRow + 1) ? 0 : 1;
				iWrong += (psPicture->sHead.iY == -29) ? 0 : 1;
				iWrong += (psPicture->cColours.Get(PERSON_FEET_X + ((iX == 0) ? (iRow + 1) : (-iRow - 2)), PERSON_FEET_Y - 29) == GetColour(GetWearColour(&sWear, PS_Head, PT_Hair))) ? 0 : 1;
			}
			psPicture = cPeople.Draw(&sWear, PO_Leaning, uiSide, 0, TH_None, iTwist);
			iWrong += (Get8BitRedColour(psPicture->cColours.Get(PERSON_FEET_X + iX, PERSON_FEET_Y)) == 10) ? 0 : 1;
		}
	}
	AssertInt(0, iWrong);

	//A guard isn't painted so.
	sWear.auiStyles[PS_Top] = WT_Armour;
	sWear.auiStyles[PS_Middle] = WM_Armour;
	sWear.auiStyles[PS_Legs] = WL_Armour;
	sWear.auiStyles[PS_Head] = WH_Helmet;
	psPicture = cPeople.Draw(&sWear, PO_Sitting, CS_East, 0, TH_None, 1);
	AssertInt(10, (int32)Get8BitRedColour(psPicture->cColours.Get(PERSON_FEET_X, PERSON_FEET_Y)));
	cPeople.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// How many pixels of a part, from its joint's row iFrom to iTo and iLeft to iRight of it, are uiTag's.
//
//////////////////////////////////////////////////////////////////////////
static int32 CountPainted(CPersonPaintings* pcPaintings, SPersonPart* psPart, uint8 uiTag, int32 iLeft, int32 iRight, int32 iFrom, int32 iTo)
{
	SPaintedPixel*	psPixel;
	int32			iCount;
	int32			x;
	int32			y;

	iCount = 0;
	for (y = 0; y < psPart->uiHeight; y++)
	{
		for (x = 0; x < psPart->uiWidth; x++)
		{
			psPixel = &pcPaintings->GetPixels(psPart)[y * psPart->uiWidth + x];
			if ((psPixel->sColour != COLOUR_CLEAR) && (psPixel->uiTag == uiTag) && (x + psPart->iLeft >= iLeft) && (x + psPart->iLeft <= iRight) && (y + psPart->iTop >= iFrom) && (y + psPart->iTop <= iTo))
			{
				iCount++;
			}
		}
	}
	return iCount;
}


//////////////////////////////////////////////////////////////////////////
//
// The lights of everybody in police armour are blue, a private guard's too, whichever way they face.
//
//////////////////////////////////////////////////////////////////////////
static void TestPoliceLights(CPersonPaintings* pcPaintings)
{
	static const char*	aszPolice[] = {"enforcer", "guard", "guardwoman"};
	SPaintedPixel*		psPixel;
	SPersonPart*		psPart;
	uint8				uiPainting;
	uint8				uiFace;
	uint8				uiFrame;
	int32				iPart;
	int32				iRed;
	int32				iBlue;
	int32				i;

	for (const char* szPolice : aszPolice)
	{
		uiPainting = FindPaintingNamed(szPolice);
		iRed = 0;
		iBlue = 0;
		for (iPart = 0; iPart < PP_Max; iPart++)
		{
			for (uiFrame = 0; uiFrame < gasPaintingCells[iPart].uiFrames; uiFrame++)
			{
				for (uiFace = 0; uiFace < PERSON_FACES + TURNED_FACES; uiFace++)
				{
					if ((uiFace >= PERSON_FACES) && !pcPaintings->HasTurned(uiPainting, (EPaintingPart)iPart, uiFace - PERSON_FACES, uiFrame))
					{
						continue;
					}
					psPart = (uiFace < PERSON_FACES) ? pcPaintings->Get(uiPainting, (EPaintingPart)iPart, uiFace, uiFrame) : pcPaintings->GetTurned(uiPainting, (EPaintingPart)iPart, uiFace - PERSON_FACES, uiFrame);
					for (i = 0; i < psPart->uiWidth * psPart->uiHeight; i++)
					{
						psPixel = &pcPaintings->GetPixels(psPart)[i];
						if ((psPixel->sColour != COLOUR_CLEAR) && (psPixel->uiTag == PT_Max))
						{
							iRed += ((Get8BitRedColour(psPixel->sColour) > 150) && (Get8BitGreenColour(psPixel->sColour) < 90) && (Get8BitBlueColour(psPixel->sColour) < 90)) ? 1 : 0;
							iBlue += ((Get8BitBlueColour(psPixel->sColour) > 150) && (2 * Get8BitRedColour(psPixel->sColour) < Get8BitBlueColour(psPixel->sColour))) ? 1 : 0;
						}
					}
				}
			}
		}
		AssertInt(0, iRed);
		AssertTrue(iBlue > 1000);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Above their belt all of the jacket's leather is the gang's, the darkest of it too, or it'd be in patches.  It's duller than its marks.
//
//////////////////////////////////////////////////////////////////////////
static void TestJacketsEven(CPersonPaintings* pcPaintings)
{
	static const char*	aszGangs[] = {"gangman", "gangman2", "gangwoman", "gangwoman2"};
	SPaintedPixel*		psPixel;
	SPersonPart*		psPart;
	uint8				uiPainting;
	uint8				uiFace;
	uint8				uiFrame;
	int32				iRed;
	int32				iGreen;
	int32				iBlue;
	int32				iMost;
	int32				iLeft;
	int32				iDull;
	int32				iMarks;
	int32				iBetween;
	int32				i;

	for (const char* szGang : aszGangs)
	{
		uiPainting = FindPaintingNamed(szGang);
		iLeft = 0;
		iDull = 0;
		iMarks = 0;
		iBetween = 0;
		for (uiFace = 0; uiFace < PERSON_FACES; uiFace++)
		{
			for (uiFrame = 0; uiFrame < PAINTING_FRAMES; uiFrame++)
			{
				psPart = pcPaintings->Get(uiPainting, PP_Top, uiFace, uiFrame);
				for (i = 0; i < psPart->uiWidth * psPart->uiHeight; i++)
				{
					psPixel = &pcPaintings->GetPixels(psPart)[i];
					if ((psPixel->sColour == COLOUR_CLEAR) || (psPart->iTop + i / psPart->uiWidth > 0))
					{
						continue;
					}
					iRed = Get8BitRedColour(psPixel->sColour);
					iGreen = Get8BitGreenColour(psPixel->sColour);
					iBlue = Get8BitBlueColour(psPixel->sColour);
					iMost = Greater(iRed, Greater(iGreen, iBlue));
					iLeft += ((psPixel->uiTag == PT_Max) && (iMost >= 20) && (iMost <= 80) && (iRed <= iBlue + 20)) ? 1 : 0;
					if (psPixel->uiTag == PT_Cloth)
					{
						iDull += (psPixel->uiPercent <= 60) ? 1 : 0;
						iMarks += (psPixel->uiPercent >= 150) ? 1 : 0;
						iBetween += ((psPixel->uiPercent > 60) && (psPixel->uiPercent < 150)) ? 1 : 0;
					}
				}
			}
		}
		AssertInt(0, iLeft);
		AssertTrue(iMarks > 1000);
		AssertTrue(iDull > iMarks * 8);
		AssertTrue(iBetween < iMarks / 4);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A mohawk goes down to the nape of whoever has one, a head's over its neck, and a hard hat's brim is level behind.
//
//////////////////////////////////////////////////////////////////////////
static void TestHeadsFromBehind(CPersonPaintings* pcPaintings)
{
	static const char*	aszMohawks[] = {"punk", "homeman", "meshman", "towelman", "prisonman", "gangman"};
	static const char*	aszGangs[] = {"gangman", "gangman2"};
	SPersonPart*		psHead;
	uint8				uiPainting;
	uint8				uiTurned;
	int32				iRow;
	int32				iHair;
	int32				x;
	int32				iLeft;
	int32				iRight;

	for (const char* szMohawk : aszMohawks)
	{
		uiPainting = FindPaintingNamed(szMohawk);
		for (iRow = -2; iRow <= 2; iRow++)
		{
			iHair = CountPainted(pcPaintings, pcPaintings->Get(uiPainting, PP_Head, 1, 0), PT_Hair, -12, 12, iRow, iRow);
			AssertTrue((iHair >= 3) && (iHair <= 5));
			for (uiTurned = PERSON_FACES; uiTurned < TURNED_FACES; uiTurned++)
			{
				if (pcPaintings->HasTurned(uiPainting, PP_Head, uiTurned, 0))
				{
					AssertTrue(CountPainted(pcPaintings, pcPaintings->GetTurned(uiPainting, PP_Head, uiTurned, 0), PT_Hair, -12, 12, iRow, iRow) >= 2);
				}
			}
		}
	}

	//As wide to one side of the neck as to the other, or nearly: the first has the punk's head, whose ear is a pixel past his neck.
	for (const char* szGang : aszGangs)
	{
		psHead = pcPaintings->Get(FindPaintingNamed(szGang), PP_Head, 1, 0);
		iLeft = 12;
		iRight = -12;
		for (x = -12; x <= 12; x++)
		{
			if (CountPainted(pcPaintings, psHead, PT_Skin, x, x, -2, -2) + CountPainted(pcPaintings, psHead, PT_Hair, x, x, -2, -2) > 0)
			{
				iLeft = Lesser(iLeft, x);
				iRight = Greater(iRight, x);
			}
		}
		AssertTrue((iLeft >= -5) && (iLeft <= -2));
		AssertTrue((iRight >= 1) && (iRight <= 4));
	}

	//The lowest row of the hat's the widest of it.
	psHead = pcPaintings->Get(FindPaintingNamed("worker"), PP_Head, 1, 0);
	AssertInt(13, CountPainted(pcPaintings, psHead, PT_Max, -12, 12, 0, 0));
	AssertInt(0, CountPainted(pcPaintings, psHead, PT_Max, -12, -7, -10, 10));
	AssertInt(0, CountPainted(pcPaintings, psHead, PT_Max, -12, 12, 1, 2));
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever works on their feet has the legs that they stand on.
//
//////////////////////////////////////////////////////////////////////////
static void TestStandingToWork(CPersonPaintings* pcPaintings)
{
	SPersonPart*	psStanding;
	SPersonPart*	psWorking;
	uint8			uiPainting;
	uint8			uiFace;
	uint8			uiFrame;
	int32			iPose;
	int32			iPixels;
	int32			iOther;
	int32			i;

	iOther = 0;
	for (uiPainting = 0; uiPainting < PERSON_PAINTINGS; uiPainting++)
	{
		for (uiFace = 0; uiFace < PERSON_FACES; uiFace++)
		{
			psStanding = pcPaintings->Get(uiPainting, PP_Legs, uiFace, gasPaintingPoses[PO_Standing].uiLegs);
			iPixels = psStanding->uiWidth * psStanding->uiHeight;
			if (iPixels == 0)
			{
				continue;		//Only a head was painted.
			}
			for (iPose = PO_StandingHolding; iPose <= PO_StandingLifting; iPose++)
			{
				if ((iPose >= PO_StoopingWipingNear) && (iPose <= PO_StoopingWipingIn))
				{
					continue;
				}
				uiFrame = gasPaintingPoses[iPose].uiLegs;
				psWorking = pcPaintings->Get(uiPainting, PP_Legs, uiFace, uiFrame);
				iOther += ((psWorking->uiWidth != psStanding->uiWidth) || (psWorking->uiHeight != psStanding->uiHeight)) ? 1 : 0;
				for (i = 0; (i < iPixels) && (i < psWorking->uiWidth * psWorking->uiHeight); i++)
				{
					iOther += (pcPaintings->GetPixels(psWorking)[i].sColour != pcPaintings->GetPixels(psStanding)[i].sColour) ? 1 : 0;
				}
				iOther += (gaaasPaintingJoints[uiPainting][uiFace][uiFrame].sHips.iY != gaaasPaintingJoints[uiPainting][uiFace][gasPaintingPoses[PO_Standing].uiLegs].sHips.iY) ? 1 : 0;
			}
		}
	}
	AssertInt(0, iOther);
}


//////////////////////////////////////////////////////////////////////////
//
// The city's own paintings.
//
//////////////////////////////////////////////////////////////////////////
void TestPaintingsMended(CPeoplePictures* pcPictures)
{
	AssertString("", pcPictures->GetPaintingProblems());
	TestPoliceLights(pcPictures->GetPaintings());
	TestHeadsFromBehind(pcPictures->GetPaintings());
	TestJacketsEven(pcPictures->GetPaintings());
	TestStandingToWork(pcPictures->GetPaintings());
}


//////////////////////////////////////////////////////////////////////////
//
// Feet that are on the ground go further back in one picture of a run than in one of a walk.
//
//////////////////////////////////////////////////////////////////////////
void TestFrameUnits(void)
{
	int32	iPose;
	bool	bRuns;

	for (iPose = 0; iPose < PO_Max; iPose++)
	{
		bRuns = (iPose == PO_Running) || (iPose == PO_RunningForward);
		AssertInt(bRuns ? 72 : 54, (int32)GetFrameUnits((EPersonPose)iPose));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Nothing of somebody's under the water that they're in, and all that's over it is as it was.
//
//////////////////////////////////////////////////////////////////////////
void TestCutAtWater(CPeoplePictures* pcPeople)
{
	SPersonWear		sWear;
	SPersonPicture*	psWhole;
	SPersonPicture*	psCut;
	int32			iSeen;
	int32			iLine;
	uint8			uiFacing;
	int32			x;
	int32			y;

	pcPeople->Restart();
	MakePersonWear(&sWear, 7, AG_Grown, false);
	for (uiFacing = 0; uiFacing < CS_Max; uiFacing++)
	{
		pcPeople->Restart();
		psWhole = pcPeople->Draw(&sWear, PO_Sitting, uiFacing, 0);
		psCut = pcPeople->Draw(&sWear, PO_Sitting, uiFacing, 0);
		pcPeople->CutAtWater(psCut, TEST_WATER);
		iSeen = 0;
		iLine = 0;
		for (y = 0; y < PERSON_PICTURE_HEIGHT; y++)
		{
			for (x = 0; x < PERSON_PICTURE_WIDTH; x++)
			{
				if (y < PERSON_FEET_Y - TEST_WATER)
				{
					iSeen += (psCut->cDepths.Get(x, y) != 0) ? 1 : 0;
					AssertTrue(psCut->cColours.Get(x, y) == psWhole->cColours.Get(x, y));
				}
				else if (y == PERSON_FEET_Y - TEST_WATER)
				{
					iLine += (psCut->cDepths.Get(x, y) != 0) ? 1 : 0;
					AssertTrue((psCut->cDepths.Get(x, y) != 0) == (psWhole->cDepths.Get(x, y) != 0));
				}
				else
				{
					AssertInt(0, psCut->cDepths.Get(x, y));
					AssertTrue(psCut->cColours.Get(x, y) == COLOUR_CLEAR);
				}
			}
		}
		AssertTrue(iSeen > 100);
		AssertTrue(iLine > 8);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestPeoplePictures(void)
{
	CPeoplePictures	cPictures;

	BeginTests();
	ObjectsInit();
	ImageChannelDescriptorInit();

	cPictures.Init(TEST_PICTURES);		//Once for all that the city's own paintings do for: it reads every one.
	TestPartPixels();
	TestGangJackets(&cPictures);
	TestPeopleTurned(&cPictures);
	TestCutAtWater(&cPictures);
	TestPersonParts();
	TestPersonWear();
	TestWardrobes();
	TestPersonPoses();
	TestFrameUnits();
	TestPersonThings();
	TestPaintingTables();
	TestPersonPaintings();
	TestTurnedPaintings();
	TestEveryonePainted();
	TestPaintingsMended(&cPictures);
	cPictures.Kill();

	ImageChannelDescriptorKill();
	ObjectsKill(false);
	TestStatistics();
}

