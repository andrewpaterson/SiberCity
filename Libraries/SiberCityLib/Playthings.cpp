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
//////////////////////////////////////////////////////////////////////////
//
// What children play on in a playground: where they are at each thing, and how they swing, climb, slide and throw.
//
//////////////////////////////////////////////////////////////////////////
#include <stdlib.h>
#include "BaseLib/IntegerHelper.h"
#include "CitySides.h"
#include "CityUnits.h"
#include "Playthings.h"
#include "Props.h"
#include "RoomSpots.h"
#include "TableRows.h"


#define QUARTER			(WALK_UNITS / 4)
#define SWING_TICKS		44		//There and back.
#define SWING_FAR		6		//Quarters of a fine cell, each way.
#define TYRE_FAR		3
#define SWING_APART		17		//Ticks that each is behind the one beside it.
#define SHOT_BOUNCES	12		//Ticks between one bounce of a ball and the next,
#define SHOT_DRIBBLES	60		//until they take aim,
#define SHOT_AIMS		10		//throw,
#define SHOT_FLIES		18		//have it go in,
#define SHOT_FALLS		10		//and fall,
#define SHOT_ROLLS		22		//and come back to them,
#define SHOT_HOLDS		20		//for a moment.
#define BALL_HAND		11		//Quarters of a fine cell over the ground, in a hand by their hip,
#define BALL_OVER		24		//over their head,
#define BALL_HOOP		42		//and at the hoop.
#define BALL_ARC		14		//How much higher than straight there it goes.
#define BALL_AHEAD		4
#define HOOP_OUT		19		//From its back, along its middle,
#define HOOP_ALONG		16
#define SHOT_LEFT		10		//and where they throw from.
#define SHOT_RIGHT		22
#define SHOT_OUT		44


//One stretch of the way round something, in quarters of a fine cell ahead, to the right and up.
struct SPlayLeg
{
	uint8		uiTicks;
	int8		aiFrom[3];
	int8		aiTo[3];
	EPersonPose	ePose;
	uint8		uiTurn;
	bool		bWalks;
};


static const SPlaything	gasPlaythings[] =
{
//	 Prop					Along, out, high;	near along, near out, near side;	faces;	use
	{PR_Swings,			{{17, 16, 0,	17, 34, CS_South,	CS_South,	SU_Sit},
						 {32, 16, 0,	32, 34, CS_South,	CS_South,	SU_Sit},
						 {46, 16, 0,	46, 34, CS_South,	CS_South,	SU_Sit}}},
	{PR_Slide,			{{1, 16, 0,		-2, 12, CS_West,	CS_East,	SU_In},
						 {1, 16, 0,		-2, 20, CS_West,	CS_East,	SU_In},
						 {0, 0, 0,	0, 0, 0,	0,	SU_Floor}}},
	{PR_ScrapClimber,	{{18, 47, 0,	16, 50, CS_South,	CS_North,	SU_In},
						 {18, 47, 0,	22, 50, CS_South,	CS_North,	SU_In},
						 {53, 48, 2,	53, 58, CS_South,	CS_South,	SU_Sit}}},		//On its tyre.
	{PR_BasketballHoop,	{{SHOT_LEFT, SHOT_OUT, 0,	SHOT_LEFT, SHOT_OUT, CS_South,	CS_North,	SU_Stand},
						 {SHOT_RIGHT, SHOT_OUT, 0,	SHOT_RIGHT, SHOT_OUT, CS_South,	CS_North,	SU_Stand},
						 {0, 0, 0,	0, 0, 0,	0,	SU_Floor}}},
};


