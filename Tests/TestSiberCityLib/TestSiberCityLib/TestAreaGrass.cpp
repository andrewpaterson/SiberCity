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
#include <math.h>
#include "SiberCityLib/AreaGrass.h"
#include "SiberCityLib/CityAir.h"
#include "SiberCityLib/CityArea.h"
#include "SiberCityLib/CityMaker.h"
#include "SiberCityLib/CityThreads.h"
#include "StandardLib/Objects.h"
#include "SupportLib/ImageChannel.h"
#include "TestLib/Assert.h"
#include "TestCityHelpers.h"


#define GRASS_CITY			160
#define GRASS_ALONE_WIDE	160		//Room to draw one game cell of it by itself, in pixels,
#define GRASS_ALONE_HIGH	160
#define GRASS_ALONE_AT		40		//from here right and down.
#define GRASS_UNDER			0x11223344
#define GRASS_LATER			20000
#define GRASS_BANKS			70		//56 plain ones, and seven each with steps and with a path.
#define BANK_LEAST_BLADES	10		//On any bank with grass, seen from anywhere.
#define BANK_LEAST_OVER		10		//Pixels of them over its top.


//Some grass by itself, over nothing.
class CGrassAlone
{
public:
	uint32		mauiColours[GRASS_ALONE_WIDE * GRASS_ALONE_HIGH];
	int32		maiDepths[GRASS_ALONE_WIDE * GRASS_ALONE_HIGH];
	SAreaRows	msRows;

	void	Draw(CAreaGrass* pcGrass, size uiCell, int32 iBehind);
	int32	NumDrawn(int32 iTop, int32 iEnd);
};


