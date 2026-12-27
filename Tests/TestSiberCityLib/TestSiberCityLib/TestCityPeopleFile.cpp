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
#include <string.h>
#include "BaseLib/FileUtil.h"
#include "BaseLib/MemoryFile.h"
#include "BaseLib/StdRandom.h"
#include "ProceduralLib/CreatureTies.h"
#include "SiberCityLib/CityFile.h"
#include "SiberCityLib/CityPlaces.h"
#include "SiberCityLib/CitySimulation.h"
#include "StandardLib/NamedObjectFile.h"
#include "StandardLib/Objects.h"
#include "SupportLib/ImageChannel.h"
#include "TestLib/Assert.h"


#define TEST_PEOPLE_FOLDER	"Output" _FS_ "PeopleFile"
#define TEST_PEOPLE_FILE	TEST_PEOPLE_FOLDER _FS_ "City.bin"
#define TEST_SAVED_NAME		"CityPeople"
#define TEST_SAVED_FILE		TEST_PEOPLE_FOLDER _FS_ TEST_SAVED_NAME
#define TEST_PEOPLE_MOST	900


//////////////////////////////////////////////////////////////////////////
//
// Whether a section has what an array has.
//
//////////////////////////////////////////////////////////////////////////
template<class M>
static void AssertSection(CCityFile* pcFile, uint16 uiSection, CArrayTemplate<M>* pasExpected)
{
	const SCitySection*	psSection;

	psSection = pcFile->FindSection(uiSection);
	AssertSize(pasExpected->NumElements(), psSection->uiItems);
	AssertInt(0, psSection->uiOffset % CITY_SECTOR_BYTES);
	AssertTrue(memcmp(pasExpected->GetData(), pcFile->GetItems(uiSection), pasExpected->NumElements() * sizeof(M)) == 0);
}


