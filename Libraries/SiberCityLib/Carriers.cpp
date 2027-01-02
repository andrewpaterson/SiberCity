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
#include <stdlib.h>
#include "BaseLib/HashOf.h"
#include "BaseLib/IntegerHelper.h"
#include "CityBehaviour.h"
#include "CityRailway.h"
#include "CityRides.h"
#include "CityTraffic.h"
#include "MoverOrder.h"
#include "OwnedVehicles.h"
#include "PeopleNames.h"
#include "TableRows.h"
#include "Carriers.h"
#include "CityUnits.h"
#include "SavedItems.h"


#define FLOOR_HIGH		(WALK_UNITS / 2)
#define TRAIN_FLOOR_HIGH	(WALK_UNITS * 18 / 10)
#define CELLS(F)		((int16)((F) * WALK_UNITS))
#define IN_PACE			14						//How far whoever gets in walks in a tick.
#define IN_LONG_AGO		-1000000
#define DOORS_SHUT		3						//Ticks after it stops, and before it goes, that its doors are still shut,
#define DOORS_HALF		6						//and that they're no more than half open.
#define OUTSIDER_SEED	7919					//So that they aren't somebody who lives there.


//One each side of the aisle, by the windows and clear of the two doors on its left, and three across its back.  No more than two stand, which is the
//user's rule, and each has a pole to hold, out of the way of the doors.
static const SCarrierPlace	gasBusPlaces[] =
{
	//Along.		Across.			High.		Turn.		Pose.				Driver.
	{CELLS(9.4),	CELLS(2.0),		FLOOR_HIGH,	CS_North,	PO_SittingForward,	true},
	{CELLS(6.4),	CELLS(2.5),		FLOOR_HIGH,	CS_North,	PO_Sitting,			false},
	{CELLS(3.4),	CELLS(2.5),		FLOOR_HIGH,	CS_North,	PO_Sitting,			false},
	{CELLS(0.4),	CELLS(2.5),		FLOOR_HIGH,	CS_North,	PO_Sitting,			false},
	{CELLS(-2.6),	CELLS(2.5),		FLOOR_HIGH,	CS_North,	PO_Sitting,			false},
	{CELLS(-5.6),	CELLS(2.5),		FLOOR_HIGH,	CS_North,	PO_Sitting,			false},
	{CELLS(8.0),	CELLS(-2.5),	FLOOR_HIGH,	CS_North,	PO_Sitting,			false},
	{CELLS(2.2),	CELLS(-2.5),	FLOOR_HIGH,	CS_North,	PO_Sitting,			false},
	{CELLS(-0.8),	CELLS(-2.5),	FLOOR_HIGH,	CS_North,	PO_Sitting,			false},
	{CELLS(-6.4),	CELLS(-2.5),	FLOOR_HIGH,	CS_North,	PO_Sitting,			false},
	{CELLS(-9.8),	CELLS(2.5),		FLOOR_HIGH,	CS_North,	PO_Sitting,			false},
	{CELLS(-9.8),	CELLS(0.0),		FLOOR_HIGH,	CS_North,	PO_Sitting,			false},
	{CELLS(-9.8),	CELLS(-2.5),	FLOOR_HIGH,	CS_North,	PO_Sitting,			false},
	{CELLS(1.9),	CELLS(-0.4),	FLOOR_HIGH,	CS_East,	PO_StandingReaching,	false},
	{CELLS(-7.6),	CELLS(-0.4),	FLOOR_HIGH,	CS_East,	PO_StandingReaching,	false},
};


