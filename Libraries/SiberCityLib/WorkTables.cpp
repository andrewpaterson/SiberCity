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
	//Room.				Thing.				Who.						Rank.	Task.				Dress.			Shifts.		Wage.			Most.
	{RK_Reception,		PR_SwivelChair,		"a guard",					0,		PTA_Rounds,			PDR_Work,		WS_Always,	75,		110,	1},
	{RK_Toilets,		PR_RowOfBasins,		"a cleaner",				0,		PTA_Rounds,			PDR_Work,		WS_Evening,	50,		80,		2},
	{RK_Canteen,		PR_ServingCounter,	"a canteen cook",			0,		PTA_Work,			PDR_Work,		WS_Early,	60,		95,		0},
	{RK_Employment,		PR_SwivelChair,		"an employment clerk",		0,		PTA_WorkAtDesk,		PDR_Office,		WS_Office,	90,		140,	0},
	{RK_PostRoom,		PR_SortingTable,	"a post clerk",				0,		PTA_Work,			PDR_Work,		WS_Early,	65,		100,	0},
	{RK_Archive,		PR_SteelChair,		"an archivist",				0,		PTA_WorkAtDesk,		PDR_Office,		WS_Office,	75,		115,	0},
	{RK_Office,			PR_SwivelChair,		"a clerk",					0,		PTA_WorkAtDesk,		PDR_Office,		WS_Office,	95,		170,	0},
	{RK_OpenOffice,		PR_SwivelChair,		"a clerk",					0,		PTA_WorkAtDesk,		PDR_Office,		WS_Office,	80,		150,	0},
	{RK_Terminals,		PR_SwivelChair,		"a terminal operator",		0,		PTA_WorkAtDesk,		PDR_Office,		WS_Office,	65,		110,	0},
	{RK_Supervisor,		PR_HighBackedChair,	"a supervisor",				1,		PTA_WorkAtDesk,		PDR_Office,		WS_Office,	140,	230,	0},
	{RK_Secretary,		PR_SwivelChair,		"a secretary",				1,		PTA_WorkAtDesk,		PDR_Office,		WS_Office,	110,	180,	0},
	{RK_Manager,		PR_HighBackedChair,	"a manager",				2,		PTA_WorkAtDesk,		PDR_Office,		WS_Office,	240,	950,	0},
	{RK_Operators,		PR_SwivelChair,		"a computer operator",		1,		PTA_WorkAtDesk,		PDR_Office,		WS_Always,	110,	190,	0},
	{RK_Operators,		PR_SteelChair,		"a tape clerk",				0,		PTA_Work,			PDR_Office,		WS_Always,	75,		120,	0},
	{RK_Exchange,		PR_SwivelChair,		"a telephonist",			0,		PTA_WorkAtDesk,		PDR_Office,		WS_Always,	70,		115,	0},
	{RK_Exchange,		PR_SteelChair,		"an exchange engineer",		1,		PTA_Rounds,			PDR_Work,		WS_Always,	110,	190,	0},
	{RK_Agency,			PR_HighBackedChair,	"an agent",					0,		PTA_WorkAtDesk,		PDR_Office,		WS_Office,	100,	400,	0},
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
	return (uiShifts == WS_Always) ? WORK_SHIFTS_MOST : 1;
}


//////////////////////////////////////////////////////////////////////////
//
// The hours of one post, which uiChance varies a little.  The second shift is the night's.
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
	default:
		psDest->uiFrom = (uint16)(8 * 60 + 15 * (uiChance % 8));
		psDest->uiTo = (uint16)(psDest->uiFrom + 8 * 60 + 15 * ((uiChance >> 8) % 7));
		break;
	}
}

