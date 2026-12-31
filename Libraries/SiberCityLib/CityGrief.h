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
#ifndef __CITY_GRIEF_H__
#define __CITY_GRIEF_H__
#include "ProceduralLib/PersonGrief.h"


class CCityBehaviour;


//The same in a city, where people lie where they fell and rest in a garden with their names on its wall.
class CCityGrief : public CPersonGrief
{
protected:
	CCityBehaviour*	mpcPeople;	//The same as mpcWorld.

public:
	void	Init(CPersonWorld* pcWorld) override;

	bool	FindSpot(uint16 uiWho, const SDead* psDead, SPlace* psDest) override;
	bool	FindRest(uint16 uiWho, const SDead* psDead, SPlace* psDest) override;
	SPlace	GetSpotOf(const SDead* psDead);
	bool	HasFlowers(const SDead* psDead);
	bool	FindGrieving(uint16 uiWho, uint8 uiAt, const STaskStep* psStep, SStepAt* psAt);
	bool	FindGrievingPlace(uint16 uiWho, SPlace* psDest);
	int32	GetBesideFar(uint16 uiWho, int32 iBeside);

protected:
	bool	MayComeTo(uint16 uiWho, uint16 uiThem) override;
};


#endif // __CITY_GRIEF_H__

