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
#ifndef __CITY_PROTECTION_H__
#define __CITY_PROTECTION_H__
#include "ProceduralLib/BehaviourPlace.h"
#include "BaseLib/ArrayTemplate.h"


struct SCrime;
class CCityBehaviour;
class CFileReader;
class CFileWriter;


//A shop that a gang's asked for money.
struct SProtected
{
	uint16	uiShop;
	uint16	uiAsked;		//The day it last was,
	uint16	uiSmashed;		//and that something was broken there.
	uint8	uiRefused;		//How often it wouldn't pay.
	uint8	uiPays;			//Whether it's been frightened into it.
	uint16	uiPaid;			//How often it has.

	void	Init(uint16 uiSetShop);
};


//What the gangs ask of the shops on their streets, and what becomes of those that won't pay.
class CCityProtection
{
protected:
	CCityBehaviour*				mpcPeople;	//The gangs' and the shops'.  It has this.
	CArrayTemplate<SProtected>	masShops;	//Every one that a gang's been to.

public:
	void		Init(CCityBehaviour* pcPeople);
	void		Kill(void);
	bool		Write(CFileWriter* pcFile);
	bool		Read(CFileReader* pcFile);

	void		NextMinute(void);
	bool		AskProtection(SCrime* psCrime);

	size		NumShops(void) const;
	SProtected*	GetShop(size ui);
	SProtected*	FindProtected(uint16 uiShop);
	bool		WontPayGang(uint16 uiShop);
	bool		IsSmashedLately(SProtected* psShop);
	bool		IsShopSmashed(uint16 uiShop);
	bool		IsRoomSmashed(uint16 uiRoom);
	void		ShowSmashed(void);

protected:
	int32		GetProtectionDue(uint16 uiShop);
	uint16		FindFromGang(uint8 uiGang, SPlace sTo, uint16 uiNot);
	bool		FindProtection(uint8 uiGang, SCrime* psDest);
	void		PunishShop(SCrime* psCrime, SProtected* psShop, uint16 uiKeeper);
};


#endif // __CITY_PROTECTION_H__

