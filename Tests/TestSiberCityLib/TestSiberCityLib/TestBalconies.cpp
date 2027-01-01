/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2027 Andrew Paterson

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
#include "BaseLib/Logger.h"
#include "ProceduralLib/PersonTasks.h"
#include "StandardLib/Objects.h"
#include "SupportLib/ImageChannel.h"
#include "SiberCityLib/CityMaker.h"
#include "SiberCityLib/PeopleShown.h"
#include "TestCityHelpers.h"
#include "TestLib/Assert.h"


#define TEST_BALCONY_TOWN		192
#define TEST_BALCONY_MINUTES	(5 * 60)


//////////////////////////////////////////////////////////////////////////
//
// Each has a door behind it, and nearly all have somewhere to stand that's gone to from the room.
//
//////////////////////////////////////////////////////////////////////////
static void TestBalconyDoors(CCity* pcCity, CCityBehaviour* pcPeople)
{
	CCityGrid*			pcGrid;
	SCityProp*			psProp;
	SInt32Vec2			sInside;
	SInt32Vec2			sWall;
	ECitySide			eSide;
	size				uiProps;
	uint32				ui;
	int32				iBalconies;
	int32				iDoors;
	int32				iSpots;
	int32				iStorey;
	int32				x;
	int32				y;

	pcGrid = pcCity->GetGrid();
	iBalconies = 0;
	iDoors = 0;
	for (y = 0; y < pcGrid->GetDepth(); y++)
	{
		for (x = 0; x < pcGrid->GetWidth(); x++)
		{
			for (uiProps = pcGrid->GetProps(x, y, &psProp); uiProps > 0; uiProps--, psProp++)
			{
				if (!IsBalcony(psProp->uiProp))
				{
					continue;
				}
				iBalconies++;
				eSide = (ECitySide)GetPropTurn(psProp);		//The wall's behind it.
				sInside = GetBeside(x, y, eSide);
				iStorey = (pcGrid->GetPropPlace(x, y, psProp).z - pcGrid->GetStoreyHeight(sInside.x, sInside.y, 0)) / STOREY_HEIGHT;
				sWall = GetBesideWall(sInside, GetOppositeSide(eSide), 0);
				iDoors += (pcGrid->GetPatternKind(sWall.x, sWall.y, pcGrid->GetStoreyHeight(sInside.x, sInside.y, iStorey) + PROP_FOOT) == FK_Door) ? 1 : 0;
			}
		}
	}
	iSpots = 0;
	for (ui = 0; ui < pcPeople->GetParts()->pcHomes->NumSpots(); ui++)
	{
		iSpots += (pcPeople->GetSpot(ui)->uiAt == CPA_Balcony) ? 1 : 0;
	}
	gcLogger.Info2(IntToString(iSpots), " of ", IntToString(iBalconies), " balconies can be stood on", NULL);
	AssertTrue(iBalconies > 20);
	AssertInt(iBalconies, iDoors);
	AssertTrue(iSpots <= iBalconies);
	AssertTrue(iSpots * 20 >= iBalconies * 19);
}


//////////////////////////////////////////////////////////////////////////
//
// Somebody at home who has one smokes on it and not on the pavement: never two on the same.
//
//////////////////////////////////////////////////////////////////////////
static void TestBalconySmokers(CCity* pcCity, CCitySimulation* pcSimulation)
{
	CCityBehaviour*			pcPeople;
	const STaskStep*		psStep;
	SRoomSpot*				psSpot;
	SPersonShown			sShown;
	CArrayTemplate<uint32>	auiUsed;
	size					ui;
	uint32					uiSpot;
	uint16					uiWho;
	int32					iMinute;
	int32					iOut;
	int32					iWrong;

	pcPeople = pcSimulation->GetBehaviour();
	ShowWholeCity(pcPeople, pcCity);
	iOut = 0;
	iWrong = 0;
	auiUsed.Init();
	for (iMinute = 0; iMinute < TEST_BALCONY_MINUTES; iMinute++)
	{
		TickMinutes(pcSimulation, 1);
		auiUsed.ReInit();
		for (uiWho = 0; uiWho < pcPeople->NumWhos(); uiWho++)
		{
			psStep = pcPeople->GetSteps()->GetStep(uiWho);
			uiSpot = pcPeople->GetSpots()->FindOf(uiWho);
			psSpot = (uiSpot != HOME_SPOTS_NONE) ? pcPeople->GetSpot(uiSpot) : NULL;
			if ((psSpot == NULL) || (psSpot->uiAt != CPA_Balcony) || (pcPeople->GetTaskOf(uiWho) != PTA_Smoke) || (psStep == NULL) || (psStep->uiAct != TA_Do))
			{
				continue;
			}
			iOut++;
			iWrong += (pcPeople->GetPeopleShown()->GetShown(uiWho, &sShown) && (sShown.sPlace.x == psSpot->sBody.x) && (sShown.sPlace.y == psSpot->sBody.y) && (sShown.sPlace.z == psSpot->sBody.z)) ? 0 : 1;
			for (ui = 0; ui < auiUsed.NumElements(); ui++)
			{
				iWrong += (*auiUsed.Get(ui) == uiSpot) ? 1 : 0;
			}
			auiUsed.Add(&uiSpot);
		}
	}
	auiUsed.Kill();
	gcLogger.Info2("Somebody smoked on a balcony for ", IntToString(iOut), " minutes of ", IntToString(TEST_BALCONY_MINUTES), NULL);
	AssertTrue(iOut > 10);
	AssertInt(0, iWrong);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void TestBalconies(void)
{
	CCity					cCity;
	Ptr<CCitySimulation>	pSimulation;

	BeginTests();
	ObjectsInit();
	ImageChannelDescriptorInit();

	cCity.Init();
	MakeCity(&cCity, 17, TEST_BALCONY_TOWN, TEST_BALCONY_TOWN);
	pSimulation = OPMalloc<CCitySimulation>(&cCity, 17 * 60);
	TestBalconyDoors(&cCity, pSimulation->GetBehaviour());
	TestBalconySmokers(&cCity, &pSimulation);
	pSimulation = NULL;
	cCity.Kill();

	ImageChannelDescriptorKill();
	ObjectsKill(false);
	TestStatistics();
}
