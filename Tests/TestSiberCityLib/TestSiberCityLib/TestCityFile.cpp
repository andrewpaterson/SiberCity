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
#include "BaseLib/FileBasic.h"
#include "BaseLib/FileUtil.h"
#include "BaseLib/MemoryFile.h"
#include "BaseLib/StdRandom.h"
#include "SiberCityLib/CityFile.h"
#include "SiberCityLib/CityFileWriter.h"
#include "StandardLib/Objects.h"
#include "SupportLib/ImageChannel.h"
#include "TestLib/Assert.h"
#include "TestCityHelpers.h"


#define TEST_FILE_FOLDER	"Output" _FS_ "File"
#define TEST_CITY_FILE		TEST_FILE_FOLDER _FS_ "City.bin"
#define TEST_SMALL_FILE		TEST_FILE_FOLDER _FS_ "Small.bin"


//////////////////////////////////////////////////////////////////////////
//
// Nothing in the structs is where a PC would pad it.  Their sizes are
// asserted where they're declared.
//
//////////////////////////////////////////////////////////////////////////
void TestCityFormatSizes(void)
{
	AssertSize(8, offsetof(SCityPictureEntry, uiOffset));
	AssertSize(8, offsetof(SCityPropPicture, uiOffset));
	AssertSize(16, offsetof(SCityPropKind, auiPictures));
	AssertSize(26, offsetof(SCityHeader, uiLargestRegion));
}


