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
#include "WorkMovements.h"


//For so many ticks, of which there are 20 in a second.
struct SWorkStep
{
	EPersonPose		ePose;
	EPersonThing	eThing;
	uint8			uiTicks;
};


struct SWorkSteps
{
	const char*			szName;
	const SWorkStep*	asSteps;
	uint8				uiSteps;
};


static const SWorkStep	gasNoWork[] = {{PO_StandingForward, TH_None, 20}};


static const SWorkStep	gasTyping[] =
{
	{PO_SittingTypingLeft, TH_None, 3}, {PO_SittingTypingRight, TH_None, 3}, {PO_SittingTypingLeft, TH_None, 4}, {PO_SittingTypingRight, TH_None, 3},
	{PO_SittingTypingLeft, TH_None, 3}, {PO_SittingTypingRight, TH_None, 5}, {PO_SittingTypingLeft, TH_None, 3}, {PO_SittingTypingRight, TH_None, 3},
	{PO_SittingTypingLeft, TH_None, 3}, {PO_SittingForward, TH_None, 16},
	{PO_SittingTypingRight, TH_None, 4}, {PO_SittingTypingLeft, TH_None, 3}, {PO_SittingTypingRight, TH_None, 3}, {PO_SittingTypingLeft, TH_None, 5},
	{PO_SittingTypingRight, TH_None, 3}, {PO_SittingForward, TH_None, 9},
};


static const SWorkStep	gasServing[] =
{
	{PO_StandingHolding, TH_Parcel, 16}, {PO_StandingOffering, TH_Parcel, 14}, {PO_StandingOffering, TH_None, 5}, {PO_StandingHolding, TH_None, 6}, {PO_Standing, TH_None, 24},
};


static const SWorkStep	gasServingDrinks[] =
{
	{PO_StandingPanHigh, TH_Bottle, 18}, {PO_Standing, TH_None, 8}, {PO_StandingHolding, TH_Drink, 9}, {PO_StandingOffering, TH_Drink, 14}, {PO_StandingOffering, TH_None, 5},
	{PO_Standing, TH_None, 22},
};


static const SWorkStep	gasCooking[] =
{
	{PO_StandingPanLow, TH_Pan, 9}, {PO_StandingPanHigh, TH_Pan, 2}, {PO_StandingPanHigh, TH_PanTossed, 5}, {PO_StandingPanLow, TH_Pan, 7}, {PO_StandingPanHigh, TH_Pan, 2},
	{PO_StandingPanHigh, TH_PanTossed, 5}, {PO_StandingPanLow, TH_Pan, 22},
};


static const SWorkStep	gasHammering[] =
{
	{PO_StandingHammerHigh, TH_HammerUp, 6}, {PO_StandingHammerHalf, TH_HammerHalf, 1}, {PO_StandingHammerLow, TH_HammerDown, 5}, {PO_StandingHammerHalf, TH_HammerHalf, 3},
	{PO_StandingHammerHigh, TH_HammerUp, 6}, {PO_StandingHammerHalf, TH_HammerHalf, 1}, {PO_StandingHammerLow, TH_HammerDown, 5}, {PO_StandingHammerHalf, TH_HammerHalf, 3},
	{PO_StandingHammerHigh, TH_HammerUp, 6}, {PO_StandingHammerHalf, TH_HammerHalf, 1}, {PO_StandingHammerLow, TH_HammerDown, 18}, {PO_StandingHammerHalf, TH_HammerHalf, 4},
};


//They look at the work with the mask up, nod it down, and weld twice.
static const SWorkStep	gasWelding[] =
{
	{PO_StoopingWelding, TH_Torch, 22}, {PO_StoopingWelding, TH_TorchReady, 7}, {PO_StoopingWelding, TH_TorchBright, 2}, {PO_StoopingWelding, TH_TorchLit, 2}, {PO_StoopingWelding, TH_TorchDim, 2},
	{PO_StoopingWelding, TH_TorchBright, 2}, {PO_StoopingWelding, TH_TorchDim, 1}, {PO_StoopingWelding, TH_TorchLit, 3}, {PO_StoopingWelding, TH_TorchBright, 2}, {PO_StoopingWelding, TH_TorchLit, 2},
	{PO_StoopingWelding, TH_TorchDim, 2}, {PO_StoopingWelding, TH_TorchLit, 2}, {PO_StoopingWelding, TH_TorchBright, 2}, {PO_StoopingWelding, TH_TorchDim, 2}, {PO_StoopingWelding, TH_TorchReady, 8},
	{PO_StoopingWelding, TH_TorchBright, 2}, {PO_StoopingWelding, TH_TorchDim, 1}, {PO_StoopingWelding, TH_TorchLit, 3}, {PO_StoopingWelding, TH_TorchBright, 2}, {PO_StoopingWelding, TH_TorchLit, 2},
	{PO_StoopingWelding, TH_TorchDim, 2}, {PO_StoopingWelding, TH_TorchLit, 2}, {PO_StoopingWelding, TH_TorchBright, 2}, {PO_StoopingWelding, TH_TorchDim, 2}, {PO_StoopingWelding, TH_TorchLit, 2},
	{PO_StoopingWelding, TH_TorchDim, 2}, {PO_StoopingWelding, TH_TorchBright, 2}, {PO_StoopingWelding, TH_TorchDim, 1}, {PO_StoopingWelding, TH_TorchReady, 6},
};


