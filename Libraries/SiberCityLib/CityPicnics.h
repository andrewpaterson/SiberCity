/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2027 Andrew Paterson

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
#ifndef __CITY_PICNICS_H__
#define __CITY_PICNICS_H__
#include "BaseLib/PrimitiveTypes.h"


class CCityBehaviour;
struct SWant;


//Who sits with whom at the tables out of doors: some take something to eat to one and ask others along, and the rest would sooner have company.
class CCityPicnics
{
protected:
	CCityBehaviour*	mpcPeople;	//Who they are.  It has this.

public:
	void	Init(CCityBehaviour* pcPeople);

	bool	FindWant(uint16 uiWho, SWant* psWant);
	bool	FindCompany(uint16 uiWho, SWant* psWant);
	uint32	FindSeatBy(uint16 uiWho, uint16 uiHost);
	uint16	FindPicnicAt(uint32 uiSpot);
	bool	IsSameTable(uint32 uiSpot, uint32 uiOther);

protected:
	uint16	GetAt(uint32 uiSpot);
	int32	CountSeats(uint32 uiSpot);
	bool	IsInCompany(uint16 uiWho, uint32 uiSpot);
	uint32	FindTable(uint16 uiWho, int32 iMost, bool bCompany);
};


#endif // __CITY_PICNICS_H__

