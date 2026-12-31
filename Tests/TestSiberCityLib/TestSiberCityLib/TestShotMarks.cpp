/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela SiberCity

Codaphela SiberCity is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela SiberCity is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela SiberCity.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include "SiberCityLib/AreaMarks.h"
#include "SiberCityLib/AreaPanes.h"
#include "SiberCityLib/CityMaker.h"
#include "StandardLib/Objects.h"
#include "SupportLib/ImageChannel.h"
#include "TestCityHelpers.h"


#define MARKS_AREA_WIDE		700
#define MARKS_AREA_HIGH		500
#define MARKS_ON_WALLS		390			//Fewer than are mended for there being too many.
#define MARKS_TRIES			2000000


//////////////////////////////////////////////////////////////////////////
//
// One at chest height on the ground floor, or the floor above it, of walls that face us all over the city.
//
//////////////////////////////////////////////////////////////////////////
static void ShootWalls(CCity* pcCity, CCityBehaviour* pcPeople, bool bGlass)
{
	SShotMark	sMark;
	SInt32Vec3	sOut;
	uint16		uiKind;
	int32		iShots;
	int32		iTry;
	int32		i;

	memset(&sMark, 0, sizeof(SShotMark));
	sMark.uiDay = pcPeople->GetDay();
	iShots = 0;
	for (iTry = 0; (iTry < MARKS_TRIES) && (iShots < MARKS_ON_WALLS); iTry++)
	{
		i = (int32)(HashMix32((uint32)iTry) % (uint32)(pcCity->GetGrid()->GetWidth() * pcCity->GetGrid()->GetDepth() * PATTERN_SIZE * 4));
		sMark.uiSide = (uint8)((i % 2 == 0) ? CS_South : CS_East);
		sMark.iFineX = i / (PATTERN_SIZE * 4) % pcCity->GetGrid()->GetWidth() * PATTERN_SIZE + ((sMark.uiSide == CS_East) ? PATTERN_SIZE - 1 : i / 4 % PATTERN_SIZE);
		sMark.iFineY = i / (PATTERN_SIZE * 4) / pcCity->GetGrid()->GetWidth() * PATTERN_SIZE + ((sMark.uiSide == CS_East) ? i / 4 % PATTERN_SIZE : PATTERN_SIZE - 1);
		sMark.iFineZ = pcCity->GetGrid()->GetBase(sMark.iFineX / PATTERN_SIZE, sMark.iFineY / PATTERN_SIZE) + ((i / 2 % 2 == 0) ? 7 : 25);
		sOut.Init(sMark.iFineX + ((sMark.uiSide == CS_East) ? 1 : 0), sMark.iFineY + ((sMark.uiSide == CS_East) ? 0 : 1), sMark.iFineZ);
		uiKind = pcCity->GetGrid()->GetPatternKind(sMark.iFineX, sMark.iFineY, sMark.iFineZ);
		if (((GetFineKind(uiKind)->eClass == FC_Glass) != bGlass) || (!bGlass && (GetMarkedWall(uiKind) == MW_None)) || pcCity->GetGrid()->HasSolid(sOut.x, sOut.y, sOut.z, 1))
		{
			continue;
		}
		sMark.uiGlass = bGlass ? 1 : 0;
		pcPeople->GetShots()->AddMark(&sMark);
		iShots++;
	}
	AssertInt(MARKS_ON_WALLS, iShots);
}


//////////////////////////////////////////////////////////////////////////
//
// How many pixels aren't as they were, none of which is further than that from a hole if there's nothing else.
//
//////////////////////////////////////////////////////////////////////////
static int32 CountMarked(Ptr<CCityArea> pArea, CArrayTemplate<uint32>* pauiBefore, CAreaMarks* pcMarks)
{
	CArrayTemplate<uint32>	auiNow;
	SAreaMark*				psMark;
	size					ui;
	size					uiMark;
	int32					iMarked;
	int32					iStray;
	bool					bNear;

	KeepColours(pArea->GetImage(), &auiNow);
	iMarked = 0;
	iStray = 0;
	for (ui = 0; ui < auiNow.NumElements(); ui++)
	{
		if (*auiNow.Get(ui) == *pauiBefore->Get(ui))
		{
			continue;
		}
		iMarked++;
		bNear = pcMarks->NumCracks() > 0;
		for (uiMark = 0; !bNear && (uiMark < pcMarks->NumMarks()); uiMark++)
		{
			psMark = pcMarks->GetMark(uiMark);
			bNear = (abs((int32)(ui % MARKS_AREA_WIDE) - psMark->sPlace.x) <= MARK_SIZE / 2) && (abs((int32)(ui / MARKS_AREA_WIDE) - psMark->sPlace.y) <= MARK_SIZE);
		}
		iStray += bNear ? 0 : 1;
	}
	AssertInt(0, iStray);
	auiNow.Kill();
	return iMarked;
}


