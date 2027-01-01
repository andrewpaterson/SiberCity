/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2027 Andrew Paterson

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
#ifndef __VENDING_MACHINES_H__
#define __VENDING_MACHINES_H__
#include "BaseLib/ArrayTemplate.h"


class CCityBehaviour;
class CObjectReader;
class CObjectWriter;
struct SCityProp;
struct SPlace;


#define MENU_MOST			6		//What one sells, at most.
#define FOOD_VENDED			2		//In the state of food from one: this and which EVended it is.


//Which machine it is, in the order of its designs.
enum EVendingMenu
{
	VM_Cold,
	VM_Hot,
	VM_Sundries,
	VM_Max,
};


//Everything that they sell.
enum EVended
{
	VE_SoyMilk,
	VE_Soda,
	VE_Beer,
	VE_Noodles,
	VE_Soup,
	VE_Coffee,
	VE_Crisps,
	VE_Sweets,
	VE_Cigarettes,
	VE_Batteries,
	VE_Cassettes,
	VE_Umbrellas,
	VE_Max,
};


struct SVendedKind
{
	const char*	szName;		//"noodles".
	uint8		uiMenu;
	uint8		uiRoom;		//How many there's room for,
	uint8		uiPrice;	//and rands for one.
	bool		bMeal;		//It's why anybody goes there.  The others are bought along with one.
	bool		bDrunk;
};


//One machine.
struct SVendingMachine
{
	uint32	uiSpot;
	uint32	uiHolder;	//What's in it.
	uint32	uiComing;	//The minute, of all there have been, that a van last set out to fill it,
	uint32	uiShort;	//and that it was first seen to be short.  0 for neither.
	uint8	uiMenu;
};


//What's saved of one, besides what its holder has.
struct SVendingTimes
{
	uint32	uiComing;
	uint32	uiShort;
};

DATA_OF_FIXED_WIDTH(SVendingTimes, 8);


//The vending machines: what's in each, what somebody has from it, and which are to be filled.  What's left is kept as an item for each thing that it sells,
//with how many in its state, and one that's only there while there's a meal to be had: that's what the offer to eat from it goes by.
class CVendingMachines
{
protected:
	CCityBehaviour*					mpcPeople;		//Who use them.  It has this.
	CArrayTemplate<SVendingMachine>	masMachines;	//In the order of their spots.
	CArrayTemplate<SVendingTimes>	masSaved;		//The same.  Only between Read and FindHolders.
	bool							mbVans;			//There's a warehouse, whose vans fill them.

public:
	void				Init(CCityBehaviour* pcPeople);
	void				Kill(void);

	void				AddHolders(void);
	bool				FindHolders(void);
	bool				Write(CObjectWriter* pcFile);
	bool				Read(CObjectReader* pcFile);

	size				NumMachines(void);
	SVendingMachine*	Get(size uiMachine);
	SVendingMachine*	FindOfSpot(uint32 uiSpot);
	SVendingMachine*	FindOfOffer(uint32 uiOffer);
	SVendingMachine*	FindBy(SPlace sPlace);
	SVendingMachine*	FindOfProp(SInt32Vec2 sCell, const SCityProp* psProp);
	int32				CountLeft(SVendingMachine* psMachine, uint8 uiVended);
	int32				CountMeals(SVendingMachine* psMachine);
	bool				IsSoldOut(uint32 uiSpot);
	bool				IsShort(SVendingMachine* psMachine);

	uint8				GetNext(SVendingMachine* psMachine);
	uint16				GetPrice(uint32 uiOffer);
	bool				Serve(uint16 uiWho, uint32 uiOffer);
	void				Fill(SVendingMachine* psMachine);
	void				NextMinute(void);
	uint32				FindToFill(uint16 uiWho, uint16 uiVehicle, int32 iNear, int32 iFar, int32 iWalk);

protected:
	void				FindMachines(void);
	bool				HasWarehouse(void);
	void				SetOffer(SVendingMachine* psMachine);
	void				SetLeft(SVendingMachine* psMachine, uint8 uiVended, int32 iLeft);
	void				BuyAlong(uint16 uiWho, SVendingMachine* psMachine);
	bool				MayBuy(uint16 uiWho, uint8 uiVended);
};


const SVendedKind*	GetVendedKind(uint8 uiVended);
uint8				GetVendingMenu(uint16 uiProp);
bool				IsVended(uint8 uiFoodState);


#endif // __VENDING_MACHINES_H__

