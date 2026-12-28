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
#include <string.h>
#include "BaseLib/Logger.h"
#include "StandardLib/Objects.h"
#include "SupportLib/ImageChannel.h"
#include "SiberCityLib/AreaMovers.h"
#include "SiberCityLib/Carriers.h"
#include "SiberCityLib/VehicleCard.h"
#include "SiberCityLib/VehiclePictures.h"
#include "TestLib/Assert.h"
#include "TestCityHelpers.h"


#define TEST_CARRIER_PICTURES	".." _FS_ ".." _FS_ ".." _FS_ "Pictures"
#define TEST_CARRIER_TICKS		3000
#define TEST_CARRIER_PEOPLE		4000
#define TEST_CARRIER_IN			8			//In the bus that's looked at, at least.
#define TEST_CARRIER_WIDTH		320
#define TEST_CARRIER_HEIGHT		260
#define TEST_CARRIER_HOLES		150		//Pixels: the least there is to be seen through from any side,
#define TEST_CARRIER_OUT		20		//and the most of everyone in it that's past its edges.


//////////////////////////////////////////////////////////////////////////
//
// One drives, everyone's in the vehicle whichever way it points, and they look the way that's nearest to its own.
//
//////////////////////////////////////////////////////////////////////////
static void TestCarrierPlaces(void)
{
	const SCarrier*			psCarrier;
	const SCarrierPlace*	psPlace;
	SInt32Vec3				sPlace;
	uint8					uiHeading;
	int32					iDrivers;
	int32					i;

	AssertNull(GetCarrier(VK_Car));
	psCarrier = GetCarrier(VK_Bus);
	AssertNotNull(psCarrier);
	iDrivers = 0;
	for (i = 0; i < psCarrier->uiPlaces; i++)
	{
		psPlace = &psCarrier->asPlaces[i];
		iDrivers += psPlace->bDriver ? 1 : 0;
		AssertTrue(abs(psPlace->iAlong) < gasVehicleKinds[VK_Bus].iLong * WALK_UNITS / 2 - WALK_UNITS);
		AssertTrue(abs(psPlace->iAcross) < gasVehicleKinds[VK_Bus].iWide * WALK_UNITS / 2 - WALK_UNITS);
		for (uiHeading = 0; uiHeading < VEHICLE_HEADINGS; uiHeading++)
		{
			sPlace = GetCarrierPlace(psPlace, SInt32Vec3(0, 0, 0), uiHeading);
			AssertTrue(abs(sPlace.x * sPlace.x + sPlace.y * sPlace.y - psPlace->iAlong * psPlace->iAlong - psPlace->iAcross * psPlace->iAcross) < 20 * WALK_UNITS);
		}
	}
	AssertInt(1, iDrivers);

	//The driver of one that goes north is ahead of its middle and to the east of it, and of one that goes west to the north.
	psPlace = &psCarrier->asPlaces[0];
	AssertTrue(psPlace->bDriver);
	sPlace = GetCarrierPlace(psPlace, SInt32Vec3(10000, 20000, 640), 0);
	AssertInt(10000 + psPlace->iAcross, sPlace.x);
	AssertInt(20000 - psPlace->iAlong, sPlace.y);
	AssertInt(640 + psPlace->iHigh, sPlace.z);
	sPlace = GetCarrierPlace(psPlace, SInt32Vec3(10000, 20000, 640), 9);
	AssertInt(10000 - psPlace->iAlong, sPlace.x);
	AssertInt(20000 - psPlace->iAcross, sPlace.y);

	AssertInt(CS_North, GetCarrierFacing(psPlace, 0));
	AssertInt(CS_North, GetCarrierFacing(psPlace, 1));
	AssertInt(CS_East, GetCarrierFacing(psPlace, 2));
	AssertInt(CS_East, GetCarrierFacing(psPlace, 4));
	AssertInt(CS_South, GetCarrierFacing(psPlace, 5));
	AssertInt(CS_West, GetCarrierFacing(psPlace, 9));
	AssertInt(CS_West, GetCarrierFacing(psPlace, 10));
	AssertInt(CS_North, GetCarrierFacing(psPlace, 11));
}


