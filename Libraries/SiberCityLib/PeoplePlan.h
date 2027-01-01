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
#ifndef __PEOPLE_PLAN_H__
#define __PEOPLE_PLAN_H__
#include "BaseLib/StdRandom.h"
#include "CityHomes.h"


struct SPlannedPerson
{
	uint8	uiAge;			//ECreatureAge.
	bool	bWoman;			//Or a girl.
	uint8	uiYears;
};


struct SPlannedHousehold
{
	int32	iMoney;
	uint16	uiDwelling;		//BEHAVIOUR_NONE for whoever only visits.
	uint16	uiFirst;		//Its people are together, grown ones first.
	uint8	uiPeople;
	bool	bComesByCar;	//If it only visits.
	bool	bPartners;		//The first two are.
	bool	bFlatmates;		//They're no family.
};


//Who lives in which of a city's homes: a few of them are empty, and each of the others has a household that would have a
//home of that kind.  After all of those come the people who live elsewhere and visit the city.
class CPeoplePlan
{
protected:
	CCityHomes*							mpcHomes;
	CRandom								mcRandom;
	CArrayTemplate<SPlannedPerson>		masPeople;
	CArrayTemplate<SPlannedHousehold>	masHouseholds;

public:
	void				Init(void);
	void				Kill(void);

	void				Make(CCityHomes* pcHomes, uint32 uiSeed, size uiMost);
	void				AddVisitors(bool bTrains, size uiOutside);

	size				NumPeople(void) const;
	size				NumHouseholds(void) const;
	SPlannedPerson*		GetPerson(size uiPerson);
	SPlannedHousehold*	GetHousehold(size uiHousehold);

protected:
	void				AddHousehold(uint16 uiDwelling);
	void				AddFamily(SPlannedHousehold* psHousehold, SHomeArea* psArea);
	void				AddVisitor(bool bByCar);
	void				AddPerson(SPlannedHousehold* psHousehold, uint8 uiAge, bool bWoman);
	bool				IsStudioForTwo(SHomeArea* psArea);
};


#endif // __PEOPLE_PLAN_H__

