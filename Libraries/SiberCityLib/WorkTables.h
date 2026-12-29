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
#ifndef __WORK_TABLES_H__
#define __WORK_TABLES_H__
#include "ProceduralLib/BehaviourTimetable.h"


#define WORK_KIND_NONE		0xff
#define WORK_SHIFTS_MOST	4
#define NIGHT_FROM			(23 * 60 + 15)		//When a shop's evening is over, for whoever's there by night.


//When somewhere's worked.
enum EWorkShifts
{
	WS_Office,		//By day, and not at the weekend.
	WS_Early,		//The same, from before the rest come in.
	WS_Evening,		//After they've gone.
	WS_Always,		//By day and by night all week, so there are two posts at each place.
	WS_Round,		//The same with never a gap: four, two of them by night, with half of the week each.
	WS_Night,		//The same, only by night: two, with half of the week each.
	WS_Counter,		//A shop's, from early until late, so there are two again, and it's shut one day a week.
	WS_ShopDay,		//The same but for one of them, by day.
	WS_Late,		//The same, from the afternoon until the small hours.
	WS_Stall,		//The same, from before midday until the evening, or later by the bars and the subway: iShift is 1 for those.
};


//Somewhere that someone works: at one kind of thing in one kind of room.
struct SWorkKind
{
	uint8		uiRoom;			//ERoomKind,
	uint8		uiHome;			//and the EHomeKind that it's in, HK_None for any.
	uint16		uiProp;			//PR_Max for whoever drives.
	const char*	szName;			//Whoever works there.
	uint8		uiRank;			//Those above 0 are filled from the ranks below of the same firm.
	uint16		uiTask;
	uint8		uiDress;		//EPersonDress.
	uint8		uiShifts;		//EWorkShifts.
	uint16		uiWageLeast;	//A day.
	uint16		uiWageMost;
	uint8		uiMost;			//In one firm, or in the building if it's everybody's room.  0 for as many as there are places.
	uint8		uiOpens;		//EShopService that's to be had while they're there, SV_None for none.
	uint8		uiMovement;		//EWorkMovement that's seen of them while they're at it, WV_None if they only stand or sit there.
};


uint8				FindWorkKind(uint8 uiRoom, uint8 uiHome, uint16 uiProp);
uint8				FindDriverKind(uint8 uiHome, uint8 uiVehicle);
uint8				FindWorkKindOf(uint16 uiTask);
uint8				FindWorkKindIn(uint8 uiDress);
const SWorkKind*	GetWorkKind(uint8 uiKind);
uint8				NumWorkKinds(void);
bool				IsStaffRoom(uint8 uiRoom);
int32				NumWorkShifts(uint8 uiShifts);
void				MakeWorkHours(STimetableEntry* psDest, uint8 uiShifts, int32 iShift, uint32 uiChance);


#endif // __WORK_TABLES_H__

