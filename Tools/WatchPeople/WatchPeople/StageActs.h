/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela SiberCity

Codaphela SiberCity is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela SiberCity is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela SiberCity.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#ifndef __STAGE_ACTS_H__
#define __STAGE_ACTS_H__
#include "BaseLib/Chars.h"
#include "ProceduralLib/PersonTasks.h"
#include "SiberCityLib/PersonThings.h"


//What there's a heading for in the list of what can be watched.
enum EStageGroup
{
	SG_GettingAbout,
	SG_Carrying,
	SG_Standing,
	SG_Armed,
	SG_Working,
	SG_Tasks,		//What people do in the city, by the very steps that they do it in.

	SG_Max,
};


enum EStageKind
{
	AK_Go,			//On and on, in the act's pose.
	AK_Stand,		//Only that pose.
	AK_Wait,		//All that somebody does who waits, when they'd do it.
	AK_Habit,		//One of those things, again and again.
	AK_Smoking,
	AK_Talking,
	AK_Work,
	AK_Task,
};


//Something to be watched.
struct SStageAct
{
	uint8				uiGroup;	//EStageGroup.
	uint8				uiKind;		//EStageKind.
	const char*			szName;
	uint8				uiPose;		//PERSON_POSE.
	EPersonThing		eThing;
	uint8				uiHabit;	//EStandingHabit, or EWorkMovement for AK_Work.
	const STaskKind*	psTask;
};


size			NumStageActs(void);
SStageAct		GetStageAct(size uiAct);
const char*		GetStageGroupName(uint8 uiGroup);
size			FindStageAct(const char* szName);

void			AppendActName(CChars* pszDest, size uiAct);
const char*		GetTaskActName(uint8 uiAct);


#endif // __STAGE_ACTS_H__

