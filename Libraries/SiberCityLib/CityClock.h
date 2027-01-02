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
#ifndef __CITY_CLOCK_H__
#define __CITY_CLOCK_H__
#include "CitySimulation.h"


#define CITY_CLOCK_TICK		(1000 / SIMULATION_TICKS_IN_SECOND)		//Milliseconds.


//Takes a city's time along with a window's, at a speed that's chosen, or stops it.  Where the city can't keep up it goes slower than it was asked to, but is
//drawn as often.
//
//Signs, screens, smoke and beacons go by the window's time, whatever the city's speed.
class CCityClock
{
protected:
	int32	miSpeed;		//Which of gaiCitySpeeds.
	int32	miDone;			//Of the city's ticks that go by in the window's next, how many have.
	int32	miBehind;		//Milliseconds the city's time is behind the window's.
	int64	miAnimated;		//Milliseconds that have gone by while it wasn't stopped.
	int64	miDrawn;		//What that was when the city was last drawn.
	bool	mbStopped;
	bool	mbSteady;		//However long the city takes, it doesn't fall behind: a snapshot's of the same moment every time.

public:
	void	Init(void);

	bool	Pass(CCitySimulation* pcSimulation, int64 iMilliseconds);	//Whether the city's gone on, so what moves is somewhere else.
	void	SetDrawn(void);

	void	ChangeSpeed(int32 iBy);
	void	ChooseSpeed(int32 iSpeed);			//Which of them, as GetChosenSpeed says.
	void	StopOrGo(void);
	void	SetSteady(bool bSteady);

	bool	IsDrawingDue(void) const;
	bool	IsStopped(void) const;
	int32	GetSpeed(void) const;				//Times that people walk at.
	int32	GetChosenSpeed(void) const;
	int64	GetAnimated(void) const;
	float32	GetPart(void) const;				//How far on it is from the tick that was found before the last one to that one.
	int32	GetWait(bool bDrawn) const;			//Milliseconds until the city goes on, or it's to be drawn again if it is at all.
};


#endif // __CITY_CLOCK_H__
