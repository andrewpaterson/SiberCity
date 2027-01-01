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
#include "BaseLib/IntegerHelper.h"
#include "ProceduralLib/PersonTasks.h"
#include "StandardLib/ObjectReader.h"
#include "StandardLib/ObjectWriter.h"
#include "CityFights.h"
#include "CityPassing.h"
#include "CityUnits.h"


#define FIGHT_ANGLES		16			//As many ways as the two can stand to each other.
#define FIGHT_HALF			115			//WALK_UNITS that each is from the middle of them,
#define FIGHT_HELD_HALF		160			//and when somebody has hold of them.
#define FIGHT_BEAT			22			//Ticks that a swing, a shove or a bit of circling takes.
#define FIGHT_TURN			7			//Ticks of circling until they're one of the FIGHT_ANGLES further.
#define FIGHT_HOMES			24			//WALK_UNITS that they get back to where it began by, when there's no room to go round.
#define FIGHT_SHUFFLE		10			//WALK_UNITS a tick, round each other,
#define FIGHT_LUNGE			26			//in a swing or a shove,
#define FIGHT_RUN			40			//and while one's still on their way to the other.
#define FIGHT_TOGETHER		48			//As near as this to where they'll stand, and they've come together,
#define FIGHT_COMES_MOST	40			//or after so many ticks.
#define MEETING_FAR			(TRAFFIC_CELL / 2)	//How far round about the two of them that's looked for.
#define SWING_FROM			4			//Ticks into it that an arm's out,
#define SWING_TO			11			//and that it's back.
#define SWING_FAR			60			//WALK_UNITS that somebody steps in to do it,
#define STRUCK_FAR			36			//and that whoever's hit goes back.
#define STRUCK_TO			17			//Ticks into it that they're over it.
#define SHOVE_FAR			80			//The same as SWING_FAR and STRUCK_FAR, for a shove.
#define SHOVED_FAR			90
#define SHOVE_MOVES			50			//How far the two of them get by one.
#define ROAD_NEAR			(7 * TRAFFIC_CELL / 4)	//How near a road has to be for them to end up in it,
#define ROAD_CHANCE			65			//and of 100, how often they do.
#define ROAD_AFTER			26			//Ticks until they go that way,
#define ROAD_LATEST			110			//and until it's too late to, as they'd not be out of it before the fight's over.
#define ROAD_SHOVE			13			//WALK_UNITS a tick, there and back.
#define ROAD_IN				40			//Ticks in it until they come back.
#define ROAD_CLEAR			70			//Ticks that nothing's to come by for, when they step off the kerb.
#define ROAD_WAITS			40			//Ticks that they're at the kerb for, if something does.
#define WALKED_ENOUGH		0x10000		//So that somebody who goes backwards doesn't get to less than none.


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityFights::Init(void)
{
	mpcWays = NULL;
	mpcPaths = NULL;
	mpcTraffic = NULL;
	mpcStanding = NULL;
	masFights.Init();
	muiNumber = 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityFights::Kill(void)
{
	masFights.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityFights::Make(CIndoorWays* pcWays, CFootPaths* pcPaths, CCityTraffic* pcTraffic, CStandingPlaces* pcStanding)
{
	mpcWays = pcWays;
	mpcPaths = pcPaths;
	mpcTraffic = pcTraffic;
	mpcStanding = pcStanding;
	masFights.ReInit();
}


//////////////////////////////////////////////////////////////////////////
//
// The fights that come after go by their numbers, so that the same fight goes the same way.  The fights that are seen aren't saved,
// but that is.
//
//////////////////////////////////////////////////////////////////////////
void CCityFights::SetNumber(uint32 uiNumber) { muiNumber = uiNumber; }
bool CCityFights::Write(CObjectWriter* pcFile) { return pcFile->WriteInt32(muiNumber); }
bool CCityFights::Read(CObjectReader* pcFile) { return pcFile->ReadInt32(&muiNumber); }


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
size CCityFights::Num(void) const { return masFights.NumElements(); }
SCityFight* CCityFights::Get(size uiFight) { return masFights.Get(uiFight); }
void CCityFights::Remove(size uiFight) { masFights.RemoveAt(uiFight, false); }


//////////////////////////////////////////////////////////////////////////
//
// The one that they're in, or NULL.
//
//////////////////////////////////////////////////////////////////////////
SCityFight* CCityFights::FindOf(uint16 uiWho)
{
	SCityFight*	psFight;
	size		ui;

	for (ui = 0; ui < masFights.NumElements(); ui++)
	{
		psFight = masFights.Get(ui);
		if ((psFight->asWho[0].uiWho == uiWho) || (psFight->asWho[1].uiWho == uiWho))
		{
			return psFight;
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// NULL if they aren't in any.
//
//////////////////////////////////////////////////////////////////////////
SCityFighter* CCityFights::FindFighter(uint16 uiWho)
{
	SCityFight*	psFight;

	psFight = FindOf(uiWho);
	return (psFight == NULL) ? NULL : &psFight->asWho[(psFight->asWho[0].uiWho == uiWho) ? 0 : 1];
}


//////////////////////////////////////////////////////////////////////////
//
// They're wherever they've got to, and whoever began it comes up to the other from there.
//
//////////////////////////////////////////////////////////////////////////
void CCityFights::Add(uint16 uiWho, uint16 uiOther, uint16 uiBegan, SPlace sPlace, SInt32Vec3 sFeet, SInt32Vec3 sOther)
{
	SCityFight	sFight;
	SInt32Vec2	sWay;
	SInt32Vec2	sFar;
	int32		iBest;
	int32		iAlong;
	int32		i;

	for (i = 0; i < 2; i++)
	{
		sFight.asWho[i].sFeet.Init((i == 0) ? sFeet.x : sOther.x, (i == 0) ? sFeet.y : sOther.y);
		sFight.asWho[i].uiWalked = WALKED_ENOUGH;
		sFight.asWho[i].uiWho = (i == 0) ? uiWho : uiOther;
		sFight.asWho[i].uiFacing = CS_North;
		sFight.asWho[i].uiPose = PERSON_POSE(CPO_Standing, PAR_Down);
	}

	//The nearest of the ways to how they are to each other now.
	sFar.Init(sOther.x - sFeet.x, sOther.y - sFeet.y);
	iBest = INT32_MIN;
	sFight.iAngle = 0;
	for (i = 0; i < FIGHT_ANGLES; i++)
	{
		sWay = GetApart(i, WALK_UNITS);
		iAlong = sWay.x * sFar.x + sWay.y * sFar.y;
		if (iAlong > iBest)
		{
			iBest = iAlong;
			sFight.iAngle = i;
		}
	}
	sWay = GetApart(sFight.iAngle, FIGHT_HALF);
	sFight.sMiddle.Init(sOther.x - sWay.x, sOther.y - sWay.y);
	sFight.sHome = sFight.sMiddle;
	sFight.sPlace = sPlace;
	sFight.iStorey = GetPlaceStorey(sPlace);
	sFight.iTicks = -1;
	sFight.iInRoad = 0;
	sFight.iWaited = 0;
	muiNumber++;
	sFight.uiNumber = muiNumber;
	sFight.uiBegan = uiBegan;
	sFight.uiRoad = FR_Never;
	sFight.uiToRoad = CS_North;
	sFight.uiMove = FM_Circle;
	sFight.uiStrikes = 0;
	sFight.bHeld = false;
	sFight.bVia = false;
	sFight.sVia = sFight.sMiddle;
	FindMeeting(&sFight);
	sFight.sHome = sFight.sMiddle;
	FindRoad(&sFight);
	FaceBoth(&sFight);
	masFights.Add(&sFight);
}


//////////////////////////////////////////////////////////////////////////
//
// Where both get to with nothing in between, nearest to whoever's gone for.  If there isn't anywhere, whoever began it goes round.
//
//////////////////////////////////////////////////////////////////////////
void CCityFights::FindMeeting(SCityFight* psFight)
{
	SInt32Vec2	sOne;
	SInt32Vec2	sOther;
	SInt32Vec2	sWay;
	SInt32Vec2	sMiddle;
	SInt32Vec2	sHalf;
	int32		iMost;
	int32		iFar;
	int32		iBest;
	int32		iAngle;
	int32		x;
	int32		y;

	sOne = psFight->asWho[0].sFeet;
	sOther = psFight->asWho[1].sFeet;
	sHalf.Init((sOne.x + sOther.x) / 2, (sOne.y + sOther.y) / 2);
	iMost = Greater(abs(sOne.x - sOther.x), abs(sOne.y - sOther.y)) / 2 + MEETING_FAR;
	iBest = INT32_MAX;
	for (y = -iMost; y <= iMost; y += WALK_UNITS)
	{
		for (x = -iMost; x <= iMost; x += WALK_UNITS)
		{
			sMiddle.Init(sHalf.x + x, sHalf.y + y);
			for (iAngle = 0; iAngle < FIGHT_ANGLES; iAngle++)
			{
				sWay = GetApart(iAngle, FIGHT_HALF);
				iFar = GetPassFar(SInt32Vec3(sMiddle.x - sWay.x, sMiddle.y - sWay.y, 0), SInt32Vec3(sOne.x, sOne.y, 0)) + 2 * GetPassFar(SInt32Vec3(sMiddle.x + sWay.x, sMiddle.y + sWay.y, 0), SInt32Vec3(sOther.x, sOther.y, 0));
				if ((iFar < iBest) && CanBothGetTo(psFight, sMiddle, iAngle))
				{
					iBest = iFar;
					psFight->sMiddle = sMiddle;
					psFight->iAngle = iAngle;
				}
			}
		}
	}
	if (iBest == INT32_MAX)
	{
		FindWayRound(psFight, iMost);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The shortest way round a corner, to beside whoever's gone for, who stays where they are.  It's left as it was if there's none.
//
//////////////////////////////////////////////////////////////////////////
void CCityFights::FindWayRound(SCityFight* psFight, int32 iMost)
{
	SInt32Vec2	sOne;
	SInt32Vec2	sOther;
	SInt32Vec2	sWay;
	SInt32Vec2	sMiddle;
	SInt32Vec2	sBeside;
	SInt32Vec2	sVia;
	int32		iFar;
	int32		iBest;
	int32		iAngle;
	int32		x;
	int32		y;

	sOne = psFight->asWho[0].sFeet;
	sOther = psFight->asWho[1].sFeet;
	iBest = INT32_MAX;
	for (iAngle = 0; iAngle < FIGHT_ANGLES; iAngle++)
	{
		sWay = GetApart(iAngle, FIGHT_HALF);
		sMiddle.Init(sOther.x - sWay.x, sOther.y - sWay.y);
		sBeside.Init(sMiddle.x - sWay.x, sMiddle.y - sWay.y);
		if (!CanBothBe(psFight, sMiddle, iAngle))
		{
			continue;
		}
		for (y = -iMost; y <= iMost; y += WALK_UNITS)
		{
			for (x = -iMost; x <= iMost; x += WALK_UNITS)
			{
				sVia.Init((sOne.x + sOther.x) / 2 + x, (sOne.y + sOther.y) / 2 + y);
				iFar = GetPassFar(SInt32Vec3(sOne.x, sOne.y, 0), SInt32Vec3(sVia.x, sVia.y, 0)) + GetPassFar(SInt32Vec3(sVia.x, sVia.y, 0), SInt32Vec3(sBeside.x, sBeside.y, 0));
				if ((iFar < iBest) && CanComeBy(psFight, sVia) && CanGetTo(psFight, sOne, sVia) && CanGetTo(psFight, sVia, sBeside))
				{
					iBest = iFar;
					psFight->sMiddle = sMiddle;
					psFight->iAngle = iAngle;
					psFight->sVia = sVia;
					psFight->bVia = true;
				}
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityFights::Tick(void)
{
	size	ui;

	for (ui = 0; ui < masFights.NumElements(); ui++)
	{
		PassFight(masFights.Get(ui));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A twentieth of a second.
//
//////////////////////////////////////////////////////////////////////////
void CCityFights::PassFight(SCityFight* psFight)
{
	int32	iInto;

	if (psFight->iTicks < 0)
	{
		ComeTogether(psFight);
		FaceBoth(psFight);
		return;
	}
	iInto = psFight->iTicks % FIGHT_BEAT;
	if (iInto == 0)
	{
		ChooseMove(psFight);
	}
	if (!psFight->bHeld && ((psFight->uiMove == FM_Circle) ? (iInto % FIGHT_TURN == 1) : (iInto == FIGHT_BEAT - 1)))
	{
		GoRound(psFight, ((psFight->uiNumber + psFight->iTicks / (4 * FIGHT_BEAT)) & 1) ? 1 : -1);
	}
	if (!psFight->bHeld && (psFight->uiMove == FM_Shove) && (iInto == SWING_TO) && (psFight->uiRoad != FR_Back))
	{
		Push(psFight, GetApart(psFight->iAngle + ((psFight->uiStrikes == 0) ? 0 : FIGHT_ANGLES / 2), SHOVE_MOVES));
	}
	PassRoad(psFight);
	Pose(psFight, iInto);
	MoveBoth(psFight);
	FaceBoth(psFight);
	psFight->iTicks++;
}


//////////////////////////////////////////////////////////////////////////
//
// One runs up to the other, who turns to them.
//
//////////////////////////////////////////////////////////////////////////
void CCityFights::ComeTogether(SCityFight* psFight)
{
	SInt32Vec2	sFar;
	int32		iFar;
	int32		i;
	bool		bComes;

	iFar = 0;
	for (i = 0; i < 2; i++)
	{
		sFar = GetApart(psFight->iAngle + ((i == 0) ? FIGHT_ANGLES / 2 : 0), FIGHT_HALF);
		sFar.Init(psFight->sMiddle.x + sFar.x, psFight->sMiddle.y + sFar.y);
		if ((i == 0) && psFight->bVia)
		{
			psFight->bVia = (psFight->asWho[0].sFeet.x != psFight->sVia.x) || (psFight->asWho[0].sFeet.y != psFight->sVia.y);
			sFar = psFight->bVia ? psFight->sVia : sFar;
		}
		bComes = Greater(abs(psFight->asWho[i].sFeet.x - sFar.x), abs(psFight->asWho[i].sFeet.y - sFar.y)) > FIGHT_TOGETHER;
		psFight->asWho[i].uiPose = PERSON_POSE(bComes ? CPO_Running : CPO_Standing, bComes ? PAR_Down : PAR_Forward);
		Move(psFight, &psFight->asWho[i], sFar, bComes ? FIGHT_RUN : FIGHT_SHUFFLE);
		iFar = Greater(iFar, Greater(abs(psFight->asWho[i].sFeet.x - sFar.x), abs(psFight->asWho[i].sFeet.y - sFar.y)));
	}
	psFight->iWaited++;
	if (((iFar <= FIGHT_TOGETHER) && !psFight->bVia) || (psFight->iWaited >= FIGHT_COMES_MOST))
	{
		psFight->iWaited = 0;
		psFight->iTicks = 0;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether there's a road near enough on some side that they may end up in it.
//
//////////////////////////////////////////////////////////////////////////
void CCityFights::FindRoad(SCityFight* psFight)
{
	SInt32Vec2	sStep;
	SInt32Vec2	sAt;
	int32		iFar;
	int32		iSide;

	if ((mpcTraffic == NULL) || (psFight->iStorey != 0) || (mpcWays->GetRoomAt(psFight->sPlace) != CITY_NONE) || (HashMix32(psFight->uiNumber * 31u) % 100 >= ROAD_CHANCE))
	{
		return;
	}
	for (iFar = FIGHT_HALF; iFar < ROAD_NEAR; iFar += WALK_UNITS)
	{
		for (iSide = 0; iSide < CS_Max; iSide++)
		{
			sStep = GetSideStep((ECitySide)iSide);
			sAt.Init(psFight->sHome.x + sStep.x * iFar, psFight->sHome.y + sStep.y * iFar);
			if (IsInRoad(sAt))
			{
				psFight->uiRoad = FR_Out;
				psFight->uiToRoad = (uint8)iSide;
				return;
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// They take turns, though not always.  On the way to the road whoever's further from it shoves.
//
//////////////////////////////////////////////////////////////////////////
void CCityFights::ChooseMove(SCityFight* psFight)
{
	uint32	uiChance;
	uint32	uiBeat;

	uiBeat = (uint32)(psFight->iTicks / FIGHT_BEAT);
	uiChance = HashMix32(psFight->uiNumber * 977u + uiBeat * 13u);
	psFight->uiStrikes = (uint8)((uiBeat + (((uiChance & 3) == 0) ? 1u : 0u)) & 1);
	uiChance = (uiChance >> 8) % 100;
	psFight->uiMove = (uint8)((uiChance < 35) ? FM_Circle : ((uiChance < 77) ? FM_Swing : FM_Shove));
}


//////////////////////////////////////////////////////////////////////////
//
// By as many of the FIGHT_ANGLES, if there's room for them both.  If there isn't they get back towards where it began, where there
// was.
//
//////////////////////////////////////////////////////////////////////////
void CCityFights::GoRound(SCityFight* psFight, int32 iTurn)
{
	SInt32Vec2	sBack;
	int32		iAngle;

	iAngle = (psFight->iAngle + iTurn + FIGHT_ANGLES) % FIGHT_ANGLES;
	if (CanBothGetTo(psFight, psFight->sMiddle, iAngle))
	{
		psFight->iAngle = iAngle;
		return;
	}
	sBack.Init(psFight->sHome.x - psFight->sMiddle.x, psFight->sHome.y - psFight->sMiddle.y);
	if (psFight->uiRoad == FR_Never)
	{
		Push(psFight, SInt32Vec2(Greater(-FIGHT_HOMES, Lesser(FIGHT_HOMES, sBack.x)), Greater(-FIGHT_HOMES, Lesser(FIGHT_HOMES, sBack.y))));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The two of them get as much further, if there's room.
//
//////////////////////////////////////////////////////////////////////////
bool CCityFights::Push(SCityFight* psFight, SInt32Vec2 sBy)
{
	SInt32Vec2	sMiddle;

	sMiddle.Init(psFight->sMiddle.x + sBy.x, psFight->sMiddle.y + sBy.y);
	if (!CanBothGetTo(psFight, sMiddle, psFight->iAngle))
	{
		return false;
	}
	psFight->sMiddle = sMiddle;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Off the kerb if nothing's about to come by there, and back again soon.
//
//////////////////////////////////////////////////////////////////////////
void CCityFights::PassRoad(SCityFight* psFight)
{
	SInt32Vec2	sStep;
	SInt32Vec2	sApart;
	SInt32Vec2	sKerb;
	uint8		uiKind;
	bool		bIn;

	bIn = IsInRoad(psFight->asWho[0].sFeet) || IsInRoad(psFight->asWho[1].sFeet);
	psFight->iInRoad += bIn ? 1 : 0;
	if ((psFight->uiRoad == FR_Never) || (psFight->iTicks < ROAD_AFTER))
	{
		return;
	}

	sStep = GetSideStep((ECitySide)psFight->uiToRoad);
	if (psFight->uiRoad == FR_Back)
	{
		if (!Push(psFight, SInt32Vec2(-sStep.x * ROAD_SHOVE, -sStep.y * ROAD_SHOVE)))
		{
			psFight->uiRoad = FR_Never;		//Something's in the way, so to wherever's nearest on the pavement.
			FindMeeting(psFight);
			return;
		}
		psFight->uiRoad = (uint8)(bIn ? FR_Back : FR_Never);
		return;
	}
	if ((psFight->iInRoad >= ROAD_IN) || psFight->bHeld || (!bIn && (psFight->iTicks > ROAD_LATEST)))
	{
		psFight->uiRoad = (uint8)(bIn ? FR_Back : FR_Never);
		return;
	}

	if (!bIn)
	{
		sKerb.Init(psFight->sMiddle.x + sStep.x * 2 * FIGHT_HALF, psFight->sMiddle.y + sStep.y * 2 * FIGHT_HALF);
		if (IsInRoad(sKerb) && (mpcTraffic->GetPeople()->GetTicksUntilBy(sKerb, ROAD_CLEAR, &uiKind) < ROAD_CLEAR))
		{
			WaitAtKerb(psFight);
			return;
		}
	}
	if ((!bIn || !IsInRoad(psFight->sMiddle)) && !Push(psFight, SInt32Vec2(sStep.x * ROAD_SHOVE, sStep.y * ROAD_SHOVE)))
	{
		WaitAtKerb(psFight);
		return;
	}

	//Whoever's further from it shoves the other along.
	sApart = GetApart(psFight->iAngle, WALK_UNITS);
	psFight->uiStrikes = (uint8)((sApart.x * sStep.x + sApart.y * sStep.y >= 0) ? 0 : 1);
	psFight->uiMove = FM_Shove;
}


//////////////////////////////////////////////////////////////////////////
//
// They go on where they are, and don't end up in the road after all if they can't get there soon.
//
//////////////////////////////////////////////////////////////////////////
void CCityFights::WaitAtKerb(SCityFight* psFight)
{
	psFight->iWaited++;
	psFight->uiRoad = (uint8)(((psFight->iWaited > ROAD_WAITS) && !IsInRoad(psFight->asWho[0].sFeet) && !IsInRoad(psFight->asWho[1].sFeet)) ? FR_Never : FR_Out);
}


//////////////////////////////////////////////////////////////////////////
//
// What each of them's seen to do so many ticks into a move.
//
//////////////////////////////////////////////////////////////////////////
void CCityFights::Pose(SCityFight* psFight, int32 iInto)
{
	SCityFighter*	psStrikes;
	SCityFighter*	psStruck;
	bool			bSwing;

	psStrikes = &psFight->asWho[psFight->uiStrikes];
	psStruck = &psFight->asWho[1 - psFight->uiStrikes];
	psStrikes->uiPose = PERSON_POSE(CPO_Standing, PAR_Forward);
	psStruck->uiPose = PERSON_POSE(CPO_Standing, PAR_Forward);
	if (psFight->bHeld || (psFight->uiMove == FM_Circle))
	{
		return;
	}
	bSwing = psFight->uiMove == FM_Swing;
	if ((iInto >= SWING_FROM) && (iInto < SWING_TO))
	{
		psStrikes->uiPose = PERSON_POSE(CPO_Standing, PAR_Reaching);
	}
	if ((iInto >= (SWING_FROM + SWING_TO) / 2) && (iInto < STRUCK_TO))
	{
		psStruck->uiPose = PERSON_POSE(CPO_Standing, bSwing ? PAR_ToHead : PAR_Down);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Towards where they'd be if they were standing to each other, and in to swing or back from it.
//
//////////////////////////////////////////////////////////////////////////
void CCityFights::MoveBoth(SCityFight* psFight)
{
	SInt32Vec2	sFar;
	int32		iInto;
	int32		iHalf;
	int32		iPace;
	int32		i;
	bool		bShove;

	iInto = psFight->iTicks % FIGHT_BEAT;
	bShove = psFight->uiMove == FM_Shove;
	for (i = 0; i < 2; i++)
	{
		iHalf = psFight->bHeld ? FIGHT_HELD_HALF : FIGHT_HALF;
		iPace = (psFight->uiRoad == FR_Never) ? FIGHT_SHUFFLE : 2 * FIGHT_SHUFFLE;
		if (!psFight->bHeld && (psFight->uiMove != FM_Circle))
		{
			if ((i == psFight->uiStrikes) && (iInto >= SWING_FROM) && (iInto < SWING_TO))
			{
				iHalf -= bShove ? SHOVE_FAR : SWING_FAR;
				iPace = FIGHT_LUNGE;
			}
			if ((i != psFight->uiStrikes) && (iInto >= (SWING_FROM + SWING_TO) / 2) && (iInto < STRUCK_TO))
			{
				iHalf += bShove ? SHOVED_FAR : STRUCK_FAR;
				iPace = FIGHT_LUNGE;
			}
		}
		sFar = GetApart(psFight->iAngle + ((i == 0) ? FIGHT_ANGLES / 2 : 0), iHalf);
		Move(psFight, &psFight->asWho[i], SInt32Vec2(psFight->sMiddle.x + sFar.x, psFight->sMiddle.y + sFar.y), iPace);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// As far that way as they get in a tick.  Their feet go, backwards if they do.
//
//////////////////////////////////////////////////////////////////////////
void CCityFights::Move(SCityFight* psFight, SCityFighter* psWho, SInt32Vec2 sTo, int32 iPace)
{
	SInt32Vec2	sFar;
	SInt32Vec2	sAt;
	SInt32Vec2	sFace;
	int32		iFar;
	bool		bAlongX;

	sFar.Init(sTo.x - psWho->sFeet.x, sTo.y - psWho->sFeet.y);
	iFar = Greater(abs(sFar.x), abs(sFar.y));
	if (iFar == 0)
	{
		return;
	}
	iPace = Lesser(iPace, iFar);
	sFar.Init(sFar.x * iPace / iFar, sFar.y * iPace / iFar);
	sAt.Init(psWho->sFeet.x + sFar.x, psWho->sFeet.y + sFar.y);
	if (!CanComeBy(psFight, sAt) && CanComeBy(psFight, psWho->sFeet))
	{
		//Along whatever's in the way.
		sFar.Init((sFar.x > 0) ? iPace : ((sFar.x < 0) ? -iPace : 0), (sFar.y > 0) ? iPace : ((sFar.y < 0) ? -iPace : 0));
		bAlongX = CanComeBy(psFight, SInt32Vec2(psWho->sFeet.x + sFar.x, psWho->sFeet.y)) && (sFar.x != 0);
		sFar.Init(bAlongX ? sFar.x : 0, bAlongX ? 0 : sFar.y);
		sAt.Init(psWho->sFeet.x + sFar.x, psWho->sFeet.y + sFar.y);
		if (!CanComeBy(psFight, sAt))
		{
			return;
		}
	}
	psWho->sFeet = sAt;
	sFace = GetSideStep((ECitySide)psWho->uiFacing);
	if (iPace > 2)
	{
		psWho->uiWalked = (sFar.x * sFace.x + sFar.y * sFace.y >= 0) ? psWho->uiWalked + iPace : psWho->uiWalked - iPace;
		if ((psWho->uiPose & CREATURE_LEGS) == CPO_Standing)
		{
			psWho->uiPose = PERSON_POSE(CPO_Walking, psWho->uiPose >> PERSON_ARMS_SHIFT);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Each looks at the other.  When the other's as much to one side as ahead they go on facing as they did.
//
//////////////////////////////////////////////////////////////////////////
void CCityFights::FaceBoth(SCityFight* psFight)
{
	SInt32Vec2	sFar;
	int32		i;
	bool		bAlongX;

	sFar.Init(psFight->asWho[1].sFeet.x - psFight->asWho[0].sFeet.x, psFight->asWho[1].sFeet.y - psFight->asWho[0].sFeet.y);
	bAlongX = (psFight->asWho[0].uiFacing == CS_East) || (psFight->asWho[0].uiFacing == CS_West);
	bAlongX = bAlongX ? (abs(sFar.x) * 4 >= abs(sFar.y) * 3) : (abs(sFar.x) * 3 > abs(sFar.y) * 4);
	for (i = 0; i < 2; i++)
	{
		if (bAlongX)
		{
			psFight->asWho[i].uiFacing = (uint8)(((sFar.x >= 0) == (i == 0)) ? CS_East : CS_West);
		}
		else
		{
			psFight->asWho[i].uiFacing = (uint8)(((sFar.y >= 0) == (i == 0)) ? CS_South : CS_North);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// So far, at one of the FIGHT_ANGLES.
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec2 CCityFights::GetApart(int32 iAngle, int32 iFar)
{
	static const int8	aaiWays[FIGHT_ANGLES][2] =
	{
		{64, 0}, {59, 24}, {45, 45}, {24, 59}, {0, 64}, {-24, 59}, {-45, 45}, {-59, 24}, {-64, 0}, {-59, -24}, {-45, -45}, {-24, -59}, {0, -64}, {24, -59}, {45, -45}, {59, -24},
	};

	iAngle %= FIGHT_ANGLES;
	return SInt32Vec2(aaiWays[iAngle][0] * iFar / 64, aaiWays[iAngle][1] * iFar / 64);
}


//////////////////////////////////////////////////////////////////////////
//
// Not on a crossing, nor where something's parked.
//
//////////////////////////////////////////////////////////////////////////
bool CCityFights::IsInRoad(SInt32Vec2 sFeet) { return (sFeet.x >= 0) && (sFeet.y >= 0) && mpcPaths->GetRoom()->IsRoad(sFeet.x / TRAFFIC_CELL, sFeet.y / TRAFFIC_CELL); }


//////////////////////////////////////////////////////////////////////////
//
// Somewhere they could stand in the room or the street that it began in, or in the road while it's got that far.
//
//////////////////////////////////////////////////////////////////////////
bool CCityFights::CanBeAt(SCityFight* psFight, SInt32Vec2 sFeet)
{
	SInt32Vec2	sFine;
	SPlace		sPlace;

	if ((sFeet.x < 0) || (sFeet.y < 0))
	{
		return false;
	}
	sFine.Init(sFeet.x / WALK_UNITS, sFeet.y / WALK_UNITS);
	sPlace = MakeCityPlace(sFine, psFight->iStorey);
	if ((mpcWays->GetRoomAt(sPlace) == mpcWays->GetRoomAt(psFight->sPlace)) && mpcStanding->CanStand(sPlace))
	{
		return true;
	}
	return (psFight->uiRoad != FR_Never) && IsInRoad(sFeet) && mpcPaths->GetRoom()->CanStandInRoad(sFine);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CCityFights::CanBothBe(SCityFight* psFight, SInt32Vec2 sMiddle, int32 iAngle)
{
	SInt32Vec2	sFar;

	sFar = GetApart(iAngle, FIGHT_HALF);
	return CanBeAt(psFight, SInt32Vec2(sMiddle.x + sFar.x, sMiddle.y + sFar.y)) && CanBeAt(psFight, SInt32Vec2(sMiddle.x - sFar.x, sMiddle.y - sFar.y));
}


//////////////////////////////////////////////////////////////////////////
//
// On the way to somewhere, which can be over a crossing, or out of the road while either's still in it.
//
//////////////////////////////////////////////////////////////////////////
bool CCityFights::CanComeBy(SCityFight* psFight, SInt32Vec2 sFeet)
{
	SInt32Vec2	sFine;

	if (CanBeAt(psFight, sFeet))
	{
		return true;
	}
	if ((psFight->iStorey != 0) || (sFeet.x < 0) || (sFeet.y < 0) || (mpcWays->GetRoomAt(psFight->sPlace) != CITY_NONE))
	{
		return false;
	}
	sFine.Init(sFeet.x / WALK_UNITS, sFeet.y / WALK_UNITS);
	return mpcPaths->GetRoom()->CanStand(sFine) || (mpcPaths->GetRoom()->CanStandInRoad(sFine) && (IsInRoad(psFight->asWho[0].sFeet) || IsInRoad(psFight->asWho[1].sFeet)));
}


//////////////////////////////////////////////////////////////////////////
//
// In a straight line, once they're out of anything that they're up against now.
//
//////////////////////////////////////////////////////////////////////////
bool CCityFights::CanGetTo(SCityFight* psFight, SInt32Vec2 sFrom, SInt32Vec2 sTo)
{
	SInt32Vec2	sFar;
	int32		iFar;
	int32		iAt;
	bool		bOut;

	sFar.Init(sTo.x - sFrom.x, sTo.y - sFrom.y);
	iFar = Greater(abs(sFar.x), abs(sFar.y));
	bOut = false;
	for (iAt = 0; iAt < iFar; iAt += WALK_UNITS / 4)
	{
		if (CanComeBy(psFight, SInt32Vec2(sFrom.x + sFar.x * iAt / iFar, sFrom.y + sFar.y * iAt / iFar)))
		{
			bOut = true;
		}
		else if (bOut)
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Each to their side of a middle.
//
//////////////////////////////////////////////////////////////////////////
bool CCityFights::CanBothGetTo(SCityFight* psFight, SInt32Vec2 sMiddle, int32 iAngle)
{
	SInt32Vec2	sFar;

	if (!CanBothBe(psFight, sMiddle, iAngle))
	{
		return false;
	}
	sFar = GetApart(iAngle, FIGHT_HALF);
	return CanGetTo(psFight, psFight->asWho[0].sFeet, SInt32Vec2(sMiddle.x - sFar.x, sMiddle.y - sFar.y)) && CanGetTo(psFight, psFight->asWho[1].sFeet, SInt32Vec2(sMiddle.x + sFar.x, sMiddle.y + sFar.y));
}