//////////////////////////////////////////////////////////////////////////
//
// Everyone and everything in the simulation is found in the file, starting from the lots.
//
//////////////////////////////////////////////////////////////////////////
static void TestPeopleReadBack(CCityMaker* pcMaker, CCityBehaviour* pcPeople, CCityFile* pcFile)
{
	const SCityLot*			psLots;
	const SCityLotHomes*	psLotHomes;
	const SCityDwelling*	psDwellings;
	const SCityHousehold*	psHouseholds;
	const SCityPerson*		psPeople;
	const SHousehold*		psHousehold;
	CArrayTemplate<uint8>	auiFound;
	uint32					uiLot;
	uint32					uiInLot;
	uint32					uiWorkers;
	uint32					uiWorking;
	uint32					uiWrong;
	uint16					ui;
	uint16					uiWho;

	psLots = (const SCityLot*)pcFile->GetItems(CITY_SECTION_LOTS);
	psLotHomes = (const SCityLotHomes*)pcFile->GetItems(CITY_SECTION_LOT_HOMES);
	psDwellings = (const SCityDwelling*)pcFile->GetItems(CITY_SECTION_DWELLINGS);
	psHouseholds = (const SCityHousehold*)pcFile->GetItems(CITY_SECTION_HOUSEHOLDS);
	psPeople = (const SCityPerson*)pcFile->GetItems(CITY_SECTION_PEOPLE);
	auiFound.Init();
	auiFound.AddNum(pcPeople->NumWhos());
	auiFound.Zero();
	uiWrong = 0;
	uiWorkers = 0;
	for (uiLot = 0; uiLot < pcFile->FindSection(CITY_SECTION_LOTS)->uiItems; uiLot++)
	{
		uiInLot = 0;
		for (ui = psLotHomes[uiLot].uiFirstDwelling; ui < psLotHomes[uiLot].uiFirstDwelling + psLotHomes[uiLot].uiDwellings; ui++)
		{
			uiWrong += (((const SCityHome*)pcFile->GetItems(CITY_SECTION_HOMES))[psDwellings[ui].uiHome].uiLot != uiLot) ? 1 : 0;
			if (psDwellings[ui].sDwelling.uiHousehold == BEHAVIOUR_NONE)
			{
				continue;
			}
			psHousehold = &psHouseholds[psDwellings[ui].sDwelling.uiHousehold].sHousehold;
			uiInLot += psHousehold->uiPeople;
			for (uiWho = psHousehold->uiFirst; uiWho != BEHAVIOUR_NONE; uiWho = psPeople[uiWho].uiNext)
			{
				(*auiFound.Get(uiWho))++;
				uiWrong += (memcmp(pcPeople->GetPerson(uiWho), &psPeople[uiWho].sPerson, sizeof(SPerson)) != 0) ? 1 : 0;
				uiWrong += (memcmp(pcPeople->GetCreature(uiWho), &psPeople[uiWho].sCreature, sizeof(SCreature)) != 0) ? 1 : 0;
				uiWrong += (memcmp(pcPeople->GetLook(uiWho), &psPeople[uiWho].sWear, sizeof(SPersonWear)) != 0) ? 1 : 0;
				uiWrong += pcPeople->GetPlace(uiWho).Is(psPeople[uiWho].sPlace) ? 0 : 1;
			}
		}
		uiWrong += (psLots[uiLot].uiPeople != uiInLot) ? 1 : 0;
		uiWorkers += psLots[uiLot].uiWorkers;
	}
	uiWorking = 0;
	for (uiWho = 0; uiWho < pcPeople->NumWhos(); uiWho++)
	{
		uiWrong += (*auiFound.Get(uiWho) != 1) ? 1 : 0;
		uiWorking += ((pcPeople->GetPerson(uiWho)->uiPost != BEHAVIOUR_NONE) && (pcPeople->GetPost(pcPeople->GetPerson(uiWho)->uiPost)->uiWage > 0)) ? 1 : 0;
	}
	AssertInt(0, uiWrong);
	AssertInt(uiWorking, uiWorkers);
	AssertTrue(uiWorking > 0);
	AssertInt(pcPeople->GetMinuteOfDay(), ((const SCityTime*)pcFile->GetItems(CITY_SECTION_TIME))->uiMinute);
	AssertInt(pcPeople->GetDay(), ((const SCityTime*)pcFile->GetItems(CITY_SECTION_TIME))->uiDay);
	auiFound.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Each is listed once, in the region it's in, and what holds some has as many as it says.
//
//////////////////////////////////////////////////////////////////////////
static void TestItemsReadBack(CCityMaker* pcMaker, CCityBehaviour* pcPeople, CCityFile* pcFile)
{
	CArrayTemplate<uint8>	auiHeld;
	const SItemHolder*		psHolders;
	const SItem*			psItems;
	SInt32Vec2				sCell;
	SPlace					sPlace;
	uint32					uiItems;
	uint32					uiWrong;
	uint32					uiHolder;
	uint32					ui;
	uint16					uiRegionItems;
	uint16					uiItem;
	uint8					uiWhere;

	psHolders = (const SItemHolder*)pcFile->GetItems(CITY_SECTION_HOLDERS);
	auiHeld.Init();
	auiHeld.AddNum((size)pcPeople->GetItems()->NumHolders());
	auiHeld.Zero();
	uiItems = 0;
	uiWrong = 0;
	for (ui = 0; ui < pcMaker->mcGrid.NumRegions(); ui++)
	{
		psItems = pcFile->GetRegionItems(ui, &uiRegionItems);
		AssertInt(0, (int32)(((const uint8*)psItems - (const uint8*)pcFile->GetHeader()) % CITY_SECTOR_BYTES));
		uiItems += uiRegionItems;
		for (uiItem = 0; uiItem < uiRegionItems; uiItem++)
		{
			uiWhere = (uint8)(psItems[uiItem].uiWhere >> ITEM_WHERE_SHIFT);
			sPlace.Init(psItems[uiItem].auiWhere[0], psItems[uiItem].auiWhere[1]);
			if (uiWhere == IW_Held)
			{
				uiHolder = psItems[uiItem].auiWhere[0] | ((uint32)psItems[uiItem].auiWhere[1] << 16);
				(*auiHeld.Get((size)uiHolder))++;
				sPlace = psHolders[uiHolder].sPlace;
				if (psHolders[uiHolder].uiKind == HOLDER_WORN)
				{
					continue;
				}
			}
			if (uiWhere != IW_Carried)
			{
				sCell = GetPlaceCell(sPlace);
				uiWrong += ((uint32)((sCell.y >> REGION_SHIFT) * pcFile->GetHeader()->uiRegionsAcross + (sCell.x >> REGION_SHIFT)) != ui) ? 1 : 0;
			}
		}
	}
	AssertInt(pcPeople->GetItems()->NumItems(), uiItems);
	AssertInt(0, uiWrong);
	for (ui = 0; ui < pcPeople->GetItems()->NumHolders(); ui++)
	{
		uiWrong += (*auiHeld.Get((size)ui) != psHolders[ui].uiItems) ? 1 : 0;
	}
	AssertInt(0, uiWrong);
	auiHeld.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static bool LoadPeopleBytes(CCityFile* pcFile, CArrayTemplate<uint8>* pauiBytes)
{
	CFileBasic	cFile;
	bool		bResult;

	cFile.Init(MemoryFile(pauiBytes->GetData(), (filePos)pauiBytes->NumElements()));
	bResult = pcFile->Load(&cFile);
	cFile.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// A file is refused if what it says of its people can't be: here the number at an offset into a section's first item is one
// there can't be.
//
//////////////////////////////////////////////////////////////////////////
static void AssertRefused(CCityFile* pcFile, CArrayTemplate<uint8>* pauiBytes, uint16 uiSection, size uiAt, uint16 uiWrong)
{
	uint8*	puiAt;
	uint8	auiOld[2];

	puiAt = pauiBytes->Get((size)pcFile->FindSection(uiSection)->uiOffset + uiAt);
	memcpy(auiOld, puiAt, sizeof(auiOld));
	puiAt[0] = (uint8)uiWrong;
	puiAt[1] = (uint8)(uiWrong >> 8);
	AssertFalse(LoadPeopleBytes(pcFile, pauiBytes));
	memcpy(puiAt, auiOld, sizeof(auiOld));
	AssertTrue(LoadPeopleBytes(pcFile, pauiBytes));
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static void TestPeopleFileBroken(CCityFile* pcFile)
{
	CArrayTemplate<uint8>	auiBytes;
	size					uiBytes;

	uiBytes = pcFile->GetHeader()->uiFileBytes;
	auiBytes.Init();
	auiBytes.AddNum(uiBytes);
	memcpy(auiBytes.GetData(), pcFile->GetHeader(), uiBytes);
	AssertRefused(pcFile, &auiBytes, CITY_SECTION_ROOMS, offsetof(SCityRoom, uiLot), 60000);
	AssertRefused(pcFile, &auiBytes, CITY_SECTION_HOMES, offsetof(SCityHome, uiFirstRoom), 60000);
	AssertRefused(pcFile, &auiBytes, CITY_SECTION_HOMES, offsetof(SCityHome, uiFirstRoom), 1 + ((const SCityHome*)pcFile->GetItems(CITY_SECTION_HOMES))->uiFirstRoom);
	AssertRefused(pcFile, &auiBytes, CITY_SECTION_LOT_HOMES, offsetof(SCityLotHomes, uiDwellings), 60000);
	AssertRefused(pcFile, &auiBytes, CITY_SECTION_DWELLINGS, offsetof(SCityDwelling, uiHome), 60000);
	AssertRefused(pcFile, &auiBytes, CITY_SECTION_HOUSEHOLDS, offsetof(SCityHousehold, sHousehold.uiFirst), 60000);
	AssertRefused(pcFile, &auiBytes, CITY_SECTION_HOUSEHOLDS, offsetof(SCityHousehold, sHousehold.uiFirst), 1 + ((const SCityHousehold*)pcFile->GetItems(CITY_SECTION_HOUSEHOLDS))->sHousehold.uiFirst);
	AssertRefused(pcFile, &auiBytes, CITY_SECTION_PEOPLE, offsetof(SCityPerson, sPerson.uiHousehold), 60000);
	AssertRefused(pcFile, &auiBytes, CITY_SECTION_PEOPLE, offsetof(SCityPerson, sPerson.uiPost), 60000);
	AssertRefused(pcFile, &auiBytes, CITY_SECTION_PEOPLE, offsetof(SCityPerson, uiNext), 60000);
	AssertRefused(pcFile, &auiBytes, CITY_SECTION_PEOPLE, offsetof(SCityPerson, uiNext), 0);
	AssertRefused(pcFile, &auiBytes, CITY_SECTION_PEOPLE, offsetof(SCityPerson, sWear.auiStyles), 0xffff);
	AssertRefused(pcFile, &auiBytes, CITY_SECTION_TIES, offsetof(SCityTies, asTies[1].uiWho), 60000);
	AssertRefused(pcFile, &auiBytes, CITY_SECTION_POSTS, offsetof(SCityPost, sPost.uiWho), 60000);
	AssertRefused(pcFile, &auiBytes, CITY_SECTION_ITEM_INDEX, offsetof(SCityRegionEntry, uiRuns), 65000);
	auiBytes.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A simulation in the city as it's made by, with nobody watching it.
//
//////////////////////////////////////////////////////////////////////////
static Ptr<CCityBehaviour> MakePeople(SCityParts* psParts, uint16 uiMinute)
{
	Ptr<CCityBehaviour>	pPeople;
	CPeoplePlan			cPlan;

	cPlan.Init();
	cPlan.Make(psParts->pcHomes, psParts->pcCity->muiSeed, TEST_PEOPLE_MOST);
	pPeople = OPNMalloc<CCityBehaviour>(TEST_SAVED_NAME, psParts, &cPlan, uiMinute);
	cPlan.Kill();
	return pPeople;
}


//////////////////////////////////////////////////////////////////////////
//
// Everyone's written as they are, and read again they're the same and go on: they get where they're going, their needs are
// seen to, and nothing of theirs is lost.
//
//////////////////////////////////////////////////////////////////////////
static void TestPeopleSaved(SCityParts* psParts)
{
	Ptr<CCityBehaviour>	pPeople;
	CCityPeopleRecords	cBefore;
	CCityPeopleRecords	cAfter;
	size				uiOut;
	uint32				uiHungry;
	uint16				uiWho;
	bool				bRefused;
	int32				i;

	pPeople = MakePeople(psParts, 8 * 60);
	ORoot()->Add(pPeople);
	for (i = 0; i < 20 * 30 + 7; i++)
	{
		pPeople->Tick();
	}
	AssertTrue(pPeople->NumOut() > 20);

	//Whoever's come into the building they're going to over a walkway goes the rest of the way unseen.
	uiOut = 0;
	for (uiWho = 0; uiWho < pPeople->NumWhos(); uiWho++)
	{
		if (pPeople->GetWalkers()->IsWalking(uiWho))
		{
			uiOut += psParts->pcWays->IsSameLot(pPeople->GetPlace(uiWho), pPeople->GetWalkers()->Get(uiWho)->sGoal) ? 0 : 1;
		}
	}
	cBefore.Init();
	cBefore.Make(psParts->pcCity, &pPeople);
	AssertTrue(WriteNamedObjectFile(CPointer(pPeople).BaseObject(), TEST_SAVED_FILE));
	pPeople = NULL;
	ORoot()->RemoveAll();
	ObjectsFlush();
	ObjectsKill();
	ObjectsInit();

	gcObjects.AddConstructor<CCityBehaviour>();
	gcObjects.AddConstructor<CHouseholds>();
	gcObjects.AddConstructor<CItemStore>();
	gcObjects.AddConstructor<COfferTable>();
	gcObjects.AddConstructor<CTieTable>();
	gcObjects.AddConstructor<CStepQueue>();
	gcObjects.AddConstructor<CBehaviourStepper>();
	bRefused = true;
	pPeople = CPointer(ReadNamedObjectFile(TEST_SAVED_FILE, TEST_SAVED_NAME, &bRefused));
	AssertFalse(bRefused);
	AssertTrue(pPeople.IsNotNull());
	pPeople->GoOn(psParts);
	cAfter.Init();
	cAfter.Make(psParts->pcCity, &pPeople);
	AssertInt(0, memcmp(cBefore.masTime.GetData(), cAfter.masTime.GetData(), sizeof(SCityTime)));
	AssertTrue(cBefore.masPeople.Equals(&cAfter.masPeople));
	AssertTrue(cBefore.masTies.Equals(&cAfter.masTies));
	AssertTrue(cBefore.masHouseholds.Equals(&cAfter.masHouseholds));
	AssertTrue(cBefore.masDwellings.Equals(&cAfter.masDwellings));
	AssertTrue(cBefore.masPosts.Equals(&cAfter.masPosts));
	AssertTrue(cBefore.masHolders.Equals(&cAfter.masHolders));
	AssertTrue(cBefore.masItems.Equals(&cAfter.masItems));
	AssertTrue(cBefore.mauiFirstItems.Equals(&cAfter.mauiFirstItems));
	AssertSize(uiOut, pPeople->NumOut());

	for (i = 0; i < 20 * 60 * 10; i++)
	{
		pPeople->Tick();
	}
	AssertInt(18 * 60 + 30, pPeople->GetMinuteOfDay());
	uiHungry = 0;
	for (uiWho = 0; uiWho < pPeople->NumWhos(); uiWho++)
	{
		uiHungry += (pPeople->GetCreature(uiWho)->auiLevels[CN_Hunger] < 30) ? 1 : 0;
	}
	AssertTrue(uiHungry * 20 < pPeople->NumWhos());
	cAfter.Kill();
	cBefore.Kill();
	pPeople = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void TestCityPeopleFile(void)
{
	CFileUtil				cFileUtil;
	CCityMaker				cMaker;
	CPictureStore			cStore;
	CCityFile				cFile;
	CCityPeopleRecords		cRecords;
	CFootPaths				cPaths;
	CIndoorWays				cWays;
	CCityRoutes				cRoutes;
	CCityHomes				cHomes;
	SCityParts				sParts;
	Ptr<CCityBehaviour>		pPeople;

	BeginTests();
	ObjectsInit();
	ImageChannelDescriptorInit();
	cFileUtil.RemoveDir(TEST_PEOPLE_FOLDER);
	AssertTrue(cFileUtil.TouchDir(TEST_PEOPLE_FOLDER));

	cMaker.Init();
	cMaker.Make(2, 192, 160);
	cPaths.Init();
	cPaths.Make(&cMaker.mcLayout, &cMaker.mcGrid);
	cWays.Init();
	cWays.Make(&cMaker.mcGrid, &cMaker.mcRooms, &cPaths);
	cRoutes.Init();
	cRoutes.Make(&cMaker.mcGrid, &cMaker.mcRooms, &cPaths, &cWays);
	cHomes.Init();
	cHomes.Make(&cMaker, &cWays, &cPaths);
	sParts.pcCity = &cMaker;
	sParts.pcPaths = &cPaths;
	sParts.pcWays = &cWays;
	sParts.pcRoutes = &cRoutes;
	sParts.pcHomes = &cHomes;
	sParts.pcTraffic = NULL;

	pPeople = MakePeople(&sParts, 12 * 60);
	cStore.Init(&cMaker.mcGrid, &cMaker.mcPictures, NULL);
	AssertTrue(WriteCity(&cMaker, &cStore, &pPeople, TEST_PEOPLE_FILE));
	cStore.Kill();
	cFile.Init();
	AssertTrue(cFile.Load(TEST_PEOPLE_FILE));
	cRecords.Init();
	cRecords.Make(&cMaker, &pPeople);
	AssertSection(&cFile, CITY_SECTION_LOTS, &cRecords.masLots);
	AssertSection(&cFile, CITY_SECTION_HOMES, &cRecords.masHomes);
	AssertSection(&cFile, CITY_SECTION_HOUSEHOLDS, &cRecords.masHouseholds);
	AssertSection(&cFile, CITY_SECTION_PEOPLE, &cRecords.masPeople);
	AssertSection(&cFile, CITY_SECTION_TIES, &cRecords.masTies);
	AssertSection(&cFile, CITY_SECTION_POSTS, &cRecords.masPosts);
	AssertSection(&cFile, CITY_SECTION_HOLDERS, &cRecords.masHolders);
	cRecords.Kill();
	TestPeopleReadBack(&cMaker, &pPeople, &cFile);
	TestItemsReadBack(&cMaker, &pPeople, &cFile);
	TestPeopleFileBroken(&cFile);
	cFile.Kill();
	pPeople = NULL;
	ObjectsFlush();

	TestPeopleSaved(&sParts);

	cHomes.Kill();
	cRoutes.Kill();
	cWays.Kill();
	cPaths.Kill();
	cMaker.Kill();
	cFileUtil.RemoveDir(TEST_PEOPLE_FOLDER);
	ORoot()->RemoveAll();
	ObjectsFlush();
	ImageChannelDescriptorKill();
	ObjectsKill();
	TestStatistics();
}
