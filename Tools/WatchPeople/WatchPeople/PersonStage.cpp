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
#include "BaseLib/IntegerHelper.h"
#include "SiberCityLib/CitySimulation.h"
#include "SiberCityLib/PeopleShown.h"
#include "SiberCityLib/StandingHabits.h"
#include "SiberCityLib/WorkMovements.h"
#include "PersonStage.h"


#define STAGE_RESTS			((size)-1)
#define STAGE_REST_TICKS	20		//Between one time through a task and the next.
#define STAGE_GO_FAR		(3 * PATTERN_SIZE * WALK_UNITS)	//That's as far as anywhere is, or twice it at a run.
#define STAGE_LEAST_TICKS	STEP_BRIEF_TICKS	//The least that can be seen of a step.
#define STAGE_MOST_TICKS	100		//And all that's shown of one that takes hours.
#define STAGE_STOOD			2000	//Ticks that whoever waits has stood for already.
#define STAGE_HABIT_ROUND	120		//Ticks from one time that a habit is shown to the next,
#define STAGE_HABIT_TICKS	80		//and how long each is.

//As the likes of a chair and of a bed are in the city.
#define SEAT_AHEAD			96		//WALK_UNITS from where somebody stands to where they sit,
#define SEAT_HALF			64
#define SEAT_HIGH			128
#define BED_AHEAD			224		//or lie.
#define BED_HALF_WIDE		160
#define BED_HALF_LONG		288
#define BED_HIGH			192


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool IsGoing(const STaskStep* psStep) { return psStep->uiAct == TA_Go; }


