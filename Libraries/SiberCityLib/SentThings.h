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
#ifndef __SENT_THINGS_H__
#define __SENT_THINGS_H__
#include "BaseLib/ArrayTemplate.h"


class CCityBehaviour;


//What people have bought that's too big to be carried home, and that no car of theirs is there for: it waits at a warehouse until somebody
//brings it with a van.  Each is an item in the warehouse's holder with whoever bought it as its owner, so there's nothing more to save.
class CSentThings
{
protected:
	CCityBehaviour*			mpcPeople;		//It has this.
	CArrayTemplate<uint32>	mauiHolders;	//One for each warehouse.

public:
	void	Init(CCityBehaviour* pcPeople);
	void	Kill(void);

	void	AddHolders(void);
	void	FindHolders(void);

	bool	MayGetHome(uint16 uiWho, uint8 uiThing);
	bool	TakeHome(uint16 uiWho, uint32 uiItem);
	bool	IsSent(uint16 uiHousehold, uint8 uiThing);
	int32	NumWaiting(void);

	uint32	PutInVan(uint16 uiDriver, uint16 uiVehicle);
	uint32	FindInVan(uint16 uiDriver);
	uint16	GetDwellingFor(uint32 uiItem);
	bool	Bring(uint16 uiDriver);
	void	BringAll(void);

protected:
	bool	HasBoot(uint16 uiWho, uint8 uiThing);
	bool	HasDriver(uint16 uiWarehouse);
	uint32	FindWarehouse(uint16 uiWho);
	void	PutInHome(uint32 uiItem);
};


#endif // __SENT_THINGS_H__

