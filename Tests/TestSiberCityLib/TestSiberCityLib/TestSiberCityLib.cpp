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
#include <stdio.h>
#include "BaseLib/LeakDetector.h"
#include "BaseLib/TypeNames.h"
#include "BaseLib/TypeConverter.h"
#include "BaseLib/GlobalMemory.h"
#include "BaseLib/GlobalDataTypesIO.h"
#include "BaseLib/StringHelper.h"
#include "TestLib/Assert.h"


//Every suite, in the order they're run.  One that isn't here isn't run.
#define TEST_SUITES(SUITE) \
	SUITE(TestCityLayout) \
	SUITE(TestCityChance) \
	SUITE(TestCityNames) \
	SUITE(TestCityPlanner) \
	SUITE(TestCityLifts) \
	SUITE(TestCityCalls) \
	SUITE(TestCityLines) \
	SUITE(TestCityMap) \
	SUITE(TestFinePattern) \
	SUITE(TestCityGrid) \
	SUITE(TestColourPicture) \
	SUITE(TestPropPictures) \
	SUITE(TestPropGroups) \
	SUITE(TestPictureReader) \
	SUITE(TestPeopleNames) \
	SUITE(TestPeoplePictures) \
	SUITE(TestProps) \
	SUITE(TestCityNumbers) \
	SUITE(TestVehicleColours) \
	SUITE(TestStreetBuilder) \
	SUITE(TestStreetFittings) \
	SUITE(TestPictures) \
	SUITE(TestPictureScreen) \
	SUITE(TestFacades) \
	SUITE(TestGroundSlabs) \
	SUITE(TestOutdoors) \
	SUITE(TestCityFile) \
	SUITE(TestCityArea) \
	SUITE(TestAreaSteps) \
	SUITE(TestAreaUnderGround) \
	SUITE(TestAreaChanges) \
	SUITE(TestAreaDrawer) \
	SUITE(TestAreaGrass) \
	SUITE(TestAreaEnlarger) \
	SUITE(TestWindows) \
	SUITE(TestWindowsOpen) \
	SUITE(TestWindowClimbs) \
	SUITE(TestFireEscapes) \
	SUITE(TestBalconies) \
	SUITE(TestShacks) \
	SUITE(TestRoomAir) \
	SUITE(TestFansDrawn) \
	SUITE(TestRoomSmoke) \
	SUITE(TestCityAiring) \
	SUITE(TestShotMarks) \
	SUITE(TestHeadlights) \
	SUITE(TestScreenLight) \
	SUITE(TestLevelGauge) \
	SUITE(TestViewFit) \
	SUITE(TestAirSheet) \
	SUITE(TestCityWind) \
	SUITE(TestCityWeather) \
	SUITE(TestStreetAir) \
	SUITE(TestCityAir) \
	SUITE(TestWindArrows) \
	SUITE(TestWayLines) \
	SUITE(TestWindLitter) \
	SUITE(TestCellLines) \
	SUITE(TestDepthView) \
	SUITE(TestCitySmoke) \
	SUITE(TestLiveFlames) \
	SUITE(TestCandleFlames) \
	SUITE(TestSwaySprings) \
	SUITE(TestHangingThings) \
	SUITE(TestHedgePieces) \
	SUITE(TestSmallPlants) \
	SUITE(TestSmoothMovers) \
	SUITE(TestCityTour) \
	SUITE(TestCityView) \
	SUITE(TestMoverOrder) \
	SUITE(TestWorkMovements) \
	SUITE(TestThingsInUse) \
	SUITE(TestVendingMachines) \
	SUITE(TestCitySimulation) \
	SUITE(TestCityTraffic) \
	SUITE(TestTrafficWeaving) \
	SUITE(TestTrafficOvertaking) \
	SUITE(TestBuildingBuilder) \
	SUITE(TestCityRooms) \
	SUITE(TestRoomParts) \
	SUITE(TestRoomFurnisher) \
	SUITE(TestIndoorWays) \
	SUITE(TestCityHomes) \
	SUITE(TestCityShops) \
	SUITE(TestCityStores) \
	SUITE(TestCityLoads) \
	SUITE(TestCarPools) \
	SUITE(TestCityBins) \
	SUITE(TestCityWork) \
	SUITE(TestCityTrouble) \
	SUITE(TestCityFights) \
	SUITE(TestCityGangs) \
	SUITE(TestCityProtection) \
	SUITE(TestCityFeuds) \
	SUITE(TestCityLaw) \
	SUITE(TestCityJobs) \
	SUITE(TestCityStalls) \
	SUITE(TestCitySeats) \
	SUITE(TestCityCouples) \
	SUITE(TestCityBelongings) \
	SUITE(TestCityCards) \
	SUITE(TestDebugCard) \
	SUITE(TestCityDeciding) \
	SUITE(TestCityPostsFar) \
	SUITE(TestCityWorking) \
	SUITE(TestCityPostsFull) \
	SUITE(TestCityPostsNoOffice) \
	SUITE(TestParkingPlaces) \
	SUITE(TestScooterBays) \
	SUITE(TestTwoVehicles) \
	SUITE(TestCityChildren) \
	SUITE(TestCityFoodOrders) \
	SUITE(TestDriveWays) \
	SUITE(TestCityDrives) \
	SUITE(TestCityDeliveries) \
	SUITE(TestCityDealers) \
	SUITE(TestVehicleDoors) \
	SUITE(TestServiceParking) \
	SUITE(TestCityRides) \
	SUITE(TestBusCrews) \
	SUITE(TestCarInsides) \
	SUITE(TestLiftCars) \
	SUITE(TestStairs) \
	SUITE(TestGlassLifts) \
	SUITE(TestGoodsLifts) \
	SUITE(TestOutsiderWork) \
	SUITE(TestCityFares) \
	SUITE(TestStationStaff) \
	SUITE(TestCityVisitors) \
	SUITE(TestLifeOnBoard) \
	SUITE(TestCarriers) \
	SUITE(TestServiceHours) \
	SUITE(TestCityLayers) \
	SUITE(TestCityRoutes) \
	SUITE(TestCityPassing) \
	SUITE(TestCityOwners) \
	SUITE(TestCityPrison) \
	SUITE(TestCitySlum) \
	SUITE(TestCityMoney) \
	SUITE(TestCityOrders) \
	SUITE(TestCityFailing) \
	SUITE(TestCityHiring) \
	SUITE(TestCityBreaking) \
	SUITE(TestCityLending) \
	SUITE(TestCityLosing) \
	SUITE(TestCityRoadside) \
	SUITE(TestCityMeals) \
	SUITE(TestCityOnCall) \
	SUITE(TestCityPastimes) \
	SUITE(TestCityOutdoors) \
	SUITE(TestCityRunning) \
	SUITE(TestCityInvites) \
	SUITE(TestCityAppointments) \
	SUITE(TestCityTalk) \
	SUITE(TestCityThreads) \
	SUITE(TestCityOnlookers) \
	SUITE(TestCityHabits) \
	SUITE(TestCityHurt) \
	SUITE(TestCityAccidents) \
	SUITE(TestCityCarThefts) \
	SUITE(TestCityWeapons) \
	SUITE(TestCityEnforcers) \
	SUITE(TestCityCrimes) \
	SUITE(TestCityPickPockets) \
	SUITE(TestCityGrief) \
	SUITE(TestCityClinics) \
	SUITE(TestCityTogether) \
	SUITE(TestCityStanding) \
	SUITE(TestCityPods) \
	SUITE(TestCityLettingOut) \
	SUITE(TestCityDashing) \
	SUITE(TestCityDoors) \
	SUITE(TestCityPeopleFile) \
	SUITE(TestSavedCity) \
	SUITE(TestSavedCitySafe) \
	SUITE(TestTrafficSaved) \
	SUITE(TestWalkersSaved) \
	SUITE(TestWayPoints) \
	SUITE(TestGroundMaker) \
	SUITE(TestCityGround) \
	SUITE(TestGroundEdges) \
	SUITE(TestGroundLayers) \
	SUITE(TestCityTrees) \
	SUITE(TestCityRecords) \
	SUITE(TestProgramOptions)