//////////////////////////////////////////////////////////////////////////
//
// As many ride in a bus as there are places.  Whoever gets in walks from the door to theirs, a little at a time, and never through its sides.
//
//////////////////////////////////////////////////////////////////////////
static void TestCarrierWalks(void)
{
	const SCarrier*	psCarrier;
	SCarrierPlace	sPlace;
	SCarrierPlace	sWas;
	uint32			uiWalked;
	int32			iPlace;
	int32			iTicks;
	int32			iLeaps;
	int32			iOutside;

	psCarrier = GetCarrier(VK_Bus);
	AssertInt(psCarrier->uiPlaces - 1, GetCarrierHolds(VK_Bus));
	AssertInt(0, GetCarrierHolds(VK_Car));
	iLeaps = 0;
	iOutside = 0;
	for (iPlace = 0; iPlace < psCarrier->uiPlaces; iPlace++)
	{
		AssertTrue(GetCarrierWalk(psCarrier, (uint8)iPlace, 0, &sWas, &uiWalked));
		AssertInt(psCarrier->iDoor, sWas.iAlong);
		AssertInt(psCarrier->iSide, sWas.iAcross);
		for (iTicks = 1; GetCarrierWalk(psCarrier, (uint8)iPlace, iTicks, &sPlace, &uiWalked); iTicks++)
		{
			iLeaps += (abs(sPlace.iAlong - sWas.iAlong) + abs(sPlace.iAcross - sWas.iAcross) > WALK_UNITS / 2) ? 1 : 0;
			iOutside += (abs(sPlace.iAcross) > abs(psCarrier->iSide)) ? 1 : 0;
			AssertInt(PO_Walking, sPlace.uiPose);
			sWas = sPlace;
		}
		AssertTrue(iTicks < 150);
		AssertTrue(abs(psCarrier->asPlaces[iPlace].iAlong - sWas.iAlong) + abs(psCarrier->asPlaces[iPlace].iAcross - sWas.iAcross) < WALK_UNITS / 2);
	}
	AssertInt(0, iLeaps);
	AssertInt(0, iOutside);
}


//////////////////////////////////////////////////////////////////////////
//
// They open once it has stopped and shut before it goes, and never while it drives.
//
//////////////////////////////////////////////////////////////////////////
static void TestCarrierDoors(void)
{
	SCityVehicle	sBus;
	uint8			uiMost;

	memset(&sBus, 0, sizeof(SCityVehicle));
	sBus.uiKind = VK_Bus;
	sBus.iStood = 1000;		//It stood somewhere long ago.
	AssertInt(0, GetCarrierDoors(&sBus));
	uiMost = 0;
	sBus.iStood = 0;
	for (sBus.iStands = 50; sBus.iStands > 0; sBus.iStands--)
	{
		AssertTrue(abs(GetCarrierDoors(&sBus) - uiMost) <= 1);
		uiMost = GetCarrierDoors(&sBus);
		AssertInt(((sBus.iStood > 6) && (sBus.iStands > 6)) ? CARRIER_DOOR_STAGES : uiMost, uiMost);
		sBus.iStood++;
	}
	AssertInt(0, uiMost);
	sBus.uiLane = CITY_NONE;	//It's out of the city, until it comes back.
	sBus.iStands = 100;
	AssertInt(0, GetCarrierDoors(&sBus));
}


//////////////////////////////////////////////////////////////////////////
//
// It's the same person whenever that vehicle's seen, and most of them aren't each other.
//
//////////////////////////////////////////////////////////////////////////
static void TestOutsiders(void)
{
	SPersonWear	sWear;
	SPersonWear	sAgain;
	CChars		szName;
	CChars		szAgain;
	uint16		ui;
	int32		iAlike;

	iAlike = 0;
	for (ui = 0; ui < 50; ui++)
	{
		MakeOutsiderWear(&sWear, 3, ui);
		MakeOutsiderWear(&sAgain, 3, ui);
		AssertTrue(IsWearRight(&sWear));
		AssertInt(0, memcmp(&sWear, &sAgain, sizeof(SPersonWear)));
		szName.Init();
		szAgain.Init();
		AppendOutsiderName(&szName, 3, ui);
		AppendOutsiderName(&szAgain, 3, ui);
		AssertString(szName.Text(), szAgain.Text());
		szAgain.Kill();
		szAgain.Init();
		AppendOutsiderName(&szAgain, 3, ui + 1);
		iAlike += szName.Equals(szAgain.Text()) ? 1 : 0;
		szAgain.Kill();
		szName.Kill();
	}
	AssertTrue(iAlike < 3);
}


