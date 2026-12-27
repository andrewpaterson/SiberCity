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
#ifndef __STANDING_HABITS_H__
#define __STANDING_HABITS_H__
#include "BaseLib/Int32Vec3.h"
#include "BaseLib/PrimitiveTypes.h"


#define HABIT_AFTER			60		//Ticks that somebody's stood for before they do any of these,
#define HABIT_ROUND			320		//and that they do one of them in, or two if they've had enough.
#define HABIT_TURN_APART	160		//At least, between one look to the side and the next.


//What people do while they stand and wait.
enum EStandingHabit
{
	SH_None,
	SH_ShiftFeet,
	SH_Hands,		//Into their pockets, or out if that's where they are.
	SH_Neck,		//They rub it.
	SH_Look,		//To where what they wait for comes from.
	SH_Reach,		//For what's on sale.
	SH_Crouch,
	SH_Step,		//Forward and back again.

	SH_Max,
};


//Somebody who stands.
struct SIdler
{
	uint16	uiWho;
	uint32	uiTick;			//Now,
	uint32	uiStood;		//and how many they've stood for.
	uint8	uiScales;		//SCreature's.
	bool	bChild;
	bool	bStraight;		//They're a guard, or have their hands full.
	bool	bLate;
	bool	bBuying;		//They're in a queue for something that's sold.
	bool	bFedUp;			//Nearly out of patience.
};


//What they do at this moment.
struct SHabitNow
{
	uint8	uiHabit;		//EStandingHabit.
	int32	iInto;			//Ticks since it began,
	int32	iTicks;			//and how long it takes.
	uint32	uiChance;		//For whatever else is to be chosen about it, the same for as long as it lasts.
};


bool	FindStandingHabit(const SIdler* psIdler, SHabitNow* psDest);
void	ShowStandingHabit(const SHabitNow* psHabit, uint8 uiLook, uint8* puiPose, SInt32Vec3* psPlace, uint8* puiFacing, uint32* puiWalked);
bool	IsDrawingOnSmoke(uint16 uiWho, uint32 uiTick);
uint8	GetTalkArms(uint16 uiWho, bool bFirst, uint32 uiSince);


#endif // __STANDING_HABITS_H__

