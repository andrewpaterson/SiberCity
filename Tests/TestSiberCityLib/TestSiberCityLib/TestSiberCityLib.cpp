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
#include "BaseLib/LeakDetector.h"
#include "BaseLib/TypeNames.h"
#include "BaseLib/TypeConverter.h"
#include "BaseLib/GlobalMemory.h"
#include "BaseLib/GlobalDataTypesIO.h"
#include "TestLib/Assert.h"


void TestCityLayout(void);
void TestCityPlanner(void);
void TestCityLines(void);
void TestCityMap(void);
void TestFinePattern(void);
void TestCityGrid(void);
void TestPropPictures(void);
void TestPropGroups(void);
void TestPictureReader(void);
void TestPeoplePictures(void);
void TestProps(void);
void TestVehicleColours(void);
void TestStreetBuilder(void);
void TestStreetFittings(void);
void TestPictures(void);
void TestPictureScreen(void);
void TestFacades(void);
void TestGroundSlabs(void);
void TestOutdoors(void);
void TestCityFile(void);
void TestCityArea(void);
void TestAreaChanges(void);
void TestShownPicture(void);
void TestLevelGauge(void);
void TestCitySimulation(void);
void TestCityTraffic(void);
void TestBuildingBuilder(void);
void TestCityRooms(void);
void TestRoomParts(void);
void TestRoomFurnisher(void);
void TestIndoorWays(void);
void TestCityHomes(void);
void TestCityShops(void);
void TestCityWork(void);
void TestCityFights(void);
void TestCityStalls(void);
void TestCityCouples(void);
void TestCityTrouble(void);
void TestServiceParking(void);
void TestCityRides(void);
void TestCityLayers(void);
void TestCityRoutes(void);
void TestCityPassing(void);
void TestCityRoadside(void);
void TestCityMeals(void);
void TestCityOutdoors(void);
void TestCityInvites(void);
void TestCityTalk(void);
void TestCityOnlookers(void);
void TestCityHabits(void);
void TestCityTogether(void);
void TestCityStanding(void);
void TestCityPods(void);
void TestCityLettingOut(void);
void TestCityDashing(void);
void TestCityPeopleFile(void);
void TestGroundMaker(void);
void TestCityRecords(void);


struct STestSuite
{
	const char*	szName;
	void		(*Func)(void);
};


static const STestSuite	gasSuites[] =
{
	{"TestCityLayout",	TestCityLayout},
	{"TestCityPlanner",	TestCityPlanner},
	{"TestCityLines",	TestCityLines},
	{"TestCityMap",	TestCityMap},
	{"TestFinePattern",	TestFinePattern},
	{"TestCityGrid",	TestCityGrid},
	{"TestPropPictures",	TestPropPictures},
	{"TestPropGroups",	TestPropGroups},
	{"TestPictureReader",	TestPictureReader},
	{"TestPeoplePictures",	TestPeoplePictures},
	{"TestProps",	TestProps},
	{"TestVehicleColours",	TestVehicleColours},
	{"TestStreetBuilder",	TestStreetBuilder},
	{"TestStreetFittings",	TestStreetFittings},
	{"TestPictures",	TestPictures},
	{"TestPictureScreen",	TestPictureScreen},
	{"TestFacades",	TestFacades},
	{"TestGroundSlabs",	TestGroundSlabs},
	{"TestOutdoors",	TestOutdoors},
	{"TestCityFile",	TestCityFile},
	{"TestCityArea",	TestCityArea},
	{"TestAreaChanges",	TestAreaChanges},
	{"TestShownPicture",	TestShownPicture},
	{"TestLevelGauge",	TestLevelGauge},
	{"TestCitySimulation",	TestCitySimulation},
	{"TestCityTraffic",	TestCityTraffic},
	{"TestBuildingBuilder",	TestBuildingBuilder},
	{"TestCityRooms",		TestCityRooms},
	{"TestRoomParts",		TestRoomParts},
	{"TestRoomFurnisher",	TestRoomFurnisher},
	{"TestIndoorWays",	TestIndoorWays},
	{"TestCityHomes",	TestCityHomes},
	{"TestCityShops",	TestCityShops},
	{"TestCityWork",	TestCityWork},
	{"TestCityTrouble",	TestCityTrouble},
	{"TestCityFights",	TestCityFights},
	{"TestCityStalls",	TestCityStalls},
	{"TestCityCouples",	TestCityCouples},
	{"TestServiceParking",	TestServiceParking},
	{"TestCityRides",	TestCityRides},
	{"TestCityLayers",	TestCityLayers},
	{"TestCityRoutes",	TestCityRoutes},
	{"TestCityPassing",	TestCityPassing},
	{"TestCityRoadside",	TestCityRoadside},
	{"TestCityMeals",	TestCityMeals},
	{"TestCityOutdoors",	TestCityOutdoors},
	{"TestCityInvites",	TestCityInvites},
	{"TestCityTalk",	TestCityTalk},
	{"TestCityOnlookers",	TestCityOnlookers},
	{"TestCityHabits",	TestCityHabits},
	{"TestCityTogether",	TestCityTogether},
	{"TestCityStanding",	TestCityStanding},
	{"TestCityPods",	TestCityPods},
	{"TestCityLettingOut",	TestCityLettingOut},
	{"TestCityDashing",	TestCityDashing},
	{"TestCityPeopleFile",	TestCityPeopleFile},
	{"TestGroundMaker",	TestGroundMaker},
	{"TestCityRecords",	TestCityRecords},
};


//////////////////////////////////////////////////////////////////////////
//
// Runs all the suites, or those named.  Run from its own folder: it writes
// to Output there, so two runs at once need a folder each.
//
//////////////////////////////////////////////////////////////////////////
int __cdecl main(int argc, char* argv[])
{
	int		iResult;
	size	ui;
	int		i;
	bool	bRun;

	BreakOnAllocation(0);
	InitTotalStatistics();

	TypesInit();
	TypeConverterInit();
	MemoryInit();
	DataIOInit();

	for (ui = 0; ui < sizeof(gasSuites) / sizeof(gasSuites[0]); ui++)
	{
		bRun = argc == 1;
		for (i = 1; i < argc; i++)
		{
			bRun = bRun || (strcmp(argv[i], gasSuites[ui].szName) == 0);
		}
		if (bRun)
		{
			gasSuites[ui].Func();
		}
	}

	DataIOKill();
	MemoryKill();
	TypeConverterKill();
	TypesKill();

	iResult = TestTotalStatistics();
	LeakDetection();
	return iResult;
}

