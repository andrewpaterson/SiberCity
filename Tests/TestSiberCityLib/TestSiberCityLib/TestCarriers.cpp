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
#include "SiberCityLib/CityMaker.h"
#include "SiberCityLib/CityView.h"
#include "SiberCityLib/TableRows.h"
#include "SiberCityLib/SubjectCard.h"
#include "SiberCityLib/VehiclePictures.h"
#include "TestLib/Assert.h"
#include "TestCityHelpers.h"


#define TEST_CARRIER_PICTURES	".." _FS_ ".." _FS_ ".." _FS_ "Pictures"
#define TEST_CARRIER_TICKS		3000
#define TEST_CARRIER_PEOPLE		4000
#define TEST_CARRIER_IN			8			//In the bus that's looked at, at least.
#define TEST_CARRIER_FROM		(16 * 60)	//When buses are fullest,
#define TEST_CARRIER_RUSH		120			//and minutes after it that there's one with so many in it.
#define TEST_TRAIN_TICKS		(TICKS_IN_MINUTE * 60)	//Somebody gets on one long before.
#define TEST_CARRIER_WIDTH		320
#define TEST_CARRIER_HEIGHT		260
#define TEST_CARRIER_HOLES		150		//Pixels: the least there is to be seen through from any side,
#define TEST_CARRIER_OUT		20		//and the most of everyone in it that's past its edges, but for the feet of those who sit, which aren't drawn there.
#define TEST_BUS_SEATS			12
#define TEST_BUS_STANDING		2
#define TEST_SEAT_PIXELS		20		//The least of a head or a body for it to say anything.


//What's hidden, by the inside of what they're in, of whoever sits in one place, in pixels.
struct STestSeat
{
	int32	iHead;
	int32	iHeadHidden;
	int32	iHeadBySeats;
	int32	iBody;			//From their shoulders to their hips.
	int32	iBodyBySeats;
};


static const uint8	gauiCarrierKinds[] = {VK_Bus, VK_TrainFront, VK_TrainMiddle, VK_TrainEnd, VK_TrainStart, VK_TrainBack};


