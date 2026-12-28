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
#include "BaseLib/HashOf.h"
#include "CityBehaviour.h"
#include "CityTraffic.h"
#include "MoverOrder.h"
#include "PeopleNames.h"
#include "TableRows.h"
#include "Carriers.h"


#define SEAT_HIGH		(WALK_UNITS * 17 / 10)	//Whoever sits by a window has their face at it.
#define CELLS(F)		((int16)((F) * WALK_UNITS))
#define OUTSIDER_SEED	7919					//So that they aren't somebody who lives there.


//One each side of the aisle, by the windows and clear of the two doors on its left, and three across its back.
static const SCarrierPlace	gasBusPlaces[] =
{
	//Along.		Across.			High.		Turn.		Pose.				Driver.
	{CELLS(9.4),	CELLS(2.0),		SEAT_HIGH,	CS_North,	PO_SittingForward,	true},
	{CELLS(6.4),	CELLS(2.5),		SEAT_HIGH,	CS_North,	PO_Sitting,			false},
	{CELLS(3.4),	CELLS(2.5),		SEAT_HIGH,	CS_North,	PO_Sitting,			false},
	{CELLS(0.4),	CELLS(2.5),		SEAT_HIGH,	CS_North,	PO_Sitting,			false},
	{CELLS(-2.6),	CELLS(2.5),		SEAT_HIGH,	CS_North,	PO_Sitting,			false},
	{CELLS(-5.6),	CELLS(2.5),		SEAT_HIGH,	CS_North,	PO_Sitting,			false},
	{CELLS(8.0),	CELLS(-2.5),	SEAT_HIGH,	CS_North,	PO_Sitting,			false},
	{CELLS(2.2),	CELLS(-2.5),	SEAT_HIGH,	CS_North,	PO_Sitting,			false},
	{CELLS(-0.8),	CELLS(-2.5),	SEAT_HIGH,	CS_North,	PO_Sitting,			false},
	{CELLS(-6.4),	CELLS(-2.5),	SEAT_HIGH,	CS_North,	PO_Sitting,			false},
	{CELLS(-9.8),	CELLS(2.5),		SEAT_HIGH,	CS_North,	PO_Sitting,			false},
	{CELLS(-9.8),	CELLS(0.0),		SEAT_HIGH,	CS_North,	PO_Sitting,			false},
	{CELLS(-9.8),	CELLS(-2.5),	SEAT_HIGH,	CS_North,	PO_Sitting,			false},
};


static const SCarrier	gasCarriers[] =
{
	{VK_Bus,	gasBusPlaces,	NUM_ROWS(gasBusPlaces)},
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
// The nearest of the four sides, as people are painted facing no other way.
//
//////////////////////////////////////////////////////////////////////////
uint8 GetCarrierFacing(const SCarrierPlace* psPlace, uint8 uiHeading)
{
	return (uint8)(((uiHeading + VEHICLE_HEADINGS_A_SIDE / 2) / VEHICLE_HEADINGS_A_SIDE + psPlace->uiTurn) % CS_Max);
}


//////////////////////////////////////////////////////////////////////////
//
// Which of the traffic's vehicles they're riding in, or whoever they're beside is.  CITY_NONE if it's none, or a train.
//
//////////////////////////////////////////////////////////////////////////
uint16 GetVehicleOf(CCityBehaviour* pcPeople, uint16 uiWho)
{
	CCityTraffic*	pcTraffic;
	SCityWalker*	psWalker;

	pcTraffic = pcPeople->GetParts()->pcTraffic;
	psWalker = pcPeople->GetWalkers()->Get(uiWho);
	if (pcPeople->GetWalkers()->IsBeside(uiWho))
	{
		psWalker = pcPeople->GetWalkers()->Get(psWalker->uiBeside);
	}
	return ((pcTraffic != NULL) && (psWalker->uiLeg == WK_Riding) && (psWalker->uiRide < pcTraffic->NumVehicles())) ? psWalker->uiRide : (uint16)CITY_NONE;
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
//////////////////////////////////////////////////////////////////////////
void CCarried::Make(size uiPeople)
{
	SCarried	sCarried;
	size		ui;

	sCarried.uiVehicle = CITY_NONE;
	sCarried.uiPlace = CARRIER_PLACE_NONE;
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
	const SCarrier*	psCarrier;
	SCarried*		psCarried;
	uint16			uiVehicle;
	uint16			uiWho;
	uint8			uiPlace;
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
		psCarrier = GetCarrier(pcPeople->GetParts()->pcTraffic->GetVehicle(uiVehicle)->uiKind);
		uiPlace = (psCarrier != NULL) ? FindFree(psCarrier, uiVehicle, uiWho) : (uint8)CARRIER_PLACE_NONE;
		if (uiPlace != CARRIER_PLACE_NONE)
		{
			Get(uiWho)->uiVehicle = uiVehicle;
			Get(uiWho)->uiPlace = uiPlace;
			mauiWho.Add(&uiWho);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Each looks from another place on, or they'd all sit at one end of it.
//
//////////////////////////////////////////////////////////////////////////
uint8 CCarried::FindFree(const SCarrier* psCarrier, uint16 uiVehicle, uint16 uiWho)
{
	uint32	uiTaken;
	uint8	uiPlace;
	uint8	uiTried;
	size	ui;

	uiTaken = 0;	//A bit for each.
	for (ui = 0; ui < mauiWho.NumElements(); ui++)
	{
		uiTaken |= (Get(GetWho(ui))->uiVehicle == uiVehicle) ? (1u << Get(GetWho(ui))->uiPlace) : 0;
	}
	for (uiTried = 0; uiTried < psCarrier->uiPlaces; uiTried++)
	{
		uiPlace = (uint8)((HashMix32(uiWho) % psCarrier->uiPlaces + uiTried) % psCarrier->uiPlaces);
		if (!psCarrier->asPlaces[uiPlace].bDriver && ((uiTaken & (1u << uiPlace)) == 0))
		{
			return uiPlace;
		}
	}
	return CARRIER_PLACE_NONE;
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


//////////////////////////////////////////////////////////////////////////
//
// Dressed for work.
//
//////////////////////////////////////////////////////////////////////////
void MakeOutsiderWear(SPersonWear* psDest, uint32 uiSeed, uint16 uiVehicle)
{
	uint32	uiPerson;

	uiPerson = GetOutsider(uiSeed, uiVehicle);
	MakePersonWear(psDest, uiPerson, AG_Grown, (HashMix32(uiPerson) & 1) != 0);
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
	pszDest->Append(GetGivenName(HashMix32(uiPerson + 1)))->Append(" ")->Append(GetFamilyName(HashMix32(uiPerson + 2)));
}