static const SWorkStep	gasPullingLever[] =
{
	{PO_StandingPulling, TH_None, 14}, {PO_StandingPanHigh, TH_None, 2}, {PO_StandingPanLow, TH_None, 16}, {PO_StandingPanHigh, TH_None, 2}, {PO_StandingPulling, TH_None, 6},
	{PO_Standing, TH_None, 20},
};


static const SWorkStep	gasAssembling[] =
{
	{PO_StandingHolding, TH_None, 7}, {PO_StandingWritingOut, TH_None, 5}, {PO_StandingWritingIn, TH_None, 4}, {PO_StandingWritingOut, TH_None, 8}, {PO_StandingHolding, TH_None, 4},
	{PO_StandingHammerLow, TH_None, 10}, {PO_StandingWritingIn, TH_None, 6}, {PO_StandingWritingOut, TH_None, 4}, {PO_StandingWritingIn, TH_None, 12},
};


static const SWorkStep	gasWriting[] =
{
	{PO_StandingWritingIn, TH_Board, 3}, {PO_StandingWritingOut, TH_Board, 3}, {PO_StandingWritingIn, TH_Board, 3}, {PO_StandingWritingOut, TH_Board, 4}, {PO_StandingWritingIn, TH_Board, 3},
	{PO_StandingWritingOut, TH_Board, 3}, {PO_StandingWritingIn, TH_Board, 26}, {PO_StandingWritingOut, TH_Board, 3}, {PO_StandingWritingIn, TH_Board, 3}, {PO_StandingWritingOut, TH_Board, 3},
	{PO_StandingWritingIn, TH_Board, 14},
};


//Round three times, and a rest.
static const SWorkStep	gasWiping[] =
{
	{PO_StoopingWipingNear, TH_Cloth, 3}, {PO_StoopingWipingOut, TH_Cloth, 3}, {PO_StoopingWipingFar, TH_Cloth, 3}, {PO_StoopingWipingIn, TH_Cloth, 3},
	{PO_StoopingWipingNear, TH_Cloth, 3}, {PO_StoopingWipingOut, TH_Cloth, 3}, {PO_StoopingWipingFar, TH_Cloth, 3}, {PO_StoopingWipingIn, TH_Cloth, 3},
	{PO_StoopingWipingNear, TH_Cloth, 3}, {PO_StoopingWipingOut, TH_Cloth, 3}, {PO_StoopingWipingFar, TH_Cloth, 3}, {PO_StoopingWipingIn, TH_Cloth, 3},
	{PO_StoopingWipingNear, TH_Cloth, 14},
};


static const SWorkStep	gasStacking[] =
{
	{PO_StandingHolding, TH_Parcel, 12}, {PO_StandingOffering, TH_Parcel, 3}, {PO_StandingLifting, TH_Parcel, 10}, {PO_StandingLifting, TH_None, 5}, {PO_StandingOffering, TH_None, 3},
	{PO_Standing, TH_None, 14},
};


static const SWorkStep	gasTending[] =
{
	{PO_BendingTending, TH_None, 14}, {PO_BendingTendingOut, TH_None, 9}, {PO_BendingTending, TH_None, 6}, {PO_BendingTendingUp, TH_None, 12}, {PO_BendingTending, TH_None, 10},
	{PO_BendingTendingOut, TH_None, 16}, {PO_BendingTending, TH_None, 8},
};


//They look at what's in front of them, take some of it and put it in their mouth, three times and not quite alike.
static const SWorkStep	gasEating[] =
{
	{PO_SittingForward, TH_None, 26}, {PO_SittingReaching, TH_None, 6}, {PO_SittingToHead, TH_None, 12},
	{PO_SittingForward, TH_None, 34}, {PO_SittingReaching, TH_None, 5}, {PO_SittingToHead, TH_None, 14},
	{PO_SittingForward, TH_None, 18}, {PO_SittingReaching, TH_None, 7}, {PO_SittingToHead, TH_None, 11},
};


