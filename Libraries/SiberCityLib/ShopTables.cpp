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
#include "BaseLib/HashOf.h"
#include "ProceduralLib/PersonTasks.h"
#include "HomeTables.h"
#include "TableRows.h"
#include "ShopTables.h"


//What's done at one, and what it costs: from uiPrice to so much more, by the shop.
struct SServiceTask
{
	uint16	uiTask;
	uint8	uiService;
	uint16	uiPrice;
	uint16	uiDearer;
	uint8	uiQueue;		//How many can wait at each place.
};


static const SServiceTask	gasServiceTasks[] =
{
	{PTA_EatOut,		SV_Eating,		PRICE_EATING_OUT,	PRICE_DEAREST - PRICE_EATING_OUT,	QUEUE_AT_SHOPS},
	{PTA_Drink,			SV_Bar,			6,					5,									QUEUE_AT_SHOPS},
	{PTA_PlayCards,		SV_Cards,		15,					25,									0},
	{PTA_PlayRoulette,	SV_Cards,		8,					15,									0},
	{PTA_PlayBandit,	SV_Cards,		3,					4,									0},
	{PTA_PlayPool,		SV_Bar,			3,					3,									0},
	{PTA_PlayPinball,	SV_Bar,			2,					2,									0},
	{PTA_BorrowMoney,	SV_Cards,		0,					0,									QUEUE_AT_SHOPS},
	{PTA_Pawn,			SV_Pawn,		0,					0,									QUEUE_AT_SHOPS},
	{PTA_Redeem,		SV_Pawn,		0,					0,									QUEUE_AT_SHOPS},
	{PTA_SellStolen,	SV_Pawn,		0,					0,									QUEUE_AT_SHOPS},
	{PTA_BuyThing,		SV_Goods,		0,					0,									QUEUE_AT_SHOPS},
	{PTA_Bank,			SV_Bank,		0,					0,									QUEUE_AT_BANK},
	{PTA_SeeAboutLoan,	SV_Loans,		0,					0,									QUEUE_AT_SHOPS},
	{PTA_BuyCar,		SV_Cars,		0,					0,									QUEUE_AT_SHOPS},
	{PTA_SellCar,		SV_Cars,		0,					0,									QUEUE_AT_SHOPS},
	{PTA_BatheOut,		SV_Baths,		7,					6,									0},
	{PTA_ShowerOut,		SV_Baths,		4,					3,									0},
	{PTA_Haircut,		SV_Barber,		14,					16,									QUEUE_AT_SHOPS},
	{PTA_PlayMachine,	SV_Games,		2,					2,									0},
	{PTA_Dance,			SV_Club,		8,					8,									0},
	{PTA_Sing,			SV_Karaoke,		10,					6,									0},
	{PTA_SeeMedic,		SV_Clinic,		45,					40,									QUEUE_AT_CLINIC},
	{PTA_BuyMedicine,	SV_Pharmacy,	12,					10,									QUEUE_AT_SHOPS},
	{PTA_LieInWard,		SV_Ward,		60,					35,									0},
	{PTA_Pray,			SV_Shrine,		1,					2,									0},
	{PTA_HangAbout,		SV_Street,		0,					0,									0},
	{PTA_EatAtStall,	SV_Stall,		PRICE_AT_STALL,		3,									QUEUE_AT_SHOPS},
};


//////////////////////////////////////////////////////////////////////////
//
// NULL for what isn't done at a shop.
//
//////////////////////////////////////////////////////////////////////////
static const SServiceTask* FindServiceTask(uint16 uiTask)
{
	size	ui;

	for (ui = 0; ui < NUM_ROWS(gasServiceTasks); ui++)
	{
		if (gasServiceTasks[ui].uiTask == uiTask)
		{
			return &gasServiceTasks[ui];
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// SV_None for what isn't one.
//
//////////////////////////////////////////////////////////////////////////
uint8 GetServiceOf(uint16 uiTask)
{
	const SServiceTask*	psTask;

	psTask = FindServiceTask(uiTask);
	return (psTask != NULL) ? psTask->uiService : (uint8)SV_None;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether it's there at any hour: machines that take coins, a shrine, and the street.  Anything else is only for as long as somebody's
// there who sees to it.
//
//////////////////////////////////////////////////////////////////////////
bool IsUnattended(uint8 uiService)
{
	return (uiService == SV_Laundry) || (uiService == SV_Games) || (uiService == SV_Street) || (uiService == SV_Shrine);
}


//////////////////////////////////////////////////////////////////////////
//
// Always the same at one shop.
//
//////////////////////////////////////////////////////////////////////////
uint16 GetServicePrice(uint16 uiTask, uint16 uiShop)
{
	const SServiceTask*	psTask;

	psTask = FindServiceTask(uiTask);
	return (psTask != NULL) ? (uint16)(psTask->uiPrice + HashMix32(uiShop) % (psTask->uiDearer + 1u)) : (uint16)0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
uint8 GetServiceQueue(uint16 uiTask)
{
	const SServiceTask*	psTask;

	psTask = FindServiceTask(uiTask);
	return (psTask != NULL) ? psTask->uiQueue : (uint8)0;
}

