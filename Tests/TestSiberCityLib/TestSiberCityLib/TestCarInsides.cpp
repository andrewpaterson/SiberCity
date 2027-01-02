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
#include <stdlib.h>
#include "BaseLib/Logger.h"
#include "StandardLib/Objects.h"
#include "SupportLib/ImageChannel.h"
#include "SiberCityLib/AreaMovers.h"
#include "SiberCityLib/Carriers.h"
#include "SiberCityLib/CityMaker.h"
#include "SiberCityLib/TableRows.h"
#include "SiberCityLib/VehiclePictures.h"
#include "TestLib/Assert.h"
#include "TestCityHelpers.h"


#define TEST_CAR_PICTURES	".." _FS_ ".." _FS_ ".." _FS_ "Pictures"
#define TEST_CAR_MINUTES	90
#define TEST_CAR_WIDTH		320
#define TEST_CAR_HEIGHT		260
#define TEST_CAR_GLASS		15		//Pixels: the least of it that's seen, from the side it has the least at.  A truck has none at its back.
#define TEST_CAR_PARKED		10		//Parked ones that are looked at: some are behind a building.
#define TEST_CAR_HEAD		25		//Of a driver, with their shoulders,
#define TEST_GLASS_APART	7		//Percent.
#define TEST_CAR_SIDES		8		//in most of the ways that it points.


static const uint8	gauiCarKinds[] = {VK_Car, VK_Saloon, VK_Van, VK_Truck, VK_Police, VK_Ambulance, VK_RubbishTruck, VK_ArmouredVan, VK_Bakkie};


//////////////////////////////////////////////////////////////////////////
//
// How many pixels of whoever's in that place are seen through its glass.
//
//////////////////////////////////////////////////////////////////////////
static int32 CountSeen(CPeoplePictures* pcPeople, SVehiclePicture* psInside, const SCarrierPlace* psPlace, uint8 uiHeading)
{
	SPersonPicture*	psPerson;
	SPersonWear		sWear;
	SInt32Vec3		sPlace;
	SInt32Vec2		sFeet;
	int32			iSeen;
	int32			x;
	int32			y;

	MakeOutsiderWear(&sWear, 1, 1);
	psPerson = pcPeople->Draw(&sWear, (EPersonPose)psPlace->uiPose, GetCarrierFacing(psPlace, uiHeading), 0);
	sPlace = GetCarrierPlace(psPlace, SInt32Vec3(0, 0, 0), uiHeading);
	sFeet.Init((sPlace.x - sPlace.y) * CELL_HALF_WIDTH / (PATTERN_SIZE * WALK_UNITS), (sPlace.x + sPlace.y) * CELL_HALF_HEIGHT / (PATTERN_SIZE * WALK_UNITS) - sPlace.z * FINE_HEIGHT / WALK_UNITS);
	iSeen = 0;
	for (y = 0; y < PERSON_PICTURE_HEIGHT; y++)
	{
		for (x = 0; x < PERSON_PICTURE_WIDTH; x++)
		{
			iSeen += ((psPerson->cColours.Get(x, y) != COLOUR_CLEAR) && (psInside->cColours.Get(sFeet.x - PERSON_FEET_X + x - psInside->sCorner.x, sFeet.y - PERSON_FEET_Y + y - psInside->sCorner.y) != COLOUR_CLEAR)) ? 1 : 0;
		}
	}
	return iSeen;
}