//////////////////////////////////////////////////////////////////////////
//
// What was shot is seen, and nothing else is any different.  What's been shot in the back of a wall isn't.
//
//////////////////////////////////////////////////////////////////////////
static void CheckMarksDrawn(CCity* pcCity, bool bGlass)
{
	CPictureStore			cStore;
	CAreaMarks				cMarks;
	CAreaMarks				cNone;
	CAreaPanes				cPanes;
	Ptr<CCitySimulation>	pSimulation;
	Ptr<CCityArea>			pArea;
	CArrayTemplate<uint32>	auiBefore;
	SInt32Vec2				sMiddle;
	size					ui;
	int32					iFound;
	int32					iMarked;

	cStore.Init(pcCity->GetGrid(), pcCity->GetPictures(), TEST_PICTURES);
	pSimulation = OPMalloc<CCitySimulation>(pcCity, 20 * 60);
	ShootWalls(pcCity, pSimulation->GetBehaviour(), bGlass);
	cMarks.Init(pcCity->GetGrid(), TEST_PICTURES);
	cNone.Init(pcCity->GetGrid(), NULL);
	cPanes.Init(&cStore, pcCity->GetRooms());
	gcObjects.DisableValidation();
	pArea = OTMalloc<CCityArea>(pcCity->GetGrid(), &cStore, MARKS_AREA_WIDE, MARKS_AREA_HIGH);
	iFound = 0;
	iMarked = 0;
	for (sMiddle.Init(24, 24); sMiddle.y < 96; sMiddle.y += 24)
	{
		for (sMiddle.x = 24; sMiddle.x < 128; sMiddle.x += 32)
		{
			pArea->Choose(sMiddle, CITY_AREA_ALL_LEVELS, SInt32Vec2(0, 0), CITY_AREA_OWN_GROUND);
			cPanes.Find(pArea, NULL);
			cNone.Find(pArea, &pSimulation, NULL);
			cPanes.Choose(&pSimulation, 1000, &cNone, &cNone);
			AssertSize(0, cNone.NumMarks() + cNone.NumCracks() + cPanes.NumCracks());
			pArea->Draw(&cPanes);
			KeepColours(pArea->GetImage(), &auiBefore);
			cMarks.Find(pArea, &pSimulation, NULL);
			AssertSize(0, bGlass ? cMarks.NumMarks() : cMarks.NumCracks());
			cPanes.Choose(&pSimulation, 1000, &cMarks, &cMarks);
			pArea->Draw(&cPanes);
			iFound += (int32)(bGlass ? cPanes.NumCracks() : cMarks.NumMarks());
			iMarked += CountMarked(pArea, &auiBefore, &cMarks);
			auiBefore.Kill();
		}
	}
	AssertTrue(iFound > 40);
	AssertTrue(iMarked > iFound * 10);

	for (ui = 0; ui < pSimulation->GetBehaviour()->GetShots()->NumMarks(); ui++)
	{
		pSimulation->GetBehaviour()->GetShots()->GetMark(ui)->uiSide = (uint8)GetOppositeSide((ECitySide)pSimulation->GetBehaviour()->GetShots()->GetMark(ui)->uiSide);
	}
	cMarks.Find(pArea, &pSimulation, NULL);
	AssertSize(0, cMarks.NumMarks());
	AssertTrue((cMarks.NumCracks() > 0) == bGlass);		//Cracked glass is cracked from both sides.
	gcObjects.EnableValidation();
	pArea = NULL;
	cPanes.Kill();
	cNone.Kill();
	cMarks.Kill();
	pSimulation = NULL;
	cStore.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void TestShotMarksDrawn(void)
{
	CCity		cCity;

	cCity.Init();
	MakeCity(&cCity, 4, 128, 96, 40);
	CheckMarksDrawn(&cCity, false);
	CheckMarksDrawn(&cCity, true);
	cCity.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Each kind of wall has holes of its own, all with a dark middle, and a crack goes further than any of them.
//
//////////////////////////////////////////////////////////////////////////
void TestShotMarksSheet(void)
{
	CAreaMarks		cMarks;
	CColourPicture	cSheet;
	CChars			szFileName;
	int32			iDark;
	int32			iLines;
	int32			i;

	cSheet.Init();
	GetPaintedFileName(&szFileName, TEST_PICTURES, "Facades", MARKS_SHEET);
	AssertTrue(cSheet.LoadSized(szFileName.Text(), MARKS_WIDTH, MARKS_HEIGHT));
	szFileName.Kill();
	iDark = 0;
	for (i = 0; i < MARK_KINDS * MW_Max; i++)
	{
		iDark += ((cSheet.Get(i % MARK_KINDS * MARK_SIZE + MARK_SIZE / 2, i / MARK_KINDS * MARK_SIZE + MARK_SIZE / 2) != COLOUR_CLEAR) && (GetBrightest(cSheet.Get(i % MARK_KINDS * MARK_SIZE + MARK_SIZE / 2, i / MARK_KINDS * MARK_SIZE + MARK_SIZE / 2)) < 60)) ? 1 : 0;
	}
	AssertInt(MARK_KINDS * MW_Max, iDark);
	cSheet.Kill();

	cMarks.Init(NULL, TEST_PICTURES);
	AssertTrue(GetBrightest(cMarks.GetCrackColour(0, 0, 0)) < 60);
	AssertInt(COLOUR_CLEAR, cMarks.GetCrackColour(0, CRACK_WIDTH, 0));
	iLines = 0;
	for (i = 0; i < CRACK_WIDTH * CRACK_HEIGHT; i++)
	{
		iLines += ((abs(i % CRACK_WIDTH - CRACK_WIDTH / 2) > MARK_SIZE / 2) && (cMarks.GetCrackColour(0, i % CRACK_WIDTH - CRACK_WIDTH / 2, i / CRACK_WIDTH - CRACK_HEIGHT / 2) != COLOUR_CLEAR)) ? 1 : 0;
		AssertInt(cMarks.GetCrackColour(0, i % CRACK_WIDTH - CRACK_WIDTH / 2, i / CRACK_WIDTH - CRACK_HEIGHT / 2), cMarks.GetCrackColour(3, CRACK_WIDTH / 2 - i % CRACK_WIDTH, CRACK_HEIGHT / 2 - i / CRACK_WIDTH));
	}
	AssertTrue(iLines > 40);

	//A shop's window has glass left round its edge and none in the middle, and nothing's solid.
	AssertNotNull((void*)cMarks.GetSmashed());
	iLines = 0;
	iDark = 0;
	for (i = 0; i < GLASS_WIDTH * GLASS_HEIGHT; i++)
	{
		iLines += (cMarks.GetSmashed()[i] != COLOUR_CLEAR) ? 1 : 0;
		iDark += (Get8BitAlphaColour(cMarks.GetSmashed()[i]) == 255) ? 1 : 0;
	}
	AssertTrue((iLines > SMASHED_WIDTH * SMASHED_HEIGHT / 3) && (iLines < SMASHED_WIDTH * SMASHED_HEIGHT * 9 / 10));
	AssertInt(0, iDark);
	AssertInt(COLOUR_CLEAR, cMarks.GetSmashed()[(36 + SMASHED_HEIGHT / 2) * GLASS_WIDTH + GLASS_WIDTH / 2]);
	cMarks.Kill();

	AssertInt(MW_Concrete, GetMarkedWall(FK_Brick));
	AssertInt(MW_Steel, GetMarkedWall(FK_RivetedPlate));
	AssertInt(MW_Tile, GetMarkedWall(FK_GlazedTile));
	AssertInt(MW_None, GetMarkedWall(FK_Air));
	AssertInt(MW_None, GetMarkedWall(FK_SecurityGrille));
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void TestShotMarks(void)
{
	BeginTests();

	ObjectsInit();
	ImageChannelDescriptorInit();
	TestShotMarksSheet();
	TestShotMarksDrawn();
	ImageChannelDescriptorKill();
	ObjectsKill(false);

	TestStatistics();
}

