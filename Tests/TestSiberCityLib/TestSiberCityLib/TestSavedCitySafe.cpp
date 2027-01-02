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
#include "BaseLib/ArrayUint8.h"
#include "BaseLib/Codabase.h"
#include "BaseLib/CodabaseFactory.h"
#include "BaseLib/FileUtil.h"
#include "BaseLib/Logger.h"
#include "BaseLib/SequenceFactory.h"
#include "SiberCityLib/CityMaker.h"
#include "SiberCityLib/FootPaths.h"
#include "SiberCityLib/OwnedVehicles.h"
#include "SiberCityLib/SavedCity.h"
#include "StandardLib/Objects.h"
#include "SupportLib/ImageChannel.h"
#include "TestLib/Assert.h"


#define TEST_SAFE_FOLDER	"Output" _FS_ "SavedCitySafe"
#define TEST_OTHER_FOLDER	"Output" _FS_ "SavedByAnother"
#define TEST_SAFE_SEED		15
#define TEST_SAFE_SIZE		192
#define TEST_SAFE_PEOPLE	60


//The same, with what only a test does to it.
class CTestSavedCity : public CSavedCity
{
public:
	CCodabase*	GetDatabase(void) { return mpcDatabase; }

	//The process dying: nothing more is written.
	void Crash(void)
	{
		ObjectsKill(false);
		Kill();
	}
};