//////////////////////////////////////////////////////////////////////////
//
// The saloon has as much glass on its left as on its right, as each way it points is another's in a mirror.  It hasn't if a window's painted
// broken, or if the dark slats behind its back pillar are taken for one.
//
//////////////////////////////////////////////////////////////////////////
static void TestSaloonGlass(CCity* pcCity)
{
	CPictureStore		cStore;
	CVehiclePictures	cPictures;
	uint8				uiHeading;
	int32				iGlass;
	int32				iOther;

	cStore.Init(pcCity->GetGrid(), pcCity->GetPictures(), NULL);
	cPictures.Init(pcCity->GetGrid()->GetPropTable(), cStore.GetPropPictures(), TEST_CAR_PICTURES);
	for (uiHeading = 0; uiHeading < VEHICLE_HEADINGS; uiHeading++)
	{
		iGlass = (int32)cPictures.GetInside(VK_Saloon, uiHeading)->cColours.NumDrawn();
		iOther = (int32)cPictures.GetInside(VK_Saloon, (uint8)((VEHICLE_HEADINGS + 9 - uiHeading) % VEHICLE_HEADINGS))->cColours.NumDrawn();
		AssertTrue(abs(iGlass - iOther) * 100 <= iOther * TEST_GLASS_APART);
	}
	cPictures.Kill();
	cStore.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The windows are holes in all of its colours just where there's something of its inside, and as they're painted if it isn't to be seen into.  Whoever
// drives is seen through them from nearly every side.
//
//////////////////////////////////////////////////////////////////////////
static void TestCarWindows(CCity* pcCity)
{
	CPictureStore		cStore;
	CVehiclePictures	cPictures;
	CVehiclePictures	cPainted;
	CPeoplePictures		cPeople;
	SVehiclePicture*	psInside;
	SVehiclePicture*	psOutside;
	SVehiclePicture*	psPainted;
	SInt32Vec2			sAt;
	uint8				uiHeading;
	uint8				uiColour;
	size				uiKind;
	int32				iGlass;
	int32				iWrong;
	int32				iUnpainted;
	int32				iSides;
	int32				x;
	int32				y;

	cStore.Init(pcCity->GetGrid(), pcCity->GetPictures(), NULL);
	cPictures.Init(pcCity->GetGrid()->GetPropTable(), cStore.GetPropPictures(), TEST_CAR_PICTURES);
	cPainted.Init(pcCity->GetGrid()->GetPropTable(), cStore.GetPropPictures(), TEST_CAR_PICTURES, false);
	cPeople.Init(TEST_CAR_PICTURES);
	for (uiKind = 0; uiKind < NUM_ROWS(gauiCarKinds); uiKind++)
	{
		iSides = 0;
		for (uiHeading = 0; uiHeading < VEHICLE_HEADINGS; uiHeading++)
		{
			AssertNull(cPainted.GetInside(gauiCarKinds[uiKind], uiHeading));
			psInside = cPictures.GetInside(gauiCarKinds[uiKind], uiHeading);
			AssertNotNull(psInside);
			iGlass = 0;
			iWrong = 0;
			iUnpainted = 0;
			for (uiColour = 0; uiColour < VEHICLE_COLOURS; uiColour++)
			{
				psOutside = cPictures.Get(gauiCarKinds[uiKind], uiColour, uiHeading);
				psPainted = cPainted.Get(gauiCarKinds[uiKind], uiColour, uiHeading);
				for (y = 0; y < psInside->cColours.GetHeight(); y++)
				{
					for (x = 0; x < psInside->cColours.GetWidth(); x++)
					{
						if (psInside->cColours.Get(x, y) != COLOUR_CLEAR)
						{
							sAt.Init(x + psInside->sCorner.x, y + psInside->sCorner.y);
							iGlass++;
							iWrong += (psOutside->cColours.Get(sAt.x - psOutside->sCorner.x, sAt.y - psOutside->sCorner.y) != COLOUR_CLEAR) ? 1 : 0;
							iUnpainted += (psPainted->cColours.Get(sAt.x - psPainted->sCorner.x, sAt.y - psPainted->sCorner.y) == COLOUR_CLEAR) ? 1 : 0;
						}
					}
				}
			}
			AssertTrue(iGlass > TEST_CAR_GLASS * VEHICLE_COLOURS);
			AssertInt(0, iWrong);
			AssertInt(0, iUnpainted);
			cPeople.Restart();
			iSides += (CountSeen(&cPeople, psInside, &GetCarrier(gauiCarKinds[uiKind])->asPlaces[0], uiHeading) > TEST_CAR_HEAD) ? 1 : 0;
		}
		AssertTrue(iSides >= ((gauiCarKinds[uiKind] == VK_Car) ? VEHICLE_HEADINGS : TEST_CAR_SIDES));
	}
	cPeople.Kill();
	cPainted.Kill();
	cPictures.Kill();
	cStore.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Each has a number of its own after the buses and the trains, and it's where it's parked.  Nobody's in it.
//
//////////////////////////////////////////////////////////////////////////
static void TestParkedNumbers(CCitySimulation* pcSimulation)
{
	CCityBehaviour*	pcPeople;
	SCarrierPart	sPart;
	SInt32Vec3		sMiddle;
	uint16			uiOwned;
	uint16			uiNumber;
	int32			iWrong;

	pcPeople = pcSimulation->GetBehaviour();
	AssertInt((int32)(pcSimulation->GetTraffic()->NumVehicles() + pcSimulation->GetRailway()->NumTrains()), GetOwnedNumber(pcPeople, 0));
	AssertInt(BEHAVIOUR_NONE, GetOwnedOf(pcPeople, 0));
	AssertInt(BEHAVIOUR_NONE, GetOwnedOf(pcPeople, (uint16)(GetOwnedNumber(pcPeople, 0) - 1)));
	iWrong = 0;
	for (uiOwned = 0; uiOwned < pcPeople->GetVehicles()->NumVehicles(); uiOwned++)
	{
		uiNumber = GetOwnedNumber(pcPeople, uiOwned);
		sMiddle = pcPeople->GetVehicles()->GetMiddle(pcPeople->GetVehicles()->Get(uiOwned));
		iWrong += (GetOwnedOf(pcPeople, uiNumber) == uiOwned) ? 0 : 1;
		iWrong += (NumCarrierParts(pcPeople, uiNumber) == 1) ? 0 : 1;
		iWrong += (GetCarrierPart(pcPeople, uiNumber, 0, &sPart) && (sPart.sPlace.x == sMiddle.x) && (sPart.sPlace.y == sMiddle.y) && !sPart.bOutsider && (sPart.uiDoors == 0)) ? 0 : 1;
	}
	AssertTrue(uiOwned > 20);
	AssertInt(0, iWrong);
}


//////////////////////////////////////////////////////////////////////////
//
// What's drawn of one and pressed at each pixel of it: how many of them have uiWho, and how many have it.  Nobody else is ever there.
//
//////////////////////////////////////////////////////////////////////////
static void LookAtCar(CCity* pcCity, CPictureStore* pcStore, CAreaMovers* pcMovers, CCitySimulation* pcSimulation, uint16 uiOwned, uint16 uiWho, int32* piWho, int32* piVehicle, int32* piOutsiders)
{
	Ptr<CCityArea>	pArea;
	CCityBehaviour*	pcPeople;
	SCarrierPart	sPart;
	SInt32Vec2		sMiddle;
	SInt32Vec2		sPoint;

	pcPeople = pcSimulation->GetBehaviour();
	*piWho = 0;
	*piVehicle = 0;
	*piOutsiders = 0;
	GetCarrierPart(pcPeople, GetOwnedNumber(pcPeople, uiOwned), 0, &sPart);
	pArea = OTMalloc<CCityArea>(pcCity->GetGrid(), pcStore, TEST_CAR_WIDTH, TEST_CAR_HEIGHT);
	pArea->Show(SInt32Vec2(sPart.sPlace.x / TRAFFIC_CELL, sPart.sPlace.y / TRAFFIC_CELL), 1);
	DrawMovers(pArea, pcMovers, pcSimulation);
	sMiddle = GetMoverPlace(pArea, sPart.sPlace);
	for (sPoint.y = sMiddle.y - VEHICLE_BOX_Y; sPoint.y < sMiddle.y + VEHICLE_BOX_HEIGHT - VEHICLE_BOX_Y; sPoint.y++)
	{
		for (sPoint.x = sMiddle.x - VEHICLE_BOX_X; sPoint.x < sMiddle.x + VEHICLE_BOX_X; sPoint.x++)
		{
			*piWho += ((uiWho != BEHAVIOUR_NONE) && (pcMovers->GetSeen()->FindWhoAt(pArea, sPoint) == uiWho)) ? 1 : 0;
			if (pcMovers->GetSeen()->FindVehicleAt(pArea, sPoint) == uiOwned)
			{
				(*piVehicle)++;
				*piOutsiders += (pcMovers->GetSeen()->FindDriverAt(pArea, sPoint) != BEHAVIOUR_NONE) ? 1 : 0;
			}
		}
	}
	AssertSize(0, pcMovers->NumWrong());
	pArea = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Somebody who drives is seen at the wheel, wherever it's got to, and pressed there, and the rest of it's pressed for the vehicle.  Whoever a taxi's
// for sits in its back.  Parked again, there's nobody in it.
//
//////////////////////////////////////////////////////////////////////////
static void TestDriverSeen(CCity* pcCity, CCitySimulation* pcSimulation)
{
	CPictureStore	cStore;
	CAreaMovers		cMovers;
	CCityBehaviour*	pcPeople;
	SCarrierPart	sPart;
	SPersonShown	sShown;
	SCarried*		psCarried;
	SOwnedVehicle*	psVehicle;
	uint16			uiWho;
	uint16			uiOwned;
	uint16			uiTraffic;
	uint16			auiParked[TEST_CAR_PARKED];
	int32			iParked;
	int32			iInSight;
	int32			i;
	int32			iTick;
	int32			iWrong;
	int32			iDriving;
	int32			iPassengers;
	int32			iAstride;
	int32			iBags;
	int32			iInFront;
	int32			iSeen;
	int32			iVehicle;
	int32			iOutsiders;
	size			ui;

	pcPeople = pcSimulation->GetBehaviour();
	iWrong = 0;
	iDriving = 0;
	iPassengers = 0;
	iAstride = 0;
	iBags = 0;
	iInFront = 0;
	for (iTick = 0; iTick < TEST_CAR_MINUTES * TICKS_IN_MINUTE; iTick++)
	{
		pcSimulation->Tick();
		pcPeople->GetPeopleShown()->FindCarried();
		for (ui = 0; ui < pcPeople->GetPeopleShown()->GetCarried()->NumCarried(); ui++)
		{
			uiWho = pcPeople->GetPeopleShown()->GetCarried()->GetWho(ui);
			psCarried = pcPeople->GetPeopleShown()->GetCarried()->Get(uiWho);
			uiOwned = GetOwnedOf(pcPeople, psCarried->uiVehicle);
			if (uiOwned == BEHAVIOUR_NONE)
			{
				continue;
			}
			psVehicle = pcPeople->GetVehicles()->Get(uiOwned);
			iWrong += (GetCarrierPart(pcPeople, psCarried->uiVehicle, 0, &sPart) && pcPeople->GetPeopleShown()->GetShown(uiWho, &sShown) && (sShown.uiAboard == psCarried->uiVehicle)) ? 0 : 1;
			iWrong += ((abs(sShown.sPlace.x - sPart.sPlace.x) < TRAFFIC_CELL) && (abs(sShown.sPlace.y - sPart.sPlace.y) < TRAFFIC_CELL)) ? 0 : 1;
			if (psVehicle->uiKind == VK_Scooter)
			{
				iAstride++;
				if (iBags == 0)
				{
					pcPeople->GetItems()->AddCarried(PIT_Bag, 1, uiWho);		//Not in every city does anybody ride with one at the time.
					pcPeople->GetPeopleShown()->GetShown(uiWho, &sShown);
				}
				iBags += (pcPeople->GetItems()->GetFirstCarried(uiWho) != ITEM_NONE) ? 1 : 0;
				iWrong += ((sShown.ePose == (EPersonPose)sPart.psCarrier->asPlaces[psCarried->uiPlace].uiPose) && (sShown.eCarried == TH_None)) ? 0 : 1;		//What they've with them is put away.
			}
			if (sPart.psCarrier->asPlaces[psCarried->uiPlace].bDriver)
			{
				iDriving++;
			}
			else
			{
				iPassengers++;
				iInFront += (pcPeople->GetVehicles()->IsTaxi(psVehicle) && (sPart.psCarrier->asPlaces[psCarried->uiPlace].iAlong > 0)) ? 1 : 0;
			}
		}
	}
	gcLogger.Info2(IntToString(iDriving), " times somebody was at a wheel, and ", IntToString(iPassengers), " beside or behind them.  ", IntToString(iAstride), " times it was on a scooter, ", IntToString(iBags), " of them with something to carry", NULL);
	AssertTrue(iAstride > 100);
	AssertTrue(iBags > 0);
	AssertTrue(iDriving > 100);
	AssertInt(0, iInFront);
	AssertInt(0, iWrong);

	cStore.Init(pcCity->GetGrid(), pcCity->GetPictures(), NULL);
	cMovers.Init(pcCity->GetGrid(), &cStore, TEST_CAR_PICTURES);		//Once for all of them: it reads every painting.
	cMovers.GetProps()->SetFlames(false);
	gcObjects.DisableValidation();
	iSeen = 0;
	iVehicle = 0;
	iOutsiders = 0;
	iParked = 0;
	for (uiOwned = 0; uiOwned < pcPeople->GetVehicles()->NumVehicles(); uiOwned++)
	{
		uiTraffic = pcPeople->GetDrives()->GetTraffic(uiOwned);
		if ((uiTraffic != CITY_NONE) && (pcPeople->GetDrives()->GetDriver(uiOwned) != BEHAVIOUR_NONE))
		{
			//Some go by a road out of the city and in again, and aren't to be seen until they're back.  Others are behind a building, or
			//go away from whoever looks.  A scooter's too small for this.
			if ((iSeen <= TEST_CAR_HEAD) && (pcPeople->GetVehicles()->Get(uiOwned)->uiKind != VK_Scooter) && pcSimulation->GetTraffic()->IsAbout(pcSimulation->GetTraffic()->GetVehicle(uiTraffic)))
			{
				LookAtCar(pcCity, &cStore, &cMovers, pcSimulation, uiOwned, pcPeople->GetDrives()->GetDriver(uiOwned), &iSeen, &iVehicle, &iOutsiders);
				AssertInt(0, iOutsiders);
			}
		}
		else if ((iParked < TEST_CAR_PARKED) && (pcPeople->GetDrives()->GetState(uiOwned) == DR_None) && (pcPeople->GetVehicles()->Get(uiOwned)->uiKind == VK_Car) && !pcPeople->GetVehicles()->IsOutside(pcPeople->GetVehicles()->Get(uiOwned)))
		{
			auiParked[iParked++] = uiOwned;
		}
	}
	AssertTrue(iParked > 0);
	AssertTrue(iSeen > TEST_CAR_HEAD);
	AssertTrue(iVehicle > 1000);
	iInSight = 0;
	for (i = 0; i < iParked; i++)
	{
		LookAtCar(pcCity, &cStore, &cMovers, pcSimulation, auiParked[i], BEHAVIOUR_NONE, &iSeen, &iVehicle, &iOutsiders);
		iInSight += (iVehicle > 1000) ? 1 : 0;
		AssertInt(0, iOutsiders);
	}
	AssertTrue(iInSight * 2 >= iParked);
	gcObjects.EnableValidation();
	cMovers.Kill();
	cStore.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void TestCarInsides(void)
{
	CCity					cCity;
	Ptr<CCitySimulation>	pSimulation;

	BeginTests();
	ObjectsInit();
	ImageChannelDescriptorInit();

	cCity.Init();
	MakeCity(&cCity, 6, 256, 256);
	TestCarWindows(&cCity);
	TestSaloonGlass(&cCity);
	pSimulation = OPMalloc<CCitySimulation>(&cCity, 8 * 60);
	TestParkedNumbers(&pSimulation);
	TestDriverSeen(&cCity, &pSimulation);
	pSimulation = NULL;
	cCity.Kill();

	ImageChannelDescriptorKill();
	ObjectsKill(false);
	TestStatistics();
}

