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
#include "BaseLib/FileUtil.h"
#include "SiberCityLib/Facades.h"
#include "SiberCityLib/PropBoxes.h"
#include "SiberCityLib/PropGroups.h"
#include "SiberCityLib/TurningPictures.h"
#include "StandardLib/Objects.h"
#include "SupportLib/ImageChannel.h"
#include "TestLib/Assert.h"
#include "TestCityHelpers.h"


#define TEST_TURNING_PICTURES	"Output" _FS_ "Turning"


//////////////////////////////////////////////////////////////////////////
//
// A thing of many game cells has each of its parts once whichever way it's
// turned, and they turn with it.
//
//////////////////////////////////////////////////////////////////////////
void TestThingParts(void)
{
	SInt32Vec2	sSize;
	uint16		uiProp;
	uint8		uiTurn;
	int32		iParts;
	int32		iSeen;
	int32		i;

	for (uiProp = PR_Boxed; uiProp < PR_OtherColours; uiProp++)
	{
		if (GetBoxedThing(uiProp)->uiProp != uiProp)
		{
			continue;
		}
		iParts = GetBoxedThing(uiProp)->iWide * GetBoxedThing(uiProp)->iDeep;
		for (uiTurn = 0; uiTurn < PATTERN_TURNS; uiTurn++)
		{
			sSize = GetThingSize(uiProp, uiTurn);
			AssertInt(iParts, sSize.x * sSize.y);
			iSeen = 0;
			for (i = 0; i < iParts; i++)
			{
				iSeen |= 1 << (GetThingPart(uiProp, uiTurn, i % sSize.x, i / sSize.x) - uiProp);
			}
			AssertInt((1 << iParts) - 1, iSeen);
		}
	}

	sSize = GetThingSize(PR_BigBillboard, CS_East);
	AssertInt(1, sSize.x);
	AssertInt(2, sSize.y);
	AssertInt(PR_BigBillboard + 1, GetThingPart(PR_BigBillboard, CS_North, 1, 0));
	AssertInt(PR_BigBillboard + 1, GetThingPart(PR_BigBillboard, CS_East, 0, 1));
	AssertInt(PR_BigBillboard + 1, GetThingPart(PR_BigBillboard, CS_South, 0, 0));
	AssertInt(PR_BigBillboard + 1, GetThingPart(PR_BigBillboard, CS_West, 0, 0));
	AssertInt(PR_WaterTank, GetThingPart(PR_WaterTank, CS_East, 1, 0));
	AssertInt(PR_WaterTank + 2, GetThingPart(PR_WaterTank, CS_East, 0, 0));
	sSize = GetThingSize(PR_Tree, CS_West);
	AssertInt(1, sSize.x * sSize.y);
	AssertInt(PR_Tree, GetThingPart(PR_Tree, CS_West, 0, 0));
}