//////////////////////////////////////////////////////////////////////////
//
// One drives, but in the rest of a train, everyone's in the vehicle whichever way it points, and they look the way that's nearest to its own.
//
//////////////////////////////////////////////////////////////////////////
static void TestCarrierPlaces(void)
{
	const SCarrier*			psCarrier;
	const SCarrierPlace*	psPlace;
	SInt32Vec3				sPlace;
	uint8					uiHeading;
	size					uiKind;
	int32					iDrivers;
	int32					i;

	for (uiKind = 0; uiKind < VK_Max; uiKind++)
	{
		psCarrier = GetCarrier((uint8)uiKind);
		AssertNotNull(psCarrier);
		AssertTrue(psCarrier->uiPlaces <= 32);	//CCarried has a bit for each.
		iDrivers = 0;
		for (i = 0; i < psCarrier->uiPlaces; i++)
		{
			psPlace = &psCarrier->asPlaces[i];
			iDrivers += psPlace->bDriver ? 1 : 0;
			AssertTrue(abs(psPlace->iAlong) < gasVehicleKinds[psCarrier->uiKind].iLong * WALK_UNITS / 2 - WALK_UNITS / 2);
			AssertTrue(abs(psPlace->iAcross) < gasVehicleKinds[psCarrier->uiKind].iWide * WALK_UNITS / 2 - WALK_UNITS);
			for (uiHeading = 0; uiHeading < VEHICLE_HEADINGS; uiHeading++)
			{
				sPlace = GetCarrierPlace(psPlace, SInt32Vec3(0, 0, 0), uiHeading);
				AssertTrue(abs(sPlace.x * sPlace.x + sPlace.y * sPlace.y - psPlace->iAlong * psPlace->iAlong - psPlace->iAcross * psPlace->iAcross) < 20 * WALK_UNITS);
			}
		}
		AssertInt((psCarrier->uiKind <= VK_TrainFront) ? 1 : 0, iDrivers);
		AssertTrue(psCarrier->asPlaces[0].bDriver == (iDrivers == 1));
	}
	psCarrier = GetCarrier(VK_Bus);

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
	for (uiHeading = 0; uiHeading < VEHICLE_HEADINGS; uiHeading++)
	{
		AssertInt(uiHeading, (GetCarrierFacing(psPlace, uiHeading) * VEHICLE_HEADINGS_A_SIDE + GetCarrierTwist(uiHeading) + VEHICLE_HEADINGS) % VEHICLE_HEADINGS);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever gets in walks from the door to theirs, a little at a time, and never through its sides.
//
//////////////////////////////////////////////////////////////////////////
static void TestCarrierWalks(uint8 uiKind)
{
	const SCarrier*	psCarrier;
	SCarrierPlace	sPlace;
	SCarrierPlace	sWas;
	uint32			uiWalked;
	int32			iPlace;
	int32			iTicks;
	int32			iLeaps;
	int32			iOutside;

	psCarrier = GetCarrier(uiKind);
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
	uint8	uiDoors;
	uint8	uiBefore;
	int32	iStood;

	AssertInt(0, GetCarrierDoors(1000, 0));		//It stood somewhere long ago.
	uiBefore = 0;
	for (iStood = 0; iStood <= 50; iStood++)
	{
		uiDoors = GetCarrierDoors(iStood, 50 - iStood);
		AssertTrue(abs(uiDoors - uiBefore) <= 1);
		AssertInt(((iStood > 6) && (50 - iStood > 6)) ? CARRIER_DOOR_STAGES : uiDoors, uiDoors);
		uiBefore = uiDoors;
	}
	AssertInt(0, uiBefore);
}


//////////////////////////////////////////////////////////////////////////
//
// There are places for as many as may get on.
//
//////////////////////////////////////////////////////////////////////////
static void TestCarrierHolds(void)
{
	const SCarrier*	psBus;
	int32			iHolds;
	int32			iPart;
	int32			iStanding;
	int32			i;

	psBus = GetCarrier(VK_Bus);
	iStanding = 0;
	for (i = 0; i < psBus->uiPlaces; i++)
	{
		iStanding += ((psBus->asPlaces[i].uiPose == PO_Sitting) || (psBus->asPlaces[i].uiPose == PO_SittingForward)) ? 0 : 1;
	}
	AssertInt(TEST_BUS_STANDING, iStanding);
	AssertInt(TEST_BUS_SEATS + TEST_BUS_STANDING, GetCarrierHolds(VK_Bus));
	AssertInt(3, GetCarrierHolds(VK_Car));
	AssertInt(1, GetCarrierHolds(VK_Van));
	AssertInt(4, GetVehicleSeats(VK_Car));
	AssertInt(4, GetVehicleSeats(VK_Police));
	AssertInt(2, GetVehicleSeats(VK_Van));
	AssertInt(2, GetVehicleSeats(VK_Truck));
	AssertInt(2, GetVehicleSeats(VK_ArmouredVan));
	AssertInt(2, GetVehicleSeats(VK_Bakkie));
	AssertInt(3, GetVehicleSeats(VK_RubbishTruck));
	AssertInt(3, GetVehicleSeats(VK_Ambulance));
	AssertInt(2, GetVehicleSeats(VK_Scooter));
	iHolds = 0;
	for (iPart = 0; iPart < TRAIN_PARTS; iPart++)
	{
		iHolds += GetCarrier(GetTrainKind(iPart))->uiPlaces;
	}
	AssertInt(iHolds - 1, GetTrainHolds());
	AssertTrue(GetTrainHolds() <= 255);
	AssertInt(VK_TrainFront, GetTrainKind(0));
	AssertInt(VK_TrainEnd, GetTrainKind(TRAIN_CAR - 1));
	AssertInt(VK_TrainStart, GetTrainKind(TRAIN_CAR));
	AssertInt(VK_TrainBack, GetTrainKind(TRAIN_PARTS - 1));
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
// A sheet of a kind's, <vehicle><which>.png.
//
//////////////////////////////////////////////////////////////////////////
static void LoadCarrierSheet(CColourPicture* pcSheet, uint8 uiKind, const char* szWhich)
{
	CChars	szName;
	CChars	szFileName;

	szName.Init(gasVehicleKinds[uiKind].szName);
	szName.Append(szWhich);
	GetPaintedFileName(&szFileName, TEST_CARRIER_PICTURES, "Vehicles", szName.Text());
	pcSheet->Init();
	AssertTrue(pcSheet->LoadSized(szFileName.Text(), VEHICLE_SHEET_ACROSS * VEHICLE_WHOLE_BOX, VEHICLE_WHOLE_DOWN * VEHICLE_WHOLE_BOX));
	szFileName.Kill();
	szName.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Seats are the only thing in a bus or a train that's more green than red.
//
//////////////////////////////////////////////////////////////////////////
static void LookAtSeat(CPeoplePictures* pcPeople, CColourPicture* pcInside, CColourPicture* pcNear, const SCarrierPlace* psPlace, uint8 uiHeading, uint16 uiWho, STestSeat* psSeen)
{
	SPersonPicture*	psPerson;
	SPersonWear		sWear;
	SInt32Vec3		sPlace;
	SInt32Vec2		sAt;
	ARGB32			sInside;
	int32			iGrey;
	int32			x;
	int32			y;
	bool			bHidden;
	bool			bSeat;

	memset(psSeen, 0, sizeof(STestSeat));
	MakeOutsiderWear(&sWear, 1, uiWho);
	pcPeople->Restart();
	psPerson = pcPeople->Draw(&sWear, (EPersonPose)psPlace->uiPose, GetCarrierFacing(psPlace, uiHeading), 0);
	sPlace = GetCarrierPlace(psPlace, SInt32Vec3(0, 0, 0), uiHeading);
	for (y = 0; y < PERSON_PICTURE_HEIGHT; y++)
	{
		for (x = 0; x < PERSON_PICTURE_WIDTH; x++)
		{
			sAt.x = (sPlace.x - sPlace.y) * CELL_HALF_WIDTH / (PATTERN_SIZE * WALK_UNITS) + x - PERSON_FEET_X + VEHICLE_WHOLE_BOX_X;
			sAt.y = (sPlace.x + sPlace.y) * CELL_HALF_HEIGHT / (PATTERN_SIZE * WALK_UNITS) - sPlace.z * FINE_HEIGHT / WALK_UNITS + y - PERSON_FEET_Y + VEHICLE_WHOLE_BOX_Y;
			if ((psPerson->cColours.Get(x, y) == COLOUR_CLEAR) || (sAt.x < 0) || (sAt.y < 0) || (sAt.x >= VEHICLE_WHOLE_BOX) || (sAt.y >= VEHICLE_WHOLE_BOX))
			{
				continue;
			}
			sAt.Init(sAt.x + uiHeading % VEHICLE_SHEET_ACROSS * VEHICLE_WHOLE_BOX, sAt.y + uiHeading / VEHICLE_SHEET_ACROSS * VEHICLE_WHOLE_BOX);
			sInside = pcInside->Get(sAt.x, sAt.y);
			iGrey = Get8BitRedColour(pcNear->Get(sAt.x, sAt.y));
			if ((sInside == COLOUR_CLEAR) || (iGrey == 0))
			{
				continue;
			}
			bHidden = sPlace.x + sPlace.y + psPerson->cDepths.Get(x, y) - MOVER_DEPTH_MIDDLE < (iGrey - INSIDE_NEAR_MIDDLE) * DEPTH_UNITS / INSIDE_NEAR_UNITS;
			bSeat = (int32)Get8BitGreenColour(sInside) > (int32)Get8BitRedColour(sInside) + 15;
			if (y - PERSON_FEET_Y <= psPerson->sHead.iY)
			{
				psSeen->iHead++;
				psSeen->iHeadHidden += bHidden ? 1 : 0;
				psSeen->iHeadBySeats += (bHidden && bSeat) ? 1 : 0;
			}
			else if (PERSON_FEET_Y - y > SEATED_HIPS * FINE_HEIGHT / WALK_UNITS)
			{
				psSeen->iBody++;
				psSeen->iBodyBySeats += (bHidden && bSeat) ? 1 : 0;
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whichever way it points, the backs of the seats are over whoever faces away and over nobody's face, and there's a cushion right under everyone's hips.
//
//////////////////////////////////////////////////////////////////////////
static void TestCarrierSeats(CPeoplePictures* pcPeople)
{
	CColourPicture			cInside;
	CColourPicture			cNear;
	const SCarrier*			psCarrier;
	const SCarrierPlace*	psPlace;
	SInt32Vec3				sPlace;
	SInt32Vec2				sHips;
	STestSeat				sSeen;
	uint8					uiFacing;
	uint8					uiHeading;
	uint8					uiKind;
	int32					iHeadsHidden;
	int32					iFacesBySeats;
	int32					iAway;
	int32					iUncovered;
	int32					iBody;
	int32					iBodyBySeats;
	int32					iSeats;
	int32					iFloating;
	int32					iOnCushion;
	int32					iOff;
	int32					i;
	bool					bAway;

	pcPeople->Restart();
	for (uiKind = 0; uiKind < VK_Max; uiKind++)
	{
		psCarrier = GetCarrier(uiKind);
		if (psCarrier->bOpen)
		{
			continue;		//It has no inside: TestOpenCarriers.
		}
		LoadCarrierSheet(&cInside, uiKind, " inside");
		LoadCarrierSheet(&cNear, uiKind, " inside near");
		iHeadsHidden = 0;
		iFacesBySeats = 0;
		iAway = 0;
		iUncovered = 0;
		iBody = 0;
		iBodyBySeats = 0;
		iSeats = 0;
		iFloating = 0;
		iOnCushion = 0;
		for (uiHeading = 0; uiHeading < VEHICLE_HEADINGS; uiHeading += (uint8)((uiKind >= VK_TrainFront) ? VEHICLE_HEADINGS_A_SIDE : 1))
		{
			for (i = 0; i < psCarrier->uiPlaces; i++)
			{
				psPlace = &psCarrier->asPlaces[i];
				if ((psPlace->uiPose != PO_Sitting) && (psPlace->uiPose != PO_SittingForward))
				{
					continue;
				}
				uiFacing = GetCarrierFacing(psPlace, uiHeading);
				bAway = (uiFacing == CS_North) || (uiFacing == CS_West);
				if (bAway && (uiKind == VK_TrainFront))
				{
					continue;		//There's a wall behind its driver.
				}
				LookAtSeat(pcPeople, &cInside, &cNear, psPlace, uiHeading, (uint16)i, &sSeen);
				iHeadsHidden += ((sSeen.iHead >= TEST_SEAT_PIXELS) && (sSeen.iHeadHidden * 3 > sSeen.iHead)) ? 1 : 0;
				if (!psCarrier->bWalkedIn)
				{
					continue;		//Only what's behind the glass is there.
				}
				iFacesBySeats += bAway ? 0 : sSeen.iHeadBySeats;
				if (bAway && (sSeen.iBody >= TEST_SEAT_PIXELS))
				{
					iAway++;
					iUncovered += (sSeen.iBodyBySeats == 0) ? 1 : 0;
					iBody += sSeen.iBody;
					iBodyBySeats += sSeen.iBodyBySeats;
				}

				//The middle of the cushion counts as 2 fine cells further than it is.  Something nearer may be before it.
				sPlace = GetCarrierPlace(psPlace, SInt32Vec3(0, 0, 0), uiHeading);
				sHips.x = (sPlace.x - sPlace.y) * CELL_HALF_WIDTH / (PATTERN_SIZE * WALK_UNITS) + VEHICLE_WHOLE_BOX_X;
				sHips.y = (sPlace.x + sPlace.y) * CELL_HALF_HEIGHT / (PATTERN_SIZE * WALK_UNITS) - (sPlace.z + SEATED_HIPS) * FINE_HEIGHT / WALK_UNITS + VEHICLE_WHOLE_BOX_Y;
				iOff = Get8BitRedColour(cNear.Get(sHips.x + uiHeading % VEHICLE_SHEET_ACROSS * VEHICLE_WHOLE_BOX, sHips.y + uiHeading / VEHICLE_SHEET_ACROSS * VEHICLE_WHOLE_BOX));
				if (iOff == 0)
				{
					continue;		//In the next length of a train.
				}
				iOff -= INSIDE_NEAR_MIDDLE + (sPlace.x + sPlace.y) * INSIDE_NEAR_UNITS / DEPTH_UNITS - 2 * INSIDE_NEAR_UNITS;
				iSeats++;
				iFloating += (iOff < -2) ? 1 : 0;
				iOnCushion += (abs(iOff) <= 2) ? 1 : 0;
			}
		}
		gcLogger.Info2(gasVehicleKinds[uiKind].szName, ": ", IntToString(iHeadsHidden), " heads hidden, ", IntToString(iFacesBySeats), " pixels of faces by seats; ", IntToString(iUncovered), " of ", IntToString(iAway), " who face away uncovered, ", IntToString(iBodyBySeats), " of ", IntToString(iBody), " pixels covered; ", NULL);
		gcLogger.Info2("on cushions ", IntToString(iOnCushion), " of ", IntToString(iSeats), ", over them ", IntToString(iFloating), NULL);
		AssertInt(0, iHeadsHidden);
		if (psCarrier->bWalkedIn)
		{
			AssertInt(0, iFacesBySeats);
			AssertInt(0, iUncovered);
			AssertTrue((iAway > 0) == (uiKind != VK_TrainFront));
			AssertTrue(iBodyBySeats * 5 >= iBody);
			AssertInt(0, iFloating);
			AssertTrue((iOnCushion * 3 >= iSeats) || (uiKind == VK_TrainFront));		//The back of the seat's before the cushion of whoever faces away, and what's driven with before a train driver's.
		}
		cNear.Kill();
		cInside.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever's on one is seen but for a leg or so that's behind it, whichever way it points, and all of their head is.
//
//////////////////////////////////////////////////////////////////////////
static void TestOpenCarriers(CCity* pcCity, CPeoplePictures* pcPeople)
{
	CPictureStore			cStore;
	CVehiclePictures		cPictures;
	SVehiclePicture*		psOn;
	SPersonPicture*			psPerson;
	const SCarrier*			psCarrier;
	const SCarrierPlace*	psPlace;
	SPersonWear				sWear;
	SInt32Vec3				sPlace;
	SInt32Vec2				sAt;
	uint8					uiKind;
	uint8					uiHeading;
	int32					iOpen;
	int32					iSeen;
	int32					iHidden;
	int32					iHiddenAny;
	int32					iHeadHidden;
	int32					iNear;
	int32					i;
	int32					x;
	int32					y;

	cStore.Init(pcCity->GetGrid(), pcCity->GetPictures(), NULL);
	cPictures.Init(pcCity->GetGrid()->GetPropTable(), cStore.GetPropPictures(), TEST_CARRIER_PICTURES);
	pcPeople->Restart();
	iOpen = 0;
	for (uiKind = 0; uiKind < VK_Max; uiKind++)
	{
		psCarrier = GetCarrier(uiKind);
		AssertTrue((cPictures.GetSatOn(uiKind, 0, 0) != NULL) == psCarrier->bOpen);
		if (!psCarrier->bOpen)
		{
			continue;
		}
		iOpen++;
		iHiddenAny = 0;
		for (uiHeading = 0; uiHeading < VEHICLE_HEADINGS; uiHeading++)
		{
			psOn = cPictures.GetSatOn(uiKind, uiHeading % VEHICLE_COLOURS, uiHeading);
			AssertInt(psOn->cColours.GetWidth(), psOn->cSeats.GetWidth());
			AssertInt(psOn->cColours.GetHeight(), psOn->cSeats.GetHeight());
			pcPeople->Restart();
			for (i = 0; i < psCarrier->uiPlaces; i++)
			{
				psPlace = &psCarrier->asPlaces[i];
				MakeOutsiderWear(&sWear, 1, (uint16)i);
				psPerson = pcPeople->Draw(&sWear, (EPersonPose)psPlace->uiPose, GetCarrierFacing(psPlace, uiHeading), 0, TH_None, GetCarrierTwist(uiHeading));
				sPlace = GetCarrierPlace(psPlace, SInt32Vec3(0, 0, 0), uiHeading);
				iSeen = 0;
				iHidden = 0;
				iHeadHidden = 0;
				for (y = 0; y < PERSON_PICTURE_HEIGHT; y++)
				{
					for (x = 0; x < PERSON_PICTURE_WIDTH; x++)
					{
						sAt.x = (sPlace.x - sPlace.y) * CELL_HALF_WIDTH / (PATTERN_SIZE * WALK_UNITS) + x - PERSON_FEET_X - psOn->sCorner.x;
						sAt.y = (sPlace.x + sPlace.y) * CELL_HALF_HEIGHT / (PATTERN_SIZE * WALK_UNITS) - sPlace.z * FINE_HEIGHT / WALK_UNITS + y - PERSON_FEET_Y - psOn->sCorner.y;
						if (psPerson->cColours.Get(x, y) == COLOUR_CLEAR)
						{
							continue;
						}
						iNear = (psOn->cColours.Get(sAt.x, sAt.y) != COLOUR_CLEAR) ? psOn->cSeats.Get(sAt.x, sAt.y) : 0;
						if (sPlace.x + sPlace.y + psPerson->cDepths.Get(x, y) >= iNear)
						{
							iSeen++;
							continue;
						}
						iHidden++;
						iHeadHidden += (y - PERSON_FEET_Y <= psPerson->sHead.iY) ? 1 : 0;
					}
				}
				gcLogger.Info2(gasVehicleKinds[uiKind].szName, " ", IntToString(uiHeading), ", place ", IntToString(i), ": ", IntToString(iSeen), " seen and ", IntToString(iHidden), " hidden", NULL);
				AssertInt(0, iHeadHidden);
				AssertTrue(iSeen > iHidden);		//From in front their legs are behind it.
				iHiddenAny += iHidden;
			}
		}
		AssertTrue(iHiddenAny > 0);
	}
	AssertInt(1, iOpen);
	cPictures.Kill();
	cStore.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// There's something behind every hole, whichever way it points, and whoever sits in it hardly sticks out of it.  What does isn't drawn.
//
//////////////////////////////////////////////////////////////////////////
static void TestCarrierPictures(CCity* pcCity, CPeoplePictures* pcPeople)
{
	CPictureStore			cStore;
	CVehiclePictures		cPictures;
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
	int32					iBottom;
	int32					i;
	int32					x;
	int32					y;

	cStore.Init(pcCity->GetGrid(), pcCity->GetPictures(), NULL);
	cPictures.Init(pcCity->GetGrid()->GetPropTable(), cStore.GetPropPictures(), TEST_CARRIER_PICTURES);
	pcPeople->Restart();
	psCarrier = GetCarrier(VK_Bus);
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
		pcPeople->Restart();
		for (i = 0; i < psCarrier->uiPlaces; i++)
		{
			MakeOutsiderWear(&sWear, 1, (uint16)i);
			psPerson = pcPeople->Draw(&sWear, (EPersonPose)psCarrier->asPlaces[i].uiPose, GetCarrierFacing(&psCarrier->asPlaces[i], uiHeading), 0);
			sPlace = GetCarrierPlace(&psCarrier->asPlaces[i], SInt32Vec3(0, 0, 0), uiHeading);
			sFeet.Init((sPlace.x - sPlace.y) * CELL_HALF_WIDTH / (PATTERN_SIZE * WALK_UNITS), (sPlace.x + sPlace.y) * CELL_HALF_HEIGHT / (PATTERN_SIZE * WALK_UNITS) - sPlace.z * FINE_HEIGHT / WALK_UNITS);
			iBottom = ((psCarrier->asPlaces[i].uiPose == PO_Sitting) || (psCarrier->asPlaces[i].uiPose == PO_SittingForward)) ? (PERSON_FEET_Y - SEATED_HIPS * FINE_HEIGHT / WALK_UNITS) : PERSON_PICTURE_HEIGHT;
			for (y = 0; y < iBottom; y++)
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
	cPictures.Kill();
	cStore.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Every length of a train has its inside behind its windows, the four ways that a railway goes, and more of it is seen when its doors are open.
//
//////////////////////////////////////////////////////////////////////////
static void TestTrainPictures(CCity* pcCity)
{
	CPictureStore		cStore;
	CVehiclePictures	cPictures;
	uint8				uiHeading;
	int32				iShut;
	int32				iOpen;
	size				ui;

	cStore.Init(pcCity->GetGrid(), pcCity->GetPictures(), NULL);
	cPictures.Init(pcCity->GetGrid()->GetPropTable(), cStore.GetPropPictures(), TEST_CARRIER_PICTURES);
	for (ui = 1; ui < NUM_ROWS(gauiCarrierKinds); ui++)
	{
		for (uiHeading = 0; uiHeading < VEHICLE_HEADINGS; uiHeading += VEHICLE_HEADINGS_A_SIDE)
		{
			AssertNotNull(cPictures.GetInside(gauiCarrierKinds[ui], uiHeading));
			iShut = (int32)cPictures.GetInside(gauiCarrierKinds[ui], uiHeading)->cColours.NumDrawn();
			iOpen = (int32)cPictures.GetInside(gauiCarrierKinds[ui], uiHeading, CARRIER_DOOR_STAGES)->cColours.NumDrawn();
			AssertTrue(iShut > TEST_CARRIER_HOLES);
			AssertTrue((uiHeading >= CS_South * VEHICLE_HEADINGS_A_SIDE) ? (iOpen > iShut) : (iOpen == iShut));
		}
	}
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
//
//
//////////////////////////////////////////////////////////////////////////
static bool IsOnTrain(CCityBehaviour* pcPeople, uint16 uiVehicle)
{
	return (uiVehicle != CITY_NONE) && (uiVehicle >= pcPeople->GetParts()->pcTraffic->NumVehicles()) && (GetOwnedOf(pcPeople, uiVehicle) == BEHAVIOUR_NONE);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static bool IsAtWheel(CCityBehaviour* pcPeople, uint16 uiWho, uint16 uiVehicle)
{
	uint16	uiOwned;

	uiOwned = GetOwnedOf(pcPeople, uiVehicle);
	return (uiOwned != BEHAVIOUR_NONE) ? (pcPeople->GetDrives()->GetDriver(uiOwned) == uiWho) : (pcPeople->GetWalkers()->GetRiding()->GetWheel(uiWho) == uiVehicle);
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever's in a bus, a train or a car has a place of their own there from when they get in to when they get out, and nobody else has one.
//
//////////////////////////////////////////////////////////////////////////
static void TestCarriedKeepPlaces(CCitySimulation* pcSimulation)
{
	CArrayTemplate<SCarried>	asWere;
	CArrayTemplate<uint32>		auiTaken;		//By length, of every vehicle or train.
	CCityBehaviour*				pcPeople;
	CPeopleShown*				pcShown;
	SCarried*					psCarried;
	SPersonShown				sShown;
	SCarrierPart				sPart;
	uint32*						puiTaken;
	uint16						uiWho;
	int32						iTick;
	int32						iMoved;
	int32						iShared;
	int32						iUnseen;
	int32						iWrong;
	int32						iStayed;
	int32						iLeft;
	int32						iNoPlace;
	int32						iOnTrains;
	int32						iInCars;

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
	iOnTrains = 0;
	iInCars = 0;
	auiTaken.Init();
	for (iTick = 0; iTick < TEST_CARRIER_TICKS; iTick++)
	{
		pcSimulation->Tick();
		pcShown->FindCarried();
		auiTaken.ReInit();
		auiTaken.AddNum((GetOwnedNumber(pcPeople, 0) + pcPeople->GetVehicles()->NumVehicles()) * TRAIN_PARTS);
		auiTaken.Zero();
		for (uiWho = 0; uiWho < pcPeople->NumWhos(); uiWho++)
		{
			psCarried = pcShown->GetCarried()->Get(uiWho);
			if ((asWere.Get(uiWho)->uiVehicle != CITY_NONE) && (asWere.Get(uiWho)->uiVehicle == GetVehicleOf(pcPeople, uiWho)))
			{
				iMoved += ((psCarried->uiVehicle == asWere.Get(uiWho)->uiVehicle) && (psCarried->uiPart == asWere.Get(uiWho)->uiPart) && (psCarried->uiPlace == asWere.Get(uiWho)->uiPlace)) ? 0 : 1;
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
			if (!GetCarrierPart(pcPeople, psCarried->uiVehicle, psCarried->uiPart, &sPart) && IsOnTrain(pcPeople, psCarried->uiVehicle))
			{
				iWrong += pcShown->GetShown(uiWho, &sShown) ? 1 : 0;		//In a length of it that isn't in the city yet, or any more.
				continue;
			}
			iWrong += (psCarried->uiPart < NumCarrierParts(pcPeople, psCarried->uiVehicle)) ? 0 : 1;
			iWrong += (GetVehicleOf(pcPeople, uiWho) == psCarried->uiVehicle) ? 0 : 1;
			iWrong += (sPart.psCarrier->asPlaces[psCarried->uiPlace].bDriver == IsAtWheel(pcPeople, uiWho, psCarried->uiVehicle)) ? 0 : 1;
			puiTaken = auiTaken.Get(psCarried->uiVehicle * TRAIN_PARTS + psCarried->uiPart);
			iShared += ((*puiTaken & (1u << psCarried->uiPlace)) != 0) ? 1 : 0;
			*puiTaken |= 1u << psCarried->uiPlace;
			iUnseen += (pcShown->GetShown(uiWho, &sShown) && (sShown.uiAboard == psCarried->uiVehicle) && sShown.bOn && (GetPassFar(sShown.sPlace, sPart.sPlace) < gasVehicleKinds[sPart.psCarrier->uiKind].iLong * WALK_UNITS / 2)) ? 0 : 1;
			iOnTrains += IsOnTrain(pcPeople, psCarried->uiVehicle) ? 1 : 0;
			iInCars += (GetOwnedOf(pcPeople, psCarried->uiVehicle) != BEHAVIOUR_NONE) ? 1 : 0;
		}
	}
	gcLogger.Info2(IntToString(iStayed), " times somebody kept their place in what they rode in, and ", IntToString(iLeft), " got out", NULL);
	AssertTrue(iStayed > 1000);
	AssertTrue(iLeft > 3);
	AssertTrue(iOnTrains > 100);
	AssertTrue(iInCars > 1000);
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
static void TestCarrierDrawn(CCity* pcCity, CPictureStore* pcStore, CAreaMovers* pcMovers, CCitySimulation* pcSimulation, uint16 uiBus)
{
	CArrayTemplate<uint32>	auiBefore;
	CArrayTemplate<uint32>	auiUnmarked;
	CSubjectCard			cCard;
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
	gcObjects.DisableValidation();
	pArea = OTMalloc<CCityArea>(pcCity->GetGrid(), pcStore, TEST_CARRIER_WIDTH, TEST_CARRIER_HEIGHT);
	pArea->Show(SInt32Vec2(psBus->sPlace.x / TRAFFIC_CELL, psBus->sPlace.y / TRAFFIC_CELL), 1);
	KeepColours(pArea->GetImage(), &auiBefore);
	DrawMovers(pArea, pcMovers, pcSimulation);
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
			uiWho = pcMovers->GetSeen()->FindWhoAt(pArea, sPoint);
			if ((uiWho != BEHAVIOUR_NONE) && (uiWho != uiDriver) && (pcSimulation->GetBehaviour()->GetPeopleShown()->GetCarried()->Get(uiWho)->uiVehicle == uiBus))
			{
				iRiders++;
				uiSomebody = uiWho;
			}
			iDriver += (uiWho == uiDriver) ? 1 : 0;
			iOutsider += (pcMovers->GetSeen()->FindDriverAt(pArea, sPoint) == uiBus) ? 1 : 0;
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
		iDriven += (pcMovers->GetSeen()->FindWhoAt(pArea, sPoint) == uiDriver) ? 1 : 0;
	}
	AssertInt(9, iDriven);
	AssertSize(0, pcMovers->NumWrong());

	KeepColours(pArea->GetImage(), &auiUnmarked);
	pcMovers->GetSeen()->SetMarked(uiSomebody);
	DrawMovers(pArea, pcMovers, pcSimulation);
	AssertTrue(CountChangedColours(pArea->GetImage(), &auiUnmarked) > 60);
	pcMovers->GetSeen()->SetMarked(uiDriver);
	DrawMovers(pArea, pcMovers, pcSimulation);
	AssertTrue(CountChangedColours(pArea->GetImage(), &auiUnmarked) > 60);
	pcMovers->GetSeen()->SetMarked(BEHAVIOUR_NONE);
	pArea->Draw();
	AssertInt(0, CountChangedColours(pArea->GetImage(), &auiBefore));

	cCard.Init();
	cCard.MakeOutsider(pcSimulation->GetBehaviour(), uiBus);
	AssertFalse(cCard.szName.Empty());
	AssertString("Drives this bus", cCard.cDoing.szText.Text());
	AssertString("Lives outside the city", cCard.cOwner.szText.Text());
	cCard.MakeOutsider(pcSimulation->GetBehaviour(), (uint16)pcSimulation->GetTraffic()->NumVehicles());
	AssertString("Drives this train", cCard.cDoing.szText.Text());
	cCard.Kill();

	auiUnmarked.Kill();
	auiBefore.Kill();
	gcObjects.EnableValidation();
	pArea = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever's on a train is over whatever's under the railway, and with no more than a storey over them.
//
//////////////////////////////////////////////////////////////////////////
static void TestTrainViewed(CCity* pcCity, CCitySimulation* pcSimulation)
{
	CPictureStore			cStore;
	Ptr<CCityArea>			pArea;
	CCityBehaviour*			pcPeople;
	CCityView				cView;
	SPersonShown			sPerson;
	uint16					uiWho;
	uint16					uiTrain;
	int32					iHigh;
	int32					iAboard;
	int32					iWrong;
	int32					iPart;
	int32					iTicks;

	cStore.Init(pcCity->GetGrid(), pcCity->GetPictures(), NULL);
	gcObjects.DisableValidation();
	pArea = OTMalloc<CCityArea>(pcCity->GetGrid(), &cStore, TEST_CARRIER_WIDTH, TEST_CARRIER_HEIGHT);
	pcPeople = pcSimulation->GetBehaviour();
	cView.Init(SInt32Vec2(pcCity->GetGrid()->GetWidth() / 2, pcCity->GetGrid()->GetDepth() / 2), 1);
	uiTrain = CITY_NONE;
	iAboard = 0;
	iWrong = 0;
	for (iTicks = 0; (iAboard == 0) && (iTicks < TEST_TRAIN_TICKS); iTicks++)
	{
		pcSimulation->Tick();
		pcPeople->GetPeopleShown()->FindCarried();
		for (uiWho = 0; uiWho < pcPeople->NumWhos(); uiWho++)
		{
			if (!IsOnTrain(pcPeople, GetVehicleOf(pcPeople, uiWho)) || !pcPeople->GetPeopleShown()->GetShown(uiWho, &sPerson))
			{
				continue;
			}
			iAboard++;
			uiTrain = GetVehicleOf(pcPeople, uiWho);
			cView.GoToPerson(pcSimulation, pArea, uiWho, false, false);
			iHigh = sPerson.sPlace.z / WALK_UNITS - pcCity->GetGrid()->GetGroundHeight(sPerson.sPlace.x / (PATTERN_SIZE * WALK_UNITS), sPerson.sPlace.y / (PATTERN_SIZE * WALK_UNITS));
			iWrong += (iHigh > PATTERN_SIZE) ? 0 : 1;
			iWrong += ((iHigh < cView.GetLevels() * PATTERN_SIZE) && (iHigh >= (cView.GetLevels() - LEVELS_IN_STOREY - 1) * PATTERN_SIZE)) ? 0 : 1;
		}
	}
	AssertTrue(iAboard > 0);
	AssertInt(0, iWrong);

	//Nobody who lives in the city drives one, whatever place those in it have.
	for (iPart = 0; iPart < TRAIN_PARTS; iPart++)
	{
		AssertInt(BEHAVIOUR_NONE, pcPeople->GetPeopleShown()->GetCarried()->FindDriver(GetCarrier(GetTrainKind(iPart)), uiTrain, iPart));
	}
	gcObjects.EnableValidation();
	pArea = NULL;
	cStore.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A city with too few people for its buses has outsiders drive them, who are pressed at any of one.
//
//////////////////////////////////////////////////////////////////////////
static void TestOutsiderDrives(CCity* pcCity, CPictureStore* pcStore, CAreaMovers* pcMovers)
{
	Ptr<CCitySimulation>	pSimulation;
	CArrayTemplate<uint32>	auiUnmarked;
	Ptr<CCityArea>			pArea;
	SCityVehicle*			psBus;
	SInt32Vec2				sRoof;
	uint16					uiBus;

	pSimulation = OPMalloc<CCitySimulation>(pcCity, 8 * 60, 1);
	AssertSize(0, pSimulation->GetBehaviour()->GetCrews()->NumDuties());
	TickMinutes(&pSimulation, 1);
	psBus = NULL;
	for (uiBus = 0; uiBus < pSimulation->GetTraffic()->NumVehicles(); uiBus++)
	{
		psBus = pSimulation->GetTraffic()->GetVehicle(uiBus);
		if ((psBus->uiLine != CITY_NONE) && (psBus->uiLane != CITY_NONE) && pcCity->GetLayout()->IsInside(psBus->sPlace.x / TRAFFIC_CELL, psBus->sPlace.y / TRAFFIC_CELL))
		{
			break;
		}
	}
	AssertTrue(uiBus < pSimulation->GetTraffic()->NumVehicles());
	if (uiBus == pSimulation->GetTraffic()->NumVehicles())
	{
		return;
	}
	gcObjects.DisableValidation();
	pArea = OTMalloc<CCityArea>(pcCity->GetGrid(), pcStore, TEST_CARRIER_WIDTH, TEST_CARRIER_HEIGHT);
	pArea->Show(SInt32Vec2(psBus->sPlace.x / TRAFFIC_CELL, psBus->sPlace.y / TRAFFIC_CELL), 1);
	DrawMovers(pArea, pcMovers, &pSimulation);
	sRoof = GetMoverPlace(pArea, psBus->sPlace);
	sRoof.y -= 12 * FINE_HEIGHT;
	AssertInt(BEHAVIOUR_NONE, pcMovers->GetSeen()->FindWhoAt(pArea, sRoof));
	AssertInt(uiBus, pcMovers->GetSeen()->FindDriverAt(pArea, sRoof));
	KeepColours(pArea->GetImage(), &auiUnmarked);
	pcMovers->GetSeen()->SetMarkedDriver(uiBus);
	DrawMovers(pArea, pcMovers, &pSimulation);
	AssertTrue(CountChangedColours(pArea->GetImage(), &auiUnmarked) > 60);
	auiUnmarked.Kill();
	gcObjects.EnableValidation();
	pArea = NULL;
	pSimulation = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestCarriers(void)
{
	CCity					cCity;
	Ptr<CCitySimulation>	pSimulation;
	CPeoplePictures			cPeople;
	CPictureStore			cStore;
	CAreaMovers				cMovers;
	uint16					uiBus;
	int32					iMinute;
	size					ui;

	BeginTests();
	ObjectsInit();
	ImageChannelDescriptorInit();

	TestCarrierPlaces();
	for (ui = 0; ui < NUM_ROWS(gauiCarrierKinds); ui++)
	{
		TestCarrierWalks(gauiCarrierKinds[ui]);
	}
	TestCarrierHolds();
	TestCarrierDoors();
	cPeople.Init(TEST_CARRIER_PICTURES);		//Once for all of them, and so are the movers: they read every painting.
	TestCarrierSeats(&cPeople);
	TestOutsiders();
	cCity.Init();
	MakeCity(&cCity, 13, 320, 320);
	TestCarrierPictures(&cCity, &cPeople);
	TestOpenCarriers(&cCity, &cPeople);
	cPeople.Kill();
	TestTrainPictures(&cCity);
	pSimulation = OPMalloc<CCitySimulation>(&cCity, TEST_CARRIER_FROM, (size)TEST_CARRIER_PEOPLE);
	pSimulation->Tick();
	pSimulation->GetBehaviour()->GetPeopleShown()->FindCarried();
	uiBus = FindFullest(&pSimulation);
	for (iMinute = 0; (iMinute < TEST_CARRIER_RUSH) && (CountCarried(pSimulation->GetBehaviour()->GetPeopleShown()->GetCarried(), uiBus) < TEST_CARRIER_IN); iMinute++)
	{
		TickMinutes(&pSimulation, 1);
		pSimulation->GetBehaviour()->GetPeopleShown()->FindCarried();
		uiBus = FindFullest(&pSimulation);
	}
	AssertTrue(CountCarried(pSimulation->GetBehaviour()->GetPeopleShown()->GetCarried(), uiBus) >= TEST_CARRIER_IN);
	cStore.Init(cCity.GetGrid(), cCity.GetPictures(), NULL);
	cMovers.Init(cCity.GetGrid(), &cStore, TEST_CARRIER_PICTURES);
	cMovers.GetProps()->SetFlames(false);
	TestCarrierDrawn(&cCity, &cStore, &cMovers, &pSimulation, uiBus);
	TestCarriedKeepPlaces(&pSimulation);
	TestTrainViewed(&cCity, &pSimulation);
	pSimulation = NULL;
	TestOutsiderDrives(&cCity, &cStore, &cMovers);
	cMovers.Kill();
	cStore.Kill();
	cCity.Kill();

	ImageChannelDescriptorKill();
	ObjectsKill(false);
	TestStatistics();
}