//A pair of seats by each window, that face each other, seven along the aisle and one inside each door.  A train is higher off the rails than a bus is off the road.
static const SCarrierPlace	gasTrainPlaces[] =
{
	{CELLS(1.7),	CELLS(4.4),		TRAIN_FLOOR_HIGH,	CS_North,	PO_Sitting,				false},
	{CELLS(5.8),	CELLS(4.4),		TRAIN_FLOOR_HIGH,	CS_South,	PO_Sitting,				false},
	{CELLS(1.7),	CELLS(-4.4),	TRAIN_FLOOR_HIGH,	CS_North,	PO_Sitting,				false},
	{CELLS(5.8),	CELLS(-4.4),	TRAIN_FLOOR_HIGH,	CS_South,	PO_Sitting,				false},
	{CELLS(-3.0),	CELLS(4.2),		TRAIN_FLOOR_HIGH,	CS_South,	PO_StandingInPockets,	false},
	{CELLS(-5.0),	CELLS(-4.0),	TRAIN_FLOOR_HIGH,	CS_East,	PO_Standing,			false},
	{CELLS(-6.8),	CELLS(0.7),		TRAIN_FLOOR_HIGH,	CS_East,	PO_StandingReaching,	false},
	{CELLS(-4.8),	CELLS(1.6),		TRAIN_FLOOR_HIGH,	CS_West,	PO_Standing,			false},
	{CELLS(-1.6),	CELLS(-0.8),	TRAIN_FLOOR_HIGH,	CS_West,	PO_StandingReaching,	false},
	{CELLS(0.6),	CELLS(0.8),		TRAIN_FLOOR_HIGH,	CS_North,	PO_StandingInPockets,	false},
	{CELLS(2.8),	CELLS(-0.8),	TRAIN_FLOOR_HIGH,	CS_East,	PO_StandingReaching,	false},
	{CELLS(5.0),	CELLS(0.8),		TRAIN_FLOOR_HIGH,	CS_South,	PO_Standing,			false},
	{CELLS(7.2),	CELLS(-0.8),	TRAIN_FLOOR_HIGH,	CS_West,	PO_StandingInPockets,	false},
};


//Behind the driver's cab there's only room to stand by the doors.
static const SCarrierPlace	gasTrainFrontPlaces[] =
{
	{CELLS(5.3),	CELLS(2.4),		TRAIN_FLOOR_HIGH,	CS_North,	PO_SittingForward,		true},
	{CELLS(-3.0),	CELLS(4.2),		TRAIN_FLOOR_HIGH,	CS_South,	PO_StandingInPockets,	false},
	{CELLS(-5.0),	CELLS(-4.0),	TRAIN_FLOOR_HIGH,	CS_East,	PO_Standing,			false},
	{CELLS(-6.8),	CELLS(0.7),		TRAIN_FLOOR_HIGH,	CS_East,	PO_StandingReaching,	false},
	{CELLS(-4.8),	CELLS(1.6),		TRAIN_FLOOR_HIGH,	CS_West,	PO_Standing,			false},
	{CELLS(-1.8),	CELLS(-0.8),	TRAIN_FLOOR_HIGH,	CS_West,	PO_StandingReaching,	false},
};


//Two in front and two behind, whose heads are at the windows and as near to them as they can be, or its pillars would hide them.  They're as high and
//as far back as they can be before its roof hides much more of them.  A car's lower than they are, so that puts their feet under the road, but only
//what's behind its glass is seen.
#define CAR_PLACES(FRONT, BACK, ACROSS, HIGH)	\
	{CELLS(FRONT),	CELLS(ACROSS),		CELLS(HIGH),	CS_North,	PO_SittingForward,	true},	\
	{CELLS(FRONT),	CELLS(-(ACROSS)),	CELLS(HIGH),	CS_North,	PO_Sitting,			false},	\
	{CELLS(BACK),	CELLS(-(ACROSS)),	CELLS(HIGH),	CS_North,	PO_Sitting,			false},	\
	{CELLS(BACK),	CELLS(ACROSS),		CELLS(HIGH),	CS_North,	PO_Sitting,			false}

#define CAB_PLACES(ALONG, ACROSS, HIGH)	\
	{CELLS(ALONG),	CELLS(ACROSS),		CELLS(HIGH),	CS_North,	PO_SittingForward,	true},	\
	{CELLS(ALONG),	CELLS(-(ACROSS)),	CELLS(HIGH),	CS_North,	PO_Sitting,			false}


static const SCarrierPlace	gasCarPlaces[] = {CAR_PLACES(.9, -2.9, 2.2, -1.7)};
static const SCarrierPlace	gasSaloonPlaces[] = {CAR_PLACES(-.1, -3.7, 2.1, -2.3)};
static const SCarrierPlace	gasPolicePlaces[] = {CAR_PLACES(.3, -3.2, 2.2, -1.5)};
static const SCarrierPlace	gasVanPlaces[] = {CAB_PLACES(4.1, 2.3, -1.4)};
static const SCarrierPlace	gasTruckPlaces[] = {CAB_PLACES(5.5, 2.4, -.8)};
static const SCarrierPlace	gasAmbulancePlaces[] = {CAB_PLACES(4.2, 2.2, -.5)};
static const SCarrierPlace	gasArmouredPlaces[] = {CAB_PLACES(2.7, 1.9, -.5)};
static const SCarrierPlace	gasBakkiePlaces[] = {CAB_PLACES(1.1, 2.1, -.9)};


