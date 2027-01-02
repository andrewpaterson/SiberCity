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
#include "SiberCityLib/CityMaker.h"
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
	AssertSize(3, offsetof(SCityPattern, uiLean));
	AssertSize(12, offsetof(SCityPropKind, auiSizes));
	AssertSize(26, offsetof(SCityHeader, uiLargestRegion));
}


//////////////////////////////////////////////////////////////////////////
//
// Everything read back is what was made.
//
//////////////////////////////////////////////////////////////////////////
void TestCityFileReadBack(CCity* pcCity, CCityFile* pcFile)
{
	SCityRegion*				psRegion;
	STurnedPattern				sPattern;
	const SCityRun*				psRun;
	const SCityPattern*			psPattern;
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
	for (ui = 0; ui < pcCity->GetGrid()->NumRegions(); ui++)
	{
		psRegion = pcCity->GetGrid()->GetRegion(ui);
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
		sPattern = pcCity->GetGrid()->GetPattern(x, y, z);
		uiWrong += (((psRun != NULL) ? psRun->uiPattern : PATTERN_AIR) != sPattern.uiPattern) ? 1 : 0;
		uiWrong += ((psRun != NULL) && ((psRun->uiTurn >> RUN_LOOK_SHIFT) != sPattern.uiLook)) ? 1 : 0;
		uiLooks += (sPattern.uiLook != 0) ? 1 : 0;
	}
	AssertTrue(uiLooks > 50);
	AssertSize(0, uiWrong);

	for (ui = 0; ui < pcCity->GetPatterns()->NumPatterns(); ui++)
	{
		psPattern = (const SCityPattern*)pcFile->GetItems(CITY_SECTION_PATTERNS) + ui;
		uiWrong += (pcCity->GetPatterns()->GetLean((uint16)ui) != psPattern->uiLean) ? 1 : 0;
		if (psPattern->uiClassBlock == CITY_CLASS_BLOCK_NONE)
		{
			uiWrong += (GetOnlyClass(pcCity->GetPatterns()->Get((uint16)ui)) != psPattern->uiOnlyClass) ? 1 : 0;
		}
		else
		{
			MakeClassBlock(pcCity->GetPatterns()->Get((uint16)ui), &sBlock);
			uiWrong += (memcmp(&sBlock, (const SClassBlock*)pcFile->GetItems(CITY_SECTION_CLASS_BLOCKS) + psPattern->uiClassBlock, sizeof(SClassBlock)) != 0) ? 1 : 0;
		}
	}
	AssertSize(0, uiWrong);

	//What the simulation has.  Each starts a sector.
	AssertSection(pcFile, CITY_SECTION_LOTS, pcCity->GetRecords()->GetLot(0), pcCity->GetRecords()->NumLots());
	AssertSection(pcFile, CITY_SECTION_NODES, pcCity->GetRoads()->GetNode(0), pcCity->GetRoads()->NumNodes());
	AssertSection(pcFile, CITY_SECTION_EDGES, pcCity->GetRoads()->GetEdge(0), pcCity->GetRoads()->NumEdges());
	AssertTrue(memcmp(pcCity->GetRecords()->GetLayers()->GetData(), pcFile->GetItems(CITY_SECTION_LAYERS), pcCity->GetRecords()->GetLayers()->NumElements()) == 0);
	AssertSize(pcCity->GetLayout()->GetLines()->NumElements(), pcFile->FindSection(CITY_SECTION_LINES)->uiItems);
	AssertSection(pcFile, CITY_SECTION_LINES, pcCity->GetRecords()->GetLines()->GetData(), pcCity->GetRecords()->GetLines()->NumElements());
	AssertSize(pcCity->GetLayout()->GetStations()->NumElements(), pcFile->FindSection(CITY_SECTION_STATIONS)->uiItems);
	AssertSection(pcFile, CITY_SECTION_STATIONS, pcCity->GetRecords()->GetStations()->GetData(), pcCity->GetRecords()->GetStations()->NumElements());
	AssertSection(pcFile, CITY_SECTION_ROOMS, pcCity->GetRooms()->GetRoom(0), pcCity->GetRooms()->NumRooms());
	AssertSection(pcFile, CITY_SECTION_HOMES, pcCity->GetRooms()->GetHome(0), pcCity->GetRooms()->NumHomes());
	AssertSection(pcFile, CITY_SECTION_GROUND_LAYERS, pcCity->GetGrid()->GetLayers()->GetTable()->GetData(), pcCity->GetGrid()->GetLayers()->GetTable()->NumElements());
	AssertSection(pcFile, CITY_SECTION_GROUND, pcCity->GetGrid()->GetLayers()->GetSamples()->GetData(), pcCity->GetGrid()->GetLayers()->GetSamples()->NumElements());
	AssertTrue(pcFile->FindSection(CITY_SECTION_GROUND)->uiItems > 0);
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
		uiWrong += (FindCityLot((const SCityLot*)pcFile->GetItems(CITY_SECTION_LOTS), (const uint16*)pcFile->GetItems(CITY_SECTION_REGION_LOTS) + ui, (const uint16*)pcFile->GetItems(CITY_SECTION_LOT_NUMBERS), (uint16)x, (uint16)y) != pcCity->GetLayout()->GetCell(x, y)->uiLot) ? 1 : 0;
	}
	AssertSize(0, uiWrong);
}


