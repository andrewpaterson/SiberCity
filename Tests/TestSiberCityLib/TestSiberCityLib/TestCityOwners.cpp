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
#include "BaseLib/StringHelper.h"
#include "SiberCityLib/CityOwners.h"
#include "SiberCityLib/CityPlaces.h"
#include "SiberCityLib/OwnedVehicles.h"
#include "SiberCityLib/Props.h"
#include "SiberCityLib/Valuables.h"
#include "StandardLib/Objects.h"
#include "TestCityHelpers.h"
#include "TestLib/Assert.h"


#define TEST_OWNERS_PEOPLE	1600
#define TEST_OWNERS_STOREYS	12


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
	for (ui = 0; ui < pcPeople->NumPosts(); ui++)
	{
		if ((pcPeople->GetPost(ui)->uiWorkplace != BEHAVIOUR_NONE) && (pcPeople->GetPost(ui)->uiWho != BEHAVIOUR_NONE))
		{
			sOwner = pcPeople->GetOwnerOfArea(pcPeople->GetPost(ui)->uiWorkplace);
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
		sOwner = pcPeople->GetOwnerOfArea(ui);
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
		else if ((sOwner.uiKind == OW_Person) && (psArea->uiArea == HA_Shop) && !IsSameOwner(sOwner, (psArea->uiLot != CITY_NONE) ? pcPeople->GetOwnerOfLot(psArea->uiLot) : MakeOwner(OW_City)))
		{
			uiPost = pcPeople->GetPerson(sOwner.uiWhich)->uiPost;
			iWrong += ((uiPost != BEHAVIOUR_NONE) && (pcPeople->GetPost(uiPost)->uiWorkplace == ui)) ? 0 : 1;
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
	pcGrid = &psCity->cMaker.mcGrid;
	iWrong = 0;
	iBelongings = 0;
	for (sCell.y = 0; sCell.y < pcGrid->GetDepth(); sCell.y++)
	{
		for (sCell.x = 0; sCell.x < pcGrid->GetWidth(); sCell.x++)
		{
			for (uiProps = pcGrid->GetProps(sCell.x, sCell.y, &psProp); uiProps > 0; uiProps--, psProp++)
			{
				sOwner = pcPeople->GetOwnerOfProp(sCell, psProp);
				aiKinds[sOwner.uiKind]++;
				if ((sOwner.uiKind == OW_Nobody) && !IsNobodys(GetPlainProp(psProp->uiProp)))
				{
					bUnowned = false;
					for (iStorey = 0; iStorey < TEST_OWNERS_STOREYS; iStorey++)
					{
						uiRoom = pcPeople->GetRoomAt(MakeCellPlace(sCell, iStorey));
						psRoom = (uiRoom != CITY_NONE) ? psCity->cMaker.mcRooms.GetRoom(uiRoom) : NULL;
						bUnowned = bUnowned || ((psRoom != NULL) && (psRoom->uiHome != CITY_NONE) && IsOwnedHome(psCity->cMaker.mcRooms.GetHome(psRoom->uiHome)->uiKind));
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
		sOwner = pcPeople->GetOwnerOfVehicle((uint16)ui);
		iWrong += ((sOwner.uiKind == OW_Nobody) || ((psVehicle->uiOwnerKind == VO_Household) && !IsSameOwner(sOwner, MakeOwner(OW_Household, psVehicle->uiOwner)))) ? 1 : 0;
		iWrong += ((psVehicle->uiOwnerKind == VO_Work) && !IsSameOwner(sOwner, pcPeople->GetOwnerOfArea(psVehicle->uiOwner))) ? 1 : 0;
		iWork += (psVehicle->uiOwnerKind == VO_Work) ? 1 : 0;
	}
	AssertInt(0, iWrong);
	AssertTrue(iWork >= 5);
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
	InitTestCity(&sCity, 4, 192, 192);
	pSimulation = OPMalloc<CCitySimulation>(&sCity.cMaker, 8 * 60, (size)TEST_OWNERS_PEOPLE);

	TestOwnersCorporations(pSimulation->GetBehaviour());
	TestOwnersPlaces(&sCity, pSimulation->GetBehaviour());
	TestOwnersProps(&sCity, pSimulation->GetBehaviour());
	TestOwnersVehicles(pSimulation->GetBehaviour());

	pSimulation = NULL;
	KillTestCity(&sCity);
	ObjectsKill(false);
	TestStatistics();
}