//There's room for one more between them.
static const SCarrierPlace	gasRubbishPlaces[] =
{
	CAB_PLACES(5.4, 2.4, -.5),
	{CELLS(5.4),	CELLS(0.0),		CELLS(-.5),	CS_North,	PO_Sitting,	false},
};


//Astride it, with their feet on its board, and one more behind them.
static const SCarrierPlace	gasScooterPlaces[] =
{
	{CELLS(-.7),	CELLS(0.0),		CELLS(1.0),	CS_North,	PO_SittingForward,	true},
	{CELLS(-2.7),	CELLS(0.0),		CELLS(1.2),	CS_North,	PO_Sitting,			false},
};


static bool IsSeat(const SCarrierPlace* psPlace) { return (psPlace->uiPose == PO_Sitting) || (psPlace->uiPose == PO_SittingForward); }


static const SCarrier	gasCarriers[] =
{
	//Kind.				Places.													Door.			Side.			Floor.				Walked in.	Open.
	{VK_Car,			gasCarPlaces,			NUM_ROWS(gasCarPlaces),			0,				0,				0,					false,	false},
	{VK_Saloon,			gasSaloonPlaces,		NUM_ROWS(gasSaloonPlaces),		0,				0,				0,					false,	false},
	{VK_Van,			gasVanPlaces,			NUM_ROWS(gasVanPlaces),			0,				0,				0,					false,	false},
	{VK_Truck,			gasTruckPlaces,			NUM_ROWS(gasTruckPlaces),		0,				0,				0,					false,	false},
	{VK_Police,			gasPolicePlaces,		NUM_ROWS(gasPolicePlaces),		0,				0,				0,					false,	false},
	{VK_Ambulance,		gasAmbulancePlaces,		NUM_ROWS(gasAmbulancePlaces),	0,				0,				0,					false,	false},
	{VK_RubbishTruck,	gasRubbishPlaces,		NUM_ROWS(gasRubbishPlaces),		0,				0,				0,					false,	false},
	{VK_ArmouredVan,	gasArmouredPlaces,		NUM_ROWS(gasArmouredPlaces),	0,				0,				0,					false,	false},
	{VK_Scooter,		gasScooterPlaces,		NUM_ROWS(gasScooterPlaces),		0,				0,				0,					false,	true},
	{VK_Bakkie,			gasBakkiePlaces,		NUM_ROWS(gasBakkiePlaces),		0,				0,				0,					false,	false},
	{VK_Bus,			gasBusPlaces,			NUM_ROWS(gasBusPlaces),			CELLS(5.3),		CELLS(-3.4),	FLOOR_HIGH,			true,	false},
	{VK_TrainFront,		gasTrainFrontPlaces,	NUM_ROWS(gasTrainFrontPlaces),	CELLS(-4.0),	CELLS(-5.4),	TRAIN_FLOOR_HIGH,	true,	false},
	{VK_TrainMiddle,	gasTrainPlaces,			NUM_ROWS(gasTrainPlaces),		CELLS(-4.0),	CELLS(-5.4),	TRAIN_FLOOR_HIGH,	true,	false},
	{VK_TrainEnd,		gasTrainPlaces,			NUM_ROWS(gasTrainPlaces),		CELLS(-4.0),	CELLS(-5.4),	TRAIN_FLOOR_HIGH,	true,	false},
	{VK_TrainStart,		gasTrainPlaces,			NUM_ROWS(gasTrainPlaces),		CELLS(-4.0),	CELLS(-5.4),	TRAIN_FLOOR_HIGH,	true,	false},
	{VK_TrainBack,		gasTrainPlaces,			NUM_ROWS(gasTrainPlaces),		CELLS(-4.0),	CELLS(-5.4),	TRAIN_FLOOR_HIGH,	true,	false},
};


