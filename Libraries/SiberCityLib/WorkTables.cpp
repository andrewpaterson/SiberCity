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
#include "ProceduralLib/BehaviourWorld.h"
#include "ProceduralLib/PersonTasks.h"
#include "WorkTables.h"


#define DAYS_BUT_TWO	0x1f	//Monday to Friday.


static const SWorkKind	gasWorkKinds[] =
{
	//Room.				Thing.				Who.						Rank.	Task.				Dress.			Shifts.		Wage.			Most.	Opens.
	{RK_Reception,		PR_SwivelChair,		"a guard",					0,		PTA_Rounds,			PDR_Work,		WS_Always,	75,		110,	1,	SV_None},
	{RK_Toilets,		PR_RowOfBasins,		"a cleaner",				0,		PTA_Rounds,			PDR_Work,		WS_Evening,	50,		80,		2,	SV_None},
	{RK_Canteen,		PR_ServingCounter,	"a canteen cook",			0,		PTA_Work,			PDR_Work,		WS_Early,	60,		95,		0,	SV_None},
	{RK_Employment,		PR_SwivelChair,		"an employment clerk",		0,		PTA_WorkAtDesk,		PDR_Office,		WS_Office,	90,		140,	0,	SV_None},
	{RK_PostRoom,		PR_SortingTable,	"a post clerk",				0,		PTA_Work,			PDR_Work,		WS_Early,	65,		100,	0,	SV_None},
	{RK_Archive,		PR_SteelChair,		"an archivist",				0,		PTA_WorkAtDesk,		PDR_Office,		WS_Office,	75,		115,	0,	SV_None},
	{RK_Office,			PR_SwivelChair,		"a clerk",					0,		PTA_WorkAtDesk,		PDR_Office,		WS_Office,	95,		170,	0,	SV_None},
	{RK_OpenOffice,		PR_SwivelChair,		"a clerk",					0,		PTA_WorkAtDesk,		PDR_Office,		WS_Office,	80,		150,	0,	SV_None},
	{RK_Terminals,		PR_SwivelChair,		"a terminal operator",		0,		PTA_WorkAtDesk,		PDR_Office,		WS_Office,	65,		110,	0,	SV_None},
	{RK_Supervisor,		PR_HighBackedChair,	"a supervisor",				1,		PTA_WorkAtDesk,		PDR_Office,		WS_Office,	140,	230,	0,	SV_None},
	{RK_Secretary,		PR_SwivelChair,		"a secretary",				1,		PTA_WorkAtDesk,		PDR_Office,		WS_Office,	110,	180,	0,	SV_None},
	{RK_Manager,		PR_HighBackedChair,	"a manager",				2,		PTA_WorkAtDesk,		PDR_Office,		WS_Office,	240,	950,	0,	SV_None},
	{RK_Operators,		PR_SwivelChair,		"a computer operator",		1,		PTA_WorkAtDesk,		PDR_Office,		WS_Always,	110,	190,	0,	SV_None},
	{RK_Operators,		PR_SteelChair,		"a tape clerk",				0,		PTA_Work,			PDR_Office,		WS_Always,	75,		120,	0,	SV_None},
	{RK_Exchange,		PR_SwivelChair,		"a telephonist",			0,		PTA_WorkAtDesk,		PDR_Office,		WS_Always,	70,		115,	0,	SV_None},
	{RK_Exchange,		PR_SteelChair,		"an exchange engineer",		1,		PTA_Rounds,			PDR_Work,		WS_Always,	110,	190,	0,	SV_None},
	{RK_Agency,			PR_HighBackedChair,	"an agent",					0,		PTA_WorkAtDesk,		PDR_Office,		WS_Office,	100,	400,	0,	SV_None},
	{RK_NoodleBar,	PR_NoodleCounter,	"a noodle cook",	0,	PTA_Work,	PDR_Work,	WS_Counter,	45,	80,	2,	SV_Eating},
	{RK_Galley,	PR_WokRange,	"a kitchen hand",	0,	PTA_Work,	PDR_Work,	WS_Late,	35,	60,	1,	SV_None},
	{RK_Bar,	PR_BarCounter,	"a barkeeper",	0,	PTA_Work,	PDR_Work,	WS_Late,	55,	95,	2,	SV_Bar},
	{RK_CardRoom,	PR_SteelChair,	"a moneylender",	0,	PTA_WorkAtDesk,	PDR_Office,	WS_Late,	180,	600,	1,	SV_Cards},
	{RK_CornerShop,	PR_TillCounter,	"a shopkeeper",	0,	PTA_Work,	PDR_Work,	WS_Counter,	50,	110,	1,	SV_Food},
	{RK_PawnShop,	PR_BarredCounter,	"a pawnbroker",	0,	PTA_Work,	PDR_Office,	WS_ShopDay,	90,	260,	1,	SV_Pawn},
	{RK_RepairShop,	PR_SwivelChair,	"a repairer",	0,	PTA_WorkAtDesk,	PDR_Work,	WS_ShopDay,	60,	130,	2,	SV_None},
	{RK_Changing,	PR_TillCounter,	"a bath attendant",	0,	PTA_Work,	PDR_Work,	WS_Counter,	40,	70,	1,	SV_Baths},
	{RK_Barber,	PR_BarberChair,	"a barber",	0,	PTA_Work,	PDR_Work,	WS_ShopDay,	50,	110,	0,	SV_Barber},
	{RK_Games,	PR_ChangeMachine,	"an arcade minder",	0,	PTA_Rounds,	PDR_Work,	WS_Late,	40,	70,	1,	SV_Games},
	{RK_Club,	PR_DeckBooth,	"a DJ",	0,	PTA_Work,	PDR_Street,	WS_Late,	70,	220,	1,	SV_Club},
	{RK_Club,	PR_BarCounter,	"a barkeeper",	0,	PTA_Work,	PDR_Work,	WS_Late,	55,	95,	1,	SV_Bar},
	{RK_Club,	PR_CoatCounter,	"a cloakroom attendant",	0,	PTA_Work,	PDR_Work,	WS_Late,	40,	65,	1,	SV_None},
	{RK_Karaoke,	PR_TillCounter,	"a karaoke host",	0,	PTA_Work,	PDR_Office,	WS_Late,	50,	90,	1,	SV_Karaoke},
	{RK_Clinic,	PR_TillCounter,	"a receptionist",	0,	PTA_Work,	PDR_Office,	WS_Counter,	60,	100,	1,	SV_None},
	{RK_Surgery,	PR_SurgicalChair,	"a street medic",	0,	PTA_Work,	PDR_Office,	WS_Counter,	160,	450,	1,	SV_Clinic},
	{RK_Pharmacy,	PR_PharmacyCounter,	"a pharmacist",	0,	PTA_Work,	PDR_Office,	WS_Counter,	90,	180,	1,	SV_Pharmacy},
	{RK_Market,	PR_NoodleCounter,	"a noodle cook",	0,	PTA_Work,	PDR_Work,	WS_Counter,	45,	80,	2,	SV_Eating},
	{RK_Market,	PR_HallStall,	"a stallholder",	0,	PTA_Work,	PDR_Work,	WS_ShopDay,	35,	90,	0,	SV_Food},
	{RK_Market,	PR_HallPartsStall,	"a parts seller",	0,	PTA_Work,	PDR_Work,	WS_ShopDay,	35,	100,	0,	SV_None},
	{RK_Market,	PR_MarketElectronics,	"a parts seller",	0,	PTA_Work,	PDR_Work,	WS_ShopDay,	35,	100,	0,	SV_None},
	{RK_Market,	PR_FishStall,	"a fishmonger",	0,	PTA_Work,	PDR_Work,	WS_ShopDay,	35,	85,	0,	SV_Food},
};