#define DECLARE_SUITE(NAME)	void NAME(void);
#define SUITE_ROW(NAME)		{#NAME, NAME},


struct STestSuite
{
	const char*	szName;
	void		(*Func)(void);
};


TEST_SUITES(DECLARE_SUITE)


static const STestSuite	gasSuites[] =
{
	TEST_SUITES(SUITE_ROW)
};


#define NUM_SUITES	(sizeof(gasSuites) / sizeof(STestSuite))


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static const STestSuite* FindSuite(const char* szName)
{
	size	ui;

	for (ui = 0; ui < NUM_SUITES; ui++)
	{
		if (StringCompare(gasSuites[ui].szName, szName) == 0)
		{
			return &gasSuites[ui];
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Runs all the suites, or those named, in the order of the table.  A name
// that's no suite's runs none of them.  Run from its own folder: it writes
// to Output there, so two runs at once need a folder each.
//
//////////////////////////////////////////////////////////////////////////
int __cdecl main(int argc, char* argv[])
{
	int		iResult;
	size	ui;
	int		i;
	bool	bRun;

	for (i = 1; i < argc; i++)
	{
		if (FindSuite(argv[i]) == NULL)
		{
			printf("There's no suite %s\n", argv[i]);
			return 2;
		}
	}

	BreakOnAllocation(0);
	InitTotalStatistics();

	TypesInit();
	TypeConverterInit();
	MemoryInit();
	DataIOInit();

	for (ui = 0; ui < NUM_SUITES; ui++)
	{
		bRun = argc == 1;
		for (i = 1; i < argc; i++)
		{
			bRun = bRun || (FindSuite(argv[i]) == &gasSuites[ui]);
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

