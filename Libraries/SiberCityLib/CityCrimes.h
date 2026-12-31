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
#ifndef __CITY_CRIMES_H__
#define __CITY_CRIMES_H__
#include "ProceduralLib/PersonCrimes.h"


//Where pockets are picked.
enum EPickPlace
{
	PK_Platform,
	PK_Station,		//By the foot of a platform's stairs.
	PK_Market,
	PK_Stop,		//A bus's.
	PK_Pavement,
	PK_Aboard,
	PK_Num,
};


class CCityBehaviour;


//The same in a city: who's alone enough to be robbed, whose pocket is near enough, which shop has something to steal, and who'd do it.
class CCityCrimes : public CPersonCrimes
{
protected:
	CCityBehaviour*	mpcPeople;	//The same as mpcWorld.

public:
	void		Init(CPersonWorld* pcWorld) override;

	bool		IsAt(uint8 uiKind, uint16 uiWhat);
	bool		Find(SCrime* psDest) override;
	uint8		StartCar(SCrime* psCrime) override;
	bool		AskProtection(SCrime* psCrime) override;
	bool		IsFence(uint16 uiShop);
	bool		MayBeRobbed(uint16 uiWho) override;
	void		SlipAway(uint16 uiWho, uint16 uiFrom) override;
	EPickPlace	GetPickPlace(uint16 uiWho);
	void		FindProne(CArrayTemplate<uint16>* pauiDest);
	uint16		FindShopThief(SPlace sShop, CArrayTemplate<uint16>* pauiProne);
	uint16		FindWitnessBeside(uint16 uiWho, uint16 uiAgainst);

protected:
	bool		IsInTown(uint16 uiWho) override;
	int32		CountAbout(uint16 uiWho, int32 iFar);
	bool		FindMugging(SCrime* psDest);
	bool		FindPickPocket(SCrime* psDest);
	bool		FindPocketAt(EPickPlace ePlace, CArrayTemplate<uint16>* pauiProne, SCrime* psDest);
	bool		IsByStation(SInt32Vec2 sCell);
	bool		IsBusyAbout(uint16 uiWho, EPickPlace ePlace);
	int32		GetEasyToRob(uint16 uiWho);
	int32		GetStaysFor(uint16 uiWho, EPickPlace ePlace);
	bool		WouldRob(uint16 uiBy, uint16 uiWho);
	bool		IsBesideThere(uint16 uiWho, uint16 uiOther);
	uint16		FindPickerBeside(uint16 uiWho);
	bool		IsShopToSteal(uint16 uiShop, SPlace* psDest);
	bool		FindShopTheft(SCrime* psDest);
	uint16		FindMugger(uint16 uiWho, int32 iLeft, CArrayTemplate<uint16>* pauiProne);
};


#endif // __CITY_CRIMES_H__