//////////////////////////////////////////////////////////////////////////
//
// WORK_KIND_NONE where nobody works at it.
//
//////////////////////////////////////////////////////////////////////////
uint8 FindWorkKind(uint8 uiRoom, uint16 uiProp)
{
	uint8	ui;

	for (ui = 0; ui < NumWorkKinds(); ui++)
	{
		if ((gasWorkKinds[ui].uiRoom == uiRoom) && (gasWorkKinds[ui].uiProp == uiProp))
		{
			return ui;
		}
	}
	return WORK_KIND_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
const SWorkKind* GetWorkKind(uint8 uiKind) { return &gasWorkKinds[uiKind]; }
uint8 NumWorkKinds(void) { return (uint8)(sizeof(gasWorkKinds) / sizeof(SWorkKind)); }


//////////////////////////////////////////////////////////////////////////
//
// Whether one of an office building's rooms that no firm has is only for those who work there, and those they serve.
//
//////////////////////////////////////////////////////////////////////////
bool IsStaffRoom(uint8 uiRoom)
{
	return (uiRoom == RK_Canteen) || (uiRoom == RK_Employment);
}


//////////////////////////////////////////////////////////////////////////
//
// How many posts there are at each place.
//
//////////////////////////////////////////////////////////////////////////
int32 NumWorkShifts(uint8 uiShifts)
{
	return ((uiShifts == WS_Always) || (uiShifts == WS_Counter)) ? WORK_SHIFTS_MOST : 1;
}


//////////////////////////////////////////////////////////////////////////
//
// The hours of one post, which uiChance varies a little.  The second shift is the night's, or a shop's evening.
//
//////////////////////////////////////////////////////////////////////////
void MakeWorkHours(STimetableEntry* psDest, uint8 uiShifts, int32 iShift, uint32 uiChance)
{
	uint8	uiSooner;

	psDest->uiWhat = 0;
	psDest->uiStrength = 0;
	psDest->uiChance = TIMETABLE_CERTAIN;
	psDest->uiVary = 5;
	psDest->uiDays = DAYS_BUT_TWO;
	switch (uiShifts)
	{
	case WS_Early:
		psDest->uiFrom = (uint16)(6 * 60 + 30 + 15 * (uiChance % 3));
		psDest->uiTo = (uint16)(psDest->uiFrom + 9 * 60);
		break;
	case WS_Evening:
		psDest->uiFrom = (uint16)(17 * 60 + 15 * (uiChance % 5));
		psDest->uiTo = (uint16)((psDest->uiFrom + 8 * 60) % MINUTES_IN_DAY);
		break;
	case WS_Always:
		uiSooner = (uint8)(uiChance % DAYS_IN_WEEK);
		psDest->uiDays = (uint8)(((DAYS_BUT_TWO << uiSooner) | (DAYS_BUT_TWO >> (DAYS_IN_WEEK - uiSooner))) & DAYS_ALL);
		psDest->uiFrom = (uint16)((iShift == 0) ? 7 * 60 : 19 * 60);
		psDest->uiTo = (uint16)((iShift == 0) ? 17 * 60 : 5 * 60);
		break;
	case WS_Counter:
		psDest->uiDays = (uint8)(DAYS_ALL & ~(1 << (uiChance % DAYS_IN_WEEK)));
		psDest->uiFrom = (uint16)((iShift == 0) ? 7 * 60 : 15 * 60);
		psDest->uiTo = (uint16)(psDest->uiFrom + 8 * 60 + 15);
		break;
	case WS_ShopDay:
		psDest->uiDays = (uint8)(DAYS_ALL & ~(1 << (uiChance % DAYS_IN_WEEK)));
		psDest->uiFrom = (uint16)(9 * 60 + 15 * (uiChance % 7));
		psDest->uiTo = (uint16)(psDest->uiFrom + 9 * 60);
		break;
	case WS_Late:
		psDest->uiDays = (uint8)(DAYS_ALL & ~(1 << (uiChance % 5)));
		psDest->uiFrom = (uint16)(16 * 60 + 30 * (uiChance % 5));
		psDest->uiTo = (uint16)((psDest->uiFrom + 8 * 60 + 30) % MINUTES_IN_DAY);
		break;
	default:
		psDest->uiFrom = (uint16)(8 * 60 + 15 * (uiChance % 8));
		psDest->uiTo = (uint16)(psDest->uiFrom + 8 * 60 + 15 * ((uiChance >> 8) % 7));
		break;
	}
}