//Up the ladder, along the top, down, and back round its side.
static const SPlayLeg	gasSlideLegs[] =
{
	{8,		{-6, 0, 0},		{-2, 0, 0},		PO_Walking,				0,	true},
	{30,	{-2, 0, 0},		{2, 0, 27},		PO_StandingReaching,	0,	false},
	{10,	{2, 0, 27},		{12, 0, 27},	PO_Walking,				0,	true},
	{9,		{15, 0, 20},	{16, 0, 20},	PO_Sitting,				0,	false},
	{14,	{16, 0, 20},	{57, 0, -5},	PO_Sitting,				0,	false},
	{8,		{60, 0, 0},		{60, 0, 0},		PO_Standing,			0,	false},
	{6,		{60, 0, 0},		{60, 14, 0},	PO_Running,				1,	true},
	{34,	{60, 14, 0},	{-6, 14, 0},	PO_Running,				2,	true},
	{6,		{-6, 14, 0},	{-6, 0, 0},		PO_Running,				3,	true},
	{25,	{-6, 0, 0},		{-6, 0, 0},		PO_Standing,			0,	false},
};


//The same, but down the sheet that leans on its side, and round by its front.
static const SPlayLeg	gasClimberLegs[] =
{
	{8,		{-6, 0, 0},		{-1, 0, 0},		PO_Walking,				0,	true},
	{30,	{-1, 0, 0},		{12, 0, 24},	PO_StandingReaching,	0,	false},
	{8,		{12, 0, 24},	{22, 0, 24},	PO_Walking,				0,	true},
	{22,	{22, 0, 24},	{22, 0, 24},	PO_StandingHandsUp,		2,	false},
	{8,		{22, 0, 24},	{26, 12, 24},	PO_Walking,				1,	true},
	{7,		{26, 15, 17},	{26, 15, 17},	PO_Sitting,				1,	false},
	{12,	{26, 15, 17},	{26, 42, -5},	PO_Sitting,				1,	false},
	{6,		{26, 45, 0},	{26, 45, 0},	PO_Standing,			1,	false},
	{6,		{26, 45, 0},	{14, 45, 0},	PO_Running,				2,	true},
	{14,	{14, 45, 0},	{14, 20, 0},	PO_Running,				3,	true},
	{14,	{14, 20, 0},	{-6, 8, 0},		PO_Running,				2,	true},
	{4,		{-6, 8, 0},		{-6, 0, 0},		PO_Running,				3,	true},
	{11,	{-6, 0, 0},		{-6, 0, 0},		PO_Standing,			0,	false},
};


