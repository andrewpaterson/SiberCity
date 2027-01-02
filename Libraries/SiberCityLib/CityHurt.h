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
#ifndef __CITY_HURT_H__
#define __CITY_HURT_H__
#include "ProceduralLib/PersonHurt.h"
#include "CityPeopleFormat.h"


class CFileReader;
class CFileWriter;
class CCityBehaviour;


//The same in a city, where an ambulance fetches them, and those who go down are seen to fall.
class CCityHurt : public CPersonHurt
{
protected:
	CCityBehaviour*			mpcPeople;	//The same as mpcWorld.
	CArrayTemplate<SFall>	masFalls;	//Of whoever's down.
	uint16					muiKnocked;	//Who a vehicle's knocking down now, or BEHAVIOUR_NONE.

public:
	void	Init(CPersonWorld* pcWorld) override;
	void	Kill(void) override;
	bool	WriteNow(CFileWriter* pcFile);
	bool	ReadNow(CFileReader* pcFile);		//Once it's made.

	void	AddFall(uint16 uiWho);
	void	PassFalls(void);
	bool	KnockDown(uint16 uiWho, SInt32Vec2 sLanding, uint8 uiFacing);
	SFall*	FindFall(uint16 uiWho);
	bool	IsForHurt(uint16 uiVehicle);
	void	CallHelp(uint16 uiWho) override;
	bool	CanGoDown(uint16 uiWho) override;
	bool	CanBeKnockedDown(uint16 uiWho);		//Even in the middle of a road, where they're thrown out of it.
	bool	IsCovered(uint16 uiWho);
	bool	PickUp(uint16 uiWho, uint16 uiDriver);
	void	PutDown(uint16 uiWho, const SWant* psWant);
	bool	IsMedicsPost(uint16 uiPost) override;

protected:
	uint32	GetOneIn(uint16 uiWho) override;
	uint32	GetOldAgeOneIn(uint16 uiWho) override;
	bool	MayHelp(uint16 uiWho) override;
	uint16	FindOneNear(uint16 uiWho) override;
	void	Fetch(SHurt* psHurt) override;
	uint32	FindHealing(uint16 uiWho, uint16 uiVehicle, SInt32Vec2 sFrom);
	bool	IsAnyWaiting(void);
	bool	IsToBeFetched(SHurt* psHurt);
};


#endif // __CITY_HURT_H__

