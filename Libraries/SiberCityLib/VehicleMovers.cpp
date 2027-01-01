/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela SiberCityLib

Codaphela SiberCityLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela SiberCityLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela SiberCityLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include "StandardLib/Objects.h"
#include "AreaMover.h"
#include "AreaMovers.h"
#include "VehicleMovers.h"
#include "VehicleColours.h"
#include "CityUnits.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static uint32 MakeVehicleMover(uint16 uiVehicle, int32 iPart) { return MakeMover(MVS_Vehicle, (uint32)uiVehicle * TRAIN_PARTS + (uint32)iPart); }


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CVehicleMovers::Init(CAreaMovers* pcMovers, const char* szDirectory)
{
	mpcMovers = pcMovers;
	mcVehiclePictures.Init(pcMovers->GetGrid()->GetPropTable(), pcMovers->GetStore()->GetPropPictures(), szDirectory);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CVehicleMovers::Kill(void)
{
	mcVehiclePictures.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A picture of a vehicle, or of some of a train, whose middle on the road is at a place.
//
//////////////////////////////////////////////////////////////////////////
void CVehicleMovers::MakeVehicle(Ptr<CCityArea> pArea, SAreaMover* psDest, SVehiclePicture* psPicture, SInt32Vec3 sPlace, uint8 uiKind, uint8 uiHeading)
{
	const SVehicleKind*	psKind;
	SInt32Vec2			sMiddle;

	psKind = &gasVehicleKinds[uiKind];
	sMiddle = GetMoverPlace(pArea, sPlace);
	psDest->Init(&psPicture->cColours, &psPicture->cDepths, SInt32Vec2(sMiddle.x + psPicture->sCorner.x, sMiddle.y + psPicture->sCorner.y), sPlace);
	psDest->sBox.Init(sPlace, uiHeading, psKind->iLong, psKind->iWide, psKind->iHigh);
	psDest->bLong = true;
}


//////////////////////////////////////////////////////////////////////////
//
// One that's over another at the same place is that much higher.
//
//////////////////////////////////////////////////////////////////////////
void CVehicleMovers::AddVehicle(Ptr<CCityArea> pArea, SVehiclePicture* psPicture, SInt32Vec3 sPlace, uint8 uiKind, uint8 uiHeading, uint16 uiVehicle, uint32 uiMover, uint16 uiDriven, int32 iOver)
{
	SAreaMover	sMover;

	MakeVehicle(pArea, &sMover, psPicture, sPlace, uiKind, uiHeading);
	sMover.sBox.sPlace.z += iOver;
	sMover.uiMover = uiMover;
	sMover.uiVehicle = uiVehicle;
	sMover.uiDriven = uiDriven;
	mpcMovers->AddMover(pArea, &sMover);
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever's in it goes before those who are nearer.
//
//////////////////////////////////////////////////////////////////////////
void CVehicleMovers::AddCarried(SAreaMover* psCarrier, SAreaMover* psCarried)
{
	SAreaMover*	psInside;

	psInside = mpcMovers->GetPart(psCarrier->uiFirst);
	if ((psCarried->sCorner.x + psCarried->pcPicture->GetWidth() <= psInside->sCorner.x) || (psCarried->sCorner.x >= psInside->sCorner.x + psInside->pcPicture->GetWidth()) ||
	    (psCarried->sCorner.y + psCarried->pcPicture->GetHeight() <= psInside->sCorner.y) || (psCarried->sCorner.y >= psInside->sCorner.y + psInside->pcPicture->GetHeight()))
	{
		return;		//In the next length, too far along to be seen through the windows of this one.
	}
	psCarried->sBox = psCarrier->sBox;	//What's in front of it or behind it is of them too.
	psCarried->bLong = true;
	psCarried->pcWithin = psInside->pcPicture;
	psCarried->sWithin = psInside->sCorner;
	psCarried->pcSeats = psInside->pcSeats;
	psCarried->iSeats = psInside->iDepth;
	psCarried->bAround = psInside->bAround;
	mpcMovers->PutPart(psCarried, psCarrier->uiFirst + 1);
}


//////////////////////////////////////////////////////////////////////////
//
// Something people ride in, or one length of it, with everyone who's in it.  It's found as one thing, its outside, and all of it's drawn when that's
// come to.  False if there's no picture of its inside, or nobody rides in that kind.
//
//////////////////////////////////////////////////////////////////////////
bool CVehicleMovers::AddCarrier(Ptr<CCityArea> pArea, CCityBehaviour* pcPeople, uint16 uiVehicle, int32 iPart, int32 iTick)
{
	const SCarrierPlace*	psPlace;
	SCarrierPart			sCarrier;
	SAreaMover				sOutside;
	SAreaMover				sPart;
	uint16					uiOwned;
	SVehiclePicture*		psInside;
	uint8					uiKind;
	size					uiOutside;
	size					ui;

	if (!GetCarrierPart(pcPeople, uiVehicle, iPart, &sCarrier))
	{
		return false;
	}
	uiKind = sCarrier.psCarrier->uiKind;
	psInside = sCarrier.psCarrier->bOpen ? mcVehiclePictures.GetSatOn(uiKind, sCarrier.uiColour, sCarrier.uiHeading) : mcVehiclePictures.GetInside(uiKind, sCarrier.uiHeading, sCarrier.uiDoors);
	if (psInside == NULL)
	{
		return false;
	}
	uiOwned = GetOwnedOf(pcPeople, uiVehicle);
	if ((uiOwned != BEHAVIOUR_NONE) && HasBeacons(uiKind) && pcPeople->GetVehicles()->IsDriven(uiOwned))
	{
		sCarrier.uiColour = GetBeaconColour(sCarrier.uiColour, iTick + (int32)uiOwned * 7);
	}
	MakeVehicle(pArea, &sOutside, mcVehiclePictures.Get(uiKind, sCarrier.uiColour, sCarrier.uiHeading, sCarrier.uiDoors), sCarrier.sPlace, uiKind, sCarrier.uiHeading);
	sOutside.uiMover = MakeVehicleMover(uiVehicle, iPart);
	if (uiOwned != BEHAVIOUR_NONE)
	{
		sOutside.uiVehicle = uiOwned;	//It's pressed for itself, and whoever's in it where they're seen.
	}
	else
	{
		sOutside.uiAtWheel = pcPeople->GetPeopleShown()->GetCarried()->FindDriver(sCarrier.psCarrier, uiVehicle, iPart);
		sOutside.uiDriven = (sOutside.uiAtWheel == BEHAVIOUR_NONE) ? uiVehicle : (uint16)BEHAVIOUR_NONE;
	}
	sOutside.uiFirst = mpcMovers->NumParts();
	if (sCarrier.psCarrier->bOpen)
	{
		sPart = sOutside;		//It's behind them, and nothing's drawn over them.
		sPart.uiFirst = 0;
		sPart.uiMover = MOVER_NOBODY;
		sPart.bAround = true;
	}
	else
	{
		MakeVehicle(pArea, &sPart, psInside, sCarrier.sPlace, uiKind, sCarrier.uiHeading);
	}
	sPart.pcSeats = &psInside->cSeats;
	mpcMovers->AddPart(&sPart);
	for (ui = 0; ui < sCarrier.psCarrier->uiPlaces; ui++)
	{
		psPlace = &sCarrier.psCarrier->asPlaces[ui];
		if (psPlace->bDriver && sCarrier.bOutsider && (sOutside.uiAtWheel == BEHAVIOUR_NONE))
		{
			mpcMovers->GetPeople()->MakeOutsider(pArea, &sPart, pcPeople->GetSeed(), uiVehicle, (EPersonPose)psPlace->uiPose, GetCarrierFacing(psPlace, sCarrier.uiHeading), GetCarrierPlace(psPlace, sCarrier.sPlace, sCarrier.uiHeading), GetCarrierTwist(sCarrier.uiHeading));
			AddCarried(&sOutside, &sPart);
		}
	}
	if ((uiOwned == BEHAVIOUR_NONE) || (pcPeople->GetDrives()->GetState(uiOwned) != DR_None))
	{
		AddCarriedIn(pArea, pcPeople, uiVehicle, iPart, &sOutside, iTick);
	}
	uiOutside = mpcMovers->NumParts();
	if (!sCarrier.psCarrier->bOpen)
	{
		mpcMovers->AddPart(&sOutside);
	}
	for (ui = sOutside.uiFirst; ui < uiOutside; ui++)
	{
		sPart = *mpcMovers->GetPart(ui);
		if (mpcMovers->GetSeen()->GetMark(&sPart) != COLOUR_CLEAR)
		{
			sPart.bMark = true;		//Again, over all of it, but in a car only down to the bottom of its windows, as their legs would be in the road.
			sPart.iRows = (sCarrier.psCarrier->bWalkedIn || sCarrier.psCarrier->bOpen) ? 0 : Greater(1, sPart.sWithin.y + sPart.pcWithin->GetHeight() - sPart.sCorner.y);
			sPart.pcWithin = NULL;
			mpcMovers->AddPart(&sPart);
		}
	}
	mpcMovers->AddWithParts(pArea, &sOutside);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever's in that length, and in those next to it in the same car, as they may be seen through its windows from there.
//
//////////////////////////////////////////////////////////////////////////
void CVehicleMovers::AddCarriedIn(Ptr<CCityArea> pArea, CCityBehaviour* pcPeople, uint16 uiVehicle, int32 iPart, SAreaMover* psOutside, int32 iTick)
{
	CCarried*		pcCarried;
	SCarried*		psCarried;
	SPersonShown	sPerson;
	SAreaMover		sPart;
	size			ui;

	pcCarried = pcPeople->GetPeopleShown()->GetCarried();
	for (ui = 0; ui < pcCarried->NumCarried(); ui++)
	{
		psCarried = pcCarried->Get(pcCarried->GetWho(ui));
		if ((psCarried->uiVehicle == uiVehicle) && (abs(psCarried->uiPart - iPart) <= 1) && (psCarried->uiPart / TRAIN_CAR == iPart / TRAIN_CAR) && pcPeople->GetPeopleShown()->GetShown(pcCarried->GetWho(ui), &sPerson))
		{
			mpcMovers->GetPeople()->MakePerson(pArea, &sPart, mpcMovers->GetPeople()->DrawPerson(&sPerson, iTick), sPerson.sPlace, 0);
			sPart.uiWho = pcCarried->GetWho(ui);
			AddCarried(psOutside, &sPart);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Every vehicle that's driving in the area, but not on a road that's above what's shown.
//
//////////////////////////////////////////////////////////////////////////
void CVehicleMovers::FindVehicles(Ptr<CCityArea> pArea, CCitySimulation* pcSimulation, int32 iTick)
{
	CCityTraffic*	pcTraffic;
	SCityVehicle*	psVehicle;
	uint16			uiOwned;
	uint16			uiNumber;
	uint8			uiColour;
	size			ui;

	pcTraffic = pcSimulation->GetTraffic();
	for (ui = 0; ui < pcTraffic->NumVehicles(); ui++)
	{
		psVehicle = pcTraffic->GetVehicle(ui);
		if (pcTraffic->IsAbout(psVehicle) && mpcMovers->IsNear(pArea, psVehicle->sPlace) && mpcMovers->IsBelowTop(pArea, psVehicle->sPlace))
		{
			uiOwned = (psVehicle->uiTrip != CITY_NONE) ? pcSimulation->GetBehaviour()->GetDrives()->FindDriven((uint16)ui) : (uint16)BEHAVIOUR_NONE;
			uiNumber = (uiOwned != BEHAVIOUR_NONE) ? GetOwnedNumber(pcSimulation->GetBehaviour(), uiOwned) : (uint16)ui;
			mpcMovers->AddLamps(MakeVehicleMover(uiNumber, 0), psVehicle->sPlace, psVehicle->uiHeading, psVehicle->uiKind, true);
			if (!AddCarrier(pArea, pcSimulation->GetBehaviour(), uiNumber, 0, iTick))
			{
				uiColour = HasBeacons(psVehicle->uiKind) ? GetBeaconColour(psVehicle->uiColour, iTick + (int32)ui * 7) : psVehicle->uiColour;
				AddVehicle(pArea, mcVehiclePictures.Get(psVehicle->uiKind, uiColour, psVehicle->uiHeading), psVehicle->sPlace, psVehicle->uiKind, psVehicle->uiHeading, uiOwned, MakeVehicleMover(uiNumber, 0), (psVehicle->uiTrip != CITY_NONE) ? (uint16)BEHAVIOUR_NONE : (uint16)ui);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Those that stand in their places in the area, which aren't in its picture as they may drive off.  What stands in the road is among the
// traffic, with its lights on.
//
//////////////////////////////////////////////////////////////////////////
void CVehicleMovers::FindParked(Ptr<CCityArea> pArea, CCitySimulation* pcSimulation, int32 iTick)
{
	CCityBehaviour*	pcPeople;
	COwnedVehicles*	pcVehicles;
	SOwnedVehicle*	psVehicle;
	SInt32Vec3		sMiddle;
	uint8			uiHeading;
	size			ui;

	pcPeople = pcSimulation->GetBehaviour();
	pcVehicles = pcPeople->GetVehicles();
	for (ui = 0; ui < pcVehicles->NumVehicles(); ui++)
	{
		psVehicle = pcVehicles->Get(ui);
		sMiddle = pcVehicles->GetMiddle(psVehicle);
		if (pcVehicles->IsDriven(ui) || pcVehicles->IsOutside(psVehicle) || !mpcMovers->IsNear(pArea, sMiddle) || !mpcMovers->IsBelowTop(pArea, sMiddle) || pcSimulation->GetTraffic()->GetTrips()->IsStandingIn(psVehicle->uiPlace))
		{
			continue;
		}
		uiHeading = (uint8)(pcVehicles->GetFacing(psVehicle) * VEHICLE_HEADINGS_A_SIDE);
		mpcMovers->AddLamps(MakeVehicleMover(GetOwnedNumber(pcPeople, (uint16)ui), 0), sMiddle, uiHeading, psVehicle->uiKind, false);
		if (!AddCarrier(pArea, pcPeople, GetOwnedNumber(pcPeople, (uint16)ui), 0, iTick))
		{
			AddVehicle(pArea, mcVehiclePictures.Get(psVehicle->uiKind, psVehicle->uiColour, uiHeading), sMiddle, psVehicle->uiKind, uiHeading, (uint16)ui, MakeVehicleMover(GetOwnedNumber(pcPeople, (uint16)ui), 0));
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Over those that stand in their places.
//
//////////////////////////////////////////////////////////////////////////
void CVehicleMovers::FindOpenDoors(Ptr<CCityArea> pArea, COwnedVehicles* pcVehicles, CVehicleDoors* pcDoors)
{
	SOwnedVehicle*		psVehicle;
	SVehiclePicture*	psPicture;
	SInt32Vec3			sMiddle;
	size				ui;

	for (ui = 0; ui < pcDoors->NumOpen(); ui++)
	{
		psVehicle = pcVehicles->Get(pcDoors->GetOpen(ui)->uiVehicle);
		sMiddle = pcVehicles->GetMiddle(psVehicle);
		psPicture = mcVehiclePictures.GetDoor(psVehicle->uiKind, psVehicle->uiColour, pcDoors->GetOpen(ui), pcVehicles->GetFacing(psVehicle));
		if ((psPicture != NULL) && !pcVehicles->IsDriven(pcDoors->GetOpen(ui)->uiVehicle) && mpcMovers->IsNear(pArea, sMiddle) && mpcMovers->IsBelowTop(pArea, sMiddle))
		{
			AddVehicle(pArea, psPicture, sMiddle, psVehicle->uiKind, (uint8)(pcVehicles->GetFacing(psVehicle) * VEHICLE_HEADINGS_A_SIDE), pcDoors->GetOpen(ui)->uiVehicle, MOVER_NOBODY, BEHAVIOUR_NONE, 1);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Every train's parts that are in the area.
//
//////////////////////////////////////////////////////////////////////////
void CVehicleMovers::FindTrains(Ptr<CCityArea> pArea, CCitySimulation* pcSimulation, int32 iTick)
{
	CCityRailway*	pcRailway;
	SInt32Vec3	sPlace;
	uint16		uiVehicle;
	uint8		uiHeading;
	size		ui;
	int32		iPart;

	pcRailway = pcSimulation->GetRailway();
	for (ui = 0; ui < pcRailway->NumTrains(); ui++)
	{
		for (iPart = 0; iPart < TRAIN_PARTS; iPart++)
		{
			uiVehicle = (uint16)(pcSimulation->GetTraffic()->NumVehicles() + ui);
			if (pcRailway->GetPart(ui, iPart, &sPlace, &uiHeading) && mpcMovers->IsNear(pArea, sPlace) && mpcMovers->IsBelowTop(pArea, sPlace) && !AddCarrier(pArea, pcSimulation->GetBehaviour(), uiVehicle, iPart, iTick))
			{
				AddVehicle(pArea, mcVehiclePictures.Get(GetTrainKind(iPart), 0, uiHeading), sPlace, GetTrainKind(iPart), uiHeading, BEHAVIOUR_NONE, MakeVehicleMover(uiVehicle, iPart), uiVehicle);
			}
		}
	}
}

