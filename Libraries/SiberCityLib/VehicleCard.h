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
#ifndef __VEHICLE_CARD_H__
#define __VEHICLE_CARD_H__
#include "CardText.h"


//What a vehicle is and does and whose it is, each fact by itself for a pane to lay out.  Make reads it from the city, and changes
//nothing there.
class CVehicleCard
{
public:
	uint16		uiVehicle;
	CChars		szName;		//Such as "Taxi".
	CCardText	cDoing;		//Such as "Parked", or who drives it.
	CCardText	cOwner;

	void	Init(void);
	void	Kill(void);

	void	Make(CCityBehaviour* pcPeople, uint16 uiVehicle);
};


//The same for the outsider at the wheel of a bus, a train or what only passes through, that nobody in the city drives.  Which is as the
//CCityRides number them: a train comes after all of the traffic's.
class COutsiderCard
{
public:
	CChars		szName;		//Theirs.
	CCardText	cDoing;
	CCardText	cHome;

	void	Init(void);
	void	Kill(void);

	void	Make(CCityBehaviour* pcPeople, uint16 uiVehicle);
};


void	AppendVehicleName(CChars* pszDest, CCityBehaviour* pcPeople, uint16 uiVehicle);


#endif // __VEHICLE_CARD_H__

