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
#include <math.h>
#include <stdlib.h>
#include "CityAir.h"
#include "CitySimulation.h"
#include "CityNumbers.h"
#include "CityUnits.h"


#define AIR_STEPS_AT_ONCE	4		//Of the street's.  If it's further behind than that the rest are left out.
#define AIR_STREET_HIGH		3.0f	//How high what's stirred in the street is all there, in metres, and
#define AIR_WIND_LOW		6.0f	//from how high there's none of it.
#define AIR_ON_THE_ROAD		6		//Fine cells that something may be over the ground there and still be on it.


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void RunCityAir(void* pvAir) { ((CCityAir*)pvAir)->Work(); }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCityAir::Init(CCityGrid* pcGrid, bool bThreaded)
{
	mpcGrid = pcGrid;
	mcWind.Init(pcGrid);
	msWeather = mcWind.GetWeather();
	mcStreet.Init(pcGrid, &mcWind);
	mcCalm.Init(pcGrid, &mcWind);
	mbCalm = false;
	miStep = 0;
	mbStepped = false;
	mbWindStepped = false;
	miSteps = 0;
	mbWindStep = false;
	msMiddle.Init(0, 0);
	masPushers.Init();

	mbThreaded = bThreaded;
	mbWork = false;
	mbStop = false;
	mcMutex.Init();
	mcChanged.Init();
	if (mbThreaded)
	{
		mcThread.Init();
		mcThread.Start(RunCityAir, this);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCityAir::Kill(void)
{
	if (mbThreaded)
	{
		mcMutex.Lock();
		mbStop = true;
		mcChanged.WakeAll();
		mcMutex.Unlock();
		mcThread.Join();
		mcThread.Kill();
	}
	mcChanged.Kill();
	mcMutex.Kill();
	masPushers.Kill();
	mcCalm.Kill();
	mcStreet.Kill();
	mcWind.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The air as it is then, for whoever looks at the game cell sMiddle.  The street's is what was worked out since the last time, and
// the next is begun.
//
//////////////////////////////////////////////////////////////////////////
void CCityAir::MoveTo(int64 iMilliseconds, SInt32Vec2 sMiddle, CCityTraffic* pcTraffic)
{
	int64	iStep;
	int32	iDue;

	iStep = iMilliseconds / STREET_AIR_STEP + 1;
	if (mbStepped && (iStep <= miStep))
	{
		return;
	}

	Wait();
	mcWind.SetWeather(msWeather);
	if (mbStepped)
	{
		mcStreet.Keep();
		if (mbCalm)
		{
			mcCalm.Keep();
		}
	}
	for (iDue = mcWind.GetDue(iMilliseconds); iDue > 0; iDue--)
	{
		if (!mbWindStepped)
		{
			mcWind.Step();
		}
		mcWind.Keep();
		mbWindStepped = false;
	}

	miSteps = (mbStepped && (iStep - miStep < AIR_STEPS_AT_ONCE)) ? (int32)(iStep - miStep) : (mbStepped ? AIR_STEPS_AT_ONCE : 1);
	miStep = iStep;
	mbStepped = true;
	mbWindStep = !mbWindStepped;
	mbWindStepped = true;
	msMiddle = sMiddle;
	FindPushers(pcTraffic);
	Start();
}


//////////////////////////////////////////////////////////////////////////
//
// The vehicles on the ground that are near enough.  They go as fast as they'd go at the city's usual speed, however fast it's run.
//
//////////////////////////////////////////////////////////////////////////
void CCityAir::FindPushers(CCityTraffic* pcTraffic)
{
	const SVehicleKind*	psKind;
	SCityVehicle*		psVehicle;
	SAirPusher			sPusher;
	SInt32Vec2			sCell;
	float32				fSpeed;
	float32				fHeading;
	size				ui;

	masPushers.ReInit();
	for (ui = 0; (pcTraffic != NULL) && (ui < pcTraffic->NumVehicles()); ui++)
	{
		psVehicle = pcTraffic->GetVehicle(ui);
		sCell.Init(psVehicle->sPlace.x / TRAFFIC_CELL, psVehicle->sPlace.y / TRAFFIC_CELL);
		if (!pcTraffic->IsAbout(psVehicle) || (abs(sCell.x - msMiddle.x) > STREET_AIR_CELLS) || (abs(sCell.y - msMiddle.y) > STREET_AIR_CELLS) ||
			(abs(psVehicle->sPlace.z / WALK_UNITS - mpcGrid->GetGroundHeight(sCell.x, sCell.y)) > AIR_ON_THE_ROAD))
		{
			continue;
		}
		psKind = &gasVehicleKinds[psVehicle->uiKind];
		fSpeed = (float32)psVehicle->iSpeed * SIMULATION_TICKS_IN_SECOND / WALK_UNITS * FINE_CELL_METRES;
		sPusher.sPlace.Init((float32)psVehicle->sPlace.x / TRAFFIC_CELL, (float32)psVehicle->sPlace.y / TRAFFIC_CELL);
		fHeading = (float32)psVehicle->uiHeading * ONCE_ROUND / VEHICLE_HEADINGS;
		sPusher.sAhead.Init(sinf(fHeading), -cosf(fHeading));
		sPusher.sHalf.Init((float32)psKind->iLong * 0.5f / PATTERN_SIZE, (float32)psKind->iWide * 0.5f / PATTERN_SIZE);
		sPusher.sSpeed.Init(sPusher.sAhead.x * fSpeed, sPusher.sAhead.y * fSpeed);
		masPushers.Add(&sPusher);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What the thread does.  It reads what the wind has kept, and nobody changes that before Wait.
//
//////////////////////////////////////////////////////////////////////////
void CCityAir::DoSteps(void)
{
	SAirPusher*	psPusher;
	float32		fCells;		//As many as something at a metre a second goes in a step.
	size		ui;
	int32		i;

	fCells = STREET_AIR_STEP / 1000.0f / CELL_METRES;
	for (i = miSteps - 1; i >= 0; i--)
	{
		mcStreet.Step(msMiddle, &masPushers, (miStep - i) * STREET_AIR_STEP);
		if (mbCalm)
		{
			mcCalm.Step(msMiddle, NULL, (miStep - i) * STREET_AIR_STEP);
		}
		for (ui = 0; ui < masPushers.NumElements(); ui++)
		{
			psPusher = masPushers.Get(ui);
			psPusher->sPlace.x += psPusher->sSpeed.x * fCells;
			psPusher->sPlace.y += psPusher->sSpeed.y * fCells;
		}
	}
	if (mbWindStep)
	{
		mcWind.Step();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCityAir::Start(void)
{
	if (!mbThreaded)
	{
		DoSteps();
		return;
	}
	mcMutex.Lock();
	mbWork = true;
	mcChanged.WakeAll();
	mcMutex.Unlock();
}


//////////////////////////////////////////////////////////////////////////
//
// Until the thread has done what it was asked for.
//
//////////////////////////////////////////////////////////////////////////
void CCityAir::Wait(void)
{
	mcMutex.Lock();
	while (mbWork)
	{
		mcChanged.Wait(&mcMutex);
	}
	mcMutex.Unlock();
}


//////////////////////////////////////////////////////////////////////////
//
// The thread's, until Kill.
//
//////////////////////////////////////////////////////////////////////////
void CCityAir::Work(void)
{
	mcMutex.Lock();
	while (!mbStop)
	{
		if (!mbWork)
		{
			mcChanged.Wait(&mcMutex);
			continue;
		}
		mcMutex.Unlock();
		DoSteps();
		mcMutex.Lock();
		mbWork = false;
		mcChanged.WakeAll();
	}
	mcMutex.Unlock();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CCityWind* CCityAir::GetCityWind(void) { return &mcWind; }
void CCityAir::SetWeather(SWindNow sNow) { msWeather = sNow; }
SFloat32Vec2 CCityAir::GetAir(SInt32Vec3 sPlace, int64 iMilliseconds) { return GetOver(&mcStreet, sPlace, iMilliseconds); }
SFloat32Vec2 CCityAir::GetCalm(SInt32Vec3 sPlace, int64 iMilliseconds) { return GetOver(&mcCalm, sPlace, iMilliseconds); }
CStreetAir* CCityAir::GetStreetAir(void) { return &mcStreet; }
void CCityAir::WantCalm(void)
{
	Wait();
	mbCalm = true;
}
SFloat32Vec2 CCityAir::GetWind(SInt32Vec3 sPlace, int64 iMilliseconds) { return mcWind.GetWind(sPlace, iMilliseconds); }


//////////////////////////////////////////////////////////////////////////
//
// The street's air near the ground, where there is any, and the wind above that.  Along x and y, in metres a second.
//
//////////////////////////////////////////////////////////////////////////
SFloat32Vec2 CCityAir::GetOver(CStreetAir* pcStreet, SInt32Vec3 sPlace, int64 iMilliseconds)
{
	SFloat32Vec2	sAir;
	SFloat32Vec2	sWind;
	float32			fHigh;
	float32			fPart;
	int32			x;
	int32			y;

	sWind = mcWind.GetWind(sPlace, iMilliseconds);
	x = sPlace.x / PATTERN_SIZE;
	y = sPlace.y / PATTERN_SIZE;
	if (!pcStreet->IsIn((float32)sPlace.x / PATTERN_SIZE, (float32)sPlace.y / PATTERN_SIZE) || !mpcGrid->IsInside(x, y) || !mcWind.IsStreet(x, y))
	{
		return sWind;
	}
	fHigh = (float32)(sPlace.z - mpcGrid->GetGroundHeight(x, y)) * FINE_CELL_METRES;
	fPart = fminf(fmaxf((AIR_WIND_LOW - fHigh) / (AIR_WIND_LOW - AIR_STREET_HIGH), 0.0f), 1.0f);
	sAir = pcStreet->GetAir((float32)sPlace.x / PATTERN_SIZE, (float32)sPlace.y / PATTERN_SIZE);
	return SFloat32Vec2(sWind.x + (sAir.x - sWind.x) * fPart, sWind.y + (sAir.y - sWind.y) * fPart);
}

