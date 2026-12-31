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
#ifndef __CITY_CASES_H__
#define __CITY_CASES_H__
#include "ProceduralLib/PersonCases.h"


class CCityBehaviour;


//The same in a city, where somebody has to be near enough to see it, the police have cars and cells, and some of them look away.
class CCityCases : public CPersonCases
{
protected:
	CCityBehaviour*	mpcPeople;	//The same as mpcWorld.

public:
	void	Init(CPersonWorld* pcWorld) override;

	void	TroubleAt(SPlace sPlace, uint8 uiKind) override;
	uint16	FindWitness(uint16 uiWho, uint16 uiAgainst) override;
	bool	IsLawKept(SPlace sPlace, uint8 uiKind) override;
	bool	LooksAway(uint16 uiOfficer, uint16 uiWho) override;
	bool	FindCell(uint16 uiWho, SPlace* psDest, bool bPrison) override;
	bool	MayBeCaught(uint16 uiWho) override;
	bool	CanBringThere(uint16 uiOfficer, SPlace sTo) override;
	uint16	GetComing(uint16 uiOfficer, SPlace sTo) override;
	bool	IsChasing(uint16 uiWho);
	bool	IsSent(uint16 uiWho);
	uint16	GetHeldIn(uint16 uiWho);
	bool	SeatHeld(SCase* psCase);

protected:
	uint16	FindFetcher(SPlace sPlace) override;
};


#endif // __CITY_CASES_H__

