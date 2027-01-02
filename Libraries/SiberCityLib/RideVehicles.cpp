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
#include "Carriers.h"
#include "CityRides.h"
#include "RideVehicles.h"
#include "SavedItems.h"


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CRideVehicles::Init(CCityRides* pcRides)
{
	mpcRides = pcRides;
	mauiAboard.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CRideVehicles::Kill(void)
{
	mauiAboard.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CRideVehicles::Write(CFileWriter* pcFile) { return WriteFew(pcFile, &mauiAboard); }
bool CRideVehicles::Read(CFileReader* pcFile) { return ReadFew(pcFile, &mauiAboard); }


//////////////////////////////////////////////////////////////////////////
//
// The train that comes into the city by a line in this tick, or CITY_NONE.
//
//////////////////////////////////////////////////////////////////////////
uint16 CRideVehicles::FindComingIn(uint16 uiLine)
{
	size	ui;

	for (ui = 0; ui < mpcRides->GetRailway()->NumTrains(); ui++)
	{
		if (mpcRides->GetRailway()->IsComingIn(ui) && (mpcRides->GetFirstTrainLine() + mpcRides->GetRailway()->GetWay(mpcRides->GetRailway()->GetTrain(ui)) == uiLine))
		{
			return (uint16)(mpcRides->GetTraffic()->NumVehicles() + ui);
		}
	}
	return CITY_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether it's a train that has left it.
//
//////////////////////////////////////////////////////////////////////////
bool CRideVehicles::IsOutOfCity(uint16 uiVehicle) { return IsTrainVehicle(uiVehicle) && !mpcRides->GetRailway()->GetTrain(GetTrainOf(uiVehicle))->bRunning; }


//////////////////////////////////////////////////////////////////////////
//
// Which of its line's calls it's standing at or is on its way to.
//
//////////////////////////////////////////////////////////////////////////
uint16 CRideVehicles::GetCallNow(uint16 uiVehicle) { return IsTrainVehicle(uiVehicle) ? mpcRides->GetRailway()->GetTrain(GetTrainOf(uiVehicle))->uiStation : mpcRides->GetTraffic()->GetVehicle(uiVehicle)->uiCall; }


//////////////////////////////////////////////////////////////////////////
//
// The trains come after the traffic's vehicles.
//
//////////////////////////////////////////////////////////////////////////
bool CRideVehicles::IsTrainVehicle(uint16 uiVehicle) { return uiVehicle >= mpcRides->GetTraffic()->NumVehicles(); }
size CRideVehicles::GetTrainOf(uint16 uiVehicle) { return uiVehicle - mpcRides->GetTraffic()->NumVehicles(); }
bool CRideVehicles::IsInService(uint16 uiVehicle) { return IsTrainVehicle(uiVehicle) || (mpcRides->GetTraffic()->GetVehicle(uiVehicle)->uiService == SV_Running); }
uint8 CRideVehicles::GetHolds(uint16 uiVehicle) { return (uint8)(IsTrainVehicle(uiVehicle) ? GetTrainHolds() : GetCarrierHolds(VK_Bus)); }


//////////////////////////////////////////////////////////////////////////
//
// What can be got on or off there now, CITY_NONE if there's nothing.
//
//////////////////////////////////////////////////////////////////////////
uint16 CRideVehicles::FindStanding(uint16 uiLine, uint16 uiCall)
{
	size	uiTrain;

	if (!mpcRides->IsTrain(uiLine))
	{
		return mpcRides->GetTraffic()->GetBuses()->FindAt(uiLine, uiCall);
	}
	uiTrain = mpcRides->GetRailway()->FindStopped(uiLine - mpcRides->GetFirstTrainLine(), uiCall);
	return (uiTrain < mpcRides->GetRailway()->NumTrains()) ? (uint16)(mpcRides->GetTraffic()->NumVehicles() + uiTrain) : (uint16)CITY_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CRideVehicles::IsStanding(uint16 uiVehicle)
{
	return IsTrainVehicle(uiVehicle) ? mpcRides->GetRailway()->IsStopped(GetTrainOf(uiVehicle)) : (mpcRides->GetTraffic()->GetVehicle(uiVehicle)->iStands > 0);
}


//////////////////////////////////////////////////////////////////////////
//
// For someone who's getting on.  Trains don't wait.
//
//////////////////////////////////////////////////////////////////////////
void CRideVehicles::Hold(uint16 uiVehicle)
{
	if (!IsTrainVehicle(uiVehicle))
	{
		mpcRides->GetTraffic()->GetBuses()->Hold(uiVehicle);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// One that has left the first of two of a line's calls and hasn't left the second, with room in it for so many.
//
//////////////////////////////////////////////////////////////////////////
uint16 CRideVehicles::FindBetween(uint16 uiLine, uint16 uiCall, uint16 uiCallTo, uint8 uiPeople)
{
	size	uiEnd;
	size	ui;

	ui = mpcRides->IsTrain(uiLine) ? mpcRides->GetTraffic()->NumVehicles() : 0;
	uiEnd = mpcRides->IsTrain(uiLine) ? mauiAboard.NumElements() : mpcRides->GetTraffic()->NumVehicles();
	for (; ui < uiEnd; ui++)
	{
		if (IsBetween((uint16)ui, uiLine, uiCall, uiCallTo) && IsInService((uint16)ui) && (*mauiAboard.Get(ui) + uiPeople <= GetHolds((uint16)ui)))
		{
			return (uint16)ui;
		}
	}
	return CITY_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CRideVehicles::IsBetween(uint16 uiVehicle, uint16 uiLine, uint16 uiCall, uint16 uiCallTo)
{
	SCityVehicle*	psVehicle;
	SCityTrain*		psTrain;

	if (mpcRides->IsTrain(uiLine))
	{
		psTrain = mpcRides->GetRailway()->GetTrain(GetTrainOf(uiVehicle));
		return psTrain->bRunning && (mpcRides->GetRailway()->GetWay(psTrain) == uiLine - mpcRides->GetFirstTrainLine()) && (psTrain->uiStation > uiCall) && (psTrain->uiStation <= uiCallTo);
	}
	psVehicle = mpcRides->GetTraffic()->GetVehicle(uiVehicle);
	return (psVehicle->uiLine == uiLine) && (psVehicle->uiLane != CITY_NONE) && (psVehicle->uiCall > uiCall) && (psVehicle->uiCall <= uiCallTo);
}


//////////////////////////////////////////////////////////////////////////
//
// By the one it stands at or was at last, and never before the call that it was got on at.  By the line's last one if it has carried them
// past that: a bus goes out of the city from there, and comes back as another line's.
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec2 CRideVehicles::GetLastStop(uint16 uiLine, uint16 uiVehicle, uint16 uiCall)
{
	int32	iLast;
	int32	iCall;

	iLast = mpcRides->NumCalls(uiLine) - 1;
	iCall = GetCallNow(uiVehicle);
	iCall -= IsStanding(uiVehicle) ? 0 : 1;
	if (!mpcRides->IsTrain(uiLine) && (mpcRides->GetTraffic()->GetVehicle(uiVehicle)->uiLine != uiLine))
	{
		iCall = iLast;
	}
	return mpcRides->GetStops()->Get(mpcRides->FindStop(uiLine, (uint16)Lesser(Greater(iCall, uiCall), iLast)))->asFeet[0];
}


//////////////////////////////////////////////////////////////////////////
//
// Somebody and whoever's at their side.  False if there's no room for all of them, or it takes nobody.
//
//////////////////////////////////////////////////////////////////////////
bool CRideVehicles::GetOn(uint16 uiVehicle, uint8 uiPeople)
{
	if (!IsInService(uiVehicle) || (*mauiAboard.Get(uiVehicle) + uiPeople > GetHolds(uiVehicle)))
	{
		return false;
	}
	*mauiAboard.Get(uiVehicle) = (uint8)(*mauiAboard.Get(uiVehicle) + uiPeople);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CRideVehicles::GetOff(uint16 uiVehicle, uint8 uiPeople) { *mauiAboard.Get(uiVehicle) = (uint8)(*mauiAboard.Get(uiVehicle) - uiPeople); }
int32 CRideVehicles::NumAboard(uint16 uiVehicle) { return *mauiAboard.Get(uiVehicle); }


//////////////////////////////////////////////////////////////////////////
//
// Nobody's aboard any of them.
//
//////////////////////////////////////////////////////////////////////////
void CRideVehicles::Make(size uiVehicles)
{
	size	ui;
	uint8	uiNone;

	uiNone = 0;
	for (ui = 0; ui < uiVehicles; ui++)
	{
		mauiAboard.Add(&uiNone);
	}
}