//////////////////////////////////////////////////////////////////////////
//
// All of a thing is put or none of it.
//
//////////////////////////////////////////////////////////////////////////
void TestPutThing(void)
{
	CPatternTable	cPatterns;
	CCityGrid		cGrid;
	CPropPlacer		cPlacer;
	int32			iHeight;

	cPatterns.Init();
	cGrid.Init(64, 64, &cPatterns);
	FillTestGround(&cGrid);
	cPlacer.Init(&cGrid);
	iHeight = cGrid.GetGroundHeight(20, 20) + PROP_FOOT;

	AssertTrue(cPlacer.PutThing(20, 20, iHeight, PR_WaterTank, CS_North));
	AssertSize(4, cGrid.NumProps());
	AssertFalse(cPlacer.PutThing(20, 20, iHeight, PR_WaterTank, CS_North));
	AssertFalse(cPlacer.PutThing(19, 19, iHeight, PR_RadarDome, CS_North));
	AssertFalse(cPlacer.PutThing(21, 21, iHeight, PR_RadarDome, CS_East));
	AssertSize(4, cGrid.NumProps());
	AssertTrue(cPlacer.PutThing(22, 20, iHeight, PR_RadarDome, CS_West));
	AssertSize(8, cGrid.NumProps());

	cPlacer.Kill();
	cGrid.Kill();
	cPatterns.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// There's room for every thing of a group with the others, whichever way it's put.
//
//////////////////////////////////////////////////////////////////////////
void CheckGroupsFit(const SPropGroup* pasGroups, size uiGroups)
{
	CPatternTable		cPatterns;
	CCityGrid			cGrid;
	CPropPlacer			cPlacer;
	const SGroupItem*	psItem;
	SInt32Vec2			sCell;
	SInt32Vec2			sSize;
	size				ui;
	uint8				uiTurn;
	int32				aiTops[PROP_GROUP_ITEMS];
	int32				iHeight;
	int32				iFoot;
	int32				iWay;
	int32				i;

	cPatterns.Init();
	for (ui = 0; ui < uiGroups; ui++)
	{
		for (iWay = 0; iWay < GROUP_WAYS; iWay++)
		{
			cGrid.Init(64, 64, &cPatterns);
			FillTestGround(&cGrid);
			cPlacer.Init(&cGrid);
			iHeight = cGrid.GetGroundHeight(20, 20) + PROP_FOOT;
			for (i = 0; (i < PROP_GROUP_ITEMS) && (pasGroups[ui].asItems[i].uiProp != PR_Max); i++)
			{
				psItem = &pasGroups[ui].asItems[i];
				uiTurn = GetItemPlace(&pasGroups[ui], i, 20, 20, iWay, &sCell, &sSize);
				AssertTrue((sCell.x >= 20) && (sCell.y >= 20));
				AssertTrue(psItem->uiOn <= i);		//It's there already, and under it.
				if (psItem->uiOn > 0)
				{
					AssertInt(pasGroups[ui].asItems[psItem->uiOn - 1].uiX, psItem->uiX);
					AssertInt(pasGroups[ui].asItems[psItem->uiOn - 1].uiY, psItem->uiY);
				}
				iFoot = (psItem->uiOn == 0) ? iHeight : aiTops[psItem->uiOn - 1];
				AssertTrue(cPlacer.PutThing(sCell.x, sCell.y, iFoot, psItem->uiProp, uiTurn));
				aiTops[i] = iFoot + cGrid.GetPropTable()->Get(psItem->uiProp)->iHeight;
			}
			AssertTrue(i > 0);
			cPlacer.Kill();
			cGrid.Kill();
		}
	}
	cPatterns.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static void CheckItemPlace(const SPropGroup* psGroup, int32 iItem, int32 iWay, int32 x, int32 y, uint8 uiTurn)
{
	SInt32Vec2	sCell;
	SInt32Vec2	sSize;

	AssertInt(uiTurn, GetItemPlace(psGroup, iItem, 20, 30, iWay, &sCell, &sSize));
	AssertInt(x, sCell.x);
	AssertInt(y, sCell.y);
}


//////////////////////////////////////////////////////////////////////////
//
// A container three game cells long, with pallets by its west end and a corner
// of a fence, in each of the ways: turned round it's on the same ground.
//
//////////////////////////////////////////////////////////////////////////
static void TestGroupWays(void)
{
	static const SPropGroup	sGroup = {"test", {0}, {{PR_RustContainer, 0, 0, CS_North, 0}, {PR_Pallets, 0, 1, CS_West, 0}, {PR_WireFenceCorner, 3, 0, CS_East, 0}, {PR_Max}}};

	CheckItemPlace(&sGroup, 0, 0, 20, 30, CS_North);
	CheckItemPlace(&sGroup, 1, 0, 20, 31, CS_West);
	CheckItemPlace(&sGroup, 2, 0, 23, 30, CS_East);
	CheckItemPlace(&sGroup, 0, GROUP_TURNED, 20, 30, CS_West);
	CheckItemPlace(&sGroup, 1, GROUP_TURNED, 21, 30, CS_North);
	CheckItemPlace(&sGroup, 2, GROUP_TURNED, 20, 33, CS_West);
	CheckItemPlace(&sGroup, 0, GROUP_ROUND, 21, 31, CS_South);
	CheckItemPlace(&sGroup, 1, GROUP_ROUND, 23, 30, CS_East);
	CheckItemPlace(&sGroup, 2, GROUP_ROUND, 20, 31, CS_West);
	CheckItemPlace(&sGroup, 0, GROUP_TURNED | GROUP_ROUND, 21, 31, CS_East);
	CheckItemPlace(&sGroup, 1, GROUP_TURNED | GROUP_ROUND, 20, 33, CS_South);
	CheckItemPlace(&sGroup, 2, GROUP_TURNED | GROUP_ROUND, 21, 30, CS_East);
}


//////////////////////////////////////////////////////////////////////////
//
// Each group is picked as often as its weight.
//
//////////////////////////////////////////////////////////////////////////
void CheckGroupsPicked(const SPropGroup* pasGroups, size uiGroups, int32 iWhere)
{
	size	ui;
	int32	iAll;
	int32	iPicked;
	int32	i;

	iAll = 0;
	for (ui = 0; ui < uiGroups; ui++)
	{
		iAll += pasGroups[ui].aiWeights[iWhere];
	}
	for (ui = 0; (ui < uiGroups) && (iAll > 0); ui++)
	{
		iPicked = 0;
		for (i = 0; i < 2 * iAll; i++)
		{
			iPicked += (PickGroup(pasGroups, uiGroups, iWhere, i) == &pasGroups[ui]) ? 1 : 0;
		}
		AssertInt(2 * pasGroups[ui].aiWeights[iWhere], iPicked);
	}
	if (iAll == 0)
	{
		AssertTrue(PickGroup(pasGroups, uiGroups, iWhere, 5) == NULL);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestGroups(void)
{
	const SPropGroup*	pasGroups;
	size				uiGroups;
	int32				i;

	uiGroups = GetRoofGroups(&pasGroups);
	CheckGroupsFit(pasGroups, uiGroups);
	for (i = 0; i < LU_Max; i++)
	{
		CheckGroupsPicked(pasGroups, uiGroups, i);
	}
	AssertTrue(PickGroup(pasGroups, uiGroups, LU_Vacant, 0) == NULL);

	uiGroups = GetGroundGroups(&pasGroups);
	CheckGroupsFit(pasGroups, uiGroups);
	for (i = 0; i < GP_Max; i++)
	{
		CheckGroupsPicked(pasGroups, uiGroups, i);
		AssertTrue(PickGroup(pasGroups, uiGroups, i, 0) != NULL);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A catwalk's never only cut off: there are steps up to each end, the right way round.
//
//////////////////////////////////////////////////////////////////////////
static void TestCatwalksEnds(void)
{
	const SPropGroup*	pasGroups;
	const SGroupItem*	psItem;
	const SGroupItem*	psOther;
	size				uiGroups;
	size				ui;
	int32				iCatwalks;
	int32				iEnds;
	int32				i;
	int32				j;

	iCatwalks = 0;
	uiGroups = GetRoofGroups(&pasGroups);
	for (ui = 0; ui < uiGroups; ui++)
	{
		for (i = 0; (i < PROP_GROUP_ITEMS) && (pasGroups[ui].asItems[i].uiProp != PR_Max); i++)
		{
			psItem = &pasGroups[ui].asItems[i];
			if (psItem->uiProp != PR_RoofCatwalk)
			{
				continue;
			}
			AssertInt(CS_North, psItem->uiTurn);
			AssertTrue(pasGroups[ui].bWhole);
			iCatwalks++;
			iEnds = 0;
			for (j = 0; (j < PROP_GROUP_ITEMS) && (pasGroups[ui].asItems[j].uiProp != PR_Max); j++)
			{
				psOther = &pasGroups[ui].asItems[j];
				iEnds += ((psOther->uiProp == PR_CatwalkSteps) && (psOther->uiTurn == CS_West) && (psOther->uiX + 1 == psItem->uiX) && (psOther->uiY == psItem->uiY)) ? 1 : 0;
				iEnds += ((psOther->uiProp == PR_CatwalkSteps) && (psOther->uiTurn == CS_East) && (psOther->uiX == psItem->uiX + 2) && (psOther->uiY == psItem->uiY)) ? 1 : 0;
			}
			AssertInt(2, iEnds);
		}
	}
	AssertInt(2, iCatwalks);
}


//////////////////////////////////////////////////////////////////////////
//
// Each frame's red says which it is.
//
//////////////////////////////////////////////////////////////////////////
void TestTurningPictures(void)
{
	CFileUtil			cFileUtil;
	CTurningPictures	cTurning;
	CColourPicture		cSheet;
	CChars				szFileName;
	int32				x;
	int32				y;

	cTurning.Init(NULL);
	AssertTrue(cTurning.Get(PR_MeshDish, 0, 0) == NULL);
	cTurning.Kill();

	cFileUtil.RemoveDir(TEST_TURNING_PICTURES);
	cFileUtil.TouchDir(TEST_TURNING_PICTURES _FS_ "Turning");
	cSheet.Init(TURNING_ACROSS * TURNING_BOX, TURNING_FRAMES / TURNING_ACROSS * TURNING_BOX);
	for (y = 0; y < cSheet.GetHeight(); y++)
	{
		for (x = 0; x < cSheet.GetWidth(); x++)
		{
			cSheet.Set(x, y, Set32BitColour((uint32)(10 + y / TURNING_BOX * TURNING_ACROSS + x / TURNING_BOX), (uint32)0, (uint32)0, (uint32)255));
		}
	}
	GetPaintedFileName(&szFileName, TEST_TURNING_PICTURES, "Turning", "mesh dish");
	AssertTrue(cSheet.Save(szFileName.Text()));
	szFileName.Kill();
	cSheet.Kill();

	cSheet.Init(RING_ACROSS * TURNING_BOX, TURNING_MOST / RING_ACROSS * TURNING_BOX);
	for (y = 0; y < cSheet.GetHeight(); y++)
	{
		for (x = 0; x < cSheet.GetWidth(); x++)
		{
			cSheet.Set(x, y, Set32BitColour((uint32)(10 + y / TURNING_BOX * RING_ACROSS + x / TURNING_BOX), (uint32)0, (uint32)0, (uint32)255));
		}
	}
	GetPaintedFileName(&szFileName, TEST_TURNING_PICTURES, "Turning", "brass rings");
	AssertTrue(cSheet.Save(szFileName.Text()));
	szFileName.Kill();
	cSheet.Kill();

	cTurning.Init(TEST_TURNING_PICTURES);
	AssertTrue(cTurning.Get(PR_Tree, 0, 0) == NULL);
	AssertTrue(cTurning.Get(PR_BarScanner, 0, 0) == NULL);
	AssertInt(10, (int32)(cTurning.Get(PR_MeshDish, 0, 0)->Get(5, 5) & 0xff));
	AssertInt(10 + 3, (int32)(cTurning.Get(PR_MeshDish, 1, 0)->Get(TURNING_BOX - 1, 5) & 0xff));
	AssertInt(10 + 9, (int32)(cTurning.Get(PR_MeshDish, 3, 0)->Get(5, TURNING_BOX - 1) & 0xff));
	AssertInt(11, (int32)(cTurning.Get(PR_MeshDish, 0, 9)->Get(5, 5) & 0xff));
	AssertInt(10, (int32)(cTurning.Get(PR_MeshDish, 0, 9 * TURNING_FRAMES)->Get(5, 5) & 0xff));

	//Each turn of the rings has its own, and starts some of the way round.
	AssertInt(10, (int32)(cTurning.Get(PR_BrassRings, 0, 0)->Get(5, 5) & 0xff));
	AssertInt(11, (int32)(cTurning.Get(PR_BrassRings, 0, 4)->Get(5, 5) & 0xff));
	AssertInt(10, (int32)(cTurning.Get(PR_BrassRings, 0, 4 * RING_FRAMES)->Get(5, 5) & 0xff));
	AssertInt(10 + RING_FRAMES + 6, (int32)(cTurning.Get(PR_BrassRings, 1, 0)->Get(5, 5) & 0xff));
	AssertInt(10 + 3 * RING_FRAMES + 18, (int32)(cTurning.Get(PR_BrassRings, 3, 0)->Get(TURNING_BOX - 1, TURNING_BOX - 1) & 0xff));
	AssertInt(10 + 3 * RING_FRAMES, (int32)(cTurning.Get(PR_BrassRings, 3, 4 * 6)->Get(5, 5) & 0xff));
	cTurning.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestPropGroups(void)
{
	BeginTests();
	ObjectsInit();
	ImageChannelDescriptorInit();

	TestThingParts();
	TestPutThing();
	TestGroupWays();
	TestGroups();
	TestCatwalksEnds();
	TestTurningPictures();

	ImageChannelDescriptorKill();
	ObjectsKill(false);
	TestStatistics();
}
