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
#include "BaseLib/FileUtil.h"
#include "BaseLib/Logger.h"
#include "BaseLib/LogString.h"
#include "SiberCityLib/CityMaker.h"
#include "SiberCityLib/SavedCity.h"
#include "StandardLib/Objects.h"
#include "SupportLib/ImageChannel.h"
#include "TestLib/Assert.h"
#include "TestCityHelpers.h"
#include "TestCityParts.h"


#define TEST_SAVED_FOLDER	"Output" _FS_ "SavedCity"
#define TEST_SAVED_SEED		15
#define TEST_SAVED_SIZE		384
#define TEST_SAVED_PEOPLE	900
#define TEST_SAVED_HOURS	3		//That it goes on for after it's loaded, and is compared in.


//////////////////////////////////////////////////////////////////////////
//
// The first part that differs is named.
//
//////////////////////////////////////////////////////////////////////////
static void AssertSameParts(const SCityParted* psExpected, const SCityParted* psActual)
{
	int32	i;

	for (i = 0; (i < CP_Max - 1) && (psExpected->auiHashes[i] == psActual->auiHashes[i]); i++)
	{
	}
	AssertString((psExpected->auiHashes[i] == psActual->auiHashes[i]) ? "" : GetCityPartName(i), "");
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static void TickTimes(CCitySimulation* pcSimulation, int32 iTicks)
{
	int32	i;

	for (i = 0; i < iTicks; i++)
	{
		pcSimulation->Tick();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The same city goes the same way whether it's saved on the way or not, and however many threads it has.  Loaded, it's as it
// was when it was saved, and hours later it's still as it is if it never was.
//
//////////////////////////////////////////////////////////////////////////
static void TestCityGoesOn(CSavedCity* pcSaved, CCity* pcCity, int32 iMinute, int32 iTicks, int32 iTicksInMinute)
{
	Ptr<CCitySimulation>	pSimulation;
	SCityParted				sExpected;
	SCityParted				asLater[TEST_SAVED_HOURS];
	SCityParted				sActual;
	SSavedView				sView;
	size					uiRoots;
	int32					iDay;
	int32					iMinuteSaved;
	int32					i;

	AssertInt(SO_Opened, pcSaved->Open(TEST_SAVED_FOLDER, DS_No));
	AssertFalse(pcSaved->IsAny());
	memset(&sView, 0, sizeof(SSavedView));
	pSimulation = OPMalloc<CCitySimulation>(pcCity, iMinute, (size)TEST_SAVED_PEOPLE);
	ShowWholeCity(pSimulation->GetBehaviour(), pcCity);
	TickTimes(&pSimulation, iTicks);
	FindParted(&sExpected, pcCity, &pSimulation);
	for (i = 0; i < TEST_SAVED_HOURS; i++)
	{
		TickTimes(&pSimulation, 60 * TICKS_IN_MINUTE);
		FindParted(&asLater[i], pcCity, &pSimulation);
	}
	pSimulation = NULL;

	pSimulation = OPMalloc<CCitySimulation>(pcCity, iMinute, (size)TEST_SAVED_PEOPLE, (size)TRAFFIC_VEHICLES_MOST, 3);
	ShowWholeCity(pSimulation->GetBehaviour(), pcCity);
	TickTimes(&pSimulation, iTicks / 3);
	AssertTrue(pcSaved->Save(pSimulation, &sView, true));
	uiRoots = ORoot()->NumObjects();
	TickTimes(&pSimulation, iTicks - iTicks / 3);
	FindParted(&sActual, pcCity, &pSimulation);
	AssertSameParts(&sExpected, &sActual);
	AssertTrue(pSimulation->GetBehaviour()->NumOut() > 20);
	AssertInt(iTicksInMinute, pSimulation->GetBehaviour()->GetTicksInMinute());

	AssertTrue(pcSaved->Save(pSimulation, &sView, true));
	AssertInt((int32)uiRoots, (int32)ORoot()->NumObjects());
	FindParted(&sActual, pcCity, &pSimulation);
	AssertSameParts(&sExpected, &sActual);
	iDay = pSimulation->GetDay();
	iMinuteSaved = pSimulation->GetMinute();
	TickTimes(&pSimulation, 40);
	pSimulation = NULL;
	AssertTrue(pcSaved->Close());		//What happened after it was saved is lost.

	AssertInt(SO_Opened, pcSaved->Open(TEST_SAVED_FOLDER, DS_No));
	AssertTrue(pcSaved->IsAny());
	pSimulation = pcSaved->Load(&sView);
	AssertTrue(pSimulation.IsNotNull());
	RemakeCity(pcCity, pSimulation->GetRecipe());
	AssertTrue(pSimulation->GoOn(pcCity, 3));
	FindParted(&sActual, pcCity, &pSimulation);
	AssertSameParts(&sExpected, &sActual);
	AssertInt(iDay, pSimulation->GetDay());
	AssertInt(iMinuteSaved, pSimulation->GetMinute());
	for (i = 0; i < TEST_SAVED_HOURS; i++)
	{
		TickTimes(&pSimulation, 60 * TICKS_IN_MINUTE);
		FindParted(&sActual, pcCity, &pSimulation);
		AssertSameParts(&asLater[i], &sActual);
	}
	AssertInt((iMinuteSaved + 60 * TEST_SAVED_HOURS) % MINUTES_IN_DAY, pSimulation->GetMinute());
	AssertInt(iDay + (iMinuteSaved + 60 * TEST_SAVED_HOURS) / MINUTES_IN_DAY, pSimulation->GetDay());
	pSimulation = NULL;
	AssertTrue(pcSaved->Close());
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static void EmptyFolder(void)
{
	CFileUtil	cFileUtil;

	cFileUtil.RemoveDir(TEST_SAVED_FOLDER);
	AssertTrue(cFileUtil.TouchDir(TEST_SAVED_FOLDER));
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void TestSavedCity(void)
{
	CFileUtil	cFileUtil;
	CSavedCity	cSaved;
	CCity		cCity;

	BeginTests();
	ImageChannelDescriptorInit();
	cCity.Init();
	MakeCity(&cCity, TEST_SAVED_SEED, TEST_SAVED_SIZE, TEST_SAVED_SIZE);
	gcLogger.Info2("The city's hash, which is to be the same on every build, is ", IntToString((int32)cCity.GetHash()), NULL);
	cSaved.Init();

	EmptyFolder();
	TestCityGoesOn(&cSaved, &cCity, 7 * 60 + 30, 47 * TICKS_IN_MINUTE + 11, 11);					//In the middle of a minute.
	EmptyFolder();
	TestCityGoesOn(&cSaved, &cCity, 23 * 60 + 15, 45 * TICKS_IN_MINUTE, TICKS_IN_MINUTE);	//At midnight.

	cSaved.Kill();
	cCity.Kill();
	cFileUtil.RemoveDir(TEST_SAVED_FOLDER);
	ImageChannelDescriptorKill();
	TestStatistics();
}