//////////////////////////////////////////////////////////////////////////
//
// Everything read back is what was made.
//
//////////////////////////////////////////////////////////////////////////
void TestCityFileReadBack(CCityMaker* pcMaker, CPictureStore* pcStore, CCityFile* pcFile)
{
	CBoardPicture				cPicture;
	CBoardPicture*				pcExpected;
	SCityRegion*				psRegion;
	STurnedPattern				sPattern;
	const SCityRun*				psRun;
	const SCityPattern*			psPattern;
	const SCityPictureEntry*	psPicture;
	SClassBlock					sBlock;
	size						ui;
	size						uiWrong;
	size						uiLooks;
	int32						x;
	int32						y;
	int32						z;
	int32						i;

	AssertInt(CITY_FILE_VERSION, pcFile->GetHeader()->uiVersion);
	AssertInt(3, pcFile->GetHeader()->uiSeed);
	AssertInt(256, pcFile->GetHeader()->uiWidth);
	AssertInt(192, pcFile->GetHeader()->uiDepth);
	AssertInt(16, pcFile->GetHeader()->uiRegionsAcross);

	uiWrong = 0;
	for (ui = 0; ui < pcMaker->mcGrid.NumRegions(); ui++)
	{
		psRegion = pcMaker->mcGrid.GetRegion(ui);
		uiWrong += (memcmp(&psRegion->sColumns, pcFile->GetRegionColumns(ui), sizeof(SCityRegionColumns)) != 0) ? 1 : 0;
		uiWrong += (memcmp(psRegion->asRuns.GetData(), pcFile->GetRegionRuns(ui), psRegion->asRuns.NumElements() * sizeof(SCityRun)) != 0) ? 1 : 0;
		AssertTrue(((const uint8*)pcFile->GetRegionColumns(ui) - (const uint8*)pcFile->GetHeader()) % CITY_SECTOR_BYTES == 0);
		AssertTrue(GetRegionBytes(psRegion->asRuns.NumElements()) <= pcFile->GetHeader()->uiLargestRegion);
	}
	AssertSize(0, uiWrong);

	uiLooks = 0;
	//As a board would find what's at a place, by the shared functions alone.
	for (i = 0; i < 4000; i++)
	{
		x = (i * 37) % 256;
		y = (i * 53) % 192;
		z = i % 3;
		ui = (size)((y >> REGION_SHIFT) * pcFile->GetHeader()->uiRegionsAcross + (x >> REGION_SHIFT));
		psRun = FindCityRun(pcFile->GetRegionColumns(ui)->asColumns, pcFile->GetRegionRuns(ui), (uint16)((x & 15) + (y & 15) * 16), (uint8)z);
		sPattern = pcMaker->mcGrid.GetPattern(x, y, z);
		uiWrong += (((psRun != NULL) ? psRun->uiPattern : PATTERN_AIR) != sPattern.uiPattern) ? 1 : 0;
		uiWrong += ((psRun != NULL) && ((psRun->uiTurn >> RUN_LOOK_SHIFT) != sPattern.uiLook)) ? 1 : 0;
		uiLooks += (sPattern.uiLook != 0) ? 1 : 0;
	}
	AssertTrue(uiLooks > 50);
	AssertSize(0, uiWrong);

	for (ui = 0; ui < pcMaker->mcPatterns.NumPatterns(); ui++)
	{
		psPattern = (const SCityPattern*)pcFile->GetItems(CITY_SECTION_PATTERNS) + ui;
		uiWrong += (pcMaker->mcPatterns.GetLean((uint16)ui) != psPattern->uiLean) ? 1 : 0;
		uiWrong += ((psPattern->uiLean != SLOPE_FLAT) && (pcFile->FindPicture((uint16)ui, 0, SLOPE_FLAT) == NULL)) ? 1 : 0;
		if (psPattern->uiClassBlock == CITY_CLASS_BLOCK_NONE)
		{
			uiWrong += (GetOnlyClass(pcMaker->mcPatterns.Get((uint16)ui)) != psPattern->uiOnlyClass) ? 1 : 0;
		}
		else
		{
			MakeClassBlock(pcMaker->mcPatterns.Get((uint16)ui), &sBlock);
			uiWrong += (memcmp(&sBlock, (const SClassBlock*)pcFile->GetItems(CITY_SECTION_CLASS_BLOCKS) + psPattern->uiClassBlock, sizeof(SClassBlock)) != 0) ? 1 : 0;
		}
	}
	AssertSize(0, uiWrong);

	//What the simulation has.  Each starts a sector.
	AssertSection(pcFile, CITY_SECTION_LOTS, pcMaker->mcRecords.GetLot(0), pcMaker->mcRecords.NumLots());
	AssertSection(pcFile, CITY_SECTION_NODES, pcMaker->mcRoads.GetNode(0), pcMaker->mcRoads.NumNodes());
	AssertSection(pcFile, CITY_SECTION_EDGES, pcMaker->mcRoads.GetEdge(0), pcMaker->mcRoads.NumEdges());
	AssertTrue(memcmp(pcMaker->mcRecords.GetLayers()->GetData(), pcFile->GetItems(CITY_SECTION_LAYERS), pcMaker->mcRecords.GetLayers()->NumElements()) == 0);
	AssertSize(pcMaker->mcLayout.GetLines()->NumElements(), pcFile->FindSection(CITY_SECTION_LINES)->uiItems);
	AssertSection(pcFile, CITY_SECTION_LINES, pcMaker->mcRecords.GetLines()->GetData(), pcMaker->mcRecords.GetLines()->NumElements());
	AssertSize(pcMaker->mcLayout.GetStations()->NumElements(), pcFile->FindSection(CITY_SECTION_STATIONS)->uiItems);
	AssertSection(pcFile, CITY_SECTION_STATIONS, pcMaker->mcRecords.GetStations()->GetData(), pcMaker->mcRecords.GetStations()->NumElements());
	AssertSection(pcFile, CITY_SECTION_ROOMS, pcMaker->mcRooms.GetRoom(0), pcMaker->mcRooms.NumRooms());
	AssertSection(pcFile, CITY_SECTION_HOMES, pcMaker->mcRooms.GetHome(0), pcMaker->mcRooms.NumHomes());
	AssertInt(0, pcFile->FindSection(CITY_SECTION_PEOPLE)->uiItems);
	AssertInt(0, pcFile->FindSection(CITY_SECTION_TIME)->uiItems);
	for (i = CITY_SECTION_LOTS; i <= CITY_SECTION_LAYERS; i++)
	{
		AssertInt(0, pcFile->FindSection((uint16)i)->uiOffset % CITY_SECTOR_BYTES);
	}
	for (i = 0; i < 4000; i++)
	{
		x = (i * 37) % 256;
		y = (i * 53) % 192;
		ui = (size)((y >> REGION_SHIFT) * pcFile->GetHeader()->uiRegionsAcross + (x >> REGION_SHIFT));
		uiWrong += (FindCityLot((const SCityLot*)pcFile->GetItems(CITY_SECTION_LOTS), (const uint16*)pcFile->GetItems(CITY_SECTION_REGION_LOTS) + ui, (const uint16*)pcFile->GetItems(CITY_SECTION_LOT_NUMBERS), (uint16)x, (uint16)y) != pcMaker->mcLayout.GetCell(x, y)->uiLot) ? 1 : 0;
	}
	AssertSize(0, uiWrong);

	cPicture.Init();
	for (ui = 0; ui < pcMaker->mcPictures.NumPictures(); ui++)
	{
		psPicture = pcFile->FindPicture(pcMaker->mcPictures.Get(ui)->uiPattern, pcMaker->mcPictures.Get(ui)->uiTurn, pcMaker->mcPictures.Get(ui)->uiSlope);
		AssertNotNull((void*)psPicture);
		pcFile->Unpack(psPicture, &cPicture);
		pcExpected = pcStore->Get(ui);
		AssertInt(pcExpected->GetHeight(), cPicture.GetHeight());
		uiWrong += (memcmp(pcExpected->GetRow(0), cPicture.GetRow(0), (size)cPicture.GetWidth() * cPicture.GetHeight() * sizeof(uint16)) != 0) ? 1 : 0;
	}
	AssertSize(0, uiWrong);
	AssertNull((void*)pcFile->FindPicture(1, 0, 7));
	cPicture.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Each region's props from a sector's start, and what each prop is and looks
// like in every turn.
//
//////////////////////////////////////////////////////////////////////////
void TestCityFileProps(CCityMaker* pcMaker, CPictureStore* pcStore, CCityFile* pcFile)
{
	CBoardPicture			cPicture;
	CBoardPicture*			pcExpected;
	CPropTable*				pcProps;
	SPropPicture*			psColours;
	SCityRegion*			psRegion;
	const SCityPropKind*	psKind;
	const SCityPropPicture*	psPicture;
	const SClassBlock*		psBlocks;
	const SPropShape*		psShape;
	const SCityProp*		psProps;
	SClassBlock				sBlock;
	uint16					uiProps;
	uint16					uiMost;
	uint8					uiTurn;
	size					uiAll;
	size					uiWrong;
	size					ui;
	int32					iLevel;

	uiAll = 0;
	uiWrong = 0;
	uiMost = 0;
	for (ui = 0; ui < pcMaker->mcGrid.NumRegions(); ui++)
	{
		psRegion = pcMaker->mcGrid.GetRegion(ui);
		psProps = pcFile->GetRegionProps(ui, &uiProps);
		AssertSize(psRegion->asProps.NumElements(), uiProps);
		uiWrong += (memcmp(psRegion->asProps.GetData(), psProps, uiProps * sizeof(SCityProp)) != 0) ? 1 : 0;
		uiWrong += (((const uint8*)psProps - (const uint8*)pcFile->GetHeader()) % CITY_SECTOR_BYTES != 0) ? 1 : 0;
		uiMost = (uiProps > uiMost) ? uiProps : uiMost;
		uiAll += uiProps;
	}
	AssertSize(0, uiWrong);
	AssertSize(pcMaker->mcGrid.NumProps(), uiAll);
	AssertTrue(uiAll > 1000);
	AssertInt(uiMost, pcFile->GetHeader()->uiMostProps);

	pcProps = pcMaker->mcGrid.GetPropTable();
	psKind = (const SCityPropKind*)pcFile->GetItems(CITY_SECTION_PROP_KINDS);
	psBlocks = (const SClassBlock*)pcFile->GetItems(CITY_SECTION_CLASS_BLOCKS);
	AssertSize(pcProps->NumProps(), pcFile->FindSection(CITY_SECTION_PROP_KINDS)->uiItems);
	cPicture.Init();
	for (ui = 0; ui < pcProps->NumProps(); ui++)
	{
		psShape = pcProps->Get((uint16)ui);
		for (iLevel = 0; iLevel < PROP_CLASS_BLOCKS; iLevel++)
		{
			if (iLevel >= psShape->iLevels)
			{
				uiWrong += (psKind[ui].auiClassBlocks[iLevel] != CITY_CLASS_BLOCK_NONE) ? 1 : 0;
				continue;
			}
			MakeClassBlock(&psShape->asCells[iLevel], &sBlock);
			uiWrong += (memcmp(&sBlock, &psBlocks[psKind[ui].auiClassBlocks[iLevel]], sizeof(SClassBlock)) != 0) ? 1 : 0;
		}
		for (uiTurn = 0; uiTurn < PATTERN_TURNS; uiTurn++)
		{
			uiWrong += (((psKind[ui].auiHomes[uiTurn] & PROP_PLACE_MASK) != psShape->asHomes[uiTurn].x) || ((psKind[ui].auiHomes[uiTurn] >> PROP_PLACE_Y_SHIFT) != psShape->asHomes[uiTurn].y)) ? 1 : 0;
			uiWrong += (((psKind[ui].auiSizes[uiTurn] & 15) != psShape->asSizes[uiTurn].x) || ((psKind[ui].auiSizes[uiTurn] >> PROP_SIZE_DEEP_SHIFT) != psShape->asSizes[uiTurn].y)) ? 1 : 0;

			psPicture = (const SCityPropPicture*)pcFile->GetItems(CITY_SECTION_PROP_PICTURES) + psKind[ui].auiPictures[uiTurn];
			psColours = pcStore->GetPropPictures()->Get(pcStore->GetPropPictures()->Find((uint16)ui, uiTurn));
			pcExpected = pcStore->Get(pcStore->NumPatternPictures() + pcStore->GetPropPictures()->Find((uint16)ui, uiTurn));
			pcFile->Unpack(psPicture, &cPicture);
			AssertInt(pcExpected->GetWidth(), cPicture.GetWidth());
			AssertInt(pcExpected->GetHeight(), cPicture.GetHeight());
			uiWrong += (memcmp(pcExpected->GetRow(0), cPicture.GetRow(0), (size)cPicture.GetWidth() * cPicture.GetHeight() * sizeof(uint16)) != 0) ? 1 : 0;
			uiWrong += ((psPicture->iLeft != psColours->sCorner.x) || (psPicture->iTop != psColours->sCorner.y)) ? 1 : 0;
		}
	}
	AssertSize(0, uiWrong);
	cPicture.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A file cut short, or with a byte of its tables changed, is refused or
// is still good: nothing in it can lead outside it.
//
//////////////////////////////////////////////////////////////////////////
void TestCityFileBroken(void)
{
	CCityMaker				cMaker;
	CPictureStore			cStore;
	CCityFile				cGood;
	CCityFile				cBroken;
	CArrayTemplate<uint8>	auiBytes;
	CRandom					cRandom;
	CBoardPicture			cPicture;
	size					uiBytes;
	size					uiTables;
	size					uiRegions;
	size					uiAt;
	size					ui;
	size					uiRefused;
	size					auiPropTables[4][2];	//Where each section is, and its bytes.
	size					uiPicture;
	SCityProp*				psProp;
	SCityColumn*				pasColumns;
	uint16					uiProps;
	uint16					uiProp;
	uint8					uiOld;

	cMaker.Init();
	cMaker.Make(2, 112, 96);
	cStore.Init(&cMaker.mcGrid, &cMaker.mcPictures, NULL);
	AssertTrue(WriteCity(&cMaker, &cStore, NULL, TEST_SMALL_FILE));
	cStore.Kill();
	cMaker.Kill();
	cGood.Init();
	AssertTrue(cGood.Load(TEST_SMALL_FILE));
	uiBytes = cGood.GetHeader()->uiFileBytes;
	uiTables = cGood.FindSection(CITY_SECTION_CLASS_BLOCKS)->uiOffset;
	uiRegions = cGood.FindSection(CITY_SECTION_REGIONS)->uiOffset;
	auiBytes.Init();
	auiBytes.AddNum(uiBytes);
	memcpy(auiBytes.GetData(), cGood.GetHeader(), uiBytes);
	for (ui = 0; ui < 4; ui++)
	{
		auiPropTables[ui][0] = cGood.FindSection((uint16)(CITY_SECTION_PROP_KINDS + ui))->uiOffset;
		auiPropTables[ui][1] = cGood.FindSection((uint16)(CITY_SECTION_PROP_KINDS + ui))->uiItems * cGood.FindSection((uint16)(CITY_SECTION_PROP_KINDS + ui))->uiItemBytes;
	}
	cGood.GetRegionProps(0, &uiProps);
	AssertTrue(uiProps > 1);
	cGood.Kill();

	cBroken.Init();
	AssertFalse(cBroken.Load(TEST_FILE_FOLDER _FS_ "None.bin"));
	AssertFalse(LoadBytes(&cBroken, auiBytes.GetData(), uiBytes - 512));
	AssertFalse(LoadBytes(&cBroken, auiBytes.GetData(), 20));
	AssertTrue(LoadBytes(&cBroken, auiBytes.GetData(), uiBytes));

	cRandom.Init(5);
	cPicture.Init();
	uiRefused = 0;
	for (ui = 0; ui < 400; ui++)
	{
		uiAt = (size)cRandom.Next(0, (ui < 200) ? 99 : (int32)uiTables - 1);
		uiOld = *auiBytes.Get(uiAt);
		*auiBytes.Get(uiAt) = (uint8)(uiOld ^ (1 << cRandom.Next(0, 7)));
		if (LoadBytes(&cBroken, auiBytes.GetData(), uiBytes))
		{
			cBroken.Unpack((const SCityPictureEntry*)cBroken.GetItems(CITY_SECTION_PICTURES), &cPicture);
		}
		else
		{
			uiRefused++;
		}
		*auiBytes.Get(uiAt) = uiOld;
	}
	AssertTrue(uiRefused > 150);

	//What the props' tables lead to: a kind's pictures and cells, a picture's pixels, a region's list, and a prop's kind
	//and level.
	uiRefused = 0;
	for (ui = 0; ui < 400; ui++)
	{
		uiAt = auiPropTables[ui % 4][0] + (size)cRandom.Next(0, (int32)auiPropTables[ui % 4][1] - 1);
		uiOld = *auiBytes.Get(uiAt);
		*auiBytes.Get(uiAt) = (uint8)cRandom.Next(0, 255);
		if (LoadBytes(&cBroken, auiBytes.GetData(), uiBytes))
		{
			for (uiPicture = 0; uiPicture < cBroken.FindSection(CITY_SECTION_PROP_PICTURES)->uiItems; uiPicture++)
			{
				cBroken.Unpack((const SCityPropPicture*)cBroken.GetItems(CITY_SECTION_PROP_PICTURES) + uiPicture, &cPicture);
			}
		}
		else
		{
			uiRefused++;
		}
		*auiBytes.Get(uiAt) = uiOld;
	}
	AssertTrue(uiRefused > 50);
	psProp = (SCityProp*)auiBytes.Get(auiPropTables[3][0]);
	uiProp = psProp->uiProp;
	psProp->uiProp = (uint16)(uiProp + PR_Max);
	AssertFalse(LoadBytes(&cBroken, auiBytes.GetData(), uiBytes));
	psProp->uiProp = uiProp;
	psProp->uiLevel ^= 0x80;
	AssertFalse(LoadBytes(&cBroken, auiBytes.GetData(), uiBytes));
	psProp->uiLevel ^= 0x80;
	uiProp = psProp->uiColumn;
	psProp->uiColumn = 255;
	AssertFalse(LoadBytes(&cBroken, auiBytes.GetData(), uiBytes));
	psProp->uiColumn = (uint8)uiProp;
	AssertTrue(LoadBytes(&cBroken, auiBytes.GetData(), uiBytes));

	//A column's runs that go on past the end of its region's, a column with more levels than any has, and items that don't begin
	//where any do.
	pasColumns = (SCityColumn*)auiBytes.Get(uiRegions);
	uiProp = pasColumns[1].uiFirstRun;
	pasColumns[1].uiFirstRun = 65535;
	AssertFalse(LoadBytes(&cBroken, auiBytes.GetData(), uiBytes));
	pasColumns[1].uiFirstRun = uiProp;
	((SCityRun*)(((SCityRegionColumns*)pasColumns) + 1))->uiLevels += 200;
	AssertFalse(LoadBytes(&cBroken, auiBytes.GetData(), uiBytes));
	((SCityRun*)(((SCityRegionColumns*)pasColumns) + 1))->uiLevels -= 200;
	((SCitySection*)auiBytes.Get(sizeof(SCityHeader)))->uiOffset++;
	AssertFalse(LoadBytes(&cBroken, auiBytes.GetData(), uiBytes));
	((SCitySection*)auiBytes.Get(sizeof(SCityHeader)))->uiOffset--;
	AssertTrue(LoadBytes(&cBroken, auiBytes.GetData(), uiBytes));
	cPicture.Kill();
	cRandom.Kill();
	cBroken.Kill();
	auiBytes.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A pattern that leans has a picture by how it does, whatever the ground's slope is under it.
//
//////////////////////////////////////////////////////////////////////////
void TestLeaningPicture(void)
{
	SCityPattern		sPattern;
	SCityPictureEntry	asPictures[2];

	memset(&sPattern, 0, sizeof(SCityPattern));
	memset(asPictures, 0, sizeof(asPictures));
	sPattern.uiPictures = 2;
	asPictures[1].uiSlope = SLOPE_NORTH_EAST | SLOPE_SOUTH_EAST | LEAN_OVER;
	AssertPointer((void*)&asPictures[0], (void*)FindCityPicture(&sPattern, asPictures, 0, SLOPE_FLAT));
	AssertNull((void*)FindCityPicture(&sPattern, asPictures, 0, SLOPE_NORTH_EAST));
	sPattern.uiLean = asPictures[1].uiSlope;
	AssertPointer((void*)&asPictures[1], (void*)FindCityPicture(&sPattern, asPictures, 0, SLOPE_FLAT));
	AssertPointer((void*)&asPictures[1], (void*)FindCityPicture(&sPattern, asPictures, 0, SLOPE_NORTH_EAST));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestCityFile(void)
{
	CFileUtil		cFileUtil;
	CCityMaker		cMaker;
	CPictureStore	cStore;
	CCityFile		cFile;

	BeginTests();
	TestLeaningPicture();
	ObjectsInit();
	ImageChannelDescriptorInit();
	AssertTrue(cFileUtil.RemoveDir(TEST_FILE_FOLDER));
	AssertTrue(cFileUtil.TouchDir(TEST_FILE_FOLDER));

	cMaker.Init();
	cMaker.Make(3, 256, 192);
	cStore.Init(&cMaker.mcGrid, &cMaker.mcPictures, NULL);
	TestCityFormatSizes();
	AssertTrue(WriteCity(&cMaker, &cStore, NULL, TEST_CITY_FILE));
	cFile.Init();
	AssertTrue(cFile.Load(TEST_CITY_FILE));
	TestCityFileReadBack(&cMaker, &cStore, &cFile);
	TestCityFileProps(&cMaker, &cStore, &cFile);
	cFile.Kill();
	TestCityFileBroken();
	cStore.Kill();
	cMaker.Kill();

	ImageChannelDescriptorKill();
	ObjectsKill(false);
	TestStatistics();
}

