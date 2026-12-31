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
#ifndef __CITY_FOOD_ORDERS_H__
#define __CITY_FOOD_ORDERS_H__
#include "ProceduralLib/BehaviourPlace.h"
#include "BaseLib/ArrayTemplate.h"


struct SWant;
class CCityBehaviour;
class CFileReader;
class CFileWriter;


#define COURIER_COMES	150		//Minutes until a courier has brought what somebody sent for, or about,
#define COURIER_MINUTES	160		//and how long before they stop work they still set out.
#define COURIER_RIDE	90		//Minutes from where the scooter stands to the door, on a clear road, at most.
#define COURIER_WALK	40		//Game cells from where they park to the door, at most.


//What somebody has sent for to eat, or what a courier takes to them without being asked.
struct SFoodOrder
{
	uint32	uiSince;	//The minute of all that they sent for it, or that it came.
	uint16	uiWho;
	uint16	uiShop;		//The area that it's from.
	uint16	uiCourier;	//Who has it with them, or BEHAVIOUR_NONE while it waits to be taken.
	bool	bHome;		//Rather than at work.
	bool	bBrought;	//It's there, and paid for.
};


//What people send for to eat, and which courier has it.
class CCityFoodOrders
{
protected:
	CCityBehaviour*				mpcPeople;	//Who send for it.  It has this.
	CArrayTemplate<SFoodOrder>	masOrders;	//Those who've waited the longest first.

public:
	void		Init(CCityBehaviour* pcPeople);
	void		Kill(void);
	bool		Write(CFileWriter* pcFile);
	bool		Read(CFileReader* pcFile);

	void		NextMinute(void);

	size		NumOrders(void) const;
	SFoodOrder*	GetOrder(size ui);
	SFoodOrder*	FindOrder(uint16 uiWho);
	void		AddOrder(uint16 uiWho, uint16 uiShop, uint16 uiCourier, bool bHome);
	uint16		GetFoodPrice(uint16 uiShop);
	bool		MayOrder(uint16 uiWho, uint16 uiShop);
	void		SendForFood(uint16 uiWho);
	bool		HasSentFromHome(uint16 uiWho);
	bool		IsWaitingIn(uint16 uiWho);
	void		FindSentMeal(uint16 uiWho, SWant* psWant);
	void		HasEaten(uint16 uiWho);

	int32		CountWaitingFor(uint16 uiShop);
	uint16		TakeOrder(uint16 uiCourier);
	SFoodOrder*	FindFoodWith(uint16 uiCourier);
	SPlace		GetFoodPlace(uint16 uiWho);
	void		BringFood(uint16 uiCourier);

protected:
	uint16		FindFoodShop(uint16 uiWho);
	bool		IsCourierIn(uint16 uiVehicle);
	SFoodOrder*	FindFoodHere(uint16 uiCourier);
	bool		IsInSameArea(uint16 uiWho, uint16 uiOther);
	void		Remove(SFoodOrder* psOrder);
};


#endif // __CITY_FOOD_ORDERS_H__