//////////////////////////////////////////////////////////////////////////
//
// Each region's props from a sector's start, and what each prop is in every
// turn.
//
//////////////////////////////////////////////////////////////////////////
void TestCityFileProps(CCity* pcCity, CCityFile* pcFile)
{
	CPropTable*				pcProps;
	SCityRegion*			psRegion;
	const SCityPropKind*	psKind;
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
	for (ui = 0; ui < pcCity->GetGrid()->NumRegions(); ui++)
	{
		psRegion = pcCity->GetGrid()->GetRegion(ui);
		psProps = pcFile->GetRegionProps(ui, &uiProps);
		AssertSize(psRegion->asProps.NumElements(), uiProps);
		uiWrong += (memcmp(psRegion->asProps.GetData(), psProps, uiProps * sizeof(SCityProp)) != 0) ? 1 : 0;
		uiWrong += (((const uint8*)psProps - (const uint8*)pcFile->GetHeader()) % CITY_SECTOR_BYTES != 0) ? 1 : 0;
		uiMost = (uiProps > uiMost) ? uiProps : uiMost;
		uiAll += uiProps;
	}
	AssertSize(0, uiWrong);
	AssertSize(pcCity->GetGrid()->NumProps(), uiAll);
	AssertTrue(uiAll > 1000);
	AssertInt(uiMost, pcFile->GetHeader()->uiMostProps);

	pcProps = pcCity->GetGrid()->GetPropTable();
	psKind = (const SCityPropKind*)pcFile->GetItems(CITY_SECTION_PROP_KINDS);
	psBlocks = (const SClassBlock*)pcFile->GetItems(CITY_SECTION_CLASS_BLOCKS);
	AssertSize(pcProps->NumProps(), pcFile->FindSection(CITY_SECTION_PROP_KINDS)->uiItems);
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
		}
	}
	AssertSize(0, uiWrong);
}


