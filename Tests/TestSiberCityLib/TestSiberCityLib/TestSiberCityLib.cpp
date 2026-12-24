/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela TestSiberCityLib

Codaphela TestSiberCityLib is free software: you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela TestSiberCityLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with Codaphela TestSiberCityLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include "BaseLib/LeakDetector.h"
#include "BaseLib/TypeNames.h"
#include "BaseLib/TypeConverter.h"
#include "BaseLib/GlobalMemory.h"
#include "BaseLib/GlobalDataTypesIO.h"
#include "TestLib/Assert.h"


void TestCityLayout(void);
void TestCityPlanner(void);
void TestCityMap(void);
void TestFinePattern(void);
void TestCityGrid(void);
void TestPropPictures(void);
void TestPeoplePictures(void);
void TestProps(void);
void TestStreetBuilder(void);
void TestPictures(void);
void TestPictureScreen(void);
void TestFacades(void);
void TestCityFile(void);
void TestCityArea(void);
void TestCitySimulation(void);
void TestBuildingBuilder(void);
void TestGroundMaker(void);
void TestCityRecords(void);


//////////////////////////////////////////////////////////////////////////
//
// Run from its own folder: it writes to Output there.
//
//////////////////////////////////////////////////////////////////////////
int __cdecl main(void)
{
	int iResult;

	BreakOnAllocation(0);
	InitTotalStatistics();

	TypesInit();
	TypeConverterInit();
	MemoryInit();
	DataIOInit();

	TestCityLayout();
	TestCityPlanner();
	TestCityMap();
	TestFinePattern();
	TestCityGrid();
	TestPropPictures();
	TestPeoplePictures();
	TestProps();
	TestStreetBuilder();
	TestPictures();
	TestPictureScreen();
	TestFacades();
	TestCityFile();
	TestCityArea();
	TestCitySimulation();
	TestBuildingBuilder();
	TestGroundMaker();
	TestCityRecords();

	DataIOKill();
	MemoryKill();
	TypeConverterKill();
	TypesKill();

	iResult = TestTotalStatistics();
	LeakDetection();
	return iResult;
}

