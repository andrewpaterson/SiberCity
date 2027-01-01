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
#include "BaseLib/StringHelper.h"
#include "SiberCityLib/AreaDoors.h"
#include "SiberCityLib/CityDrives.h"
#include "SiberCityLib/CityMaker.h"
#include "SiberCityLib/CityPlaces.h"
#include "SiberCityLib/OwnedVehicles.h"
#include "SiberCityLib/VehiclePictures.h"
#include "StandardLib/Objects.h"
#include "SupportLib/ImageChannel.h"
#include "TestCityHelpers.h"
#include "TestLib/Assert.h"


#define TEST_DOORS_PICTURES		"Output" _FS_ "VehicleDoors"
#define TEST_DOORS_PEOPLE		3000
#define TEST_DOORS_FROM			430				//Minute of the day, just before most rounds begin.
#define TEST_DOORS_TICKS		(300 * 20)
#define TEST_SHUTTER_SEEN		1000			//Pixels of a shutter that's looked at.


//////////////////////////////////////////////////////////////////////////
//
// They open and shut a tick at a time, stay open for a moment once nobody wants them, and each is by itself.
//
//////////////////////////////////////////////////////////////////////////
static void TestDoorsOpen(void)
{
	CVehicleDoors	cDoors;
	int32			i;

	AssertTrue(HasBackDoors(VK_Van));
	AssertTrue(HasBackDoors(VK_Truck));
	AssertTrue(HasBackDoors(VK_Ambulance));
	AssertTrue(HasBackDoors(VK_ArmouredVan));
	AssertFalse(HasBackDoors(VK_Car));
	AssertFalse(HasBackDoors(VK_Bakkie));
	AssertFalse(HasBackDoors(VK_RubbishTruck));

	cDoors.Init();
	AssertTrue(cDoors.IsShut(3));
	for (i = 0; i < VEHICLE_DOOR_TICKS; i++)
	{
		AssertFalse(cDoors.IsWide(3, VD_Side));
		cDoors.Want(3, VD_Side);
		cDoors.Tick();
		AssertInt(i + 1, cDoors.GetOpen(0)->uiOpen);
	}
	AssertTrue(cDoors.IsWide(3, VD_Side));
	AssertFalse(cDoors.IsWide(3, VD_Back));
	AssertFalse(cDoors.IsShut(3));
	AssertTrue(cDoors.IsShut(4));
	cDoors.Want(4, VD_Back);
	AssertInt(2, (int)cDoors.NumOpen());

	//It lingers, and then takes as long to shut as it did to open.
	for (i = 1; i < VEHICLE_DOOR_LINGERS; i++)
	{
		cDoors.Tick();
		AssertTrue(cDoors.IsWide(3, VD_Side));
	}
	for (i = 0; !cDoors.IsShut(3) && (i < 100); i++)
	{
		cDoors.Tick();
	}
	AssertInt(VEHICLE_DOOR_TICKS, i);
	for (i = 0; i < VEHICLE_DOOR_TICKS + VEHICLE_DOOR_LINGERS; i++)
	{
		cDoors.Tick();
	}
	AssertInt(0, (int)cDoors.NumOpen());
	cDoors.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Each stage and way is cut from its own box.  A side door's only seen of those that point south or west, as people get in at the left,
// and a sheet that isn't there or isn't the right size leaves it unseen.
//
//////////////////////////////////////////////////////////////////////////
static void TestDoorSheets(CCity* pcCity)
{
	CFileUtil			cFileUtil;
	CPictureStore		cStore;
	CVehiclePictures	cPictures;
	CColourPicture		cSheet;
	SVehiclePicture*	psPicture;
	SVehicleDoor		sDoor;
	int32				iRow;
	int32				iSide;
	int32				x;
	int32				y;

	cFileUtil.RemoveDir(TEST_DOORS_PICTURES);
	cFileUtil.TouchDir(TEST_DOORS_PICTURES _FS_ "Vehicles");
	cSheet.Init(CS_Max * VEHICLE_BOX_WIDTH, VD_Max * VEHICLE_DOOR_STAGES * VEHICLE_BOX_HEIGHT);
	for (iRow = 0; iRow < VD_Max * VEHICLE_DOOR_STAGES; iRow++)
	{
		for (iSide = 0; iSide < CS_Max; iSide++)
		{
			for (y = 40; y < 50; y++)
			{
				for (x = 50; x < 60 + iRow * CS_Max + iSide; x++)
				{
					cSheet.Set(iSide * VEHICLE_BOX_WIDTH + x, iRow * VEHICLE_BOX_HEIGHT + y, Set32BitColour((uint32)200, (uint32)20, (uint32)20, (uint32)255));
				}
			}
		}
	}
	AssertTrue(cSheet.Save(TEST_DOORS_PICTURES _FS_ "Vehicles" _FS_ "van doors.png"));
	AssertTrue(cSheet.Save(TEST_DOORS_PICTURES _FS_ "Vehicles" _FS_ "car doors.png"));		//Which has none at its back.
	cSheet.Kill();

	cStore.Init(pcCity->GetGrid(), pcCity->GetPictures(), NULL);
	cPictures.Init(pcCity->GetGrid()->GetPropTable(), cStore.GetPropPictures(), TEST_DOORS_PICTURES);
	sDoor.uiVehicle = 0;
	sDoor.uiLeft = 0;
	for (iRow = 0; iRow < VD_Max * VEHICLE_DOOR_STAGES; iRow++)
	{
		sDoor.uiDoor = (uint8)(iRow / VEHICLE_DOOR_STAGES);
		sDoor.uiOpen = (uint8)((iRow % VEHICLE_DOOR_STAGES == 0) ? VEHICLE_DOOR_HALF : VEHICLE_DOOR_TICKS);
		for (iSide = 0; iSide < CS_Max; iSide++)
		{
			psPicture = cPictures.GetDoor(VK_Van, 0, &sDoor, (uint8)iSide);
			AssertTrue(cPictures.GetDoor(VK_Car, 0, &sDoor, (uint8)iSide) == NULL);
			AssertTrue(cPictures.GetDoor(VK_Truck, 0, &sDoor, (uint8)iSide) == NULL);
			if ((sDoor.uiDoor == VD_Side) && ((iSide == CS_North) || (iSide == CS_East)))
			{
				AssertTrue(psPicture == NULL);
				continue;
			}
			AssertTrue(psPicture != NULL);
			AssertInt(10 + iRow * CS_Max + iSide, psPicture->cColours.GetWidth());
			AssertInt(10, psPicture->cColours.GetHeight());
			AssertInt(50 - VEHICLE_BOX_X, psPicture->sCorner.x);
			AssertInt(40 - VEHICLE_BOX_Y, psPicture->sCorner.y);
			AssertTrue(psPicture->cDepths.Get(5, 5) != 0);
		}
	}
	sDoor.uiOpen = VEHICLE_DOOR_HALF - 1;
	AssertTrue(cPictures.GetDoor(VK_Van, 0, &sDoor, CS_South) == NULL);
	cPictures.Kill();
	cStore.Kill();
	cFileUtil.RemoveDir(TEST_DOORS_PICTURES);
}


//////////////////////////////////////////////////////////////////////////
//
// Nobody gets in or out by a door that isn't wide open, but for a scooter, which has none.  Nothing's driven with one open, and whoever
// delivers puts what they carry in the back and takes it out again.
//
//////////////////////////////////////////////////////////////////////////
static void TestDoorsUsed(Ptr<CCitySimulation> pSimulation)
{
	CCityBehaviour*			pcPeople;
	CCityWalkers*			pcWalkers;
	COwnedVehicles*			pcVehicles;
	CVehicleDoors*			pcDoors;
	SCityWalker*			psWalker;
	CArrayTemplate<uint8>	auiLegs;		//By who, on the tick before.
	CArrayTemplate<uint8>	auiStowed;
	uint16					uiWho;
	size					ui;
	int32					iTick;
	int32					iIn;
	int32					iOut;
	int32					iPut;
	int32					iTaken;
	int32					iShutOn;
	int32					iDriven;
	uint8					uiLeg;
	uint8					uiDoor;
	uint8					uiStowed;

	pcPeople = pSimulation->GetBehaviour();
	pcWalkers = pcPeople->GetWalkers();
	pcVehicles = pcPeople->GetVehicles();
	pcDoors = pcPeople->GetDrives()->GetDoors();
	auiLegs.Init();
	auiLegs.AddNum(pcPeople->NumWhos());
	memset(auiLegs.GetData(), WK_None, auiLegs.NumElements());
	auiStowed.Init();
	auiStowed.AddNum(pcPeople->NumWhos());
	memset(auiStowed.GetData(), 0, auiStowed.NumElements());
	iIn = 0;
	iOut = 0;
	iPut = 0;
	iTaken = 0;
	iShutOn = 0;
	iDriven = 0;
	for (iTick = 0; iTick < TEST_DOORS_TICKS; iTick++)
	{
		pSimulation->Tick();
		for (ui = 0; ui < pcDoors->NumOpen(); ui++)
		{
			iDriven += pcVehicles->IsDriven(pcDoors->GetOpen(ui)->uiVehicle) ? 1 : 0;
		}
		for (uiWho = 0; uiWho < pcPeople->NumWhos(); uiWho++)
		{
			psWalker = pcWalkers->Get(uiWho);
			uiLeg = pcWalkers->IsWalking(uiWho) ? psWalker->uiLeg : (uint8)WK_None;
			uiStowed = (uint8)(((uiLeg != WK_None) && psWalker->bStowed) ? 1 : 0);
			if ((((uiLeg == WK_Driving) && (*auiLegs.Get(uiWho) == WK_GettingIn)) || ((uiLeg == WK_FromVehicle) && (*auiLegs.Get(uiWho) == WK_Driving))) && pcPeople->GetDrives()->HasDoors(psWalker->GetLeg()->uiLine))
			{
				uiDoor = (uint8)((psWalker->uiBack == BU_Patient) ? VD_Back : VD_Side);
				iIn += (uiLeg == WK_Driving) ? 1 : 0;
				iOut += (uiLeg == WK_Driving) ? 0 : 1;
				iShutOn += pcDoors->IsWide(psWalker->GetLeg()->uiLine, uiDoor) ? 0 : 1;
			}
			iPut += (uiStowed > *auiStowed.Get(uiWho)) ? 1 : 0;
			iTaken += ((uiStowed < *auiStowed.Get(uiWho)) && (uiLeg == WK_FromVehicle)) ? 1 : 0;
			*auiLegs.Get(uiWho) = uiLeg;
			*auiStowed.Get(uiWho) = uiStowed;
		}
	}
	gcLogger.Info2(IntToString(iIn), " got into a vehicle and ", IntToString(iOut), " out of one.  ", IntToString(iPut), " put something in the back and ", IntToString(iTaken), " took it out again", NULL);
	AssertInt(0, iShutOn);
	AssertInt(0, iDriven);
	AssertTrue(iIn > 20);
	AssertTrue(iOut > 10);
	AssertTrue(iPut > 5);
	AssertTrue(iTaken > 2);
	auiLegs.Kill();
	auiStowed.Kill();
}


//Whoever's kept from delivering for as long as the doors are looked at.
struct SWasDelivering
{
	uint16	uiWho;
	uint8	uiStep;
};


//////////////////////////////////////////////////////////////////////////
//
// None of them has been wanted for a long while, nobody walks up to any and nobody delivers any more.  Whoever did has to be put back to it
// before the city goes on.
//
//////////////////////////////////////////////////////////////////////////
static void WantNone(CAreaDoors* pcDoors, CCityBehaviour* pcPeople, CArrayTemplate<SWasDelivering>* pasDelivering)
{
	CCityWalkers*	pcWalkers;
	size			ui;
	uint16			uiWho;
	SWasDelivering	sWas;

	for (ui = 0; ui < pcDoors->NumDoors(); ui++)
	{
		pcDoors->GetDoor(ui)->iWanted = -1000;
	}
	pcWalkers = pcPeople->GetWalkers();
	for (ui = 0; ui < pcWalkers->NumWalking(); ui++)
	{
		pcWalkers->Get(pcWalkers->GetWalking(ui))->uiLeg = WK_None;
	}
	for (uiWho = 0; uiWho < pcPeople->NumWhos(); uiWho++)
	{
		if (pcPeople->GetTaskOf(uiWho) == PTA_Deliver)
		{
			sWas.uiWho = uiWho;
			sWas.uiStep = pcPeople->GetSteps()->Get(uiWho)->uiStep;
			pasDelivering->Add(&sWas);
			pcPeople->GetSteps()->Get(uiWho)->sWant.uiTask = PTA_StandReady;
			pcPeople->GetSteps()->Get(uiWho)->uiStep = 0;	//It has fewer.
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A shutter that somebody's loading at goes up, and once they've left it comes down again and the area's as it was.  False if there's none
// to be seen there, or something's in front of the half that comes down last.
//
//////////////////////////////////////////////////////////////////////////
static bool TestShutterAt(CPictureStore* pcStore, Ptr<CCitySimulation> pSimulation, Ptr<CCityArea> pArea, SInt32Vec2 sCell)
{
	CAreaDoors				cDoors;
	CArrayTemplate<uint32>	auiBefore;
	CArrayTemplate<SWasDelivering>	asDelivering;
	CCityBehaviour*			pcPeople;
	SAreaDoor*				psDoor;
	size					ui;
	int32					iOpen;
	int32					iSeen;
	int32					iTick;
	bool					bHalf;

	pcPeople = pSimulation->GetBehaviour();
	pArea->Show(sCell, LEVELS_IN_STOREY);
	KeepColours(pArea->GetImage(), &auiBefore);
	asDelivering.Init();
	cDoors.Init(pcStore);
	cDoors.Find(pArea);
	iTick = pSimulation->GetTicks();
	cDoors.Choose(pArea, &pSimulation, iTick);
	iOpen = 0;
	bHalf = false;
	for (ui = 0; ui < cDoors.NumDoors(); ui++)
	{
		psDoor = cDoors.GetDoor(ui);
		if (!psDoor->bRises || (psDoor->iOpen == 0))
		{
			continue;
		}
		AssertInt(SHUTTER_TICKS, psDoor->iOpen);
		iOpen++;
	}
	pArea->Draw();
	iSeen = (iOpen > 0) ? CountChangedColours(pArea->GetImage(), &auiBefore) : 0;
	if (iSeen > TEST_SHUTTER_SEEN)
	{
		AssertTrue(iOpen <= 6);

		//It's half way down, and then all the way.
		WantNone(&cDoors, pcPeople, &asDelivering);
		iTick += SHUTTER_TICKS / 2;
		cDoors.Choose(pArea, &pSimulation, iTick);
		pArea->Draw();
		iOpen = 0;
		for (ui = 0; ui < cDoors.NumDoors(); ui++)
		{
			iOpen += (cDoors.GetDoor(ui)->bRises && (cDoors.GetDoor(ui)->iOpen == SHUTTER_TICKS / 2)) ? 1 : 0;
		}
		AssertTrue(iOpen > 0);
		bHalf = CountChangedColours(pArea->GetImage(), &auiBefore) > 0;
		iTick += SHUTTER_TICKS;
		cDoors.Choose(pArea, &pSimulation, iTick);
		pArea->Draw();
		for (ui = 0; ui < cDoors.NumDoors(); ui++)
		{
			AssertTrue(!cDoors.GetDoor(ui)->bRises || (cDoors.GetDoor(ui)->iOpen == 0));
		}
		AssertInt(0, CountChangedColours(pArea->GetImage(), &auiBefore));
	}
	for (ui = 0; ui < asDelivering.NumElements(); ui++)
	{
		pcPeople->GetSteps()->Get(asDelivering.Get(ui)->uiWho)->sWant.uiTask = PTA_Deliver;
		pcPeople->GetSteps()->Get(asDelivering.Get(ui)->uiWho)->uiStep = asDelivering.Get(ui)->uiStep;
	}
	asDelivering.Kill();
	auiBefore.Kill();
	cDoors.Kill();
	return bHalf;
}


//////////////////////////////////////////////////////////////////////////
//
// The first driver who's loading where a shutter can be seen.
//
//////////////////////////////////////////////////////////////////////////
static void TestShutters(CCity* pcCity, Ptr<CCitySimulation> pSimulation)
{
	CPictureStore	cStore;
	Ptr<CCityArea>	pArea;
	CCityBehaviour*	pcPeople;
	SInt32Vec2		sCell;
	uint16			uiWho;
	int32			iTick;
	int32			iLoading;
	bool			bSeen;

	cStore.Init(pcCity->GetGrid(), pcCity->GetPictures(), NULL);
	gcObjects.DisableValidation();
	pArea = OTMalloc<CCityArea>(pcCity->GetGrid(), &cStore, 640, 480);
	pcPeople = pSimulation->GetBehaviour();
	iLoading = 0;
	bSeen = false;
	for (iTick = 0; (iTick < TEST_DOORS_TICKS) && !bSeen; iTick++)
	{
		for (uiWho = 0; (iTick % 100 == 0) && (uiWho < pcPeople->NumWhos()) && !bSeen; uiWho++)
		{
			sCell = GetPlaceCell(pcPeople->GetPlace(uiWho));
			if (pcPeople->GetRounds()->IsLoadingAt(uiWho, sCell))
			{
				iLoading++;
				bSeen = TestShutterAt(&cStore, pSimulation, pArea, sCell);
			}
		}
		if (!bSeen)
		{
			pSimulation->Tick();
		}
	}
	gcLogger.Info2("A shutter was seen to go up, with ", IntToString(iLoading), " looked at", NULL);
	AssertTrue(bSeen);
	pArea = NULL;
	cStore.Kill();
	gcObjects.EnableValidation();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void TestVehicleDoors(void)
{
	CCity					cCity;
	Ptr<CCitySimulation>	pSimulation;

	BeginTests();
	ObjectsInit();
	ImageChannelDescriptorInit();

	TestDoorsOpen();
	cCity.Init();
	MakeCity(&cCity, 4, 192, 192);
	TestDoorSheets(&cCity);
	pSimulation = OPMalloc<CCitySimulation>(&cCity, TEST_DOORS_FROM, TEST_DOORS_PEOPLE);
	TestDoorsUsed(pSimulation);
	TestShutters(&cCity, pSimulation);
	pSimulation = NULL;
	cCity.Kill();

	ImageChannelDescriptorKill();
	ObjectsKill(false);
	TestStatistics();
}
