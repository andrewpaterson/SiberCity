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
#include <math.h>
#include "BaseLib/IntegerHelper.h"
#include "BaseLib/Timer.h"
#include "CityClock.h"
#include "TableRows.h"


#define CITY_CLOCK_FRAME		16		//Milliseconds.  The city's drawn as often as this, with what moves between where it was and is.
#define CITY_CLOCK_MOST_BEHIND	250		//Further than this it doesn't try to catch up.
#define CITY_CLOCK_MOST_AT_ONCE	30		//How long the city goes on for before it's drawn, however far behind it is.


//Times the speed people walk at.
static const int32	gaiCitySpeeds[] = {1, 2, 3, 4, 6, 8, 10, 14, 18};


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityClock::Init(void)
{
	miSpeed = 0;
	miDone = 0;
	miBehind = 0;
	miAnimated = 0;
	miDrawn = 0;
	mbStopped = false;
	mbSteady = false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CCityClock::Pass(CCitySimulation* pcSimulation, int64 iMilliseconds)
{
	int64	iFrom;
	bool	bGone;

	iMilliseconds = mbSteady ? CITY_CLOCK_TICK : iMilliseconds;
	miAnimated += iMilliseconds;
	miBehind = (iMilliseconds > CITY_CLOCK_MOST_BEHIND - miBehind) ? CITY_CLOCK_MOST_BEHIND : miBehind + (int32)iMilliseconds;
	miDone = Lesser(miDone, gaiCitySpeeds[miSpeed] - 1);
	iFrom = GetDebugTickCount();
	bGone = false;
	while ((miDone < miBehind * gaiCitySpeeds[miSpeed] / CITY_CLOCK_TICK) && (mbSteady || (GetDebugTickCount() - iFrom < CITY_CLOCK_MOST_AT_ONCE)))
	{
		pcSimulation->Tick();
		miDone++;
		if (miDone >= gaiCitySpeeds[miSpeed])
		{
			miDone = 0;
			miBehind -= CITY_CLOCK_TICK;
			bGone = true;
		}
	}
	return bGone;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityClock::SetDrawn(void) { miDrawn = miAnimated; }
void CCityClock::StopOrGo(void) { mbStopped = !mbStopped; }
void CCityClock::SetSteady(bool bSteady) { mbSteady = bSteady; }


//////////////////////////////////////////////////////////////////////////
//
// Faster or slower by so many of gaiCitySpeeds, as far as they go.
//
//////////////////////////////////////////////////////////////////////////
void CCityClock::ChangeSpeed(int32 iBy) { ChooseSpeed(miSpeed + iBy); }
void CCityClock::ChooseSpeed(int32 iSpeed) { miSpeed = Greater(0, Lesser(iSpeed, (int32)NUM_ROWS(gaiCitySpeeds) - 1)); }


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CCityClock::IsDrawingDue(void) const { return miAnimated - miDrawn >= CITY_CLOCK_FRAME; }
bool CCityClock::IsStopped(void) const { return mbStopped; }
int32 CCityClock::GetSpeed(void) const { return gaiCitySpeeds[miSpeed]; }
int32 CCityClock::GetChosenSpeed(void) const { return miSpeed; }
int64 CCityClock::GetAnimated(void) const { return miAnimated; }
float32 CCityClock::GetPart(void) const { return mbSteady ? 1.0f : fminf(1.0f, (float32)miBehind / (float32)CITY_CLOCK_TICK); }


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
int32 CCityClock::GetWait(bool bDrawn) const
{
	int32	iWait;

	iWait = CITY_CLOCK_TICK - miBehind;
	if (bDrawn)
	{
		iWait = Lesser(iWait, CITY_CLOCK_FRAME - (int32)(miAnimated - miDrawn));
	}
	return Greater(1, iWait);
}