//Something small's moved about on the ground, and then they're up with their arms in the air as it wins.
static const SWorkStep	gasPlaying[] =
{
	{PO_CrouchingForward, TH_None, 16}, {PO_CrouchingReaching, TH_None, 9}, {PO_CrouchingForward, TH_None, 6}, {PO_CrouchingReaching, TH_None, 14}, {PO_CrouchingForward, TH_None, 24},
	{PO_CrouchingReaching, TH_None, 5}, {PO_CrouchingForward, TH_None, 5}, {PO_CrouchingReaching, TH_None, 11}, {PO_StandingHandsUp, TH_None, 9}, {PO_StandingReaching, TH_None, 5},
	{PO_StandingHandsUp, TH_None, 8}, {PO_StandingReaching, TH_None, 12},
};


//Four times, and then they get their breath back.
static const SWorkStep	gasLifting[] =
{
	{PO_SittingForward, TH_None, 7}, {PO_SittingToHead, TH_None, 9}, {PO_SittingForward, TH_None, 7}, {PO_SittingToHead, TH_None, 9}, {PO_SittingForward, TH_None, 8},
	{PO_SittingToHead, TH_None, 10}, {PO_SittingForward, TH_None, 9}, {PO_SittingToHead, TH_None, 12}, {PO_SittingForward, TH_None, 5}, {PO_Sitting, TH_None, 50},
};


static const SWorkStep	gasPool[] =
{
	{PO_StandingHolding, TH_CueUp, 40}, {PO_StoopingWipingNear, TH_Cue, 12}, {PO_StoopingWipingIn, TH_Cue, 4}, {PO_StoopingWipingNear, TH_Cue, 8}, {PO_StoopingWipingFar, TH_Cue, 12},
	{PO_StandingHolding, TH_CueUp, 64}, {PO_StoopingWipingNear, TH_Cue, 16}, {PO_StoopingWipingFar, TH_Cue, 14}, {PO_StandingHolding, TH_CueUp, 30},
};


#define WORK_STEPS(x)	x, (uint8)(sizeof(x) / sizeof(SWorkStep))


//In the order of EWorkMovement.
static const SWorkSteps	gasWorkMovements[WV_Max] =
{
	{"none", WORK_STEPS(gasNoWork)},
	{"typing", WORK_STEPS(gasTyping)},
	{"serving", WORK_STEPS(gasServing)},
	{"serving drinks", WORK_STEPS(gasServingDrinks)},
	{"cooking", WORK_STEPS(gasCooking)},
	{"hammering", WORK_STEPS(gasHammering)},
	{"welding", WORK_STEPS(gasWelding)},
	{"pulling a lever", WORK_STEPS(gasPullingLever)},
	{"assembling", WORK_STEPS(gasAssembling)},
	{"writing on a board", WORK_STEPS(gasWriting)},
	{"wiping", WORK_STEPS(gasWiping)},
	{"stacking", WORK_STEPS(gasStacking)},
	{"tending", WORK_STEPS(gasTending)},
	{"eating", WORK_STEPS(gasEating)},
	{"playing", WORK_STEPS(gasPlaying)},
	{"lifting", WORK_STEPS(gasLifting)},
	{"playing pool", WORK_STEPS(gasPool)},
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* GetWorkMovementName(EWorkMovement eMovement) { return gasWorkMovements[eMovement].szName; }
bool IsWorkSitting(EWorkMovement eMovement) { return (eMovement == WV_Typing) || (eMovement == WV_Eating) || (eMovement == WV_Lifting); }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
uint32 GetWorkRound(EWorkMovement eMovement)
{
	const SWorkSteps*	psSteps;
	uint32				uiTicks;
	uint8				ui;

	psSteps = &gasWorkMovements[eMovement];
	uiTicks = 0;
	for (ui = 0; ui < psSteps->uiSteps; ui++)
	{
		uiTicks += psSteps->asSteps[ui].uiTicks;
	}
	return uiTicks;
}


//////////////////////////////////////////////////////////////////////////
//
// Everybody's at some point of it at tick 0 that comes from who they are, and nobody (uiWho 0) is at its beginning.
//
//////////////////////////////////////////////////////////////////////////
SWorkMoment GetWorkMoment(EWorkMovement eMovement, uint16 uiWho, uint32 uiTick)
{
	const SWorkSteps*	psSteps;
	uint32				uiRound;
	uint32				uiInto;
	uint8				ui;

	psSteps = &gasWorkMovements[eMovement];
	uiRound = GetWorkRound(eMovement);
	uiInto = (uiTick % uiRound + ((uiWho == 0) ? 0 : HashMix32(uiWho) % uiRound)) % uiRound;
	for (ui = 0; uiInto >= psSteps->asSteps[ui].uiTicks; ui++)
	{
		uiInto -= psSteps->asSteps[ui].uiTicks;
	}
	return {psSteps->asSteps[ui].ePose, psSteps->asSteps[ui].eThing};
}

