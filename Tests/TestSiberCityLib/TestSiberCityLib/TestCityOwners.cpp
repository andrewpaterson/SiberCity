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
#include "BaseLib/Logger.h"
#include "BaseLib/StringHelper.h"
#include "SiberCityLib/BelongingsCard.h"
#include "SiberCityLib/CityOwners.h"
#include "SiberCityLib/CityPlaces.h"
#include "SiberCityLib/OwnedVehicles.h"
#include "SiberCityLib/Props.h"
#include "SiberCityLib/SubjectCard.h"
#include "SiberCityLib/Valuables.h"
#include "StandardLib/Objects.h"
#include "TestCityHelpers.h"
#include "TestLib/Assert.h"


#define TEST_OWNERS_PEOPLE	1600
#define TEST_OWNERS_STOREYS	12
#define TEST_OWNERS_MINUTES	600
#define TEST_OWNERS_AREA	480		//Pixels.


//////////////////////////////////////////////////////////////////////////
//
// Each has one owner, who's grown and has no other, a name that no other has and somewhere that people work.
//
//////////////////////////////////////////////////////////////////////////
static void TestOwnersCorporations(CCityBehaviour* pcPeople)
{
	CArrayTemplate<uint16>	auiPlaces;
	CCityOwners*			pcOwners;
	CChars					szOne;
	CChars					szOther;
	SOwner					sOwner;
	uint16					ui;
	uint16					uiOther;
	int32					iWrong;

	pcOwners = pcPeople->GetOwners();
	AssertTrue((pcOwners->NumCorporations() >= 4) && (pcOwners->NumCorporations() <= 30));
	auiPlaces.Init();
	auiPlaces.AddNum(pcOwners->NumCorporations());
	auiPlaces.Zero();
	for (ui = 0; ui < pcPeople->GetWork()->Num(); ui++)
	{
		if ((pcPeople->GetWork()->Get(ui)->uiWorkplace != BEHAVIOUR_NONE) && (pcPeople->GetWork()->Get(ui)->uiWho != BEHAVIOUR_NONE))
		{
			sOwner = pcPeople->GetOwning()->GetOfArea(pcPeople->GetWork()->Get(ui)->uiWorkplace);
			(*auiPlaces.Get((sOwner.uiKind == OW_Corporation) ? sOwner.uiWhich : 0)) += (uint16)((sOwner.uiKind == OW_Corporation) ? 1 : 0);
		}
	}
	iWrong = 0;
	for (ui = 0; ui < pcOwners->NumCorporations(); ui++)
	{
		iWrong += ((*auiPlaces.Get(ui) == 0) || (pcPeople->GetCreature(pcOwners->GetCorporation(ui)->uiOwner)->uiAge < CAG_Grown)) ? 1 : 0;
		AssertInt(ui, pcOwners->FindCorporationOf(pcOwners->GetCorporation(ui)->uiOwner));
		szOne.Init();
		pcOwners->AppendName(&szOne, pcPeople, ui);
		for (uiOther = 0; uiOther < ui; uiOther++)
		{
			szOther.Init();
			pcOwners->AppendName(&szOther, pcPeople, uiOther);
			iWrong += (szOne.Equals(szOther.Text()) || (pcPeople->GetPerson(pcOwners->GetCorporation(ui)->uiOwner)->uiHousehold == pcPeople->GetPerson(pcOwners->GetCorporation(uiOther)->uiOwner)->uiHousehold)) ? 1 : 0;
			szOther.Kill();
		}
		szOne.Kill();
	}
	AssertInt(0, iWrong);
	auiPlaces.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Big homes are those who live there's, and what's let is somebody else's.  A small shop is one of those who work in it's, and the city has
// its own.
//
//////////////////////////////////////////////////////////////////////////
static void TestOwnersPlaces(STestCity* psCity, CCityBehaviour* pcPeople)
{
	SHomeArea*	psArea;
	SOwner		sOwner;
	uint16		uiHousehold;
	uint16		uiPost;
	uint16		ui;
	int32		aiKinds[OW_Max];
	int32		iWrong;
	int32		iShops;
	int32		iOwnHomes;

	memset(aiKinds, 0, sizeof(aiKinds));
	iWrong = 0;
	iShops = 0;
	iOwnHomes = 0;
	for (ui = 0; ui < psCity->cHomes.NumAreas(); ui++)
	{
		psArea = psCity->cHomes.GetArea(ui);
		sOwner = pcPeople->GetOwning()->GetOfArea(ui);
		aiKinds[sOwner.uiKind]++;
		if (psArea->uiArea == HA_Dwelling)
		{
			uiHousehold = pcPeople->GetHouseholds()->GetDwelling(ui)->uiHousehold;
			if (IsOwnedHome(psArea->uiKind) && (uiHousehold != BEHAVIOUR_NONE))
			{
				iWrong += IsSameOwner(sOwner, MakeOwner(OW_Household, uiHousehold)) ? 0 : 1;
				iOwnHomes++;
			}
			else if (!IsOwnedHome(psArea->uiKind))
			{
				iWrong += ((sOwner.uiKind == OW_Corporation) || (sOwner.uiKind == OW_Person)) ? 0 : 1;
			}
		}
		else if (IsCitysWork(psArea->uiKind) && (psArea->uiHome != CITY_NONE))
		{
			iWrong += (sOwner.uiKind == OW_City) ? 0 : 1;
		}
		else if ((sOwner.uiKind == OW_Person) && (psArea->uiArea == HA_Shop) && !IsSameOwner(sOwner, (psArea->uiLot != CITY_NONE) ? pcPeople->GetOwning()->GetOfLot(psArea->uiLot) : MakeOwner(OW_City)))
		{
			uiPost = pcPeople->GetPerson(sOwner.uiWhich)->uiPost;
			iWrong += ((uiPost != BEHAVIOUR_NONE) && (pcPeople->GetWork()->Get(uiPost)->uiWorkplace == ui)) ? 0 : 1;
			iShops++;
		}
	}
	AssertInt(0, iWrong);
	AssertInt(0, aiKinds[OW_Lot]);
	AssertInt(0, aiKinds[OW_Resident]);
	AssertInt(0, aiKinds[OW_Home]);
	AssertTrue(iShops >= 20);
	AssertTrue(iOwnHomes >= 5);
	AssertTrue(aiKinds[OW_Corporation] >= 100);
}


//////////////////////////////////////////////////////////////////////////
//
// Everything that stands in the city is somebody's but for what the weather has left, and what's in shacks and squats that are empty.
//
//////////////////////////////////////////////////////////////////////////
static void TestOwnersProps(STestCity* psCity, CCityBehaviour* pcPeople)
{
	CCityGrid*	pcGrid;
	SCityProp*	psProp;
	SCityRoom*	psRoom;
	SOwner		sOwner;
	SInt32Vec2	sCell;
	size		uiProps;
	uint16		uiRoom;
	int32		aiKinds[OW_Max];
	int32		iWrong;
	int32		iBelongings;
	int32		iStorey;
	bool		bUnowned;

	memset(aiKinds, 0, sizeof(aiKinds));
	pcGrid = psCity->cCity.GetGrid();
	iWrong = 0;
	iBelongings = 0;
	for (sCell.y = 0; sCell.y < pcGrid->GetDepth(); sCell.y++)
	{
		for (sCell.x = 0; sCell.x < pcGrid->GetWidth(); sCell.x++)
		{
			for (uiProps = pcGrid->GetProps(sCell.x, sCell.y, &psProp); uiProps > 0; uiProps--, psProp++)
			{
				sOwner = pcPeople->GetOwning()->GetOfProp(sCell, psProp);
				aiKinds[sOwner.uiKind]++;
				if ((sOwner.uiKind == OW_Nobody) && !IsNobodys(GetPlainProp(psProp->uiProp)))
				{
					bUnowned = false;
					for (iStorey = 0; iStorey < TEST_OWNERS_STOREYS; iStorey++)
					{
						uiRoom = pcPeople->GetRoomAt(MakeCellPlace(sCell, iStorey));
						psRoom = (uiRoom != CITY_NONE) ? psCity->cCity.GetRooms()->GetRoom(uiRoom) : NULL;
						bUnowned = bUnowned || ((psRoom != NULL) && (psRoom->uiHome != CITY_NONE) && IsOwnedHome(psCity->cCity.GetRooms()->GetHome(psRoom->uiHome)->uiKind));
					}
					iWrong += bUnowned ? 0 : 1;
				}
				iBelongings += ((sOwner.uiKind == OW_Household) && (FindValuableOf(GetPlainProp(psProp->uiProp)) != VALUABLE_NONE)) ? 1 : 0;
			}
		}
	}
	AssertInt(0, iWrong);
	AssertInt(0, aiKinds[OW_Lot] + aiKinds[OW_Resident] + aiKinds[OW_Home]);
	AssertTrue(iBelongings > 50);
	AssertTrue((aiKinds[OW_Corporation] > 5000) && (aiKinds[OW_Household] > 500) && (aiKinds[OW_City] > 1000) && (aiKinds[OW_Person] > 100) && (aiKinds[OW_Nobody] > 50));
}


//////////////////////////////////////////////////////////////////////////
//
// A van is whose the place that it works for is, and every vehicle's somebody's.
//
//////////////////////////////////////////////////////////////////////////
static void TestOwnersVehicles(CCityBehaviour* pcPeople)
{
	SOwnedVehicle*	psVehicle;
	SOwner			sOwner;
	size			ui;
	int32			iWrong;
	int32			iWork;

	iWrong = 0;
	iWork = 0;
	for (ui = 0; ui < pcPeople->GetVehicles()->NumVehicles(); ui++)
	{
		psVehicle = pcPeople->GetVehicles()->Get(ui);
		sOwner = pcPeople->GetOwning()->GetOfVehicle((uint16)ui);
		iWrong += ((sOwner.uiKind == OW_Nobody) || ((psVehicle->uiOwnerKind == VO_Household) && !IsSameOwner(sOwner, MakeOwner(OW_Household, psVehicle->uiOwner)))) ? 1 : 0;
		iWrong += ((psVehicle->uiOwnerKind == VO_Work) && !IsSameOwner(sOwner, pcPeople->GetOwning()->GetOfArea(psVehicle->uiOwner))) ? 1 : 0;
		iWork += (psVehicle->uiOwnerKind == VO_Work) ? 1 : 0;
	}
	AssertInt(0, iWrong);
	AssertTrue(iWork >= 5);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether somebody who lives there knows them.
//
//////////////////////////////////////////////////////////////////////////
static bool IsGuest(CCityBehaviour* pcPeople, uint16 uiWho, uint16 uiDwelling)
{
	uint16	uiHousehold;
	uint16	uiOther;

	uiHousehold = pcPeople->GetHouseholds()->GetDwelling(uiDwelling)->uiHousehold;
	uiOther = (uiHousehold != BEHAVIOUR_NONE) ? pcPeople->GetHouseholds()->Get(uiHousehold)->uiFirst : (uint16)BEHAVIOUR_NONE;
	while ((uiOther != BEHAVIOUR_NONE) && (pcPeople->GetTies()->Find(uiOther, uiWho) == NULL) && (pcPeople->GetTies()->Find(uiWho, uiOther) == NULL))
	{
		uiOther = pcPeople->GetHouseholds()->GetNext(uiOther);
	}
	return uiOther != BEHAVIOUR_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether somebody may use something somewhere: it's their home, their work or their building, it's for anybody, or it's the toilet that
// whoever serves at a stall has been lent.
//
//////////////////////////////////////////////////////////////////////////
static bool MayUse(CCityBehaviour* pcPeople, uint16 uiWho, uint16 uiArea, uint16 uiTask, uint16 uiWork)
{
	SHomeArea*	psArea;
	SHomeArea*	psWork;

	psArea = pcPeople->GetParts()->pcHomes->GetArea(uiArea);
	psWork = (uiWork != POST_NO_WORKPLACE) ? pcPeople->GetParts()->pcHomes->GetArea(uiWork) : NULL;
	if ((uiTask == PTA_Toilet) && ((psArea->uiArea == HA_Shared) || ((psWork != NULL) && (psWork->uiToilet == uiArea))))
	{
		return true;		//Whoever's at a shop uses the building's.
	}
	switch (pcPeople->GetOwning()->GetWhoMayUse(uiArea, IsWorkTask(uiTask)))
	{
	case WU_Home:		return (pcPeople->GetHouseholdOf(uiWho)->uiDwelling == uiArea) || IsGuest(pcPeople, uiWho, uiArea);
	case WU_Building:	return (pcPeople->GetParts()->pcHomes->GetArea(pcPeople->GetHouseholdOf(uiWho)->uiDwelling)->uiLot == psArea->uiLot) || ((psWork != NULL) && (psWork->uiLot == psArea->uiLot));
	case WU_Staff:		return (uiWork == uiArea) || ((psWork != NULL) && (psWork->uiStaff == uiArea)) || (uiTask == PTA_FindWork);
	default:			return true;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// In a day nobody uses what isn't for them.  Whoever loses their work while they're at something there finishes that, and
// whoever mends something in a home may use its toilet.
//
//////////////////////////////////////////////////////////////////////////
static void TestWhoUses(Ptr<CCitySimulation> pSimulation)
{
	CCityBehaviour*			pcPeople;
	SDoing*					psDoing;
	uint32					uiOffer;
	uint16					uiWho;
	uint16					uiArea;
	int32					iTicks;
	int32					iUses;
	int32					iWrong;
	CArrayTemplate<uint16>	auiWork;	//By person: where they work, or did when they began what they're doing.
	CArrayTemplate<uint32>	auiOffers;	//And what that is of.
	CArrayTemplate<uint16>	auiMended;	//The last home where they mended something.
	uint16					uiNone;

	pcPeople = pSimulation->GetBehaviour();
	auiWork.Init();
	auiOffers.Init();
	auiMended.Init();
	uiNone = POST_NO_WORKPLACE;
	uiOffer = ITEM_NONE;
	for (uiWho = 0; uiWho < pcPeople->NumWhos(); uiWho++)
	{
		auiWork.Add(&uiNone);
		auiMended.Add(&uiNone);
		auiOffers.Add(&uiOffer);
	}
	iUses = 0;
	iWrong = 0;
	for (iTicks = 0; iTicks < TEST_OWNERS_MINUTES * TICKS_IN_MINUTE; iTicks++)
	{
		pSimulation->Tick();
		for (uiWho = (uint16)(iTicks % TICKS_IN_MINUTE); uiWho < pcPeople->NumWhos(); uiWho = (uint16)(uiWho + TICKS_IN_MINUTE))
		{
			psDoing = pcPeople->GetSteps()->Get(uiWho);
			uiOffer = psDoing->sWant.uiOffer;
			if (pcPeople->GetPerson(uiWho)->uiPost != BEHAVIOUR_NONE)
			{
				*auiWork.Get(uiWho) = pcPeople->GetWork()->Get(pcPeople->GetPerson(uiWho)->uiPost)->uiWorkplace;
			}
			else if (uiOffer != *auiOffers.Get(uiWho))
			{
				*auiWork.Get(uiWho) = uiNone;
			}
			*auiOffers.Get(uiWho) = uiOffer;
			if (psDoing->sWant.uiTask == PTA_Mend)
			{
				*auiMended.Get(uiWho) = pcPeople->GetParts()->pcHomes->GetAreaAt(pcPeople->GetPlace(uiWho));
			}
			if ((psDoing->sWant.uiTask == BEHAVIOUR_NONE) || (uiOffer == ITEM_NONE))
			{
				continue;
			}
			uiArea = pcPeople->GetOffers()->Get(uiOffer)->uiArea;
			iUses++;
			iWrong += (((psDoing->sWant.uiTask == PTA_Toilet) && (uiArea == *auiMended.Get(uiWho))) || MayUse(pcPeople, uiWho, uiArea, psDoing->sWant.uiTask, *auiWork.Get(uiWho))) ? 0 : 1;
		}
	}
	AssertTrue(iUses > 10000);
	AssertInt(0, iWrong);
	auiMended.Kill();
	auiOffers.Kill();
	auiWork.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Whatever's pressed in an area is found, and has all that's said of it.  There are things of all four who may use them, and a roof's are
// the building's.
//
//////////////////////////////////////////////////////////////////////////
static void TestThingCards(STestCity* psCity, CCityBehaviour* pcPeople)
{
	Ptr<CCityArea>	pArea;
	CPictureStore	cStore;
	SAreaPicture*	psShown;
	SCityProp*		psProp;
	SChosenThing	sThing;
	CSubjectCard	cCard;
	SInt32Vec2		sSize;
	size			uiProps;
	size			ui;
	int32			aiUses[WU_Staff + 1];
	int32			iFound;
	int32			iRooms;
	int32			iWrong;
	int32			x;
	int32			y;

	cStore.Init(psCity->cCity.GetGrid(), psCity->cCity.GetPictures(), NULL);
	pArea = OPMalloc<CCityArea>(psCity->cCity.GetGrid(), &cStore, TEST_OWNERS_AREA, TEST_OWNERS_AREA);
	cCard.Init();
	iWrong = 0;
	iRooms = 0;
	iFound = 0;
	pArea->Show(SInt32Vec2(psCity->cCity.GetGrid()->GetWidth() / 2, psCity->cCity.GetGrid()->GetDepth() / 2), LEVELS_IN_STOREY);
	for (ui = 0; ui < pArea->NumShown(); ui++)
	{
		psShown = pArea->GetShown(ui);
		if (cStore.IsProp(psShown->uiPicture))
		{
			psProp = pArea->FindPropOf(psShown);
			iWrong += ((psProp == NULL) || (psProp->uiColumn != (psShown->uiX % REGION_SIZE) + (psShown->uiY % REGION_SIZE) * REGION_SIZE)) ? 1 : 0;
			iFound++;
		}
	}
	gcLogger.Info2(IntToString(iFound), " things are drawn", NULL);
	AssertTrue(iFound > 20);
	AssertInt(0, iWrong);
	for (y = 0; y < TEST_OWNERS_AREA; y += 5)
	{
		for (x = 0; x < TEST_OWNERS_AREA; x += 5)
		{
			sSize.Init(x, y);
			if (FindThingAt(&pArea, pcPeople, sSize, &sThing))
			{
				cCard.MakeThing(pcPeople, &sThing);
				iRooms += sThing.bRoom ? 1 : 0;
				iWrong += ((cCard.szName.Length() < 3) || !(cCard.cOwner.szText.StartsWith("Belongs to ") || cCard.cOwner.szText.Contains("\nBelongs to ")) || cCard.cDoing.Empty() || (cCard.cDoing.szText.Contains(" degrees") != sThing.bRoom)) ? 1 : 0;
			}
		}
	}
	AssertTrue(iRooms > 50);
	AssertInt(0, iWrong);

	memset(aiUses, 0, sizeof(aiUses));
	sThing.Init();
	for (y = 0; y < psCity->cCity.GetGrid()->GetDepth(); y++)
	{
		for (x = 0; x < psCity->cCity.GetGrid()->GetWidth(); x++)
		{
			for (uiProps = psCity->cCity.GetGrid()->GetProps(x, y, &psProp); uiProps > 0; uiProps--, psProp++)
			{
				sThing.sCell.Init(x, y);
				sThing.sProp = *psProp;
				cCard.MakeThing(pcPeople, &sThing);
				iWrong += (cCard.cOwner.szText.Length() <= strlen("Belongs to ")) ? 1 : 0;
				for (ui = 0; ui <= WU_Staff; ui++)
				{
					aiUses[ui] += (cCard.cOwner.szText.Contains(GetUsePhrase((EWhoMayUse)ui))) ? 1 : 0;
				}
				if (strcmp(cCard.cDoing.szText.Text(), "On the roof") == 0)
				{
					iWrong += (pcPeople->GetRoomAt(pcPeople->GetOwning()->GetPlaceOfProp(sThing.sCell, psProp)) != CITY_NONE) ? 1 : 0;
				}
			}
		}
	}
	AssertInt(0, iWrong);
	for (ui = 0; ui <= WU_Staff; ui++)
	{
		AssertTrue(aiUses[ui] > 20);
	}
	cCard.Kill();
	pArea = NULL;
	cStore.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A thing's called what it is, not which picture of it.
//
//////////////////////////////////////////////////////////////////////////
static void TestPropNames(void)
{
	static const char* const	aaszNames[][2] = {{"fish stall one", "Fish stall"}, {"office desk", "Office desk"}, {"sofa 3", "Sofa"}, {"plane dying 2", "Plane tree"}, {"street cherry lush", "Street cherry tree"}, {"street hook thorn dying", "Street hook thorn tree"}, {"stinkwood dead", "Stinkwood tree"}, {"canary pine thin", "Canary pine tree"}, {"viburnum well", "Viburnum"}, {"laurel lush", "Laurel tree"}, {"hackberry thin 3", "Hackberry tree"}, {"street karee well", "Street karee tree"}, {"bank fill grass 4", "Bank fill grass"}, {"num num shrub thin", "Num num shrub"}, {"box hedge lush", "Box hedge"}};
	CChars						szName;
	size						ui;

	for (ui = 0; ui < sizeof(aaszNames) / sizeof(aaszNames[0]); ui++)
	{
		szName.Init();
		AppendPropName(&szName, aaszNames[ui][0]);
		AssertString(aaszNames[ui][1], szName.Text());
		szName.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever has a corporation or a shop is said to, and so is whoever has their home.
//
//////////////////////////////////////////////////////////////////////////
static void TestPlacesOwned(CCityBehaviour* pcPeople)
{
	CBelongingsCard	cCard;
	SHousehold*		psHousehold;
	uint16			uiArea;
	uint16			uiCorporation;
	SOwner			sOwner;
	int32			iPlaces;
	int32			iWrong;

	cCard.Init();
	iWrong = 0;
	iPlaces = 0;
	for (uiCorporation = 0; uiCorporation < pcPeople->GetOwners()->NumCorporations(); uiCorporation++)
	{
		cCard.Make(pcPeople, pcPeople->GetOwners()->GetCorporation(uiCorporation)->uiOwner);
		iWrong += (strstr(cCard.cPlaces.szText.Text(), " of work") == NULL) ? 1 : 0;
	}
	for (uiArea = 0; uiArea < pcPeople->GetParts()->pcHomes->GetOutdoors(); uiArea++)
	{
		sOwner = pcPeople->GetOwning()->GetOfArea(uiArea);
		if ((sOwner.uiKind == OW_Person) && (pcPeople->GetParts()->pcHomes->GetArea(uiArea)->uiArea >= HA_Firm) && (pcPeople->GetPerson(sOwner.uiWhich)->uiPost != BEHAVIOUR_NONE) &&
			(pcPeople->GetWork()->Get(pcPeople->GetPerson(sOwner.uiWhich)->uiPost)->uiWorkplace == uiArea))
		{
			cCard.Make(pcPeople, sOwner.uiWhich);
			iWrong += (strstr(cCard.cPlaces.szText.Text(), "where they work") == NULL) ? 1 : 0;
			iPlaces++;
		}
		if ((sOwner.uiKind == OW_Household) && (pcPeople->GetParts()->pcHomes->GetArea(uiArea)->uiArea == HA_Dwelling))
		{
			psHousehold = pcPeople->GetHouseholds()->Get(sOwner.uiWhich);
			cCard.Make(pcPeople, psHousehold->uiFirst);
			iWrong += ((psHousehold->uiDwelling == uiArea) && (strstr(cCard.cPlaces.szText.Text(), "Their home") == NULL)) ? 1 : 0;
		}
	}
	AssertTrue(iPlaces > 20);
	AssertInt(0, iWrong);
	cCard.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void TestCityOwners(void)
{
	Ptr<CCitySimulation>	pSimulation;
	STestCity				sCity;

	BeginTests();
	ObjectsInit();
	InitTestCity(&sCity, 5, 192, 192);
	pSimulation = OPMalloc<CCitySimulation>(&sCity.cCity, 8 * 60, (size)TEST_OWNERS_PEOPLE);

	TestOwnersCorporations(pSimulation->GetBehaviour());
	TestOwnersPlaces(&sCity, pSimulation->GetBehaviour());
	TestOwnersProps(&sCity, pSimulation->GetBehaviour());
	TestOwnersVehicles(pSimulation->GetBehaviour());
	TestThingCards(&sCity, pSimulation->GetBehaviour());
	TestPropNames();
	TestPlacesOwned(pSimulation->GetBehaviour());
	TestWhoUses(pSimulation);

	pSimulation = NULL;
	KillTestCity(&sCity);
	ObjectsKill(false);
	TestStatistics();
}
