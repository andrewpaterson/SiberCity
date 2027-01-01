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
#include "ProceduralLib/CreatureTies.h"
#include "SiberCityLib/CityFile.h"
#include "SiberCityLib/CityFileWriter.h"
#include "SiberCityLib/CityPeopleRecords.h"
#include "SiberCityLib/CityPlaces.h"
#include "SiberCityLib/CitySimulation.h"
#include "StandardLib/NamedObjectFile.h"
#include "StandardLib/Objects.h"
#include "SupportLib/ImageChannel.h"
#include "TestLib/Assert.h"
#include "TestCityHelpers.h"
#include "SiberCityLib/WindowOpening.h"


#define TEST_PEOPLE_FOLDER	"Output" _FS_ "PeopleFile"
#define TEST_PEOPLE_FILE	TEST_PEOPLE_FOLDER _FS_ "City.bin"
#define TEST_SAVED_NAME		"CityPeople"
#define TEST_SAVED_FILE		TEST_PEOPLE_FOLDER _FS_ TEST_SAVED_NAME
#define TEST_PEOPLE_MOST	900


//////////////////////////////////////////////////////////////////////////
//
// Everyone and everything in the simulation is found in the file, starting from the lots.
//
//////////////////////////////////////////////////////////////////////////
static void TestPeopleReadBack(CCityBehaviour* pcPeople, CCityFile* pcFile)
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
	InitFilled(&auiFound, pcPeople->NumWhos(), (uint8)0);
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
	for (ui = 0; ui < pcFile->FindSection(CITY_SECTION_HOUSEHOLDS)->uiItems; ui++)
	{
		psHousehold = &psHouseholds[ui].sHousehold;
		if ((psHousehold->uiDwelling == BEHAVIOUR_NONE) && (psHousehold->uiPeople == 1))
		{
			(*auiFound.Get(psHousehold->uiFirst))++;		//A visitor lives in no lot.
			uiWrong += (pcPeople->GetVisitors()->Find(psHousehold->uiFirst) == NULL) ? 1 : 0;
		}
	}
	AssertTrue(pcPeople->GetVisitors()->NumVisitors() > 10);
	uiWorking = 0;
	for (uiWho = 0; uiWho < pcPeople->NumWhos(); uiWho++)
	{
		uiWrong += (*auiFound.Get(uiWho) != 1) ? 1 : 0;
		uiWorking += ((pcPeople->GetPerson(uiWho)->uiPost != BEHAVIOUR_NONE) && (pcPeople->GetWork()->Get(pcPeople->GetPerson(uiWho)->uiPost)->uiWage > 0) && (pcPeople->GetLotOfPost(pcPeople->GetPerson(uiWho)->uiPost) != CITY_NONE)) ? 1 : 0;	//Not whoever waits in the street.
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
static void TestItemsReadBack(CCity* pcCity, CCityBehaviour* pcPeople, CCityFile* pcFile)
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
	InitFilled(&auiHeld, (size)pcPeople->GetItems()->NumHolders(), (uint8)0);
	uiItems = 0;
	uiWrong = 0;
	for (ui = 0; ui < pcCity->GetGrid()->NumRegions(); ui++)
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
	AssertFalse(LoadBytes(pcFile, pauiBytes->GetData(), pauiBytes->NumElements()));
	memcpy(puiAt, auiOld, sizeof(auiOld));
	AssertTrue(LoadBytes(pcFile, pauiBytes->GetData(), pauiBytes->NumElements()));
}