//////////////////////////////////////////////////////////////////////////
//
// Whether they're on something at a step.
//
//////////////////////////////////////////////////////////////////////////
static bool IsOnSeat(const STaskStep* psStep)
{
	uint8	uiLegs;

	uiLegs = (uint8)(psStep->uiPose & CREATURE_LEGS);
	return !IsGoing(psStep) && ((uiLegs == CPO_Sitting) || (uiLegs == CPO_Lying));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPersonStage::Init(void)
{
	msPerson.uiPerson = 0;
	msPerson.eAge = AG_Grown;
	msPerson.bWoman = false;
	msPerson.eDress = PDR_Street;
	msPerson.iPace = (PACE_SLOWEST + PACE_FASTEST) / 2;
	msPerson.bGiven = false;
	muiSide = CS_East;
	mcSeatSteps.Init();
	msAct = GetStageAct(0);
	Restart();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPersonStage::Kill(void)
{
	mcSeatSteps.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPersonStage::SetAct(size uiAct)
{
	msAct = GetStageAct(uiAct);
	Restart();
}


//////////////////////////////////////////////////////////////////////////
//
// They go on with what they were doing.
//
//////////////////////////////////////////////////////////////////////////
void CPersonStage::SetPerson(const SStagePerson* psPerson)
{
	EPersonDress	eDressed;

	eDressed = (meDressed == msPerson.eDress) ? psPerson->eDress : meDressed;
	msPerson = *psPerson;
	Dress(eDressed);
	Show();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPersonStage::SetSide(uint8 uiSide)
{
	muiSide = uiSide;
	if ((msAct.uiKind == AK_Task) || (msAct.uiKind == AK_Work))
	{
		Restart();
		return;
	}
	muiFacing = uiSide;
	Show();
}


SStagePerson* CPersonStage::GetPerson(void) { return &msPerson; }
SStageAct* CPersonStage::GetAct(void) { return &msAct; }
uint8 CPersonStage::GetSide(void) { return muiSide; }
EPersonDress CPersonStage::GetDressed(void) { return meDressed; }
uint32 CPersonStage::GetTick(void) { return muiTick; }
SPersonShown* CPersonStage::GetShown(void) { return &msShown; }
SStageSeat* CPersonStage::GetSeat(void) { return mbSeat ? &msSeat : NULL; }


//////////////////////////////////////////////////////////////////////////
//
// Whoever has nothing on for a part of what they do has a towel, as in the viewer's picture of whoever's chosen.  Only somebody
// grown who's been chosen with nothing on is without one.
//
//////////////////////////////////////////////////////////////////////////
void CPersonStage::Dress(EPersonDress eDress)
{
	bool	bBare;

	bBare = (eDress == PDR_Bare) && (msPerson.eDress == PDR_Bare) && (msPerson.eAge >= AG_Grown);
	meDressed = eDress;
	if (msPerson.bGiven && (eDress == msPerson.eDress))
	{
		msWear = msPerson.sGiven;
		return;
	}
	MakePersonWear(&msWear, msPerson.uiPerson, msPerson.eAge, msPerson.bWoman);
	DressPerson(&msWear, msPerson.uiPerson, msPerson.eAge, ((eDress == PDR_Bare) && !bBare) ? PDR_Wash : eDress);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPersonStage::Restart(void)
{
	muiTick = 0;
	muiFacing = muiSide;
	msPlace.Init(WALK_UNITS / 2, WALK_UNITS / 2, 0);
	muiWalked = 0;
	meCarried = msAct.eThing;
	mbSeat = false;
	mbOn = false;
	miInto = 0;
	miTicks = 0;
	muiStep = 0;
	mcSeatSteps.Make(1);
	Dress(msPerson.eDress);
	if (msAct.uiKind == AK_Task)
	{
		BeginStep();
	}
	else if ((msAct.uiKind == AK_Work) && IsWorkSitting((EWorkMovement)msAct.uiHabit))
	{
		msSeat.uiLegs = CPO_Sitting;
		msSeat.uiFacing = muiFacing;
		msSeat.iHigh = SEAT_HIGH;
		msSeat.sPlace = msPlace;
		msSeat.sHalf.Init(SEAT_HALF, SEAT_HALF);
		mbSeat = true;
		mbOn = true;
	}
	Show();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPersonStage::Tick(void)
{
	muiTick++;
	if (msAct.uiKind == AK_Go)
	{
		Go(GetPace(msAct.uiPose));
	}
	else if (msAct.uiKind == AK_Task)
	{
		NextStep();
	}
	Show();
}


//////////////////////////////////////////////////////////////////////////
//
// It all comes from the ticks, so it's done again up to the one before.
//
//////////////////////////////////////////////////////////////////////////
void CPersonStage::TickBack(void)
{
	uint32	uiTicks;
	uint32	ui;

	uiTicks = (muiTick == 0) ? 0 : muiTick - 1;
	Restart();
	for (ui = 0; ui < uiTicks; ui++)
	{
		Tick();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int32 CPersonStage::GetPace(uint8 uiPose)
{
	return ((uiPose & CREATURE_LEGS) == CPO_Running) ? msPerson.iPace * RUN_FASTER : msPerson.iPace;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPersonStage::Go(int32 iFar)
{
	SInt32Vec2	sStep;

	sStep = GetSideStep((ECitySide)muiFacing);
	msPlace.x += sStep.x * iFar;
	msPlace.y += sStep.y * iFar;
	muiWalked += (uint32)iFar;
}


//////////////////////////////////////////////////////////////////////////
//
// NULL while they rest.
//
//////////////////////////////////////////////////////////////////////////
const STaskStep* CPersonStage::GetStep(void)
{
	return (muiStep == STAGE_RESTS) ? NULL : &msAct.psTask->asSteps[muiStep];
}


//////////////////////////////////////////////////////////////////////////
//
// Whatever they're to be on once they've got there is there from when they set out.  They set out to their right, unless
// it's the first time, or they'd walk through what they were on.
//
//////////////////////////////////////////////////////////////////////////
void CPersonStage::BeginStep(void)
{
	const STaskStep*	psStep;
	int32				iPace;
	int32				iFar;

	psStep = GetStep();
	miInto = 0;
	if (psStep == NULL)
	{
		miTicks = STAGE_REST_TICKS;
		mbOn = false;
		return;
	}
	if (IsGoing(psStep))
	{
		iPace = GetPace(psStep->uiPose);
		iFar = STAGE_GO_FAR * iPace / msPerson.iPace;
		miTicks = iFar / iPace;
		muiFacing = (uint8)((muiWalked == 0) ? muiFacing : ((muiFacing + 1) & (CS_Max - 1)));
		muiWalked = 0;
		mbOn = false;
		mbSeat = false;
		PlaceSeat(muiStep + 1, miTicks * iPace);
		return;
	}
	miTicks = Greater(STAGE_LEAST_TICKS, Lesser(GetStepTicks(psStep), STAGE_MOST_TICKS));
	if (!mbSeat)
	{
		PlaceSeat(muiStep, 0);
	}
	mbOn = IsOnSeat(psStep);
	if (mbOn && (msSeat.uiLegs != (psStep->uiPose & CREATURE_LEGS)))
	{
		PlaceSeat(muiStep, 0);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The seat or the bed that's got onto at a step or at one soon after it, before they go anywhere else, iAhead of where they
// are.  They turn round to sit, and lie across the way that they came.
//
//////////////////////////////////////////////////////////////////////////
void CPersonStage::PlaceSeat(size uiStep, int32 iAhead)
{
	const STaskStep*	psStep;
	SInt32Vec2			sStep;
	bool				bLies;
	bool				bAcross;
	size				ui;

	for (ui = uiStep; ui < msAct.psTask->uiSteps; ui++)
	{
		psStep = &msAct.psTask->asSteps[ui];
		if (IsGoing(psStep))
		{
			return;
		}
		if (IsOnSeat(psStep))
		{
			sStep = GetSideStep((ECitySide)muiFacing);
			bLies = (psStep->uiPose & CREATURE_LEGS) == CPO_Lying;
			bAcross = (muiFacing == CS_East) || (muiFacing == CS_West);
			iAhead += bLies ? BED_AHEAD : SEAT_AHEAD;
			msSeat.uiLegs = (uint8)(psStep->uiPose & CREATURE_LEGS);
			msSeat.uiFacing = (uint8)((muiFacing + (bLies ? 1 : 2)) & (CS_Max - 1));
			msSeat.iHigh = bLies ? BED_HIGH : SEAT_HIGH;
			msSeat.sPlace.Init(msPlace.x + sStep.x * iAhead, msPlace.y + sStep.y * iAhead, bLies ? BED_HIGH : 0);
			msSeat.sHalf.Init(SEAT_HALF, SEAT_HALF);
			if (bLies)
			{
				msSeat.sHalf.Init(bAcross ? BED_HALF_WIDE : BED_HALF_LONG, bAcross ? BED_HALF_LONG : BED_HALF_WIDE);
			}
			mbSeat = true;
			return;
		}
		if ((psStep->uiFlags & TS_LAST) != 0)
		{
			return;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A tick of a task.
//
//////////////////////////////////////////////////////////////////////////
void CPersonStage::NextStep(void)
{
	const STaskStep*	psStep;

	psStep = GetStep();
	if ((psStep != NULL) && IsGoing(psStep) && (miInto < miTicks))
	{
		Go(GetPace(psStep->uiPose));
	}
	miInto++;
	if (miInto > miTicks)
	{
		EndStep();
		BeginStep();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Only what can be seen of what a step does is done.
//
//////////////////////////////////////////////////////////////////////////
void CPersonStage::EndStep(void)
{
	const STaskStep*	psStep;

	psStep = GetStep();
	if (psStep == NULL)
	{
		muiStep = 0;
		meCarried = TH_None;
		mbSeat = false;
		Dress(msPerson.eDress);
		return;
	}
	meCarried = GetCarriedAfter(psStep);
	if (psStep->uiAct == PAC_Dress)
	{
		Dress((EPersonDress)psStep->uiState);
	}
	else if (psStep->uiAct == PAC_DressForPost)
	{
		Dress(PDR_Work);
	}
	muiStep++;
	if (((psStep->uiFlags & TS_LAST) != 0) || (muiStep == msAct.psTask->uiSteps))
	{
		muiStep = STAGE_RESTS;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EPersonThing CPersonStage::GetCarriedAfter(const STaskStep* psStep)
{
	switch (psStep->uiAct)
	{
	case TA_Take:
	case TA_PickUp:
	case TA_Make:
	case TA_Change:
		return GetThingOf(psStep->uiItem, psStep->uiState);
	case PAC_Serve:
		return TH_Meal;
	case PAC_ServeDrink:
		return TH_Drink;
	case PAC_Buy:
	case PAC_Pack:
		return TH_Bag;
	case PAC_EmptyBin:
		return TH_Sack;
	case PAC_Gather:
		return TH_Washing;
	case PAC_PickUp:
		return TH_Rubbish;
	case PAC_TakeUp:
		return TH_BabyHeld;
	case TA_PutIn:
	case TA_PutDown:
	case TA_Use:
	case PAC_Unpack:
	case PAC_Drop:
	case PAC_Drank:
	case PAC_SetDown:
		return TH_None;
	default:
		return meCarried;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// How they're drawn now, as CCityBehaviour::GetShown would have it.
//
//////////////////////////////////////////////////////////////////////////
void CPersonStage::Show(void)
{
	SWorkMoment	sWork;
	uint8		uiPose;
	bool		bGoes;

	msShown.psWear = &msWear;
	msShown.sPlace = msPlace;
	msShown.uiWalked = muiWalked;
	msShown.iStorey = 0;
	msShown.bRaised = false;
	msShown.uiFacing = muiFacing;
	msShown.eCarried = meCarried;
	msShown.bBaby = false;
	msShown.bInside = false;
	msShown.bOn = mbOn;
	msShown.uiSmoke = SK_None;
	msShown.bHeld = false;
	msShown.sHeldFrom.Init(0, 0, 0);
	uiPose = msAct.uiPose;
	switch (msAct.uiKind)
	{
	case AK_Wait:
		ShowWaiting(&uiPose);
		break;
	case AK_Habit:
		ShowHabit(&uiPose);
		break;
	case AK_Smoking:
		ShowSmoke(&uiPose);
		break;
	case AK_Talking:
		uiPose = PERSON_POSE(CPO_Standing, GetTalkArms((uint16)msPerson.uiPerson, true, muiTick));
		break;
	case AK_Task:
		ShowStep(&uiPose);
		break;
	default:
		break;
	}
	msShown.ePose = GetArmedPose(msShown.eCarried, GetPoseOf(uiPose));
	if (msAct.uiKind == AK_Work)
	{
		sWork = GetWorkMoment((EWorkMovement)msAct.uiHabit, 0, muiTick);
		msShown.ePose = sWork.ePose;
		msShown.eCarried = sWork.eThing;
	}
	bGoes = (msAct.uiKind == AK_Task) && (GetStep() != NULL) && IsGoing(GetStep());
	if ((msAct.uiKind == AK_Task) && mcSeatSteps.Move(0, (int32)muiTick, 0, msShown.bOn, bGoes, &msShown.sPlace, &msShown.uiFacing, &msShown.uiWalked))
	{
		msShown.ePose = GetPoseOf((uint8)PERSON_POSE(CPO_Walking, (msShown.eCarried == TH_None) ? PAR_Down : PAR_Forward));
		msShown.uiSmoke = SK_None;
		msShown.bOn = false;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPersonStage::ShowStep(uint8* puiPose)
{
	const STaskStep*	psStep;

	psStep = GetStep();
	if (psStep == NULL)
	{
		return;
	}
	*puiPose = psStep->uiPose;
	if ((psStep->uiFlags & TS_HOLDS) != 0)
	{
		msShown.eCarried = TH_BabyHeld;
	}
	if (IsGoing(psStep))
	{
		if (msShown.eCarried != TH_None)
		{
			*puiPose = PERSON_POSE(*puiPose & CREATURE_LEGS, PAR_Forward);
		}
		return;
	}
	if (mbOn)
	{
		msShown.sPlace = msSeat.sPlace;
		msShown.uiFacing = msSeat.uiFacing;
		return;
	}
	if (msShown.eCarried == TH_BabyHeld)
	{
		*puiPose = PERSON_POSE(*puiPose & CREATURE_LEGS, PAR_Forward);
	}
	if ((psStep->uiAct == TA_Do) && (msAct.psTask == &gasPersonTasks[PTA_Smoke - CTA_Own]))
	{
		ShowSmoke(puiPose);
	}
	else if (psStep->uiAct == TA_Wait)
	{
		ShowWaiting(puiPose);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// They do what somebody of their number would who has stood for a good while.
//
//////////////////////////////////////////////////////////////////////////
void CPersonStage::ShowWaiting(uint8* puiPose)
{
	SIdler		sIdler;
	SHabitNow	sHabit;

	sIdler.uiWho = (uint16)msPerson.uiPerson;
	sIdler.uiTick = muiTick;
	sIdler.uiStood = STAGE_STOOD + muiTick;
	sIdler.uiScales = (uint8)HashMix32(msPerson.uiPerson);
	sIdler.bChild = msPerson.eAge == AG_Child;
	sIdler.bStraight = msShown.eCarried != TH_None;
	sIdler.bLate = false;
	sIdler.bBuying = false;
	sIdler.bFedUp = false;
	if (FindStandingHabit(&sIdler, &sHabit))
	{
		ShowStandingHabit(&sHabit, CS_Max, puiPose, &msShown.sPlace, &msShown.uiFacing, &msShown.uiWalked);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPersonStage::ShowHabit(uint8* puiPose)
{
	SHabitNow	sHabit;

	sHabit.uiHabit = msAct.uiHabit;
	sHabit.iInto = (int32)(muiTick % STAGE_HABIT_ROUND) - (STAGE_HABIT_ROUND - STAGE_HABIT_TICKS);
	sHabit.iTicks = STAGE_HABIT_TICKS;
	sHabit.uiChance = muiTick / STAGE_HABIT_ROUND;		//To the one side and then to the other.
	if (sHabit.iInto >= 0)
	{
		ShowStandingHabit(&sHabit, CS_Max, puiPose, &msShown.sPlace, &msShown.uiFacing, &msShown.uiWalked);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPersonStage::ShowSmoke(uint8* puiPose)
{
	bool	bDraws;

	bDraws = IsDrawingOnSmoke((uint16)msPerson.uiPerson, muiTick);
	msShown.uiSmoke = (uint8)(bDraws ? SK_AtMouth : SK_InHand);
	*puiPose = PERSON_POSE(*puiPose & CREATURE_LEGS, bDraws ? PAR_ToHead : PAR_Down);
}


//////////////////////////////////////////////////////////////////////////
//
// Such as "step 8 of 11, at it, 20 minutes in the city".  Nothing if it isn't a task.
//
//////////////////////////////////////////////////////////////////////////
void CPersonStage::AppendStep(CChars* pszDest)
{
	const STaskStep*	psStep;
	int32				iMinutes;

	if (msAct.uiKind != AK_Task)
	{
		return;
	}
	psStep = GetStep();
	if (psStep == NULL)
	{
		pszDest->Append("done, and then again");
		return;
	}
	pszDest->Append("step ")->Append((int32)muiStep + 1)->Append(": ")->Append(GetTaskActName(psStep->uiAct));
	iMinutes = (GetStepTicks(psStep) + TICKS_IN_MINUTE - 1) / TICKS_IN_MINUTE;
	if (iMinutes != 0)
	{
		pszDest->Append(", ")->Append(iMinutes)->Append((iMinutes == 1) ? " minute in the city" : " minutes in the city");
	}
}

