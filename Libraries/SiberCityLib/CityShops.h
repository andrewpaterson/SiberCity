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
#ifndef __CITY_SHOPS_H__
#define __CITY_SHOPS_H__
#include "BaseLib/ArrayTemplate.h"


class CFileReader;
class CFileWriter;
class CChooser;
class CCityBehaviour;
struct SStepAt;


//The shops: which are open, which of them somebody would go to, and where in them each thing's done.
class CCityShops
{
protected:
	CCityBehaviour*			mpcPeople;		//Who they are.  It has this.
	CArrayTemplate<uint32>	mauiOpen;		//By area: what a shop's open for, a bit for each EShopService.
	CArrayTemplate<uint32>	mauiOpenStill;	//The same, of what it'll still be open for once somebody has walked there.

public:
	void	Init(CCityBehaviour* pcPeople);
	void	Kill(void);
	bool	Write(CFileWriter* pcFile);
	bool	Read(CFileReader* pcFile);		//Once it's made.
	void	Make(void);

	void	FindOpen(void);
	bool	IsAt(uint16 uiWho, uint16 uiShop);
	bool	IsOpen(uint16 uiShop, uint8 uiService);
	bool	IsAnythingOpen(uint16 uiShop);
	uint16	GetKnownLot(uint16 uiWho);
	uint32	FindOfferIn(uint16 uiWho, uint16 uiShop, uint8 uiService, uint16 uiTask);
	uint16	GetOpen(uint16 uiLot, uint8 uiService, int32 iWhich);
	uint16	GetAt(SPlace sPlace);
	void	LookAtTask(CChooser* pcChooser, uint16 uiArea, uint16 uiTask);
	void	LookAtShared(uint16 uiWho, CChooser* pcChooser);
	void	LookAroundTown(uint16 uiWho, CChooser* pcChooser);
	uint32	FindOffer(uint16 uiWho, uint16 uiTask);
	bool	FindIn(uint16 uiWho, uint8 uiAt, SStepAt* psAt);
	bool	IsMachineOn(SPlace sPlace);
	uint16	GetTrolley(uint16 uiWho);
	uint16	GetWashPrice(uint16 uiWho);
	uint16	FindNear(uint16 uiHousehold, uint8 uiService);
	bool	IsOpenStill(uint16 uiShop, uint8 uiService);

protected:
	uint16	FindLotNear(SInt32Vec2 sCell);
	void	LookIn(uint16 uiWho, CChooser* pcChooser, uint8 uiService);
	uint16	FindFor(uint16 uiWho, uint8 uiService);
};


#endif // __CITY_SHOPS_H__

