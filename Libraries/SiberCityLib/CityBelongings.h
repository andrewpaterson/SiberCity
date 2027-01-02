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
#ifndef __CITY_BELONGINGS_H__
#define __CITY_BELONGINGS_H__
#include "ProceduralLib/PersonBelongings.h"


class CCityBehaviour;


//The same in a city: whose rooms show what they own, and whose shops have shelves of things to sell that are filled up again.
class CCityBelongings : public CPersonBelongings
{
protected:
	CCityBehaviour*			mpcPeople;		//The same as mpcWorld.
	CArrayTemplate<uint32>	mauiShelves;	//By area, the holder of what a shop there sells that people keep, or ITEM_NONE.

public:
	void	Init(CPersonWorld* pcWorld) override;
	void	Kill(void) override;

	uint32	FindShelfOf(uint16 uiShop) override;
	bool	GetTerms(uint8 uiThing, SThingTerms* psDest) override;
	bool	IsFor(uint16 uiWho, uint8 uiThing) override;
	uint32	FindShelf(SPlace sPlace) override;
	void	Changed(uint16 uiHousehold) override;
	void	HomeLeft(uint16 uiDwelling) override;
	bool	IsBroken(uint32 uiItem) override;
	bool	Mend(uint16 uiWho) override;
	bool	MayGetHome(uint16 uiWho, uint8 uiThing, uint8 uiSize) override;
	bool	TakeHome(uint16 uiWho, uint32 uiItem) override;
	uint8	GetSoldAt(uint16 uiShop);
	bool	MayHaveFor(uint16 uiWho, uint16 uiShop);
	void	Show(void);
	void	ShowBins(void);
	void	FindShelves(void);
	void	AddShelves(void);
	void	FillShelves(bool bShortOnly = false);
	void	FillShelf(uint32 uiShelf, uint8 uiSold);
	void	Pass(void);
	bool	HasForFun(SOffer* psOffer, uint32 uiOffer);
};


#endif // __CITY_BELONGINGS_H__

