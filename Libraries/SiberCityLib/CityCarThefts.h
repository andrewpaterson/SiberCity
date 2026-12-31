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
#ifndef __CITY_CAR_THEFTS_H__
#define __CITY_CAR_THEFTS_H__
#include "BaseLib/ArrayTemplate.h"
#include "CityPeopleFormat.h"


struct SCrime;
struct SStepAt;
class CCityBehaviour;
class CFileReader;
class CFileWriter;


//The cars that are stolen: which one's taken, where it's driven and left, and how whoever's it is has it back.
class CStolenCars
{
protected:
	CCityBehaviour*				mpcPeople;	//Whose they are, and who take them.  It has this.
	CArrayTemplate<SStolenCar>	masCars;

public:
	void		Init(CCityBehaviour* pcPeople);
	void		Kill(void);
	bool		Write(CFileWriter* pcFile);
	bool		Read(CFileReader* pcFile);

	void		NextMinute(void);
	void		Tick(void);

	size		NumCars(void) const;
	SStolenCar*	GetCar(size ui);
	SStolenCar*	FindCar(uint16 uiVehicle);
	uint16		GetCarTakenBy(uint16 uiWho);
	bool		IsDrivingAway(uint16 uiWho);

	bool		IsCarToSteal(uint16 uiVehicle);
	bool		FindCarTheft(SCrime* psDest);
	uint16		FindJoyRide(uint16 uiVehicle);
	uint8		StartCar(SCrime* psCrime);
	uint8		StartCarTo(SCrime* psCrime, uint16 uiTo);

	bool		IsCarToFetch(uint16 uiHousehold);
	bool		TakeCarBack(uint16 uiWho);
	bool		FindStolenAt(uint16 uiWho, uint8 uiAt, SStepAt* psAt);

protected:
	SStolenCar*	FindFoundCar(uint16 uiHousehold);
	void		TowHome(uint16 uiVehicle, uint16 uiWho);
};


#endif // __CITY_CAR_THEFTS_H__