//////////////////////////////////////////////////////////////////////////
//
// Every number of it another.
//
//////////////////////////////////////////////////////////////////////////
static void MakeView(SSavedView* psDest, int32 iFrom)
{
	size	ui;

	for (ui = 0; ui < sizeof(SSavedView) / sizeof(int32); ui++)
	{
		((int32*)psDest)[ui] = iFrom + (int32)ui;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static void AssertView(const SSavedView* psView, int32 iFrom)
{
	SSavedView	sExpected;

	MakeView(&sExpected, iFrom);
	AssertInt(0, memcmp(&sExpected, psView, sizeof(SSavedView)));
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static void TestCitySaved(CTestSavedCity* pcSaved, CCity* pcCity)
{
	Ptr<CCitySimulation>	pSimulation;
	SSavedView				sView;

	AssertInt(SO_Opened, pcSaved->Open(TEST_SAFE_FOLDER, DS_No));
	AssertFalse(pcSaved->IsAny());
	AssertTrue(pcSaved->Load(&sView).IsNull());
	pSimulation = OPMalloc<CCitySimulation>(pcCity, 8 * 60, (size)TEST_SAFE_PEOPLE);
	MakeView(&sView, 7);
	AssertTrue(pcSaved->Save(pSimulation, &sView, true));
	pSimulation = NULL;
	AssertTrue(pcSaved->Close());
}


//////////////////////////////////////////////////////////////////////////
//
// It doesn't go on in a city that isn't its own.
//
//////////////////////////////////////////////////////////////////////////
static void TestCityRefused(CTestSavedCity* pcSaved)
{
	CCity					cCity;
	Ptr<CCitySimulation>	pSimulation;
	SSavedView				sView;

	cCity.Init();
	AssertInt(SO_Opened, pcSaved->Open(TEST_SAFE_FOLDER, DS_No));
	pSimulation = pcSaved->Load(&sView);
	AssertTrue(pSimulation.IsNotNull());
	AssertInt(TEST_SAFE_SEED, (int32)pSimulation->GetRecipe()->uiSeed);
	AssertView(&sView, 7);
	AssertInt(TEST_SAFE_SIZE, pSimulation->GetRecipe()->iWidth);
	MakeCity(&cCity, TEST_SAFE_SEED + 1, TEST_SAFE_SIZE, TEST_SAFE_SIZE);
	gcLogger.SetBreakOnError(false);
	AssertFalse(pSimulation->GoOn(&cCity));
	gcLogger.SetBreakOnError(true);
	pSimulation = NULL;
	AssertTrue(pcSaved->Close());
	cCity.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// It's refused if any byte of it changes, of which one is in each object, or if another version of the program saved it.
//
//////////////////////////////////////////////////////////////////////////
static void TestCityDamaged(CTestSavedCity* pcSaved)
{
	Ptr<CSavedCityRecord>	pRecord;
	CArrayUint8				cBytes;
	CArrayTemplate<SSavedSum>	asSums;
	CCodabase*				pcDatabase;
	CSequence*				pcSequence;
	size					ui;
	lsize					uiLength;
	uint8*					puiByte;

	AssertInt(SO_Opened, pcSaved->Open(TEST_SAFE_FOLDER, DS_No));
	pRecord = gcObjects.Get<CSavedCityRecord>(CITY_SAVED_NAME);
	asSums.Init();
	for (ui = 0; ui < pRecord->NumSums(); ui++)
	{
		asSums.Add(pRecord->GetSum(ui));
	}
	pRecord = NULL;
	AssertTrue(pcSaved->Close());
	AssertTrue(asSums.NumElements() >= 6);

	cBytes.Init();
	gcLogger.SetBreakOnError(false);
	for (ui = 0; ui < asSums.NumElements(); ui++)
	{
		cBytes.ReInit();
		cBytes.AddNum((size)asSums.Get(ui)->uiLength);
		puiByte = cBytes.Get((size)((asSums.Get(ui)->uiLength - 1) * (ui % 3) / 2));		//At its beginning, in its middle or at its end.
		pcDatabase = CCodabaseFactory::Create(TEST_SAFE_FOLDER, DS_No);
		AssertTrue(pcDatabase->Open());
		AssertTrue(pcDatabase->Get(asSums.Get(ui)->oi, &uiLength, cBytes.GetData(), asSums.Get(ui)->uiLength));
		*puiByte ^= 4;
		AssertTrue(pcDatabase->Set(asSums.Get(ui)->oi, cBytes.GetData()));
		AssertTrue(pcDatabase->Close());
		SafeKill(pcDatabase);

		AssertInt(SO_Refused, pcSaved->Open(TEST_SAFE_FOLDER, DS_No));

		pcDatabase = CCodabaseFactory::Create(TEST_SAFE_FOLDER, DS_No);
		AssertTrue(pcDatabase->Open());
		*puiByte ^= 4;
		AssertTrue(pcDatabase->Set(asSums.Get(ui)->oi, cBytes.GetData()));
		AssertTrue(pcDatabase->Close());
		SafeKill(pcDatabase);
	}
	cBytes.Kill();
	asSums.Kill();
	AssertInt(SO_Opened, pcSaved->Open(TEST_SAFE_FOLDER, DS_No));
	AssertTrue(pcSaved->IsAny());
	AssertTrue(pcSaved->Close());

	pcDatabase = CCodabaseFactory::Create(TEST_OTHER_FOLDER, DS_No);
	pcSequence = CSequenceFactory::Create(TEST_OTHER_FOLDER, DS_No);
	AssertTrue(pcDatabase->Open());
	ObjectsInit(pcDatabase, pcSequence);
	gcObjects.SetSchemaIdentity(CITY_SAVED_SCHEMA, CITY_SAVED_VERSION + 1, 0);
	gcObjects.AddConstructor<CSavedCityRecord>();
	pRecord = OPNMalloc<CSavedCityRecord>(CITY_SAVED_NAME);
	ORoot()->Add(pRecord);
	AssertTrue(gcObjects.CommitSoFar());
	pRecord = NULL;
	ObjectsKill();
	AssertTrue(pcDatabase->Close());
	SafeKill(pcDatabase);
	SafeKill(pcSequence);
	AssertInt(SO_Refused, pcSaved->Open(TEST_OTHER_FOLDER, DS_No));
	gcLogger.SetBreakOnError(true);
}


//////////////////////////////////////////////////////////////////////////
//
// Another city in place of the one that's saved, which nothing's left of.  A second program can't have it open at the same time.
//
//////////////////////////////////////////////////////////////////////////
static void TestCityReplaced(CTestSavedCity* pcSaved, CCity* pcCity)
{
	Ptr<CCitySimulation>	pSimulation;
	SSavedView				sView;
	CTestSavedCity			cSecond;
	size					uiRecords;

	AssertInt(SO_Opened, pcSaved->Open(TEST_SAFE_FOLDER, DS_No));
	uiRecords = pcSaved->GetDatabase()->NumIndices();
	pSimulation = OPMalloc<CCitySimulation>(pcCity, 9 * 60, (size)TEST_SAFE_PEOPLE);
	MakeView(&sView, 8);
	AssertTrue(pcSaved->Save(pSimulation, &sView, true));
	AssertSize(uiRecords, pcSaved->GetDatabase()->NumIndices());

	cSecond.Init();
	gcLogger.SetBreakOnError(false);
	AssertInt(SO_InUse, cSecond.Open(TEST_SAFE_FOLDER, DS_No));
	gcLogger.SetBreakOnError(true);
	pSimulation = NULL;
	AssertTrue(pcSaved->Close());

	AssertInt(SO_Opened, pcSaved->Open(TEST_SAFE_FOLDER, DS_No));
	AssertSize(uiRecords, pcSaved->GetDatabase()->NumIndices());
	pSimulation = pcSaved->Load(&sView);
	AssertTrue(pSimulation.IsNotNull());
	AssertInt(TEST_SAFE_SEED + 1, (int32)pSimulation->GetRecipe()->uiSeed);
	AssertView(&sView, 8);
	pSimulation = NULL;
	AssertTrue(pcSaved->Close());
}


//////////////////////////////////////////////////////////////////////////
//
// However far the save had got when the program stopped, there's a whole city: that of the save, or of the one before.
//
//////////////////////////////////////////////////////////////////////////
static void TestCityStopped(CTestSavedCity* pcSaved, CCity* pcCity)
{
	Ptr<CCitySimulation>	pSimulation;
	SSavedView				sView;
	SLogConfig				sLogConfig;
	int32					iTicks;
	int32					iBefore;
	int32					iAfter;
	size					uiSteps;
	int32					i;
	bool					bSaved;

	AssertInt(SO_Opened, pcSaved->Open(TEST_SAFE_FOLDER, DS_No));
	pSimulation = pcSaved->Load(&sView);
	iTicks = pSimulation->GetTicks();
	pSimulation = NULL;
	AssertTrue(pcSaved->Close());

	iBefore = 0;
	iAfter = 0;
	bSaved = false;
	for (uiSteps = 0; !bSaved; uiSteps++)
	{
		AssertInt(SO_Opened, pcSaved->Open(TEST_SAFE_FOLDER, DS_No));
		pSimulation = pcSaved->Load(&sView);
		AssertTrue(pSimulation.IsNotNull());
		RemakeCity(pcCity, pSimulation->GetRecipe());
		AssertTrue(pSimulation->GoOn(pcCity));
		iTicks = pSimulation->GetTicks();
		for (i = 0; i < 7; i++)
		{
			pSimulation->Tick();
		}
		sLogConfig = gcLogger.SetSilent();
		pcSaved->GetDatabase()->StopCommitAfter(uiSteps);
		bSaved = pcSaved->Save(pSimulation, &sView, true);
		pSimulation = NULL;
		pcSaved->Crash();
		gcLogger.SetConfig(&sLogConfig);

		AssertInt(SO_Opened, pcSaved->Open(TEST_SAFE_FOLDER, DS_No));
		pSimulation = pcSaved->Load(&sView);
		AssertTrue(pSimulation.IsNotNull());
		if (pSimulation->GetTicks() == iTicks)
		{
			AssertFalse(bSaved);
			iBefore++;
		}
		else
		{
			AssertInt(iTicks + 7, pSimulation->GetTicks());
			iAfter++;
		}
		pSimulation = NULL;
		AssertTrue(pcSaved->Close());
	}
	AssertTrue(iBefore > 1);
	AssertTrue(iAfter > 1);
}


//////////////////////////////////////////////////////////////////////////
//
// A city that's refused is put aside.  There's an empty one in its place, and what was put
// aside before is gone.
//
//////////////////////////////////////////////////////////////////////////
static void TestCityPutAside(CTestSavedCity* pcSaved, CCity* pcCity)
{
	Ptr<CCitySimulation>	pSimulation;
	SSavedView				sView;
	CFileUtil				cFileUtil;
	CCodabase*				pcDatabase;
	CTestSavedCity			cSecond;
	size					uiRecords;

	MakeView(&sView, 9);
	AssertInt(SO_Opened, pcSaved->OpenOrPutAside(TEST_SAFE_FOLDER, DS_No));
	AssertTrue(pcSaved->IsOpen());
	pSimulation = OPMalloc<CCitySimulation>(pcCity, 9 * 60, (size)TEST_SAFE_PEOPLE);
	AssertTrue(pcSaved->Save(pSimulation, &sView, true));

	//Another copy of the program leaves it alone.
	cSecond.Init();
	gcLogger.SetBreakOnError(false);
	AssertInt(SO_InUse, cSecond.OpenOrPutAside(TEST_SAFE_FOLDER, DS_No));
	AssertFalse(cSecond.IsOpen());
	AssertFalse(cFileUtil.Exists(TEST_SAFE_FOLDER CITY_SAVED_ASIDE));

	//It's copied while it's open, and the copy's whole.
	AssertTrue(pcSaved->CopyAside());
	uiRecords = (size)pcSaved->GetDatabase()->NumIndices();
	pSimulation = NULL;
	AssertTrue(pcSaved->Close());
	AssertFalse(pcSaved->IsOpen());
	AssertInt(SO_Opened, pcSaved->Open(TEST_SAFE_FOLDER CITY_SAVED_ASIDE, DS_No));
	AssertSize(uiRecords, (size)pcSaved->GetDatabase()->NumIndices());
	pSimulation = pcSaved->Load(&sView);
	AssertTrue(pSimulation.IsNotNull() && pSimulation->GoOn(pcCity));
	pSimulation = NULL;
	AssertTrue(pcSaved->Close());

	//It's damaged.
	pcDatabase = CCodabaseFactory::Create(TEST_SAFE_FOLDER, DS_No);
	AssertTrue(pcDatabase->Open());
	AssertTrue(pcDatabase->Remove(CITY_SAVED_NAME));
	AssertTrue(pcDatabase->Close());
	SafeKill(pcDatabase);
	AssertInt(SO_Refused, pcSaved->OpenOrPutAside(TEST_SAFE_FOLDER, DS_No));
	gcLogger.SetBreakOnError(true);
	AssertTrue(pcSaved->IsOpen());
	AssertFalse(pcSaved->IsAny());
	AssertTrue(cFileUtil.IsDirectory(TEST_SAFE_FOLDER CITY_SAVED_ASIDE));

	//And a city's saved where it was.
	pSimulation = OPMalloc<CCitySimulation>(pcCity, 9 * 60, (size)TEST_SAFE_PEOPLE);
	AssertTrue(pcSaved->Save(pSimulation, &sView, true));
	pSimulation = NULL;
	AssertTrue(pcSaved->Close());
	AssertInt(SO_Opened, pcSaved->OpenOrPutAside(TEST_SAFE_FOLDER, DS_No));
	AssertTrue(pcSaved->IsAny());
	AssertTrue(pcSaved->Close());
}


//////////////////////////////////////////////////////////////////////////
//
// A window goes on to another city: the first's memory is freed, and what it came to since it was saved isn't.  The database has it until the other's
// saved, on its own thread.
//
//////////////////////////////////////////////////////////////////////////
static void TestCityForgotten(CTestSavedCity* pcSaved, CCity* pcCity)
{
	Ptr<CCitySimulation>	pSimulation;
	SSavedView				sView;
	OIndex					oi;
	int32					iTicks;
	int32					i;

	AssertInt(SO_Opened, pcSaved->Open(TEST_SAFE_FOLDER, DS_No));
	for (i = 0; i < 2; i++)
	{
		pSimulation = pcSaved->Load(&sView);
		AssertTrue(pSimulation.IsNotNull() && pSimulation->GoOn(pcCity));
		iTicks = pSimulation->GetTicks();
		oi = pSimulation.GetIndex();
		pSimulation->Tick();
		pcSaved->Forget(pSimulation);
		pSimulation = NULL;
		AssertFalse(gcObjects.TestGetFromMemory(oi).IsNotNull());
		AssertTrue(pcSaved->GetDatabase()->Contains(oi));
		AssertTrue(pcSaved->Close());

		AssertInt(SO_Opened, pcSaved->Open(TEST_SAFE_FOLDER, DS_No));
		pSimulation = pcSaved->Load(&sView);
		AssertInt(iTicks, pSimulation->GetTicks());
		pSimulation = NULL;
		AssertTrue(pcSaved->Close());
		AssertInt(SO_Opened, pcSaved->Open(TEST_SAFE_FOLDER, DS_No));
	}

	pSimulation = pcSaved->Load(&sView);
	AssertTrue(pSimulation->GoOn(pcCity));
	oi = pSimulation.GetIndex();
	pcSaved->Forget(pSimulation);
	pSimulation = OPMalloc<CCitySimulation>(pcCity, 10 * 60, (size)TEST_SAFE_PEOPLE);
	MakeView(&sView, 10);
	for (i = 0; i < 3; i++)
	{
		pSimulation->Tick();
		AssertTrue(pcSaved->Save(pSimulation, &sView, false));
	}
	AssertFalse(pcSaved->GetDatabase()->Contains(oi));
	iTicks = pSimulation->GetTicks();
	AssertTrue(pcSaved->Save(pSimulation, &sView, true));
	pSimulation = NULL;
	AssertTrue(pcSaved->Close());

	AssertInt(SO_Opened, pcSaved->Open(TEST_SAFE_FOLDER, DS_No));
	pSimulation = pcSaved->Load(&sView);
	AssertInt(iTicks, pSimulation->GetTicks());
	AssertView(&sView, 10);
	pSimulation = NULL;
	AssertTrue(pcSaved->Close());
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever's going to drive somewhere has a place there kept, while what they'll drive still stands where it did.  And the paths have what whoever shuns trouble
// goes round, though the people unmark it all when they're given them.
//
//////////////////////////////////////////////////////////////////////////
static void TestKeptAndMarked(CTestSavedCity* pcSaved, CCity* pcCity)
{
	Ptr<CCitySimulation>	pSimulation;
	COwnedVehicles*			pcVehicles;
	SSavedView				sView;
	CFootPaths*				pcPaths;
	SInt32Vec2				sCell;
	uint16					uiPlace;

	AssertInt(SO_Opened, pcSaved->Open(TEST_SAFE_FOLDER, DS_No));
	pSimulation = pcSaved->Load(&sView);
	AssertTrue(pSimulation.IsNotNull() && pSimulation->GoOn(pcCity));
	pcVehicles = pSimulation->GetBehaviour()->GetVehicles();
	uiPlace = pcVehicles->FindPlace(SInt32Vec2(TEST_SAFE_SIZE / 2, TEST_SAFE_SIZE / 2), TEST_SAFE_SIZE);
	AssertTrue(uiPlace != BEHAVIOUR_NONE);
	AssertInt(BEHAVIOUR_NONE, pcVehicles->GetParked(uiPlace));
	pcVehicles->Keep(uiPlace, 0);
	AssertTrue(pcVehicles->Get(0)->uiPlace != uiPlace);
	sCell.Init(TEST_SAFE_SIZE / 2, TEST_SAFE_SIZE / 2);
	pcPaths = pSimulation->GetBehaviour()->GetParts()->pcPaths;
	AssertFalse(pcPaths->IsMarked(sCell));
	pcPaths->MarkTrouble(sCell, true);
	AssertInt(CP_None, pcSaved->GetProgress());
	AssertTrue(pcSaved->Save(pSimulation, &sView, false));
	while (pcSaved->GetProgress() == CP_UnderWay)
	{
		//As the window does while it closes.
	}
	AssertInt(CP_None, pcSaved->GetProgress());
	pSimulation = NULL;
	AssertTrue(pcSaved->Close());

	AssertInt(SO_Opened, pcSaved->Open(TEST_SAFE_FOLDER, DS_No));
	pSimulation = pcSaved->Load(&sView);
	AssertTrue(pSimulation.IsNotNull() && pSimulation->GoOn(pcCity));
	pcVehicles = pSimulation->GetBehaviour()->GetVehicles();
	AssertInt(0, pcVehicles->GetParked(uiPlace));
	AssertInt(0, pcVehicles->GetParked(pcVehicles->Get(0)->uiPlace));
	AssertTrue(pSimulation->GetBehaviour()->GetParts()->pcPaths->IsMarked(sCell));
	pSimulation = NULL;
	AssertTrue(pcSaved->Close());
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void TestSavedCitySafe(void)
{
	CFileUtil		cFileUtil;
	CTestSavedCity	cSaved;
	CCity			cCity;

	BeginTests();
	ImageChannelDescriptorInit();
	cFileUtil.RemoveDir(TEST_OTHER_FOLDER);
	cFileUtil.RemoveDir(TEST_SAFE_FOLDER);
	cFileUtil.RemoveDir(TEST_SAFE_FOLDER CITY_SAVED_ASIDE);
	AssertTrue(cFileUtil.TouchDir(TEST_SAFE_FOLDER));
	cCity.Init();
	MakeCity(&cCity, TEST_SAFE_SEED, TEST_SAFE_SIZE, TEST_SAFE_SIZE);
	cSaved.Init();

	TestCitySaved(&cSaved, &cCity);
	TestCityRefused(&cSaved);
	TestCityDamaged(&cSaved);
	MakeCity(&cCity, TEST_SAFE_SEED + 1, TEST_SAFE_SIZE, TEST_SAFE_SIZE);
	TestCityReplaced(&cSaved, &cCity);
	TestCityStopped(&cSaved, &cCity);
	TestCityPutAside(&cSaved, &cCity);
	TestCityForgotten(&cSaved, &cCity);
	TestKeptAndMarked(&cSaved, &cCity);

	cSaved.Kill();
	cCity.Kill();
	cFileUtil.RemoveDir(TEST_OTHER_FOLDER);
	cFileUtil.RemoveDir(TEST_SAFE_FOLDER);
	cFileUtil.RemoveDir(TEST_SAFE_FOLDER CITY_SAVED_ASIDE);
	ImageChannelDescriptorKill();
	TestStatistics();
}