//////////////////////////////////////////////////////////////////////////
//
// A file cut short, or with a byte of its tables changed, is refused or
// is still good: nothing in it can lead outside it.
//
//////////////////////////////////////////////////////////////////////////
void TestCityFileBroken(void)
{
	static const uint16		auiPropSections[3] = {CITY_SECTION_PROP_KINDS, CITY_SECTION_PROP_INDEX, CITY_SECTION_PROPS};
	CCity					cCity;
	CCityFile				cGood;
	CCityFile				cBroken;
	CArrayTemplate<uint8>	auiBytes;
	CRandom					cRandom;
	size					uiBytes;
	size					uiTables;
	size					uiRegions;
	size					uiLayers;
	size					uiAt;
	size					ui;
	size					uiRefused;
	const SCitySection*		psSection;
	size					auiPropTables[3][2];	//Where each section is, and its bytes.
	SCityProp*				psProp;
	SCityColumn*				pasColumns;
	SCityGroundLayer*		psLayer;
	uint16					uiProps;
	uint16					uiProp;
	uint8					uiOld;

	cCity.Init();
	MakeCity(&cCity, 2, 112, 96);
	AssertTrue(WriteCity(&cCity, NULL, TEST_SMALL_FILE));
	cCity.Kill();
	cGood.Init();
	AssertTrue(cGood.Load(TEST_SMALL_FILE));
	uiBytes = cGood.GetHeader()->uiFileBytes;
	uiTables = cGood.FindSection(CITY_SECTION_CLASS_BLOCKS)->uiOffset;
	uiRegions = cGood.FindSection(CITY_SECTION_REGIONS)->uiOffset;
	uiLayers = cGood.FindSection(CITY_SECTION_GROUND_LAYERS)->uiOffset;
	auiBytes.Init();
	auiBytes.AddNum(uiBytes);
	memcpy(auiBytes.GetData(), cGood.GetHeader(), uiBytes);
	for (ui = 0; ui < 3; ui++)
	{
		psSection = cGood.FindSection(auiPropSections[ui]);
		auiPropTables[ui][0] = psSection->uiOffset;
		auiPropTables[ui][1] = (size)psSection->uiItems * psSection->uiItemBytes;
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
	uiRefused = 0;
	for (ui = 0; ui < 400; ui++)
	{
		uiAt = (size)cRandom.Next(0, (ui < 200) ? 99 : (int32)uiTables - 1);
		uiOld = *auiBytes.Get(uiAt);
		*auiBytes.Get(uiAt) = (uint8)(uiOld ^ (1 << cRandom.Next(0, 7)));
		uiRefused += LoadBytes(&cBroken, auiBytes.GetData(), uiBytes) ? 0 : 1;
		*auiBytes.Get(uiAt) = uiOld;
	}
	AssertTrue(uiRefused > 150);

	//What the props' tables lead to: a kind's cells, a region's list, and a prop's kind and level.
	uiRefused = 0;
	for (ui = 0; ui < 400; ui++)
	{
		uiAt = auiPropTables[ui % 3][0] + (size)cRandom.Next(0, (int32)auiPropTables[ui % 3][1] - 1);
		uiOld = *auiBytes.Get(uiAt);
		*auiBytes.Get(uiAt) = (uint8)cRandom.Next(0, 255);
		uiRefused += LoadBytes(&cBroken, auiBytes.GetData(), uiBytes) ? 0 : 1;
		*auiBytes.Get(uiAt) = uiOld;
	}
	AssertTrue(uiRefused > 50);
	psProp = (SCityProp*)auiBytes.Get(auiPropTables[2][0]);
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

	//A layer that isn't of any ground, and one place too few that it's known at.
	psLayer = (SCityGroundLayer*)auiBytes.Get(uiLayers);
	uiProp = psLayer->uiKind;
	psLayer->uiKind = FK_Asphalt;
	AssertFalse(LoadBytes(&cBroken, auiBytes.GetData(), uiBytes));
	psLayer->uiKind = uiProp;
	AssertTrue(LoadBytes(&cBroken, auiBytes.GetData(), uiBytes));
	for (ui = 0; ((SCitySection*)auiBytes.Get(sizeof(SCityHeader)))[ui].uiSection != CITY_SECTION_GROUND; ui++)
	{
	}
	((SCitySection*)auiBytes.Get(sizeof(SCityHeader)))[ui].uiItems--;
	AssertFalse(LoadBytes(&cBroken, auiBytes.GetData(), uiBytes));
	((SCitySection*)auiBytes.Get(sizeof(SCityHeader)))[ui].uiItems++;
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
	cRandom.Kill();
	cBroken.Kill();
	auiBytes.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestCityFile(void)
{
	CFileUtil		cFileUtil;
	CCity			cCity;
	CCityFile		cFile;
	int32			i;

	BeginTests();
	ObjectsInit();
	ImageChannelDescriptorInit();
	AssertTrue(cFileUtil.RemoveDir(TEST_FILE_FOLDER));
	AssertTrue(cFileUtil.TouchDir(TEST_FILE_FOLDER));

	cCity.Init();
	MakeCity(&cCity, 3, 256, 192);
	TestCityFormatSizes();

	//Higher than a byte can say.
	for (i = 0; i < cCity.GetGrid()->GetWidth() * cCity.GetGrid()->GetDepth(); i++)
	{
		cCity.GetGrid()->GetColumn(i % cCity.GetGrid()->GetWidth(), i / cCity.GetGrid()->GetWidth())->uiBase += 2000;
	}
	AssertTrue(WriteCity(&cCity, NULL, TEST_CITY_FILE));
	cFile.Init();
	AssertTrue(cFile.Load(TEST_CITY_FILE));
	TestCityFileReadBack(&cCity, &cFile);
	TestCityFileProps(&cCity, &cFile);
	cFile.Kill();
	TestCityFileBroken();
	cCity.Kill();

	ImageChannelDescriptorKill();
	ObjectsKill(false);
	TestStatistics();
}

