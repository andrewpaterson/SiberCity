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
#ifndef __CITY_PRISON_H__
#define __CITY_PRISON_H__
#include "ProceduralLib/PersonPrison.h"


class CCityBehaviour;


//The same in a city, whose prisons have bunks, a yard and booths to talk at.
class CCityPrison : public CPersonPrison
{
protected:
	CCityBehaviour*	mpcPeople;	//The same as mpcWorld.

public:
	void	Init(CPersonWorld* pcWorld) override;

	bool	FindBunk(uint16 uiWho, SPlace* psDest);
	bool	FindPlace(uint16 uiWho, uint8 uiAt, SStepAt* psAt);
	uint32	FindSpotAt(uint16 uiWho, SPlace sPlace);

protected:
	uint8	NumBooths(void) override;
	bool	IsArea(uint16 uiArea);
	void	FindSpots(uint8 uiAt, CArrayTemplate<uint32>* pauiDest);
	bool	IsBunkTaken(SPlace sPlace);
	size	FindNearestSpot(CArrayTemplate<uint32>* pauiSpots, SPlace sPlace);
};


#endif // __CITY_PRISON_H__

