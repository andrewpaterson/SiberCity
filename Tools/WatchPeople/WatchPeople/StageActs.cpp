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
#include <string.h>
#include "SiberCityLib/StandingHabits.h"
#include "SiberCityLib/WorkMovements.h"
#include "StageActs.h"


static const SStageAct	gasOwnActs[] =
{
	{SG_GettingAbout,	AK_Go,		"walking",						PERSON_POSE(CPO_Walking, PAR_Down),			TH_None,		SH_None,		NULL},
	{SG_GettingAbout,	AK_Go,		"walking, hands in pockets",	PERSON_POSE(CPO_Walking, PAR_InPockets),	TH_None,		SH_None,		NULL},
	{SG_GettingAbout,	AK_Go,		"walking, hand to head",		PERSON_POSE(CPO_Walking, PAR_ToHead),		TH_None,		SH_None,		NULL},
	{SG_GettingAbout,	AK_Go,		"dawdling",						PERSON_POSE(CPO_Dawdling, PAR_Down),		TH_None,		SH_None,		NULL},
	{SG_GettingAbout,	AK_Go,		"dawdling, hands in pockets",	PERSON_POSE(CPO_Dawdling, PAR_InPockets),	TH_None,		SH_None,		NULL},
	{SG_GettingAbout,	AK_Go,		"dawdling, hand to head",		PERSON_POSE(CPO_Dawdling, PAR_ToHead),		TH_None,		SH_None,		NULL},
	{SG_GettingAbout,	AK_Go,		"running",						PERSON_POSE(CPO_Running, PAR_Down),			TH_None,		SH_None,		NULL},
	{SG_GettingAbout,	AK_Go,		"running, arms forward",		PERSON_POSE(CPO_Running, PAR_Forward),		TH_None,		SH_None,		NULL},
	{SG_GettingAbout,	AK_Go,		"walking, head bowed",			PERSON_POSE(CPO_Dawdling, PAR_Folded),		TH_None,		SH_None,		NULL},

	{SG_Carrying,		AK_Go,		"a baby",						PERSON_POSE(CPO_Walking, PAR_Forward),		TH_BabyHeld,	SH_None,		NULL},
	{SG_Carrying,		AK_Go,		"food",							PERSON_POSE(CPO_Walking, PAR_Forward),		TH_Food,		SH_None,		NULL},
	{SG_Carrying,		AK_Go,		"a meal",						PERSON_POSE(CPO_Walking, PAR_Forward),		TH_Meal,		SH_None,		NULL},
	{SG_Carrying,		AK_Go,		"a bag",						PERSON_POSE(CPO_Walking, PAR_Forward),		TH_Bag,			SH_None,		NULL},
	{SG_Carrying,		AK_Go,		"rubbish",						PERSON_POSE(CPO_Walking, PAR_Forward),		TH_Rubbish,		SH_None,		NULL},
	{SG_Carrying,		AK_Go,		"a sack",						PERSON_POSE(CPO_Walking, PAR_Forward),		TH_Sack,		SH_None,		NULL},
	{SG_Carrying,		AK_Go,		"washing",						PERSON_POSE(CPO_Walking, PAR_Forward),		TH_Washing,		SH_None,		NULL},
	{SG_Carrying,		AK_Go,		"a drink",						PERSON_POSE(CPO_Walking, PAR_Forward),		TH_Drink,		SH_None,		NULL},
	{SG_Carrying,		AK_Go,		"a bag, at a run",				PERSON_POSE(CPO_Running, PAR_Forward),		TH_Bag,			SH_None,		NULL},
	{SG_Carrying,		AK_Go,		"a medic's bag, at a run",		PERSON_POSE(CPO_Running, PAR_Forward),		TH_MedicBag,	SH_None,		NULL},

	{SG_Standing,		AK_Wait,	"waiting",						PERSON_POSE(CPO_Standing, PAR_Down),		TH_None,		SH_None,		NULL},
	{SG_Standing,		AK_Wait,	"waiting with a bag",			PERSON_POSE(CPO_Standing, PAR_Forward),		TH_Bag,			SH_None,		NULL},
	{SG_Standing,		AK_Habit,	"shifting their feet",			PERSON_POSE(CPO_Standing, PAR_Down),		TH_None,		SH_ShiftFeet,	NULL},
	{SG_Standing,		AK_Habit,	"hands into pockets",			PERSON_POSE(CPO_Standing, PAR_Down),		TH_None,		SH_Hands,		NULL},
	{SG_Standing,		AK_Habit,	"rubbing their neck",			PERSON_POSE(CPO_Standing, PAR_Down),		TH_None,		SH_Neck,		NULL},
	{SG_Standing,		AK_Habit,	"looking round",				PERSON_POSE(CPO_Standing, PAR_Down),		TH_None,		SH_Look,		NULL},
	{SG_Standing,		AK_Habit,	"reaching",						PERSON_POSE(CPO_Standing, PAR_Down),		TH_None,		SH_Reach,		NULL},
	{SG_Standing,		AK_Habit,	"crouching",					PERSON_POSE(CPO_Standing, PAR_Down),		TH_None,		SH_Crouch,		NULL},
	{SG_Standing,		AK_Habit,	"a step forward and back",		PERSON_POSE(CPO_Standing, PAR_Down),		TH_None,		SH_Step,		NULL},
	{SG_Standing,		AK_Smoking,	"smoking",						PERSON_POSE(CPO_Standing, PAR_Down),		TH_None,		SH_None,		NULL},
	{SG_Standing,		AK_Smoking,	"smoking against a wall",		PERSON_POSE(CPO_Leaning, PAR_Down),			TH_None,		SH_None,		NULL},
	{SG_Standing,		AK_Talking,	"talking",						PERSON_POSE(CPO_Standing, PAR_Down),		TH_None,		SH_None,		NULL},
	{SG_Standing,		AK_Stand,	"head bowed",					PERSON_POSE(CPO_Standing, PAR_Folded),		TH_None,		SH_None,		NULL},
	{SG_Standing,		AK_Stand,	"holding somebody",				PERSON_POSE(CPO_Standing, PAR_Embracing),	TH_None,		SH_None,		NULL},
	{SG_Standing,		AK_Stand,	"leaning",						PERSON_POSE(CPO_Leaning, PAR_Down),			TH_None,		SH_None,		NULL},
	{SG_Standing,		AK_Stand,	"leaning, hands in pockets",	PERSON_POSE(CPO_Leaning, PAR_InPockets),	TH_None,		SH_None,		NULL},

	{SG_Armed,			AK_Stand,	"aiming a pistol",				PERSON_POSE(CPO_Standing, PAR_Down),		TH_Pistol,		SH_None,		NULL},
	{SG_Armed,			AK_Stand,	"aiming a taser",				PERSON_POSE(CPO_Standing, PAR_Down),		TH_Taser,		SH_None,		NULL},
	{SG_Armed,			AK_Stand,	"firing a shotgun",				PERSON_POSE(CPO_Standing, PAR_Down),		TH_Shotgun,		SH_None,		NULL},
	{SG_Armed,			AK_Stand,	"firing an automatic",			PERSON_POSE(CPO_Standing, PAR_Down),		TH_Automatic,	SH_None,		NULL},
	{SG_Armed,			AK_Stand,	"firing rubber bullets",		PERSON_POSE(CPO_Standing, PAR_Down),		TH_RubberGun,	SH_None,		NULL},
	{SG_Armed,			AK_Stand,	"an automatic held low",		PERSON_POSE(CPO_Standing, PAR_Down),		TH_AutomaticLow,	SH_None,		NULL},
	{SG_Armed,			AK_Go,	"walking, automatic low",		PERSON_POSE(CPO_Walking, PAR_Down),			TH_AutomaticLow,	SH_None,		NULL},
	{SG_Armed,			AK_Stand,	"raising a knife",				PERSON_POSE(CPO_Standing, PAR_Down),		TH_Knife,		SH_None,		NULL},
	{SG_Armed,			AK_Stand,	"raising a pipe",				PERSON_POSE(CPO_Standing, PAR_Down),		TH_Pipe,		SH_None,		NULL},
	{SG_Armed,			AK_Stand,	"down, hands over their head",	PERSON_POSE(CPO_Crouching, PAR_ToHead),		TH_None,		SH_None,		NULL},
};


