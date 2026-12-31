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
#ifndef __VEHICLE_SALES_H__
#define __VEHICLE_SALES_H__
#include "BaseLib/ArrayTemplate.h"


class CCityHomes;
class COwnedVehicles;


//Somewhere that a dealer's cars stand.
struct SSalePlace
{
	uint16	uiPlace;
	uint16	uiDealer;	//Their shop's area.
};


//The places before a city's dealers, and what's for sale in them.
class CVehicleSales
{
protected:
	COwnedVehicles*				mpcVehicles;	//Whose it is.  It has this.
	CArrayTemplate<SSalePlace>	masSales;

public:
	void		Init(COwnedVehicles* pcVehicles);
	void		Kill(void);

	void		Make(CCityHomes* pcHomes);
	void		AddForSale(uint32 uiSeed);
	uint16		AddStock(uint16 uiDealer, uint32 uiChance);

	size		NumSales(void) const;
	SSalePlace*	Get(size ui);
	uint16		GetDealerAt(uint16 uiPlace);

	uint16		FindPlace(uint16 uiDealer, uint8 uiKind);
	uint16		GetAsked(uint8 uiKind, uint16 uiPlace);

protected:
	uint16		FindDealer(CCityHomes* pcHomes, uint16 uiPlace);
};


#endif // __VEHICLE_SALES_H__

