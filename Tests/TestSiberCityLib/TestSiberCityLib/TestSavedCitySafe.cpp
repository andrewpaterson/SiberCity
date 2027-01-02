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
//
//
//////////////////////////////////////////////////////////////////////////
static void TestCitySaved(CTestSavedCity* pcSaved, CCity* pcCity)
{
	Ptr<CCitySimulation>	pSimulation;

	AssertInt(SO_Opened, pcSaved->Open(TEST_SAFE_FOLDER, DS_No));
	AssertFalse(pcSaved->IsAny());
	AssertTrue(pcSaved->Load().IsNull());
	pSimulation = OPMalloc<CCitySimulation>(pcCity, 8 * 60, (size)TEST_SAFE_PEOPLE);
	AssertTrue(pcSaved->Save(pSimulation));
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

	cCity.Init();
	AssertInt(SO_Opened, pcSaved->Open(TEST_SAFE_FOLDER, DS_No));
	pSimulation = pcSaved->Load();
	AssertTrue(pSimulation.IsNotNull());
	AssertInt(TEST_SAFE_SEED, (int32)pSimulation->GetRecipe()->uiSeed);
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
	CTestSavedCity			cSecond;
	size					uiRecords;

	AssertInt(SO_Opened, pcSaved->Open(TEST_SAFE_FOLDER, DS_No));
	uiRecords = pcSaved->GetDatabase()->NumIndices();
	pSimulation = OPMalloc<CCitySimulation>(pcCity, 9 * 60, (size)TEST_SAFE_PEOPLE);
	AssertTrue(pcSaved->Save(pSimulation));
	AssertSize(uiRecords, pcSaved->GetDatabase()->NumIndices());

	cSecond.Init();
	gcLogger.SetBreakOnError(false);
	AssertInt(SO_InUse, cSecond.Open(TEST_SAFE_FOLDER, DS_No));
	gcLogger.SetBreakOnError(true);
	pSimulation = NULL;
	AssertTrue(pcSaved->Close());

	AssertInt(SO_Opened, pcSaved->Open(TEST_SAFE_FOLDER, DS_No));
	AssertSize(uiRecords, pcSaved->GetDatabase()->NumIndices());
	pSimulation = pcSaved->Load();
	AssertTrue(pSimulation.IsNotNull());
	AssertInt(TEST_SAFE_SEED + 1, (int32)pSimulation->GetRecipe()->uiSeed);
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
	SLogConfig				sLogConfig;
	int32					iTicks;
	int32					iBefore;
	int32					iAfter;
	size					uiSteps;
	int32					i;
	bool					bSaved;

	AssertInt(SO_Opened, pcSaved->Open(TEST_SAFE_FOLDER, DS_No));
	pSimulation = pcSaved->Load();
	iTicks = pSimulation->GetTicks();
	pSimulation = NULL;
	AssertTrue(pcSaved->Close());

	iBefore = 0;
	iAfter = 0;
	bSaved = false;
	for (uiSteps = 0; !bSaved; uiSteps++)
	{
		AssertInt(SO_Opened, pcSaved->Open(TEST_SAFE_FOLDER, DS_No));
		pSimulation = pcSaved->Load();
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
		bSaved = pcSaved->Save(pSimulation);
		pSimulation = NULL;
		pcSaved->Crash();
		gcLogger.SetConfig(&sLogConfig);

		AssertInt(SO_Opened, pcSaved->Open(TEST_SAFE_FOLDER, DS_No));
		pSimulation = pcSaved->Load();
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

	cSaved.Kill();
	cCity.Kill();
	cFileUtil.RemoveDir(TEST_OTHER_FOLDER);
	cFileUtil.RemoveDir(TEST_SAFE_FOLDER);
	ImageChannelDescriptorKill();
	TestStatistics();
}