//What animals do as well that people don't do in some way of their own.
static const uint8		gauiSharedTasks[] = { CTA_Doze, CTA_Tend, CTA_Leave, CTA_Linger };


#define OWN_ACTS		(sizeof(gasOwnActs) / sizeof(SStageAct))
#define WORK_ACTS		(WV_Max - 1)
#define SHARED_TASKS	(sizeof(gauiSharedTasks) / sizeof(uint8))


//////////////////////////////////////////////////////////////////////////
//
// What's done at work comes after the rest, and then the tasks: people's own, then being with someone, then those that animals do too.
//
//////////////////////////////////////////////////////////////////////////
size NumStageActs(void) { return OWN_ACTS + WORK_ACTS + PTA_Num + 1 + SHARED_TASKS; }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SStageAct GetStageAct(size uiAct)
{
	SStageAct	sAct;
	size		uiTask;

	if (uiAct < OWN_ACTS)
	{
		return gasOwnActs[uiAct];
	}
	if (uiAct < OWN_ACTS + WORK_ACTS)
	{
		sAct.uiGroup = SG_Working;
		sAct.uiKind = AK_Work;
		sAct.uiPose = PERSON_POSE(CPO_Standing, PAR_Forward);
		sAct.eThing = TH_None;
		sAct.uiHabit = (uint8)(uiAct - OWN_ACTS + 1);
		sAct.psTask = NULL;
		sAct.szName = GetWorkMovementName((EWorkMovement)sAct.uiHabit);
		return sAct;
	}
	uiTask = uiAct - OWN_ACTS - WORK_ACTS;
	sAct.uiGroup = SG_Tasks;
	sAct.uiKind = AK_Task;
	sAct.uiPose = PERSON_POSE(CPO_Standing, PAR_Down);
	sAct.eThing = TH_None;
	sAct.uiHabit = SH_None;
	if (uiTask < PTA_Num)
	{
		sAct.psTask = &gasPersonTasks[uiTask];
	}
	else
	{
		sAct.psTask = (uiTask == PTA_Num) ? &gsPersonSeekOut : &gasCreatureTasks[gauiSharedTasks[uiTask - PTA_Num - 1]];
	}
	sAct.szName = sAct.psTask->szName;
	return sAct;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* GetStageGroupName(uint8 uiGroup)
{
	static const char* const	aszNames[SG_Max] = { "Getting about", "Carrying", "Standing", "Armed", "Working", "Tasks" };

	return aszNames[uiGroup];
}


//////////////////////////////////////////////////////////////////////////
//
// The first whose name is that or, if there's none, that has it somewhere in it.  NumStageActs if there's none of those either.
//
//////////////////////////////////////////////////////////////////////////
size FindStageAct(const char* szName)
{
	size	ui;

	for (ui = 0; ui < NumStageActs(); ui++)
	{
		if (strcmp(GetStageAct(ui).szName, szName) == 0)
		{
			return ui;
		}
	}
	for (ui = 0; ui < NumStageActs(); ui++)
	{
		if (strstr(GetStageAct(ui).szName, szName) != NULL)
		{
			return ui;
		}
	}
	return NumStageActs();
}


//////////////////////////////////////////////////////////////////////////
//
// Some tasks have the same name, as eating what somebody else has cooked does.  Those after the first are numbered.
//
//////////////////////////////////////////////////////////////////////////
void AppendActName(CChars* pszDest, size uiAct)
{
	const char*	szName;
	size		ui;
	int32		iSame;

	szName = GetStageAct(uiAct).szName;
	iSame = 1;
	for (ui = 0; ui < uiAct; ui++)
	{
		iSame += ((GetStageAct(ui).uiGroup == GetStageAct(uiAct).uiGroup) && (strcmp(GetStageAct(ui).szName, szName) == 0)) ? 1 : 0;
	}
	pszDest->Append(szName);
	if (iSame > 1)
	{
		pszDest->Append(" (")->Append(iSame)->Append(")");
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What a step of a task is, in a word or two.
//
//////////////////////////////////////////////////////////////////////////
const char* GetTaskActName(uint8 uiAct)
{
	switch (uiAct)
	{
	case TA_Do:				return "at it";
	case TA_Go:				return "on their way";
	case TA_Wait:			return "in the queue";
	case TA_Find:			return "looking for somewhere";
	case TA_Take:			return "taking it";
	case TA_PutIn:			return "putting it in";
	case TA_PickUp:
	case PAC_PickUp:		return "picking it up";
	case TA_PutDown:
	case PAC_Drop:			return "putting it down";
	case TA_Make:			return "making it";
	case TA_Use:			return "using it up";
	case TA_Change:			return "changing it";
	case PAC_Dress:
	case PAC_DressForPost:	return "dressing";
	case PAC_Pay:			return "paying";
	case PAC_Buy:			return "buying";
	case PAC_Unpack:		return "unpacking";
	case PAC_Litter:		return "done with it";
	case PAC_EmptyBin:		return "emptying the bin";
	case PAC_Gather:		return "gathering the washing";
	case PAC_Serve:
	case PAC_ServeDrink:	return "being served";
	case PAC_TakeUp:		return "picking them up";
	case PAC_SetDown:		return "setting them down";
	case PAC_PickPocket:	return "picking a pocket";
	case PAC_Hit:			return "hitting";
	case PAC_Tell:			return "telling";
	case PAC_Catch:			return "catching them";
	default:				return "seeing to it";
	}
}