//////////////////////////////////////////////////////////////////////////
//
// There's something behind every hole, whichever way it points, and whoever sits in it hardly sticks out of it.  What does isn't drawn.
//
//////////////////////////////////////////////////////////////////////////
static void TestCarrierPictures(CCityMaker* pcMaker)
{
	CPictureStore			cStore;
	CVehiclePictures		cPictures;
	CPeoplePictures			cPeople;
	SVehiclePicture*		psInside;
	SVehiclePicture*		psOutside;
	SPersonPicture*			psPerson;
	const SCarrier*			psCarrier;
	SPersonWear				sWear;
	SInt32Vec3				sPlace;
	SInt32Vec2				sFeet;
	uint8					uiHeading;
	int32					iHoles;
	int32					iShutHoles;
	int32					iDoors;
	int32					iOut;
	int32					i;
	int32					x;
	int32					y;

	cStore.Init(&pcMaker->mcGrid, &pcMaker->mcPictures, NULL);
	cPictures.Init(pcMaker->mcGrid.GetPropTable(), cStore.GetPropPictures(), TEST_CARRIER_PICTURES);
	cPeople.Init(TEST_CARRIER_PICTURES);
	psCarrier = GetCarrier(VK_Bus);
	AssertNull(cPictures.GetInside(VK_Car, 0));
	for (uiHeading = 0; uiHeading < VEHICLE_HEADINGS; uiHeading++)
	{
		//The wider its doors are open the more there is to see, where they're seen: they're at its left.
		iShutHoles = 0;
		for (iDoors = CARRIER_DOOR_STAGES; iDoors >= 0; iDoors--)
		{
			psInside = cPictures.GetInside(VK_Bus, uiHeading, (uint8)iDoors);
			psOutside = cPictures.Get(VK_Bus, 0, uiHeading, (uint8)iDoors);
			AssertNotNull(psInside);
			iHoles = 0;
			for (y = 0; y < psInside->cColours.GetHeight(); y++)
			{
				for (x = 0; x < psInside->cColours.GetWidth(); x++)
				{
					if (psInside->cColours.Get(x, y) != COLOUR_CLEAR)
					{
						iHoles += (psOutside->cColours.Get(x + psInside->sCorner.x - psOutside->sCorner.x, y + psInside->sCorner.y - psOutside->sCorner.y) == COLOUR_CLEAR) ? 1 : 0;
					}
				}
			}
			AssertTrue(iHoles > TEST_CARRIER_HOLES);
			AssertTrue((iDoors == CARRIER_DOOR_STAGES) || (((uiHeading == 6) || (uiHeading == 9)) ? (iHoles < iShutHoles) : (iHoles == iShutHoles)));
			iShutHoles = iHoles;
		}

		iOut = 0;
		cPeople.Restart();
		for (i = 0; i < psCarrier->uiPlaces; i++)
		{
			MakeOutsiderWear(&sWear, 1, (uint16)i);
			psPerson = cPeople.Draw(&sWear, (EPersonPose)psCarrier->asPlaces[i].uiPose, GetCarrierFacing(&psCarrier->asPlaces[i], uiHeading), 0);
			sPlace = GetCarrierPlace(&psCarrier->asPlaces[i], SInt32Vec3(0, 0, 0), uiHeading);
			sFeet.Init((sPlace.x - sPlace.y) * CELL_HALF_WIDTH / (PATTERN_SIZE * WALK_UNITS), (sPlace.x + sPlace.y) * CELL_HALF_HEIGHT / (PATTERN_SIZE * WALK_UNITS) - sPlace.z * FINE_HEIGHT / WALK_UNITS);
			for (y = 0; y < PERSON_PICTURE_HEIGHT; y++)
			{
				for (x = 0; x < PERSON_PICTURE_WIDTH; x++)
				{
					if ((psPerson->cColours.Get(x, y) != COLOUR_CLEAR) &&
						(psInside->cColours.Get(sFeet.x + x - PERSON_FEET_X - psInside->sCorner.x, sFeet.y + y - PERSON_FEET_Y - psInside->sCorner.y) == COLOUR_CLEAR) &&
						(psOutside->cColours.Get(sFeet.x + x - PERSON_FEET_X - psOutside->sCorner.x, sFeet.y + y - PERSON_FEET_Y - psOutside->sCorner.y) == COLOUR_CLEAR))
					{
						iOut++;
					}
				}
			}
		}
		AssertTrue(iOut < TEST_CARRIER_OUT);
	}
	cPeople.Kill();
	cPictures.Kill();
	cStore.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// How many have a place in one.
//
//////////////////////////////////////////////////////////////////////////
static int32 CountCarried(CCarried* pcCarried, uint16 uiVehicle)
{
	int32	iIn;
	size	ui;

	iIn = 0;
	for (ui = 0; ui < pcCarried->NumCarried(); ui++)
	{
		iIn += (pcCarried->Get(pcCarried->GetWho(ui))->uiVehicle == uiVehicle) ? 1 : 0;
	}
	return iIn;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static uint16 FindFullest(CCitySimulation* pcSimulation)
{
	CCarried*	pcCarried;
	uint16		uiFullest;
	size		ui;

	pcCarried = pcSimulation->GetBehaviour()->GetPeopleShown()->GetCarried();
	uiFullest = 0;
	for (ui = 0; ui < pcSimulation->GetTraffic()->NumVehicles(); ui++)
	{
		uiFullest = (CountCarried(pcCarried, (uint16)ui) > CountCarried(pcCarried, uiFullest)) ? (uint16)ui : uiFullest;
	}
	return uiFullest;
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever's in a bus has a place of their own there from when they get in to when they get out, and nobody else has one.  The most in one of them.
//
//////////////////////////////////////////////////////////////////////////
static void TestCarriedKeepPlaces(CCitySimulation* pcSimulation)
{
	CArrayTemplate<SCarried>	asWere;
	CArrayTemplate<uint32>		auiTaken;
	CCityBehaviour*				pcPeople;
	CPeopleShown*				pcShown;
	SCarried*					psCarried;
	SPersonShown				sShown;
	SCityVehicle*				psVehicle;
	uint16						uiWho;
	int32						iTick;
	int32						iMoved;
	int32						iShared;
	int32						iUnseen;
	int32						iWrong;
	int32						iStayed;
	int32						iLeft;
	int32						iNoPlace;

	pcPeople = pcSimulation->GetBehaviour();
	pcShown = pcPeople->GetPeopleShown();
	asWere.Init();
	for (uiWho = 0; uiWho < pcPeople->NumWhos(); uiWho++)
	{
		asWere.Add(pcShown->GetCarried()->Get(uiWho));
	}
	iMoved = 0;
	iShared = 0;
	iUnseen = 0;
	iWrong = 0;
	iStayed = 0;
	iLeft = 0;
	iNoPlace = 0;
	auiTaken.Init();
	for (iTick = 0; iTick < TEST_CARRIER_TICKS; iTick++)
	{
		pcSimulation->Tick();
		pcShown->FindCarried();
		auiTaken.ReInit();
		auiTaken.AddNum(pcSimulation->GetTraffic()->NumVehicles());
		auiTaken.Zero();
		for (uiWho = 0; uiWho < pcPeople->NumWhos(); uiWho++)
		{
			psCarried = pcShown->GetCarried()->Get(uiWho);
			if ((asWere.Get(uiWho)->uiVehicle != CITY_NONE) && (asWere.Get(uiWho)->uiVehicle == GetVehicleOf(pcPeople, uiWho)))
			{
				iMoved += ((psCarried->uiVehicle == asWere.Get(uiWho)->uiVehicle) && (psCarried->uiPlace == asWere.Get(uiWho)->uiPlace)) ? 0 : 1;
				iStayed++;
			}
			else if (asWere.Get(uiWho)->uiVehicle != CITY_NONE)
			{
				iLeft++;
			}
			*asWere.Get(uiWho) = *psCarried;
			if (psCarried->uiVehicle == CITY_NONE)
			{
				iNoPlace += ((GetVehicleOf(pcPeople, uiWho) != CITY_NONE) && (pcPeople->GetCreature(uiWho)->uiAge != CAG_Baby)) ? 1 : 0;
				iWrong += (pcShown->GetShown(uiWho, &sShown) && (sShown.uiAboard != CITY_NONE)) ? 1 : 0;
				continue;
			}
			psVehicle = pcSimulation->GetTraffic()->GetVehicle(psCarried->uiVehicle);
			iWrong += ((psVehicle->uiKind == VK_Bus) && (GetVehicleOf(pcPeople, uiWho) == psCarried->uiVehicle) && (GetCarrier(VK_Bus)->asPlaces[psCarried->uiPlace].bDriver == (pcPeople->GetWalkers()->GetWheel(uiWho) == psCarried->uiVehicle))) ? 0 : 1;
			iShared += ((*auiTaken.Get(psCarried->uiVehicle) & (1u << psCarried->uiPlace)) != 0) ? 1 : 0;
			*auiTaken.Get(psCarried->uiVehicle) |= 1u << psCarried->uiPlace;
			iUnseen += (pcShown->GetShown(uiWho, &sShown) && (sShown.uiAboard == psCarried->uiVehicle) && sShown.bOn && (GetPassFar(sShown.sPlace, psVehicle->sPlace) < gasVehicleKinds[VK_Bus].iLong * WALK_UNITS / 2)) ? 0 : 1;
		}
	}
	gcLogger.Info2(IntToString(iStayed), " times somebody kept their place in a bus, and ", IntToString(iLeft), " got out", NULL);
	AssertTrue(iStayed > 1000);
	AssertTrue(iLeft > 3);
	AssertInt(0, iMoved);
	AssertInt(0, iNoPlace);
	AssertInt(0, iShared);
	AssertInt(0, iUnseen);
	AssertInt(0, iWrong);
	auiTaken.Kill();
	asWere.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Those who are in a bus are seen in it and pressed there, and so is its driver, who's found at its roof as well.  Whoever's marked is outlined
// over all of it.
//
//////////////////////////////////////////////////////////////////////////
static void TestCarrierDrawn(CCityMaker* pcMaker, CCitySimulation* pcSimulation, uint16 uiBus)
{
	CPictureStore			cStore;
	CAreaMovers				cMovers;
	CArrayTemplate<uint32>	auiBefore;
	CArrayTemplate<uint32>	auiUnmarked;
	COutsiderCard			cCard;
	Ptr<CCityArea>			pArea;
	SCityVehicle*			psBus;
	SInt32Vec2				sMiddle;
	SInt32Vec2				sPoint;
	uint16					uiWho;
	uint16					uiSomebody;
	uint16					uiDriver;
	int32					iRiders;
	int32					iDriver;
	int32					iOutsider;
	int32					iDriven;

	psBus = pcSimulation->GetTraffic()->GetVehicle(uiBus);
	cStore.Init(&pcMaker->mcGrid, &pcMaker->mcPictures, NULL);
	cMovers.Init(&pcMaker->mcGrid, &cStore, TEST_CARRIER_PICTURES);
	cMovers.SetPlumes(false);
	gcObjects.DisableValidation();
	pArea = OTMalloc<CCityArea>(&pcMaker->mcGrid, &cStore, TEST_CARRIER_WIDTH, TEST_CARRIER_HEIGHT, BD_Max);
	AssertTrue(pArea->Show(SInt32Vec2(psBus->sPlace.x / TRAFFIC_CELL, psBus->sPlace.y / TRAFFIC_CELL), 1));
	KeepColours(pArea->GetImage(), &auiBefore);
	cMovers.Draw(pArea->GetImage(), pArea, pcSimulation);
	AssertTrue(CountChangedColours(pArea->GetImage(), &auiBefore) > 1000);

	sMiddle = GetMoverPlace(pArea, psBus->sPlace);
	uiDriver = pcSimulation->GetBehaviour()->GetCrews()->GetCrew(uiBus)->uiDriver;
	AssertTrue(uiDriver != BEHAVIOUR_NONE);
	iRiders = 0;
	iDriver = 0;
	iOutsider = 0;
	uiSomebody = BEHAVIOUR_NONE;
	for (sPoint.y = sMiddle.y - VEHICLE_WHOLE_BOX_Y; sPoint.y < sMiddle.y + VEHICLE_WHOLE_BOX - VEHICLE_WHOLE_BOX_Y; sPoint.y += 2)
	{
		for (sPoint.x = sMiddle.x - VEHICLE_WHOLE_BOX_X; sPoint.x < sMiddle.x + VEHICLE_WHOLE_BOX_X; sPoint.x += 2)
		{
			uiWho = cMovers.FindWhoAt(pArea, sPoint);
			if ((uiWho != BEHAVIOUR_NONE) && (uiWho != uiDriver) && (pcSimulation->GetBehaviour()->GetPeopleShown()->GetCarried()->Get(uiWho)->uiVehicle == uiBus))
			{
				iRiders++;
				uiSomebody = uiWho;
			}
			iDriver += (uiWho == uiDriver) ? 1 : 0;
			iOutsider += (cMovers.FindDriverAt(pArea, sPoint) == uiBus) ? 1 : 0;
		}
	}
	AssertTrue(iRiders > 20);
	AssertTrue(iDriver > 200);
	AssertInt(0, iOutsider);

	//Its roof, over its middle, which is pressed for whoever drives it.
	iDriven = 0;
	for (sPoint.x = sMiddle.x - 4; sPoint.x <= sMiddle.x + 4; sPoint.x++)
	{
		sPoint.y = sMiddle.y - 12 * FINE_HEIGHT;
		iDriven += (cMovers.FindWhoAt(pArea, sPoint) == uiDriver) ? 1 : 0;
	}
	AssertInt(9, iDriven);
	AssertSize(0, cMovers.NumWrong());

	KeepColours(pArea->GetImage(), &auiUnmarked);
	cMovers.Erase(pArea->GetImage());
	cMovers.SetMarked(uiSomebody);
	cMovers.Draw(pArea->GetImage(), pArea, pcSimulation);
	AssertTrue(CountChangedColours(pArea->GetImage(), &auiUnmarked) > 60);
	cMovers.Erase(pArea->GetImage());
	cMovers.SetMarked(uiDriver);
	cMovers.Draw(pArea->GetImage(), pArea, pcSimulation);
	AssertTrue(CountChangedColours(pArea->GetImage(), &auiUnmarked) > 60);
	cMovers.Erase(pArea->GetImage());
	AssertInt(0, CountChangedColours(pArea->GetImage(), &auiBefore));

	cCard.Init();
	cCard.Make(pcSimulation->GetBehaviour(), uiBus);
	AssertFalse(cCard.szName.Empty());
	AssertString("Drives this bus", cCard.cDoing.szText.Text());
	AssertString("Lives outside the city", cCard.cHome.szText.Text());
	cCard.Make(pcSimulation->GetBehaviour(), (uint16)pcSimulation->GetTraffic()->NumVehicles());
	AssertString("Drives this train", cCard.cDoing.szText.Text());
	cCard.Kill();

	auiUnmarked.Kill();
	auiBefore.Kill();
	gcObjects.EnableValidation();
	pArea = NULL;
	cMovers.Kill();
	cStore.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A city with too few people for its buses has outsiders drive them, who are pressed at any of one.
//
//////////////////////////////////////////////////////////////////////////
static void TestOutsiderDrives(CCityMaker* pcMaker)
{
	Ptr<CCitySimulation>	pSimulation;
	CPictureStore			cStore;
	CAreaMovers				cMovers;
	CArrayTemplate<uint32>	auiUnmarked;
	Ptr<CCityArea>			pArea;
	SCityVehicle*			psBus;
	SInt32Vec2				sRoof;
	uint16					uiBus;

	pSimulation = OPMalloc<CCitySimulation>(pcMaker, 8 * 60, 1);
	AssertSize(0, pSimulation->GetBehaviour()->GetCrews()->NumDuties());
	TickMinutes(&pSimulation, 1);
	uiBus = 0;
	psBus = pSimulation->GetTraffic()->GetVehicle(uiBus);
	while ((psBus->uiLine == CITY_NONE) || (psBus->uiLane == CITY_NONE) || !pcMaker->mcLayout.IsInside(psBus->sPlace.x / TRAFFIC_CELL, psBus->sPlace.y / TRAFFIC_CELL))
	{
		uiBus++;
		psBus = pSimulation->GetTraffic()->GetVehicle(uiBus);
	}
	cStore.Init(&pcMaker->mcGrid, &pcMaker->mcPictures, NULL);
	cMovers.Init(&pcMaker->mcGrid, &cStore, TEST_CARRIER_PICTURES);
	cMovers.SetPlumes(false);
	gcObjects.DisableValidation();
	pArea = OTMalloc<CCityArea>(&pcMaker->mcGrid, &cStore, TEST_CARRIER_WIDTH, TEST_CARRIER_HEIGHT, BD_Max);
	AssertTrue(pArea->Show(SInt32Vec2(psBus->sPlace.x / TRAFFIC_CELL, psBus->sPlace.y / TRAFFIC_CELL), 1));
	cMovers.Draw(pArea->GetImage(), pArea, &pSimulation);
	sRoof = GetMoverPlace(pArea, psBus->sPlace);
	sRoof.y -= 12 * FINE_HEIGHT;
	AssertInt(BEHAVIOUR_NONE, cMovers.FindWhoAt(pArea, sRoof));
	AssertInt(uiBus, cMovers.FindDriverAt(pArea, sRoof));
	KeepColours(pArea->GetImage(), &auiUnmarked);
	cMovers.Erase(pArea->GetImage());
	cMovers.SetMarkedDriver(uiBus);
	cMovers.Draw(pArea->GetImage(), pArea, &pSimulation);
	AssertTrue(CountChangedColours(pArea->GetImage(), &auiUnmarked) > 60);
	auiUnmarked.Kill();
	gcObjects.EnableValidation();
	pArea = NULL;
	cMovers.Kill();
	cStore.Kill();
	pSimulation = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestCarriers(void)
{
	CCityMaker				cMaker;
	Ptr<CCitySimulation>	pSimulation;
	uint16					uiBus;

	BeginTests();
	ObjectsInit();
	ImageChannelDescriptorInit();

	TestCarrierPlaces();
	TestCarrierWalks();
	TestCarrierDoors();
	TestOutsiders();
	cMaker.Init();
	cMaker.Make(4, 320, 320);
	TestCarrierPictures(&cMaker);
	pSimulation = OPMalloc<CCitySimulation>(&cMaker, 8 * 60, (size)TEST_CARRIER_PEOPLE);
	pSimulation->Tick();
	pSimulation->GetBehaviour()->GetPeopleShown()->FindCarried();
	uiBus = FindFullest(&pSimulation);		//At eight, when they're full.
	AssertTrue(CountCarried(pSimulation->GetBehaviour()->GetPeopleShown()->GetCarried(), uiBus) >= TEST_CARRIER_IN);
	TestCarrierDrawn(&cMaker, &pSimulation, uiBus);
	TestCarriedKeepPlaces(&pSimulation);
	pSimulation = NULL;
	TestOutsiderDrives(&cMaker);
	cMaker.Kill();

	ImageChannelDescriptorKill();
	ObjectsKill(false);
	TestStatistics();
}
