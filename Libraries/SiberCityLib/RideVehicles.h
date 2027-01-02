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
#ifndef __RIDE_VEHICLES_H__
#define __RIDE_VEHICLES_H__
#include "BaseLib/ArrayTemplate.h"
#include "BaseLib/Int32Vec2.h"


class CFileReader;
class CFileWriter;
class CCityRides;


//What's ridden in, the traffic's vehicles and then the trains: what's standing at each stop, what's on its way to one, and how many are aboard.
class CRideVehicles
{
protected:
	CCityRides*				mpcRides;	//Whose it is.  It has this.
	CArrayTemplate<uint8>	mauiAboard;	//By vehicle, the trains after the traffic's.

public:
	void		Init(CCityRides* pcRides);
	void		Kill(void);
	bool		Write(CFileWriter* pcFile);
	bool		Read(CFileReader* pcFile);		//Once it's made.

	void		Make(size uiVehicles);

	uint16		FindStanding(uint16 uiLine, uint16 uiCall);
	uint16		FindComingIn(uint16 uiLine);
	uint16		FindBetween(uint16 uiLine, uint16 uiCall, uint16 uiCallTo, uint8 uiPeople);

	bool		IsStanding(uint16 uiVehicle);
	bool		IsOutOfCity(uint16 uiVehicle);
	uint16		GetCallNow(uint16 uiVehicle);
	SInt32Vec2	GetLastStop(uint16 uiLine, uint16 uiVehicle, uint16 uiCall);
	void		Hold(uint16 uiVehicle);

	bool		GetOn(uint16 uiVehicle, uint8 uiPeople);
	void		GetOff(uint16 uiVehicle, uint8 uiPeople);
	int32		NumAboard(uint16 uiVehicle);

protected:
	bool		IsTrainVehicle(uint16 uiVehicle);
	size		GetTrainOf(uint16 uiVehicle);
	bool		IsInService(uint16 uiVehicle);
	bool		IsBetween(uint16 uiVehicle, uint16 uiLine, uint16 uiCall, uint16 uiCallTo);
	uint8		GetHolds(uint16 uiVehicle);
};


#endif // __RIDE_VEHICLES_H__

