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
#ifndef __CITY_BUSINESSES_H__
#define __CITY_BUSINESSES_H__
#include "BaseLib/ArrayTemplate.h"
#include "BaseLib/Int32Vec2.h"


class CCityBehaviour;


//Somewhere that corporations pay to be shown.
struct SBoard
{
	SInt32Vec2	sCell;
	uint16		uiLot;		//Of the building it's on, or CITY_NONE for the city's own.
	uint16		uiPrice;	//A week.
};


//The city's businesses, week by week: which fail, who takes over what stands empty, and whose advertisements are up and what they pay for them.
class CCityBusinesses
{
protected:
	CCityBehaviour*			mpcPeople;	//Who they are.  It has this.
	CArrayTemplate<SBoard>	masBoards;

public:
	void	Init(CCityBehaviour* pcPeople);
	void	Kill(void);

	void	Pass(void);
	void	Shut(uint16 uiArea);
	bool	IsShut(uint16 uiArea);
	int32	GetPrice(uint16 uiArea);
	uint16	FindPostOfOwner(uint16 uiArea);
	bool	FindTaker(uint16 uiArea);
	void	SellCorporation(uint16 uiCorporation);
	void	FindBoards(void);
	uint16	GetBoardPrice(uint16 uiProp);
	uint16	GetAdvertiser(SInt32Vec2 sCell);
	size	NumBoards(void) const;
	void	PassAdvertising(void);

protected:
	void	PayShopLoan(uint16 uiArea);
	void	TakeOver(uint16 uiWho, uint16 uiArea);
};


#endif // __CITY_BUSINESSES_H__

