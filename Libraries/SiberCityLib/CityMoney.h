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
#ifndef __CITY_MONEY_H__
#define __CITY_MONEY_H__
#include "BaseLib/ArrayTemplate.h"
#include "CityPeopleFormat.h"


class CCityBehaviour;
class CFileReader;
class CFileWriter;


#define MONEY_NO_PLACE	0xffff


//The books of every place of work, every corporation and the city, whose other side is what people have (CHouseholds).  Whatever one of
//them pays another gets, so there's only more or less money in all of them together by what's come from outside the city or gone there.
//
//People's own comes in and out as they pay and are paid.  Once a week the businesses settle with each other (PassWeek): the tax, what
//shops buy to sell, what offices are paid for, and then what's left over is their owners'.
class CCityMoney
{
protected:
	CArrayTemplate<SPlaceBook>			masPlaces;			//By area, from the first that isn't a dwelling.
	CArrayTemplate<SCorporationBook>	masCorporations;
	SCityPurse							msCity;
	uint16								muiFirst;			//The first area that has a book.

public:
	void				Init(void);
	void				Kill(void);
	bool				Write(CFileWriter* pcFile);
	bool				Read(CFileReader* pcFile);

	void				Make(CCityBehaviour* pcPeople);
	void				PassWeek(CCityBehaviour* pcPeople);
	void				SetTax(void);

	void				PayPlace(CCityBehaviour* pcPeople, uint16 uiArea, int32 iMoney);
	void				PayOwner(CCityBehaviour* pcPeople, SOwner sOwner, int32 iMoney);
	void				MoveSavings(CCityBehaviour* pcPeople, SOwner sOwner, int32 iMoney);
	void				PayRent(CCityBehaviour* pcPeople, SOwner sOwner, int32 iMoney);
	void				PayCity(int32 iMoney);
	void				CountFare(int32 iMoney);
	void				PayPool(EMoneyPool ePool, int32 iMoney);
	void				PayAway(int32 iMoney);
	void				PayTrains(CCityBehaviour* pcPeople);

	SPlaceBook*			GetPlace(uint16 uiArea);
	SCorporationBook*	GetCorporation(uint16 uiCorporation);
	SCityPurse*			GetCity(void);
	size				NumPlaces(void) const;
	size				NumCorporations(void) const;
	bool				HasWeekPassed(void) const;
	int32				GetInBusiness(void);
	void				AddAll(CArrayTemplate<SPlaceBook>* pasPlaces, CArrayTemplate<SCorporationBook>* pasCorporations);

protected:
	EMoneyPool			FindKind(CCityBehaviour* pcPeople, uint16 uiArea);
	int32				PayPart(CCityBehaviour* pcPeople, uint16 uiArea, int32 iOf, int32 iPart, EMoneyPool ePool);
	void				PayTax(CCityBehaviour* pcPeople, uint16 uiArea, int32 iTakings);
	void				SettleShops(CCityBehaviour* pcPeople);
	int32				GetShort(CCityBehaviour* pcPeople, uint16 uiArea);
	void				ShareAmongShops(CCityBehaviour* pcPeople, int32 iMoney, int32 iAll, bool bShort);
	void				SettleLandlords(void);
	void				SettleCity(CCityBehaviour* pcPeople);
	void				SettleWorks(CCityBehaviour* pcPeople, EMoneyPool ePool);
	void				CloseWeek(CCityBehaviour* pcPeople);
	int32				ShareWithOwner(CCityBehaviour* pcPeople, uint16 uiHousehold, int32 iMoney);
	void				ShareProfit(CCityBehaviour* pcPeople, uint16 uiArea);
	void				ShareCorporations(CCityBehaviour* pcPeople);
	int32				MoveToOwner(CCityBehaviour* pcPeople, uint16 uiHousehold, int32 iMoney);
};


#endif // __CITY_MONEY_H__