//How far out a swing is as it leaves its middle, a tick at a time, in 64ths of the farthest.
static const uint8		gauiSwing[SWING_TICKS / 4 + 1] = {0, 9, 18, 27, 35, 42, 48, 54, 58, 62, 63, 64};


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
const SPlaything* FindPlaything(uint16 uiProp)
{
	size	ui;

	for (ui = 0; ui < NUM_ROWS(gasPlaythings); ui++)
	{
		if (gasPlaythings[ui].uiProp == uiProp)
		{
			return &gasPlaythings[ui];
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static uint32 GetRound(const SPlayLeg* psLegs, size uiLegs)
{
	uint32	uiTicks;
	size	ui;

	uiTicks = 0;
	for (ui = 0; ui < uiLegs; ui++)
	{
		uiTicks += psLegs[ui].uiTicks;
	}
	return uiTicks;
}
static uint32 GetShotRound(void) { return SHOT_DRIBBLES + SHOT_AIMS + SHOT_FLIES + SHOT_FALLS + SHOT_ROLLS + SHOT_HOLDS; }


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
uint32 GetPlayRound(uint16 uiProp)
{
	switch (uiProp)
	{
	case PR_Slide:			return GetRound(gasSlideLegs, NUM_ROWS(gasSlideLegs));
	case PR_ScrapClimber:	return GetRound(gasClimberLegs, NUM_ROWS(gasClimberLegs));
	case PR_BasketballHoop:	return GetShotRound();
	default:				return SWING_TICKS;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static int32 GetPart(int32 iFrom, int32 iTo, int32 iPart, int32 iOf) { return iFrom + (iTo - iFrom) * iPart / iOf; }
static SInt32Vec3 GetBetween(SInt32Vec3 sFrom, SInt32Vec3 sTo, int32 iPart, int32 iOf)
{
	return SInt32Vec3(GetPart(sFrom.x, sTo.x, iPart, iOf), GetPart(sFrom.y, sTo.y, iPart, iOf), GetPart(sFrom.z, sTo.z, iPart, iOf));
}
static int32 GetArc(int32 iPart, int32 iOf) { return BALL_ARC * QUARTER * 4 * iPart * (iOf - iPart) / (iOf * iOf); }


//////////////////////////////////////////////////////////////////////////
//
// Two who go round something are half of it apart, so that they're never on its ladder at once.
//
//////////////////////////////////////////////////////////////////////////
static void GoRound(const SPlayLeg* psLegs, size uiLegs, uint8 uiPlace, uint32 uiTick, SPlayMoment* psDest)
{
	SInt32Vec3	sFrom;
	SInt32Vec3	sTo;
	uint32		uiRound;

	uiRound = GetRound(psLegs, uiLegs);
	uiTick = (uiTick + uiPlace * uiRound / 2) % uiRound;
	for (; uiTick >= psLegs->uiTicks; psLegs++)
	{
		uiTick -= psLegs->uiTicks;
		psDest->uiWalked += psLegs->bWalks ? (uint32)((abs(psLegs->aiTo[0] - psLegs->aiFrom[0]) + abs(psLegs->aiTo[1] - psLegs->aiFrom[1])) * QUARTER) : 0;
	}
	sFrom.Init(psLegs->aiFrom[0] * QUARTER, psLegs->aiFrom[1] * QUARTER, psLegs->aiFrom[2] * QUARTER);
	sTo.Init(psLegs->aiTo[0] * QUARTER, psLegs->aiTo[1] * QUARTER, psLegs->aiTo[2] * QUARTER);
	psDest->sFrom = GetBetween(sFrom, sTo, (int32)uiTick, psLegs->uiTicks);
	psDest->uiWalked += psLegs->bWalks ? (uint32)(abs(psDest->sFrom.x - sFrom.x) + abs(psDest->sFrom.y - sFrom.y)) : 0;
	psDest->ePose = psLegs->ePose;
	psDest->uiTurn = psLegs->uiTurn;
}


//////////////////////////////////////////////////////////////////////////
//
// Forward and back, a little higher at each end.
//
//////////////////////////////////////////////////////////////////////////
static void Swing(int32 iFar, uint8 uiPlace, uint32 uiTick, SPlayMoment* psDest)
{
	int32	iHalf;
	int32	iAt;
	int32	iOut;

	iHalf = SWING_TICKS / 2;
	iAt = (int32)((uiTick + uiPlace * SWING_APART) % SWING_TICKS);
	iOut = iAt % iHalf;
	iOut = gauiSwing[(iOut <= iHalf / 2) ? iOut : iHalf - iOut];
	psDest->sFrom.x = iOut * iFar * QUARTER / 64 * ((iAt < iHalf) ? 1 : -1);
	psDest->sFrom.z = iOut * iOut / 64 * iFar * QUARTER / 64 / 3;
	psDest->ePose = (iAt < iHalf) ? PO_SittingForward : PO_Sitting;
}


//////////////////////////////////////////////////////////////////////////
//
// They bounce the ball, throw it so that it falls through the hoop, and have it back.
//
//////////////////////////////////////////////////////////////////////////
static void Shoot(uint8 uiPlace, uint32 uiTick, SPlayMoment* psDest)
{
	SInt32Vec3	sHand;
	SInt32Vec3	sOver;
	SInt32Vec3	sHoop;
	SInt32Vec3	sFloor;
	int32		iAt;
	int32		iLow;

	iAt = (int32)((uiTick + uiPlace * GetShotRound() / 2) % GetShotRound());
	sHand.Init(BALL_AHEAD * QUARTER, QUARTER, BALL_HAND * QUARTER);
	sOver.Init(QUARTER, 0, BALL_OVER * QUARTER);
	sHoop.Init((SHOT_OUT - HOOP_OUT) * QUARTER, (HOOP_ALONG - ((uiPlace == 0) ? SHOT_LEFT : SHOT_RIGHT)) * QUARTER, BALL_HOOP * QUARTER);
	sFloor.Init(sHoop.x, sHoop.y, 0);
	psDest->bBall = true;
	psDest->ePose = PO_StandingForward;
	psDest->sBall = sHand;
	if (iAt < SHOT_DRIBBLES)
	{
		iLow = SHOT_BOUNCES - abs(iAt % SHOT_BOUNCES * 2 - SHOT_BOUNCES);		//None of it in their hand, and the whole on the ground.
		psDest->ePose = (iLow * 2 < SHOT_BOUNCES) ? PO_StandingForward : PO_StandingReaching;
		psDest->sBall.z -= sHand.z * iLow * iLow / (SHOT_BOUNCES * SHOT_BOUNCES);
		return;
	}
	iAt -= SHOT_DRIBBLES;
	if (iAt < SHOT_AIMS)
	{
		psDest->ePose = PO_StandingHandsUp;
		psDest->sBall = GetBetween(sHand, sOver, iAt, SHOT_AIMS);
		return;
	}
	iAt -= SHOT_AIMS;
	if (iAt < SHOT_FLIES)
	{
		psDest->ePose = PO_StandingHandsUp;
		psDest->sBall = GetBetween(sOver, sHoop, iAt, SHOT_FLIES);
		psDest->sBall.z += GetArc(iAt, SHOT_FLIES);
		return;
	}
	iAt -= SHOT_FLIES;
	if (iAt < SHOT_FALLS)
	{
		psDest->ePose = PO_Standing;
		psDest->sBall = GetBetween(sHoop, sFloor, iAt * iAt, SHOT_FALLS * SHOT_FALLS);
		return;
	}
	iAt -= SHOT_FALLS;
	if (iAt < SHOT_ROLLS)
	{
		psDest->ePose = (iAt * 2 > SHOT_ROLLS) ? PO_StandingReaching : PO_Standing;
		psDest->sBall = GetBetween(sFloor, sHand, iAt, SHOT_ROLLS);
		psDest->sBall.z += GetArc(iAt, SHOT_ROLLS);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
SPlayMoment GetPlayMoment(uint16 uiProp, uint8 uiPlace, uint32 uiTick)
{
	SPlayMoment	sMoment;

	sMoment.sFrom.Init(0, 0, 0);
	sMoment.sBall.Init(0, 0, 0);
	sMoment.ePose = PO_Sitting;
	sMoment.uiTurn = 0;
	sMoment.uiWalked = 0;
	sMoment.bBall = false;
	if (uiProp == PR_Slide)
	{
		GoRound(gasSlideLegs, NUM_ROWS(gasSlideLegs), uiPlace, uiTick, &sMoment);
	}
	else if ((uiProp == PR_ScrapClimber) && (uiPlace < 2))
	{
		GoRound(gasClimberLegs, NUM_ROWS(gasClimberLegs), uiPlace, uiTick, &sMoment);
	}
	else if (uiProp == PR_BasketballHoop)
	{
		Shoot(uiPlace, uiTick, &sMoment);
	}
	else
	{
		Swing((uiProp == PR_Swings) ? SWING_FAR : TYRE_FAR, uiPlace, uiTick, &sMoment);
	}
	return sMoment;
}


//////////////////////////////////////////////////////////////////////////
//
// Where that is, for somebody who got on at sBody and looked uiFacing's way.
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec3 GetPlayPlace(SInt32Vec3 sBody, uint8 uiFacing, SInt32Vec3 sFrom)
{
	SInt32Vec2	sAhead;
	SInt32Vec2	sRight;

	sAhead = GetSideStep((ECitySide)uiFacing);
	sRight = GetSideStep((ECitySide)((uiFacing + 1) & (CS_Max - 1)));
	return SInt32Vec3(sBody.x + sAhead.x * sFrom.x + sRight.x * sFrom.y, sBody.y + sAhead.y * sFrom.x + sRight.y * sFrom.y, sBody.z + sFrom.z);
}