//////////////////////////////////////////////////////////////////////////
//
// The same, if there's one more or less in a section than there should be.
//
//////////////////////////////////////////////////////////////////////////
static void AssertCountRefused(CCityFile* pcFile, CArrayTemplate<uint8>* pauiBytes, uint16 uiSection)
{
	SCitySection*	psSection;

	for (psSection = (SCitySection*)pauiBytes->Get(sizeof(SCityHeader)); psSection->uiSection != uiSection; psSection++)
	{
	}
	psSection->uiItems--;
	AssertFalse(LoadBytes(pcFile, pauiBytes->GetData(), pauiBytes->NumElements()));
	psSection->uiItems++;
	AssertTrue(LoadBytes(pcFile, pauiBytes->GetData(), pauiBytes->NumElements()));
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
	AssertRefused(pcFile, &auiBytes, CITY_SECTION_DWELLINGS, offsetof(SCityDwelling, uiHome), (uint16)(pcFile->FindSection(CITY_SECTION_HOMES)->uiItems - 1));	//Another lot's.
	AssertRefused(pcFile, &auiBytes, CITY_SECTION_HOUSEHOLDS, offsetof(SCityHousehold, sHousehold.uiFirst), 60000);
	AssertRefused(pcFile, &auiBytes, CITY_SECTION_HOUSEHOLDS, offsetof(SCityHousehold, sHousehold.uiThings) + 2, 60000);
	AssertRefused(pcFile, &auiBytes, CITY_SECTION_HOUSEHOLDS, offsetof(SCityHousehold, sHousehold.uiPledged) + 2, 60000);
	AssertRefused(pcFile, &auiBytes, CITY_SECTION_HOUSEHOLDS, offsetof(SCityHousehold, sHousehold.uiFirst), 1 + ((const SCityHousehold*)pcFile->GetItems(CITY_SECTION_HOUSEHOLDS))->sHousehold.uiFirst);
	AssertRefused(pcFile, &auiBytes, CITY_SECTION_PEOPLE, offsetof(SCityPerson, sPerson.uiHousehold), 60000);
	AssertRefused(pcFile, &auiBytes, CITY_SECTION_PEOPLE, offsetof(SCityPerson, sPerson.uiPost), 60000);
	AssertRefused(pcFile, &auiBytes, CITY_SECTION_PEOPLE, offsetof(SCityPerson, sCreature.uiHome), (uint16)(1 + ((const SCityPerson*)pcFile->GetItems(CITY_SECTION_PEOPLE))->sCreature.uiHome));
	AssertRefused(pcFile, &auiBytes, CITY_SECTION_PEOPLE, offsetof(SCityPerson, uiNext), 60000);
	AssertRefused(pcFile, &auiBytes, CITY_SECTION_PEOPLE, offsetof(SCityPerson, uiNext), 0);
	AssertRefused(pcFile, &auiBytes, CITY_SECTION_PEOPLE, offsetof(SCityPerson, sWear.auiStyles), 0xffff);
	AssertRefused(pcFile, &auiBytes, CITY_SECTION_TIES, offsetof(SCityTies, asTies[1].uiWho), 60000);
	AssertRefused(pcFile, &auiBytes, CITY_SECTION_POSTS, offsetof(SCityPost, sPost.uiWho), 60000);
	AssertRefused(pcFile, &auiBytes, CITY_SECTION_VEHICLES, offsetof(SOwnedVehicle, uiPlace), 60000);
	AssertRefused(pcFile, &auiBytes, CITY_SECTION_PARKING, offsetof(SParkingPlace, uiX), 60000);
	AssertRefused(pcFile, &auiBytes, CITY_SECTION_PARKING, offsetof(SParkingPlace, uiFacing), CS_Max);
	AssertRefused(pcFile, &auiBytes, CITY_SECTION_VEHICLES, offsetof(SOwnedVehicle, uiKind), 200);
	AssertRefused(pcFile, &auiBytes, CITY_SECTION_VEHICLES, offsetof(SOwnedVehicle, uiOwnerKind), VO_Dealer + 1);
	AssertRefused(pcFile, &auiBytes, CITY_SECTION_VEHICLES, offsetof(SOwnedVehicle, uiCargo), 0xffff);
	AssertRefused(pcFile, &auiBytes, CITY_SECTION_CODES, 0, DOOR_CODES + 1);
	AssertRefused(pcFile, &auiBytes, CITY_SECTION_TOLD, offsetof(SToldCode, uiWho), 60000);
	AssertRefused(pcFile, &auiBytes, CITY_SECTION_TOLD, offsetof(SToldCode, uiUnit), 60000);
	AssertRefused(pcFile, &auiBytes, CITY_SECTION_OWNERS, offsetof(SOwner, uiKind), OW_Max);
	AssertRefused(pcFile, &auiBytes, CITY_SECTION_CORPORATIONS, offsetof(SCorporation, uiOwner), 60000);
	AssertCountRefused(pcFile, &auiBytes, CITY_SECTION_BOOKS);
	AssertRefused(pcFile, &auiBytes, CITY_SECTION_POCKETS, 0, 60000);
	AssertRefused(pcFile, &auiBytes, CITY_SECTION_HOUSEHOLDS, offsetof(SCityHousehold, sHousehold.uiAtHome), 60000);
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
	cPlan.Make(psParts->pcHomes, psParts->pcCity->GetSeed(), TEST_PEOPLE_MOST);
	cPlan.AddVisitors(true, 0);
	pPeople = OPNMalloc<CCityBehaviour>(TEST_SAVED_NAME, psParts, &cPlan, uiMinute);
	cPlan.Kill();
	return pPeople;
}


