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
#ifndef __CITY_RIDES_H__
#define __CITY_RIDES_H__
#include "CityPlaces.h"
#include "CityRailway.h"
#include "CityTraffic.h"
#include "RideStops.h"
#include "RideWays.h"
#include "RideVehicles.h"


class CFileReader;
class CFileWriter;


//Where in a city can be got to by bus or train, and how.  This has the lines, the buses' and then the railway's one each way: which stops each calls at, how long
//it takes from one to another with the wait, and whether it still runs.  It's reckoned once, from how fast they usually get along while they run, and then only
//looked up.
//
//Its parts are where they stop (CRideStops), the best way from any stop to any other (CRideWays), and what's ridden in (CRideVehicles).
class CCityRides
{
protected:
	CCityLayout*					mpcLayout;		//NULL if nothing's ridden.
	CFootPaths*						mpcPaths;
	CCityTraffic*					mpcTraffic;
	CCityRailway*					mpcRailway;
	uint16							muiBusLines;	//The two lines after these are the railway's, one each way.
	int32							miMinute;		//Of the day.
	CRideStops						mcStops;
	CRideWays						mcWays;
	CRideVehicles					mcVehicles;

public:
	void			Init(void);
	void			Kill(void);
	bool			Write(CFileWriter* pcFile);
	bool			Read(CFileReader* pcFile);		//Once it's made.

	void			Make(CCity* pcCity, CFootPaths* pcPaths, CCityTraffic* pcTraffic, CCityRailway* pcRailway);
	void			SetMinute(int32 iMinute);

	uint16			NumLines(void);
	bool			IsTrain(uint16 uiLine);
	uint16			GetFirstTrainLine(void);
	size			NumTrains(void);

	uint16			NumCalls(uint16 uiLine);
	uint16			FindCall(uint16 uiLine, uint16 uiStop);
	uint16			FindStop(uint16 uiLine, uint16 uiCall);
	uint16			GetPlatformLine(size uiStop);

	int32			GetRideTicks(uint16 uiLine, uint16 uiCall, uint16 uiCallTo);
	int32			GetTicksNow(int32 iTicks);
	bool			IsOver(uint16 uiLine, uint16 uiCall, uint16 uiCallTo);

	CCityLayout*	GetLayout(void);
	CFootPaths*		GetPaths(void);
	CCityTraffic*	GetTraffic(void);
	CCityRailway*	GetRailway(void);
	CRideStops*		GetStops(void);
	CRideWays*		GetWays(void);
	CRideVehicles*	GetVehicles(void);

protected:
	int32		GetBusTicks(uint16 uiLine, uint16 uiCall, uint16 uiCallTo);
	int32		GetTrainTicks(uint16 uiLine, uint16 uiCall, uint16 uiCallTo);
};


#endif // __CITY_RIDES_H__