//////////////////////////////////////////////////////////////////////////
//
// NULL for a kind whose windows can't be seen through yet.
//
//////////////////////////////////////////////////////////////////////////
const SCarrier* GetCarrier(uint8 uiKind)
{
	size	ui;

	for (ui = 0; ui < NUM_ROWS(gasCarriers); ui++)
	{
		if (gasCarriers[ui].uiKind == uiKind)
		{
			return &gasCarriers[ui];
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// How many can ride in one, beside whoever drives it.  0 for a kind that nobody's seen in.
//
//////////////////////////////////////////////////////////////////////////
int32 GetCarrierHolds(uint8 uiKind)
{
	const SCarrier*	psCarrier;
	int32			iHolds;
	int32			i;

	psCarrier = GetCarrier(uiKind);
	iHolds = 0;
	for (i = 0; (psCarrier != NULL) && (i < psCarrier->uiPlaces); i++)
	{
		iHolds += psCarrier->asPlaces[i].bDriver ? 0 : 1;
	}
	return iHolds;
}


//////////////////////////////////////////////////////////////////////////
//
// How many go in something that somebody drives, them too.  Whoever's fetched by an ambulance lies in the back of it.
//
//////////////////////////////////////////////////////////////////////////
int32 GetVehicleSeats(uint8 uiKind) { return GetCarrierHolds(uiKind) + ((uiKind == VK_Ambulance) ? 2 : 1); }


//////////////////////////////////////////////////////////////////////////
//
// The same of a whole train.
//
//////////////////////////////////////////////////////////////////////////
int32 GetTrainHolds(void)
{
	int32	iHolds;
	int32	iPart;

	iHolds = 0;
	for (iPart = 0; iPart < TRAIN_PARTS; iPart++)
	{
		iHolds += GetCarrierHolds(GetTrainKind(iPart));
	}
	return iHolds;
}


//////////////////////////////////////////////////////////////////////////
//
// How far open the doors are of one that has stood at a stop for so many ticks and will for so many more: 0 for shut, or up to CARRIER_DOOR_STAGES.
//
//////////////////////////////////////////////////////////////////////////
uint8 GetCarrierDoors(int32 iStood, int32 iStands)
{
	int32	iTicks;

	iTicks = Lesser(iStood, iStands);
	return (uint8)((iTicks <= DOORS_SHUT) ? 0 : ((iTicks <= DOORS_HALF) ? 1 : CARRIER_DOOR_STAGES));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int32 NumCarrierParts(CCityBehaviour* pcPeople, uint16 uiVehicle) { return ((uiVehicle >= pcPeople->GetParts()->pcTraffic->NumVehicles()) && (GetOwnedOf(pcPeople, uiVehicle) == BEHAVIOUR_NONE)) ? TRAIN_PARTS : 1; }


//////////////////////////////////////////////////////////////////////////
//
// Those that somebody in the city owns come after the trains.  Each keeps its number whether it's driven or parked.
//
//////////////////////////////////////////////////////////////////////////
uint16 GetOwnedNumber(CCityBehaviour* pcPeople, uint16 uiOwned)
{
	return (uint16)(pcPeople->GetParts()->pcTraffic->NumVehicles() + pcPeople->GetParts()->pcRoutes->GetRides()->NumTrains() + uiOwned);
}


//////////////////////////////////////////////////////////////////////////
//
// Which of the COwnedVehicles it is, or BEHAVIOUR_NONE if it's a bus, a train or what drives through the city.
//
//////////////////////////////////////////////////////////////////////////
uint16 GetOwnedOf(CCityBehaviour* pcPeople, uint16 uiVehicle)
{
	uint16	uiFirst;

	uiFirst = GetOwnedNumber(pcPeople, 0);
	return (uiVehicle >= uiFirst) ? (uint16)(uiVehicle - uiFirst) : (uint16)BEHAVIOUR_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// Where it's parked, or which of the traffic it is while it's driven.
//
//////////////////////////////////////////////////////////////////////////
static bool GetOwnedPart(CCityBehaviour* pcPeople, uint16 uiOwned, SCarrierPart* psDest)
{
	SOwnedVehicle*	psVehicle;
	SCityVehicle*	psDriven;
	uint16			uiTraffic;

	psVehicle = pcPeople->GetVehicles()->Get(uiOwned);
	uiTraffic = pcPeople->GetDrives()->GetTraffic(uiOwned);
	psDest->psCarrier = GetCarrier(psVehicle->uiKind);
	psDest->uiColour = psVehicle->uiColour;
	psDest->uiDoors = 0;
	psDest->bOutsider = false;
	if (uiTraffic != CITY_NONE)
	{
		psDriven = pcPeople->GetParts()->pcTraffic->GetVehicle(uiTraffic);
		psDest->sPlace = psDriven->sPlace;
		psDest->uiHeading = psDriven->uiHeading;
	}
	else
	{
		psDest->sPlace = pcPeople->GetVehicles()->GetMiddle(psVehicle);
		psDest->uiHeading = (uint8)(pcPeople->GetVehicles()->GetFacing(psVehicle) * VEHICLE_HEADINGS_A_SIDE);
	}
	return psDest->psCarrier != NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// False if nobody's ever seen in it, or it isn't in the city.  What it is of a train is known even then.
//
//////////////////////////////////////////////////////////////////////////
bool GetCarrierPart(CCityBehaviour* pcPeople, uint16 uiVehicle, int32 iPart, SCarrierPart* psDest)
{
	CCityTraffic*	pcTraffic;
	CCityRailway*	pcRailway;
	SCityVehicle*	psVehicle;
	size			uiTrain;

	if (GetOwnedOf(pcPeople, uiVehicle) != BEHAVIOUR_NONE)
	{
		return GetOwnedPart(pcPeople, GetOwnedOf(pcPeople, uiVehicle), psDest);
	}
	pcTraffic = pcPeople->GetParts()->pcTraffic;
	psDest->bOutsider = true;
	if (uiVehicle < pcTraffic->NumVehicles())
	{
		psVehicle = pcTraffic->GetVehicle(uiVehicle);
		psDest->psCarrier = GetCarrier(psVehicle->uiKind);
		psDest->sPlace = psVehicle->sPlace;
		psDest->uiHeading = psVehicle->uiHeading;
		psDest->uiColour = psVehicle->uiColour;
		psDest->uiDoors = (psVehicle->uiLane == CITY_NONE) ? 0 : GetCarrierDoors(psVehicle->iStood, psVehicle->iStands);
		return psDest->psCarrier != NULL;
	}
	pcRailway = pcPeople->GetParts()->pcRoutes->GetRides()->GetRailway();
	uiTrain = uiVehicle - pcTraffic->NumVehicles();
	psDest->psCarrier = GetCarrier(GetTrainKind(iPart));
	psDest->uiColour = 0;
	psDest->uiDoors = pcRailway->IsStopped(uiTrain) ? GetCarrierDoors(pcRailway->GetStood(uiTrain), pcRailway->GetTrain(uiTrain)->iWait) : 0;
	return pcRailway->GetPart(uiTrain, iPart, &psDest->sPlace, &psDest->uiHeading);
}


//////////////////////////////////////////////////////////////////////////
//
// Where somebody is so many ticks after they got in, on their way from the door to their place: in to the middle of the aisle, along it, and
// across.  False once they're there, or if it isn't walked in.
//
//////////////////////////////////////////////////////////////////////////
bool GetCarrierWalk(const SCarrier* psCarrier, uint8 uiPlace, int32 iTicks, SCarrierPlace* psDest, uint32* puiWalked)
{
	const SCarrierPlace*	psPlace;
	int32					aiFar[3];
	int32					iGone;
	int32					iPart;

	*puiWalked = 0;
	if (!psCarrier->bWalkedIn)
	{
		return false;
	}
	psPlace = &psCarrier->asPlaces[uiPlace];
	aiFar[0] = -psCarrier->iSide;
	aiFar[1] = psPlace->iAlong - psCarrier->iDoor;
	aiFar[2] = psPlace->iAcross;
	iGone = Greater(iTicks, 0) * IN_PACE;
	*puiWalked = (uint32)iGone;
	for (iPart = 0; (iPart < 3) && (iGone >= abs(aiFar[iPart])); iPart++)
	{
		iGone -= abs(aiFar[iPart]);
	}
	if (iPart == 3)
	{
		return false;
	}
	iGone = (aiFar[iPart] < 0) ? -iGone : iGone;
	psDest->iAlong = (int16)((iPart == 0) ? psCarrier->iDoor : ((iPart == 1) ? (psCarrier->iDoor + iGone) : psPlace->iAlong));
	psDest->iAcross = (int16)((iPart == 0) ? (psCarrier->iSide + iGone) : ((iPart == 1) ? 0 : iGone));
	psDest->iHigh = psCarrier->iFloor;
	psDest->uiTurn = (uint8)((iPart == 1) ? ((iGone < 0) ? CS_South : CS_North) : ((aiFar[iPart] < 0) ? CS_West : CS_East));
	psDest->uiPose = PO_Walking;
	psDest->bDriver = false;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Where in the city it is, in one that's at sVehicle.
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec3 GetCarrierPlace(const SCarrierPlace* psPlace, SInt32Vec3 sVehicle, uint8 uiHeading)
{
	SInt32Vec2	sForward;

	sForward = GetMoverForward(uiHeading);
	sVehicle.x += (psPlace->iAlong * sForward.x - psPlace->iAcross * sForward.y) / MOVER_FORWARD_ONE;
	sVehicle.y += (psPlace->iAlong * sForward.y + psPlace->iAcross * sForward.x) / MOVER_FORWARD_ONE;
	sVehicle.z += psPlace->iHigh;
	return sVehicle;
}


//////////////////////////////////////////////////////////////////////////
//
// The nearest of the four sides to a heading, and to the way that whoever's in a place faces.
//
//////////////////////////////////////////////////////////////////////////
uint8 GetHeadingSide(uint8 uiHeading) { return (uint8)((uiHeading + VEHICLE_HEADINGS_A_SIDE / 2) / VEHICLE_HEADINGS_A_SIDE % CS_Max); }
uint8 GetCarrierFacing(const SCarrierPlace* psPlace, uint8 uiHeading)
{
	return (uint8)((GetHeadingSide(uiHeading) + psPlace->uiTurn) % CS_Max);
}


//////////////////////////////////////////////////////////////////////////
//
// How much further to the right than that they really face, of VEHICLE_HEADINGS: -1, 0 or 1.
//
//////////////////////////////////////////////////////////////////////////
int8 GetCarrierTwist(uint8 uiHeading)
{
	return (int8)((uiHeading + VEHICLE_HEADINGS_A_SIDE / 2) % VEHICLE_HEADINGS_A_SIDE - VEHICLE_HEADINGS_A_SIDE / 2);
}


//////////////////////////////////////////////////////////////////////////
//
// What they're riding in, or whoever they're beside is, numbered as SCarried has it.  CITY_NONE if it's nothing.
//
//////////////////////////////////////////////////////////////////////////
uint16 GetVehicleOf(CCityBehaviour* pcPeople, uint16 uiWho)
{
	SCityWalker*	psWalker;

	psWalker = pcPeople->GetWalkers()->Get(uiWho);
	if (pcPeople->GetWalkers()->GetCompany()->IsBeside(uiWho))
	{
		psWalker = pcPeople->GetWalkers()->Get(psWalker->uiBeside);
	}
	if (pcPeople->GetParts()->pcTraffic == NULL)
	{
		return CITY_NONE;
	}
	if (psWalker->uiLeg == WK_Driving)
	{
		return GetOwnedNumber(pcPeople, psWalker->GetLeg()->uiLine);
	}
	return (psWalker->uiLeg == WK_Riding) ? psWalker->uiRide : (uint16)CITY_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCarried::Init(void)
{
	masCarried.Init();
	mauiWho.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCarried::Kill(void)
{
	mauiWho.Kill();
	masCarried.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CCarried::Write(CFileWriter* pcFile)
{
	ReturnOnFalse(WriteItems(pcFile, &masCarried));
	return WriteItems(pcFile, &mauiWho);
}
bool CCarried::Read(CFileReader* pcFile)
{
	ReturnOnFalse(ReadAllItems(pcFile, &masCarried));
	return ReadItems(pcFile, &mauiWho, masCarried.NumElements());
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCarried::Make(size uiPeople)
{
	SCarried	sCarried;
	size		ui;

	sCarried.uiVehicle = CITY_NONE;
	sCarried.uiPart = 0;
	sCarried.uiPlace = CARRIER_PLACE_NONE;
	sCarried.iSince = IN_LONG_AGO;
	mauiWho.ReInit();
	masCarried.ReInit();
	for (ui = 0; ui < uiPeople; ui++)
	{
		masCarried.Add(&sCarried);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Those who have got out leave their places, and whoever has got in since the last time takes one.  Everywhere, not only where it's
// watched, so that nobody has moved when the vehicle they're in comes into sight.
//
//////////////////////////////////////////////////////////////////////////
void CCarried::Find(CCityBehaviour* pcPeople)
{
	CCityWalkers*	pcWalkers;
	SCarried*		psCarried;
	SCarried		sCarried;
	SCarrierPart	sPart;
	uint16			uiVehicle;
	uint16			uiOwned;
	uint16			uiWho;
	bool			bGettingOn;
	size			ui;

	pcWalkers = pcPeople->GetWalkers();
	for (ui = mauiWho.NumElements(); ui > 0; ui--)
	{
		psCarried = Get(GetWho(ui - 1));
		if (GetVehicleOf(pcPeople, GetWho(ui - 1)) != psCarried->uiVehicle)
		{
			psCarried->uiVehicle = CITY_NONE;
			psCarried->uiPlace = CARRIER_PLACE_NONE;
			mauiWho.RemoveAt(ui - 1);
		}
	}
	for (ui = 0; ui < pcWalkers->NumWalking(); ui++)
	{
		uiWho = pcWalkers->GetWalking(ui);
		uiVehicle = GetVehicleOf(pcPeople, uiWho);
		if ((uiVehicle == CITY_NONE) || (Get(uiWho)->uiVehicle != CITY_NONE) || (pcPeople->GetCreature(uiWho)->uiAge == CAG_Baby))
		{
			continue;	//A baby's on somebody's lap.
		}
		GetCarrierPart(pcPeople, uiVehicle, 0, &sPart);
		bGettingOn = sPart.uiDoors != 0;
		sCarried.uiVehicle = uiVehicle;
		sCarried.uiPart = 0;
		sCarried.uiPlace = CARRIER_PLACE_NONE;
		sCarried.iSince = bGettingOn ? (int32)pcPeople->GetTicks() : IN_LONG_AGO;
		uiOwned = GetOwnedOf(pcPeople, uiVehicle);
		if ((uiOwned != BEHAVIOUR_NONE) ? (pcPeople->GetDrives()->GetDriver(uiOwned) == uiWho) : (pcWalkers->GetRiding()->GetWheel(uiWho) == uiVehicle))
		{
			GiveDrivers(sPart.psCarrier, &sCarried);
		}
		else if (uiOwned != BEHAVIOUR_NONE)
		{
			//Beside the driver first, but in the back of a taxi.  Whoever there's no seat for is in the back of a van, out of sight.
			sCarried.uiPlace = FindFreeIn(sPart.psCarrier, uiVehicle, 0, pcPeople->GetVehicles()->IsTaxi(pcPeople->GetVehicles()->Get(uiOwned)) ? 2 : 1);
		}
		else
		{
			FindFree(pcPeople, uiVehicle, uiWho, bGettingOn, &sCarried);
		}
		if (sCarried.uiPlace != CARRIER_PLACE_NONE)
		{
			*Get(uiWho) = sCarried;
			mauiWho.Add(&uiWho);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// In the length that they got on at, or as near to it as there's room.  Whoever has been in it for a while may be anywhere.
//
//////////////////////////////////////////////////////////////////////////
bool CCarried::FindFree(CCityBehaviour* pcPeople, uint16 uiVehicle, uint16 uiWho, bool bGettingOn, SCarried* psDest)
{
	SCarrierPart	sPart;
	SInt32Vec3		sFrom;
	int32			iParts;
	int32			iPart;
	int32			iFirst;
	int32			iTried;
	int32			iFar;
	int32			iBest;

	iParts = NumCarrierParts(pcPeople, uiVehicle);
	iFirst = (int32)(HashMix32(uiWho + 1u) % (uint32)iParts);
	if (bGettingOn && (iParts > 1))
	{
		sFrom = pcPeople->GetWalkers()->Get(pcPeople->GetWalkers()->GetCompany()->IsBeside(uiWho) ? pcPeople->GetWalkers()->Get(uiWho)->uiBeside : uiWho)->sPlace;
		iBest = INT32_MAX;
		for (iPart = 0; iPart < iParts; iPart++)
		{
			iFar = GetCarrierPart(pcPeople, uiVehicle, iPart, &sPart) ? (abs(sPart.sPlace.x - sFrom.x) + abs(sPart.sPlace.y - sFrom.y)) : INT32_MAX;
			if (iFar < iBest)
			{
				iBest = iFar;
				iFirst = iPart;
			}
		}
	}
	for (iTried = 0; iTried < 2 * iParts; iTried++)
	{
		iPart = iFirst + ((iTried % 2 == 0) ? iTried / 2 : -(iTried + 1) / 2);
		if ((iPart < 0) || (iPart >= iParts))
		{
			continue;
		}
		GetCarrierPart(pcPeople, uiVehicle, iPart, &sPart);
		psDest->uiPart = (uint8)iPart;
		psDest->uiPlace = (sPart.psCarrier == NULL) ? (uint8)CARRIER_PLACE_NONE : FindFreeIn(sPart.psCarrier, uiVehicle, iPart, HashMix32(uiWho));
		if (psDest->uiPlace != CARRIER_PLACE_NONE)
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// The first from uiFirst on, which is another for each in a bus, or they'd all sit at one end of it.  They sit if there's a seat, and stand if
// there isn't.
//
//////////////////////////////////////////////////////////////////////////
uint8 CCarried::FindFreeIn(const SCarrier* psCarrier, uint16 uiVehicle, int32 iPart, uint32 uiFirst)
{
	SCarried*	psCarried;
	uint32		uiTaken;
	uint8		uiPlace;
	uint8		uiStanding;
	uint8		uiTried;
	size		ui;

	uiTaken = 0;	//A bit for each.
	for (ui = 0; ui < mauiWho.NumElements(); ui++)
	{
		psCarried = Get(GetWho(ui));
		uiTaken |= ((psCarried->uiVehicle == uiVehicle) && (psCarried->uiPart == iPart)) ? (1u << psCarried->uiPlace) : 0;
	}
	uiStanding = CARRIER_PLACE_NONE;
	for (uiTried = 0; uiTried < psCarrier->uiPlaces; uiTried++)
	{
		uiPlace = (uint8)((uiFirst % psCarrier->uiPlaces + uiTried) % psCarrier->uiPlaces);
		if (psCarrier->asPlaces[uiPlace].bDriver || ((uiTaken & (1u << uiPlace)) != 0))
		{
			continue;
		}
		if (IsSeat(&psCarrier->asPlaces[uiPlace]))
		{
			return uiPlace;
		}
		uiStanding = (uiStanding == CARRIER_PLACE_NONE) ? uiPlace : uiStanding;
	}
	return uiStanding;
}


//////////////////////////////////////////////////////////////////////////
//
// The place that whoever's at its wheel has.
//
//////////////////////////////////////////////////////////////////////////
void CCarried::GiveDrivers(const SCarrier* psCarrier, SCarried* psDest)
{
	uint8	uiPlace;

	for (uiPlace = 0; uiPlace < psCarrier->uiPlaces; uiPlace++)
	{
		if (psCarrier->asPlaces[uiPlace].bDriver)
		{
			psDest->uiPlace = uiPlace;
			return;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Who's at the wheel in that length, or BEHAVIOUR_NONE if it's nobody who lives in the city.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCarried::FindDriver(const SCarrier* psCarrier, uint16 uiVehicle, int32 iPart)
{
	SCarried*	psCarried;
	size		ui;

	for (ui = 0; ui < mauiWho.NumElements(); ui++)
	{
		psCarried = Get(GetWho(ui));
		if ((psCarried->uiVehicle == uiVehicle) && (psCarried->uiPart == iPart) && psCarrier->asPlaces[psCarried->uiPlace].bDriver)
		{
			return GetWho(ui);
		}
	}
	return BEHAVIOUR_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CCarried::NumCarried(void) const { return mauiWho.NumElements(); }
uint16 CCarried::GetWho(size ui) { return *mauiWho.Get(ui); }
SCarried* CCarried::Get(uint16 uiWho) { return masCarried.Get(uiWho); }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static uint32 GetOutsider(uint32 uiSeed, uint16 uiVehicle) { return HashMix32(uiSeed * OUTSIDER_SEED + uiVehicle); }
static bool IsOutsiderWoman(uint32 uiPerson) { return (HashMix32(uiPerson) & 1) != 0; }


//////////////////////////////////////////////////////////////////////////
//
// Dressed for work.
//
//////////////////////////////////////////////////////////////////////////
void MakeOutsiderWear(SPersonWear* psDest, uint32 uiSeed, uint16 uiVehicle)
{
	uint32	uiPerson;

	uiPerson = GetOutsider(uiSeed, uiVehicle);
	MakePersonWear(psDest, uiPerson, AG_Grown, IsOutsiderWoman(uiPerson));
	DressPerson(psDest, uiPerson, AG_Grown, PDR_Work);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void AppendOutsiderName(CChars* pszDest, uint32 uiSeed, uint16 uiVehicle)
{
	uint32	uiPerson;

	uiPerson = GetOutsider(uiSeed, uiVehicle);
	pszDest->Append(GetGivenName(HashMix32(uiPerson + 1), (uint8)(IsOutsiderWoman(uiPerson) ? PB_Woman : PB_Man)))->Append(" ");
	AppendFamilyName(pszDest, HashMix32(uiPerson + 2));
}