//////////////////////////////////////////////////////////////////////////
//
// Everyone's written as they are, and read again they're the same and go on, as many of them out as were, and by the evening
// few of them are hungry.
//
//////////////////////////////////////////////////////////////////////////
static void TestPeopleSaved(SCityParts* psParts)
{
	uint32					uiOpens;		//A window that opens.
	Ptr<CCityBehaviour>	pPeople;
	CCityPeopleRecords	cBefore;
	CCityPeopleRecords	cAfter;
	size				uiOut;
	size				uiVisitors;
	float32				fOutside;
	uint32				uiHungry;
	uint16				uiWho;
	uint32				uiTicks;
	uint32				uiOpened;		//When the window was,
	uint32				uiSwitched;		//and the fan.
	int32				iOpen;
	int32				iSpeed;
	bool				bRefused;
	int32				i;

	pPeople = MakePeople(psParts, 8 * 60);
	ORoot()->Add(pPeople);
	for (i = 0; i < 30 * TICKS_IN_MINUTE + 7; i++)
	{
		pPeople->Tick();
	}
	AssertTrue(pPeople->NumOut() > 20);
	uiOpens = 0;
	while (psParts->pcCity->GetWindows()->Get(uiOpens)->uiOpens == 0)
	{
		uiOpens++;
	}
	pPeople->GetWindows()->Open(uiOpens, true, pPeople->GetTicks());
	pPeople->GetWindows()->Bar(uiOpens + 1);
	pPeople->GetRoomAir()->SwitchFan(5, true);
	for (i = 0; i < 5; i++)
	{
		pPeople->Tick();		//Neither has got as far as it goes, and it's in the middle of a minute.
	}
	uiTicks = pPeople->GetTicks();
	uiOpened = pPeople->GetWindows()->GetMoved(uiOpens);
	uiSwitched = pPeople->GetFans()->GetMoved(5);
	iOpen = pPeople->GetWindows()->GetOpen(uiOpens, uiTicks);
	iSpeed = pPeople->GetFans()->GetSpeed(5, uiTicks);
	AssertInt(12, pPeople->GetTicksInMinute());
	AssertTrue((iOpen > 0) && (iOpen < WINDOW_OPEN));
	AssertTrue((iSpeed > 0) && (iSpeed < GetFanFastest(5, pPeople->GetFans()->GetFans()->Get(5)->uiKind)));

	//Whoever's come into the building they're going to over a walkway goes the rest of the way unseen.  Whoever's been told to go
	//elsewhere this minute, and hasn't had their turn to set off, sets off as soon as they're read,
	//unless they're there already, as whoever drives for their work is.
	uiOut = 0;
	for (uiWho = 0; uiWho < pPeople->NumWhos(); uiWho++)
	{
		if (pPeople->GetWalkers()->IsWalking(uiWho))
		{
			uiOut += psParts->pcWays->IsSameLot(pPeople->GetPlace(uiWho), pPeople->GetWalkers()->Get(uiWho)->sGoal) ? 0 : 1;
		}
		else if (pPeople->IsWell(uiWho) && pPeople->IsGoing(uiWho) && !pPeople->GetPlace(uiWho).Is(pPeople->GetSteps()->Get(uiWho)->sPlace))
		{
			uiOut += psParts->pcWays->IsSameLot(pPeople->GetPlace(uiWho), pPeople->GetSteps()->Get(uiWho)->sPlace) ? 0 : 1;
		}
	}
	uiVisitors = pPeople->GetVisitors()->NumVisitors();
	AssertTrue(uiVisitors > 10);
	pPeople->GetVisitors()->GetVisitor(3)->uiVisit = VS_Coming;		//On a train, that isn't saved.
	pPeople->GetVisitors()->GetVisitor(4)->uiUntil = 1001;
	fOutside = pPeople->GetAir()->GetOutside();
	pPeople->GetAir()->SetDegrees(7, 31.5f);
	pPeople->GetAir()->SetSmoke(7, 0.25f);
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
	gcObjects.AddConstructor<CBehaviourStepper>();
	bRefused = true;
	pPeople = CPointer(ReadNamedObjectFile(TEST_SAVED_FILE, TEST_SAVED_NAME, &bRefused));
	AssertFalse(bRefused);
	AssertTrue(pPeople.IsNotNull());
	pPeople->GoOn(psParts);
	AssertInt(uiTicks, pPeople->GetTicks());
	AssertInt(12, pPeople->GetTicksInMinute());
	AssertTrue(pPeople->GetWindows()->IsOpen(uiOpens));
	AssertInt(uiOpened, pPeople->GetWindows()->GetMoved(uiOpens));
	AssertInt(iOpen, pPeople->GetWindows()->GetOpen(uiOpens, pPeople->GetTicks()));
	AssertFalse(pPeople->GetWindows()->IsOpen(uiOpens + 1));
	AssertTrue(pPeople->GetWindows()->IsBarred(uiOpens + 1));
	AssertTrue(pPeople->GetFans()->IsOn(5));
	AssertInt(uiSwitched, pPeople->GetFans()->GetMoved(5));
	AssertInt(iSpeed, pPeople->GetFans()->GetSpeed(5, pPeople->GetTicks()));
	AssertFloat(31.5f, pPeople->GetAir()->GetDegrees(7), 4);
	AssertFloat(fOutside, pPeople->GetAir()->GetOutside(), 5);
	AssertFloat(0.25f, pPeople->GetAir()->GetSmoke(7), 4);
	AssertSize(uiVisitors, pPeople->GetVisitors()->NumVisitors());
	AssertInt(VS_Away, pPeople->GetVisitors()->GetVisitor(3)->uiVisit);
	AssertInt(1001, pPeople->GetVisitors()->GetVisitor(4)->uiUntil);
	cAfter.Init();
	cAfter.Make(psParts->pcCity, &pPeople);
	AssertInt(0, memcmp(cBefore.masTime.GetData(), cAfter.masTime.GetData(), sizeof(SCityTime)));
	AssertTrue(cBefore.masPeople.Equals(&cAfter.masPeople));
	AssertTrue(cBefore.masTies.Equals(&cAfter.masTies));
	AssertTrue(cBefore.masHouseholds.Equals(&cAfter.masHouseholds));
	AssertTrue(cBefore.masDwellings.Equals(&cAfter.masDwellings));
	AssertTrue(cBefore.masPosts.Equals(&cAfter.masPosts));
	AssertTrue(cBefore.masVehicles.NumElements() > 0);
	AssertTrue(cBefore.masVehicles.Equals(&cAfter.masVehicles));
	AssertTrue(cBefore.mauiCodes.NumElements() > 0);
	AssertTrue(cBefore.mauiCodes.Equals(&cAfter.mauiCodes));
	AssertTrue(cBefore.masTold.NumElements() > 0);
	AssertTrue(cBefore.masTold.Equals(&cAfter.masTold));
	AssertTrue(cBefore.mauiPockets.NumElements() > 0);
	AssertTrue(cBefore.mauiPockets.Equals(&cAfter.mauiPockets));
	AssertTrue(cBefore.masPlaceBooks.NumElements() > 0);
	AssertTrue(cBefore.masPlaceBooks.Equals(&cAfter.masPlaceBooks));
	AssertTrue(cBefore.masBooks.NumElements() > 0);
	AssertTrue(cBefore.masBooks.Equals(&cAfter.masBooks));
	AssertTrue(cBefore.masPurse.Equals(&cAfter.masPurse));
	AssertTrue(cBefore.masHolders.Equals(&cAfter.masHolders));
	AssertTrue(cBefore.masItems.Equals(&cAfter.masItems));
	AssertTrue(cBefore.mauiFirstItems.Equals(&cAfter.mauiFirstItems));
	AssertSize(uiOut, pPeople->NumOut());

	for (i = 0; i < 10 * 60 * TICKS_IN_MINUTE; i++)
	{
		pPeople->Tick();
	}
	AssertInt(18 * 60 + 30, pPeople->GetMinuteOfDay());
	uiHungry = 0;
	for (uiWho = 0; uiWho < pPeople->NumWhos(); uiWho++)
	{
		uiHungry += (pPeople->GetCreature(uiWho)->auiLevels[CN_Hunger] < 30) ? 1 : 0;
	}
	AssertTrue(uiHungry * 10 < pPeople->NumWhos());		//It's nearly time to eat.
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
	STestCity				sCity;
	CFileUtil				cFileUtil;
	CCityFile				cFile;
	CCityPeopleRecords		cRecords;
	SCityParts				sParts;
	Ptr<CCityBehaviour>		pPeople;

	BeginTests();
	ObjectsInit();
	ImageChannelDescriptorInit();
	cFileUtil.RemoveDir(TEST_PEOPLE_FOLDER);
	AssertTrue(cFileUtil.TouchDir(TEST_PEOPLE_FOLDER));

	InitTestCity(&sCity, 2, 192, 160);
	sParts.pcCity = &sCity.cCity;
	sParts.pcPaths = &sCity.cPaths;
	sParts.pcWays = &sCity.cWays;
	sParts.pcRoutes = &sCity.cRoutes;
	sParts.pcHomes = &sCity.cHomes;
	sParts.pcTraffic = NULL;
	sParts.pcThreads = NULL;

	pPeople = MakePeople(&sParts, 12 * 60);
	AssertTrue(WriteCity(&sCity.cCity, &pPeople, TEST_PEOPLE_FILE));
	cFile.Init();
	AssertTrue(cFile.Load(TEST_PEOPLE_FILE));
	cRecords.Init();
	cRecords.Make(&sCity.cCity, &pPeople);
	AssertSection(&cFile, CITY_SECTION_LOTS, &cRecords.masLots);
	AssertSection(&cFile, CITY_SECTION_HOMES, &cRecords.masHomes);
	AssertSection(&cFile, CITY_SECTION_HOUSEHOLDS, &cRecords.masHouseholds);
	AssertSection(&cFile, CITY_SECTION_PEOPLE, &cRecords.masPeople);
	AssertSection(&cFile, CITY_SECTION_TIES, &cRecords.masTies);
	AssertSection(&cFile, CITY_SECTION_POSTS, &cRecords.masPosts);
	AssertSection(&cFile, CITY_SECTION_HOLDERS, &cRecords.masHolders);
	cRecords.Kill();
	TestPeopleReadBack(&pPeople, &cFile);
	TestItemsReadBack(&sCity.cCity, &pPeople, &cFile);
	TestPeopleFileBroken(&cFile);
	cFile.Kill();
	pPeople = NULL;
	ObjectsFlush();

	TestPeopleSaved(&sParts);

	KillTestCity(&sCity);
	cFileUtil.RemoveDir(TEST_PEOPLE_FOLDER);
	ORoot()->RemoveAll();
	ObjectsFlush();
	ImageChannelDescriptorKill();
	ObjectsKill();
	TestStatistics();
}
