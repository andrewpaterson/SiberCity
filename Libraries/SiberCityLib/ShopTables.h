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
#ifndef __SHOP_TABLES_H__
#define __SHOP_TABLES_H__
#include "BaseLib/PrimitiveTypes.h"


//What people go to a shop for, or to a hospital, a shrine or a police station.
enum EShopService
{
	SV_Eating,
	SV_Bar,
	SV_Cards,		//And money lent, by whoever holds the bank.
	SV_Food,		//To take home.
	SV_Pawn,
	SV_Laundry,
	SV_Baths,
	SV_Barber,
	SV_Games,
	SV_Club,
	SV_Karaoke,
	SV_Clinic,
	SV_Pharmacy,
	SV_Ward,
	SV_Shrine,
	SV_Street,		//Outside its door, or about its machines: somewhere to hang about.
	SV_Stall,		//Something to eat, from a stall in the street.
	SV_Goods,		//Something to keep.
	SV_Bank,		//Cash paid in, or drawn out.
	SV_Cars,		//Bought and sold, or scooters.
	SV_Loans,		//Talked over, and paid off.

	SV_Num,
	SV_None = SV_Num,
};


#define PRICE_OF_WASH		5		//A load, where the machine isn't theirs.
#define QUEUE_AT_SHOPS		3		//How many wait their turn at each place,
#define QUEUE_AT_CLINIC		8
#define QUEUE_AT_BANK		8


uint8	GetServiceOf(uint16 uiTask);
bool	IsUnattended(uint8 uiService);
uint16	GetServicePrice(uint16 uiTask, uint16 uiShop);
uint8	GetServiceQueue(uint16 uiTask);


#endif // __SHOP_TABLES_H__

