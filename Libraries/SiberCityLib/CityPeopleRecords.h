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
#ifndef __CITY_PEOPLE_RECORDS_H__
#define __CITY_PEOPLE_RECORDS_H__
#include "CityBehaviour.h"
#include "CityMaker.h"
#include "CityPeopleFormat.h"


//Who lives in a city and all they have, as its file has it (CityPeopleFormat.h), taken from a simulation of it as it is
//at that moment.  The lots and the homes are the city's own, but with how many live and work there.
class CCityPeopleRecords
{
protected:
	CCityBehaviour*						mpcPeople;		//NULL if nobody lives there yet.
	SInt32Vec2							msRegions;

public:
	CArrayTemplate<SCityLot>			masLots;
	CArrayTemplate<SCityHome>			masHomes;
	CArrayTemplate<SCityTime>			masTime;		//The only one, or none.
	CArrayTemplate<SCityLotHomes>		masLotHomes;	//By lot.
	CArrayTemplate<SCityDwelling>		masDwellings;	//These are all by behaviour's numbers.
	CArrayTemplate<SCityHousehold>		masHouseholds;
	CArrayTemplate<SCityPerson>			masPeople;
	CArrayTemplate<SCityTies>			masTies;
	CArrayTemplate<SCityPost>			masPosts;
	CArrayTemplate<SOwnedVehicle>		masVehicles;
	CArrayTemplate<uint16>				mauiCodes;		//By home.
	CArrayTemplate<uint16>				mauiPockets;	//By person.
	CArrayTemplate<SToldCode>			masTold;
	CArrayTemplate<SOwner>				masOwners;		//The homes', then the lots' and the stalls'.
	CArrayTemplate<SCorporation>		masCorporations;
	CArrayTemplate<SPlaceBook>			masPlaceBooks;	//By area, from the first that isn't a dwelling.
	CArrayTemplate<SCorporationBook>	masBooks;
	CArrayTemplate<SCityPurse>			masPurse;		//One, if anybody's in the city.
	CArrayTemplate<SItemHolder>			masHolders;
	CArrayTemplate<SItem>				masItems;		//Each region's together, in the order of behaviour's numbers.
	CArrayTemplate<uint32>				mauiFirstItems;	//Where each region's start, and one more: where they end.

public:
	void	Init(void);
	void	Kill(void);

	void	Make(CCityMaker* pcCity, CCityBehaviour* pcPeople);

protected:
	void	MakeDwellings(void);
	void	MakeHouseholds(void);
	void	MakePeople(void);
	void	MakePosts(void);
	void	MakeVehicles(void);
	void	MakeCodes(void);
	void	MakeOwners(void);
	void	MakeHolders(CArrayTemplate<uint16>* pauiHolderRegions);
	void	MakeItems(CArrayTemplate<uint16>* pauiHolderRegions);
	uint16	GetRegion(SPlace sPlace);
	uint16	GetItemRegion(uint32 uiItem, CArrayTemplate<uint16>* pauiHolderRegions);
};


#endif // __CITY_PEOPLE_RECORDS_H__