//////////////////////////////////////////////////////////////////////////
//
// What's there already is as near as iBehind.
//
//////////////////////////////////////////////////////////////////////////
void CGrassAlone::Draw(CAreaGrass* pcGrass, size uiCell, int32 iBehind)
{
	int32	i;

	for (i = 0; i < GRASS_ALONE_WIDE * GRASS_ALONE_HIGH; i++)
	{
		mauiColours[i] = GRASS_UNDER;
		maiDepths[i] = iBehind;
	}
	msRows.puiColours = mauiColours;
	msRows.piDepths = maiDepths;
	msRows.piMoved = NULL;
	msRows.iWidth = GRASS_ALONE_WIDE;
	msRows.iTop = 0;
	msRows.iEnd = GRASS_ALONE_HIGH;
	msRows.bBlueFirst = false;
	pcGrass->DrawRows(&msRows, SInt32Vec2(GRASS_ALONE_AT, GRASS_ALONE_AT), 0, uiCell);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int32 CGrassAlone::NumDrawn(int32 iTop, int32 iEnd)
{
	int32	iDrawn;
	int32	i;

	iDrawn = 0;
	for (i = iTop * GRASS_ALONE_WIDE; i < iEnd * GRASS_ALONE_WIDE; i++)
	{
		iDrawn += (mauiColours[i] != GRASS_UNDER) ? 1 : 0;
	}
	return iDrawn;
}


//////////////////////////////////////////////////////////////////////////
//
// Every blade of a slab is in one of its parts, with its foot in that part's game cell, and a mirrored slab has the same ones the other way round.
//
//////////////////////////////////////////////////////////////////////////
void TestGroundBlades(void)
{
	CGroundBlades		cBlades;
	SGroundBlade*		psBlade;
	const SBladePixel*	psPixels;
	size				ui;
	int32				aiBlades[2];
	int32				aiPixels[2];
	int32				aiAcross[2];
	int32				iWrong;
	int32				iMirrored;
	int32				iPart;
	int32				i;
	int32				j;

	cBlades.Init(NULL);
	AssertInt(0, cBlades.NumBlades(0));
	cBlades.Kill();

	cBlades.Init(TEST_PICTURES);
	iWrong = 0;
	for (ui = 0; ui < NumGroundSlabs(); ui++)
	{
		for (iMirrored = 0; iMirrored < 2; iMirrored++)
		{
			aiBlades[iMirrored] = 0;
			aiPixels[iMirrored] = 0;
			aiAcross[iMirrored] = 0;
			for (iPart = 0; iPart < SLAB_PARTS; iPart++)
			{
				for (i = 0; i < cBlades.NumBlades((ui * 2 + iMirrored) * SLAB_PARTS + iPart); i++)
				{
					psBlade = cBlades.GetBlades((ui * 2 + iMirrored) * SLAB_PARTS + iPart) + i;
					iWrong += (abs(2 * psBlade->iX + 1 - GROUND_WIDTH) + 2 * abs(2 * psBlade->iY + 1 - GROUND_HEIGHT) > 2 * GROUND_HEIGHT + 2) ? 1 : 0;
					iWrong += ((i > 0) && (psBlade[-1].iY > psBlade->iY)) ? 1 : 0;
					iWrong += ((psBlade->uiPixels == 0) || (psBlade->uiUp >= BLADE_LONGEST) || (psBlade->uiLong > BLADE_LONGEST)) ? 1 : 0;
					psPixels = cBlades.GetPixels(psBlade);
					for (j = 0; j < psBlade->uiPixels; j++)
					{
						iWrong += (psPixels[j].uiUp > psBlade->uiUp) ? 1 : 0;
						aiAcross[iMirrored] += psPixels[j].iAcross;
					}
					aiPixels[iMirrored] += psBlade->uiPixels;
					aiBlades[iMirrored]++;
				}
			}
		}
		AssertInt(aiPixels[0], aiPixels[1]);
		AssertInt(aiBlades[0], aiBlades[1]);
		AssertInt(aiAcross[0], -aiAcross[1]);
		if ((gasGroundSlabs[ui].uiKind == FK_Grass) || (gasGroundSlabs[ui].uiKind == FK_PatchyGrass) || (gasGroundSlabs[ui].uiKind == FK_DryGrass))
		{
			AssertTrue(aiBlades[0] > 50);
		}
		else
		{
			AssertInt(0, aiBlades[0]);
		}
	}
	AssertInt(0, iWrong);
	cBlades.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The first game cell of grass that has something else to the north of it and grass to the west, and nothing over it.
//
//////////////////////////////////////////////////////////////////////////
static bool FindGrassEdge(CCityGrid* pcGrid, SInt32Vec2* psDest)
{
	uint16	uiKind;
	int32	x;
	int32	y;

	for (y = 10; y < GRASS_CITY - 10; y++)
	{
		for (x = 10; x < GRASS_CITY - 10; x++)
		{
			uiKind = pcGrid->GetGroundKind(x, y);
			if (((uiKind == FK_Grass) || (uiKind == FK_PatchyGrass) || (uiKind == FK_DryGrass)) && (pcGrid->GetGroundKind(x, y - 1) != uiKind) && (pcGrid->GetGroundKind(x - 1, y) == uiKind)
				&& (pcGrid->GetPattern(x, y, pcGrid->GetGroundLevel(x, y) + 1).uiPattern == PATTERN_AIR))
			{
				psDest->Init(x, y);
				return true;
			}
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Blades along the edge of a lawn go up over what's behind it, and none is drawn where something's nearer.  Only that edge has more of them.
//
//////////////////////////////////////////////////////////////////////////
static void TestGrassEdge(CCityGrid* pcGrid, CPictureStore* pcStore)
{
	CAreaGrass		cGrass;
	CAreaDepths		cDepths;
	CAreaGlow		cGlow;
	CAreaDrawer		cDrawer;
	CGrassAlone*	pcAlone;
	SInt32Vec2		sCell;
	SInt32Vec2		sPlace;
	size			uiPicture;
	int32			iGround;	//The first row of the ground, in the picture that it's drawn on.
	int32			iLeft;
	int32			iRight;
	int32			x;
	int32			y;

	AssertTrue(FindGrassEdge(pcGrid, &sCell));
	AssertTrue(pcStore->FindShownCell(sCell.x, sCell.y, pcGrid->GetGroundLevel(sCell.x, sCell.y), &uiPicture, &sPlace));
	AssertTrue(pcStore->HasBlades(uiPicture));
	cDepths.Init(pcStore, 16, 16);
	cGlow.Init(pcStore, pcGrid->GetPropTable(), 16, 16);
	cDrawer.Init(pcStore, &cDepths, &cGlow, NULL, false);
	cDrawer.Add(uiPicture, uiPicture, SInt32Vec2(0, 0), 0, 0);
	cGrass.Init(pcGrid, pcStore);
	cGrass.Add(uiPicture, 0, sCell, &cDrawer);
	AssertSize(1, cGrass.NumCells());
	AssertTrue(cGrass.NumBlades() > 5);
	AssertPointer(&cGrass, cDrawer.GetLook(0)->pcGrowing);

	pcAlone = (CGrassAlone*)malloc(sizeof(CGrassAlone));
	pcAlone->Draw(&cGrass, 0, -1);
	iGround = GRASS_ALONE_AT + pcStore->GetSize(uiPicture).y - GROUND_HEIGHT - 2 * FINE_HEIGHT;
	iLeft = 0;
	iRight = 0;
	for (y = 0; y < GRASS_ALONE_HIGH; y++)
	{
		for (x = 0; x < GRASS_ALONE_WIDE; x++)
		{
			if ((pcAlone->mauiColours[y * GRASS_ALONE_WIDE + x] != GRASS_UNDER) && (y < iGround + abs(x - GRASS_ALONE_AT - GROUND_WIDTH / 2) / 2 - 1))
			{
				iLeft += (x < GRASS_ALONE_AT + GROUND_WIDTH / 2) ? 1 : 0;
				iRight += (x < GRASS_ALONE_AT + GROUND_WIDTH / 2) ? 0 : 1;
			}
		}
	}
	AssertTrue(iRight > 30);
	AssertTrue(iRight > iLeft);
	AssertInt(0, pcAlone->NumDrawn(iGround + GROUND_HEIGHT, GRASS_ALONE_HIGH));
	pcAlone->Draw(&cGrass, 0, 100 * DEPTH_UNITS);
	AssertInt(0, pcAlone->NumDrawn(0, GRASS_ALONE_HIGH));
	free(pcAlone);
	cGrass.Kill();
	cDrawer.Kill();
	cGlow.Kill();
	cDepths.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Every bank with grass on it has blades, each with its foot on the bank, and nothing else that's a prop has any.
//
//////////////////////////////////////////////////////////////////////////
static void TestPropBlades(CPictureStore* pcStore)
{
	CPropBlades*	pcBlades;
	CPropPictures*	pcProps;
	SPropPicture*	psPicture;
	SGroundBlade*	psBlade;
	size			ui;
	int32			iBanks;
	int32			iBare;
	int32			iWrong;
	int32			i;

	pcBlades = pcStore->GetPropBlades();
	pcProps = pcStore->GetPropPictures();
	iBanks = 0;
	for (ui = 0; ui < pcProps->NumThings(); ui++)
	{
		iBanks += IsGrassBank(pcProps->GetThing(ui)->uiProp) ? 1 : 0;
	}
	iBare = 0;
	iWrong = 0;
	for (ui = 0; ui < pcProps->NumPictures(); ui++)
	{
		psPicture = pcProps->Get(ui);
		if (!IsGrassBank(psPicture->uiProp))
		{
			iWrong += (pcBlades->NumBlades(ui) != 0) ? 1 : 0;
			continue;
		}
		iBare += (pcBlades->NumBlades(ui) < BANK_LEAST_BLADES) ? 1 : 0;
		iWrong += pcStore->HasBlades(pcStore->NumPatternPictures() + ui) ? 0 : 1;
		for (i = 0; i < pcBlades->NumBlades(ui); i++)
		{
			psBlade = pcBlades->GetBlades(ui) + i;
			iWrong += ((psBlade->uiPixels == 0) || (psBlade->uiUp >= BLADE_LONGEST) || (psPicture->cColours.Get(psBlade->iX, psBlade->iY) == COLOUR_CLEAR)) ? 1 : 0;
		}
	}
	AssertInt(GRASS_BANKS, iBanks);
	AssertInt(0, iBare);
	AssertInt(0, iWrong);
	AssertFalse(IsGrassBank(PR_BankConcrete2));
	AssertTrue(IsBank(PR_BankConcrete2));
}


//////////////////////////////////////////////////////////////////////////
//
// Blades go up over the top of a bank where that isn't grass behind it, whichever way the bank faces, and none is drawn where something's nearer.
//
//////////////////////////////////////////////////////////////////////////
static void TestBankCrest(CCityGrid* pcGrid, CPictureStore* pcStore, uint16 uiProp, uint8 uiTurn)
{
	CAreaGrass		cGrass;
	CAreaDepths		cDepths;
	CAreaGlow		cGlow;
	CAreaDrawer		cDrawer;
	CGrassAlone*	pcAlone;
	CColourPicture*	pcColours;
	SInt32Vec2		sCell;
	size			uiPicture;
	int32			iOver;
	int32			x;
	int32			y;

	AssertTrue(FindGrassEdge(pcGrid, &sCell));
	uiPicture = pcStore->NumPatternPictures() + pcStore->GetPropPictures()->Find(uiProp, uiTurn);
	cDepths.Init(pcStore, 16, 16);
	cGlow.Init(pcStore, pcGrid->GetPropTable(), 16, 16);
	cDrawer.Init(pcStore, &cDepths, &cGlow, NULL, false);
	cDrawer.Add(uiPicture, uiPicture, SInt32Vec2(0, 0), 0, 0);
	cGrass.Init(pcGrid, pcStore);
	cGrass.Add(uiPicture, 0, sCell, &cDrawer);
	AssertSize(1, cGrass.NumCells());
	AssertTrue((int32)cGrass.NumBlades() > pcStore->GetPropBlades()->NumBlades(uiPicture - pcStore->NumPatternPictures()));

	pcAlone = (CGrassAlone*)malloc(sizeof(CGrassAlone));
	pcAlone->Draw(&cGrass, 0, -1);
	pcColours = pcStore->GetColours(uiPicture);
	iOver = 0;
	for (x = 0; x < pcColours->GetWidth(); x++)
	{
		for (y = 0; (y < pcColours->GetHeight()) && (pcColours->Get(x, y) == COLOUR_CLEAR); y++)
		{
			iOver += (pcAlone->mauiColours[(GRASS_ALONE_AT + y) * GRASS_ALONE_WIDE + GRASS_ALONE_AT + x] != GRASS_UNDER) ? 1 : 0;
		}
	}
	AssertTrue(iOver > BANK_LEAST_OVER);
	pcAlone->Draw(&cGrass, 0, 100 * DEPTH_UNITS);
	AssertInt(0, pcAlone->NumDrawn(0, GRASS_ALONE_HIGH));
	free(pcAlone);
	cGrass.Kill();
	cDrawer.Kill();
	cGlow.Kill();
	cDepths.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Blades stand until there's wind, lean the way it goes and never farther than they can, and it comes to the same on several threads.
//
//////////////////////////////////////////////////////////////////////////
static void TestGrassLeans(CCityGrid* pcGrid, CPictureStore* pcStore)
{
	CCityAir					cAir;
	CCityThreads				cThreads;
	CArrayTemplate<SBladeLean>	asLeans;
	Ptr<CCityArea>				pArea;
	CAreaGrass*					pcGrass;
	SBladeLean*					psLean;
	SInt32Vec2					sCell;
	size						ui;
	int32						iUpright;
	int32						iFar;
	int32						iMoved;
	int32						iWrong;
	int32						iTime;

	AssertTrue(FindGrassEdge(pcGrid, &sCell));
	pArea = OTMalloc<CCityArea>(pcGrid, pcStore, 480, 360);
	pArea->Show(sCell, 40);
	pcGrass = pArea->GetGrass();
	AssertTrue(pcGrass->NumCells() > 5);
	iUpright = 0;
	for (ui = 0; ui < pcGrass->NumBlades(); ui++)
	{
		iUpright += ((pcGrass->GetLean(ui)->iAcross == 0) && (pcGrass->GetLean(ui)->iDown == 0)) ? 1 : 0;
	}
	AssertInt((int32)pcGrass->NumBlades(), iUpright);

	cThreads.Init(4);
	cAir.Init(pcGrid, false);
	asLeans.Init();
	asLeans.AddNum(pcGrass->NumBlades());
	iFar = 0;
	iMoved = 0;
	iWrong = 0;
	for (iTime = 0; iTime < 40; iTime++)
	{
		cAir.MoveTo(GRASS_LATER + iTime * 50, sCell, NULL);
		pcGrass->Lean(&cAir, GRASS_LATER + iTime * 50, NULL);
		for (ui = 0; ui < pcGrass->NumBlades(); ui++)
		{
			psLean = pcGrass->GetLean(ui);
			iFar += ((abs(psLean->iAcross) > 256) || (abs(psLean->iDown) > 256)) ? 1 : 0;
			iMoved += ((iTime > 0) && (memcmp(psLean, asLeans.Get(ui), sizeof(SBladeLean)) != 0)) ? 1 : 0;
			*asLeans.Get(ui) = *psLean;
		}
		pcGrass->Lean(&cAir, GRASS_LATER + iTime * 50, &cThreads);		//No time's gone by, so it's as it was.
		for (ui = 0; ui < pcGrass->NumBlades(); ui++)
		{
			iWrong += (memcmp(pcGrass->GetLean(ui), asLeans.Get(ui), sizeof(SBladeLean)) != 0) ? 1 : 0;
		}
	}
	AssertInt(0, iFar);
	AssertInt(0, iWrong);
	AssertTrue(iMoved > 100);
	asLeans.Kill();
	cAir.Kill();
	cThreads.Kill();
	pArea = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestGrassInCity(void)
{
	CCity			cCity;
	CPictureStore	cStore;
	uint8			uiTurn;

	cCity.Init();
	MakeCity(&cCity, 6, GRASS_CITY, GRASS_CITY, 0);
	cStore.Init(cCity.GetGrid(), cCity.GetPictures(), TEST_PICTURES);
	TestPropBlades(&cStore);
	TestGrassEdge(cCity.GetGrid(), &cStore);
	for (uiTurn = 0; uiTurn < 4; uiTurn++)
	{
		TestBankCrest(cCity.GetGrid(), &cStore, PR_BankGrass8, uiTurn);
		TestBankCrest(cCity.GetGrid(), &cStore, PR_BankNookDry6, uiTurn);
	}
	TestGrassLeans(cCity.GetGrid(), &cStore);
	cStore.Kill();
	cCity.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestAreaGrass(void)
{
	BeginTests();
	ObjectsInit();
	ImageChannelDescriptorInit();

	TestGroundBlades();
	TestGrassInCity();

	ImageChannelDescriptorKill();
	ObjectsKill(false);
	TestStatistics();
}

