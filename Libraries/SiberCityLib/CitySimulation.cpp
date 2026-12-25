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
#include <stdlib.h>
#include "CitySimulation.h"


#define WORK_DAY_LEAVE		(6 * 60)	//The first of them leave home at six, and the last three and a half hours later.
#define WORK_DAY_LEAVE_FOR	210
#define WORK_DAY_LONG		(8 * 60)	//How long after that they set off for home, and as much as two hours more.
#define WORK_DAY_LONGER		120

#define PACE_SLOWEST		17			//WALK_UNITS a tick: 20 is 1.4 m in a second.
#define PACE_FASTEST		24

#define KEEP_FIRST			2			//The fine cells of a game cell that people keep to, clear of walls and kerbs.
#define KEEP_LAST			5

#define WORK_TRIES			32			//Jobs someone looks at, to take the nearest.


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCitySimulation::Init(void)
{
	int32	i;

	mpcCity = NULL;
	mcPaths.Init();
	mcTraffic.Init();
	mcRailway.Init();
	masPeople.Init();
	mcRandom.Init(0);
	miDay = 1;
	miMinute = 0;
	miTick = 0;
	miTicks = 0;
	for (i = 0; i < PD_Max; i++)
	{
		auiDoing[i] = 0;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCitySimulation::Kill(void)
{
	size	ui;

	for (ui = 0; ui < masPeople.NumElements(); ui++)
	{
		masPeople.Get(ui)->asWay.Kill();
	}
	mcRandom.Kill();
	masPeople.Kill();
	mcRailway.Kill();
	mcTraffic.Kill();
	mcPaths.Kill();
	mpcCity = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// In place of any city there was before.  The city outlives it.  It
// begins on the first day at iMinute, with everyone where they'd be.
//
//////////////////////////////////////////////////////////////////////////
void CCitySimulation::Make(CCityMaker* pcCity, int32 iMinute, size uiMost, size uiVehiclesMost)
{
	size	ui;

	Kill();
	Init();
	mpcCity = pcCity;
	miMinute = iMinute % SIMULATION_MINUTES_IN_DAY;
	mcRandom.Kill();
	mcRandom.Init(pcCity->muiSeed);
	mcPaths.Make(&pcCity->mcLayout, &pcCity->mcGrid);
	mcTraffic.Make(pcCity, &mcPaths, uiVehiclesMost);
	mcRailway.Make(pcCity);
	AddPeople(uiMost);
	for (ui = 0; ui < masPeople.NumElements(); ui++)
	{
		StartDay(masPeople.Get(ui));
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CCitySimulation::NumPeople(void) const { return masPeople.NumElements(); }
SCityPerson* CCitySimulation::GetPerson(size uiPerson) { return masPeople.Get(uiPerson); }
CCityTraffic* CCitySimulation::GetTraffic(void) { return &mcTraffic; }
CCityRailway* CCitySimulation::GetRailway(void) { return &mcRailway; }
int32 CCitySimulation::GetTicks(void) const { return miTicks; }
size CCitySimulation::NumDoing(EPersonDoing eDoing) const { return auiDoing[eDoing]; }
int32 CCitySimulation::GetDay(void) const { return miDay; }
int32 CCitySimulation::GetMinute(void) const { return miMinute; }


//////////////////////////////////////////////////////////////////////////
//
// Such as "day 1, 08:05".
//
//////////////////////////////////////////////////////////////////////////
void CCitySimulation::AppendTime(CChars* pszDest) const
{
	int32	iHour;
	int32	iMinute;

	iHour = miMinute / 60;
	iMinute = miMinute % 60;
	pszDest->Append("day ")->Append(miDay)->Append((iHour < 10) ? ", 0" : ", ")->Append(iHour);
	pszDest->Append((iMinute < 10) ? ":0" : ":")->Append(iMinute);
}


//////////////////////////////////////////////////////////////////////////
//
// As many as there are homes for, or the most there may be: then each lot
// has its share of them.
//
//////////////////////////////////////////////////////////////////////////
void CCitySimulation::AddPeople(size uiMost)
{
	CArrayTemplate<uint16>	auiJobs;
	SCityPerson*			psPerson;
	SCityLot*				psLot;
	size					uiHomes;
	size					uiBefore;
	size					uiPeople;
	size					ui;
	uint16					uiLot;
	uint16					uiPerson;
	int32						iAge;

	uiHomes = 0;
	auiJobs.Init();
	for (ui = 0; ui < mpcCity->mcRecords.NumLots(); ui++)
	{
		psLot = mpcCity->mcRecords.GetLot(ui);
		uiLot = (uint16)ui;
		uiHomes += psLot->uiHomes;
		if ((psLot->uiJobs != 0) && mcPaths.IsWalkable(psLot->uiDoorX, psLot->uiDoorY))
		{
			auiJobs.Add(&uiLot);
		}
	}

	uiPeople = (uiHomes < uiMost) ? uiHomes : uiMost;
	uiBefore = 0;
	for (ui = 0; ui < mpcCity->mcRecords.NumLots(); ui++)
	{
		psLot = mpcCity->mcRecords.GetLot(ui);
		uiPerson = (uint16)((uiBefore + psLot->uiHomes) * uiPeople / Greater(1, (int32)uiHomes) - uiBefore * uiPeople / Greater(1, (int32)uiHomes));
		uiBefore += psLot->uiHomes;
		for (; uiPerson > 0; uiPerson--)
		{
			psPerson = masPeople.Add();
			psPerson->asWay.Init();
			psPerson->uiHome = (uint16)ui;
			psPerson->uiWork = PickWork(&auiJobs, (uint16)ui);
			psPerson->uiLeaves = (uint16)(WORK_DAY_LEAVE + mcRandom.Next(0, WORK_DAY_LEAVE_FOR));
			psPerson->uiReturns = (uint16)(psPerson->uiLeaves + WORK_DAY_LONG + mcRandom.Next(0, WORK_DAY_LONGER));
			psPerson->uiDoing = PD_AtHome;
			psPerson->uiFacing = CS_South;
			iAge = mcRandom.Next(1, 100);
			MakePersonWear(&psPerson->sWear, (uint32)masPeople.NumElements(), (iAge <= 12) ? AG_Old : AG_Grown, mcRandom.Next(0, 1) == 1);
			psPerson->uiPace = (uint8)mcRandom.Next(PACE_SLOWEST, PACE_FASTEST);
			psPerson->sPlace.Init(0, 0, 0);
			psPerson->sNext.Init(0, 0, 0);
			psPerson->uiWalked = 0;
			psPerson->uiStep = 0;
			psPerson->sKeep.Init(mcRandom.Next(KEEP_FIRST, KEEP_LAST), mcRandom.Next(KEEP_FIRST, KEEP_LAST));
			auiDoing[PD_AtHome]++;
		}
	}
	auiJobs.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The nearest of a few places of work, more of which are taken than have
// room if the city has more homes than jobs.  CITY_NONE if there are none
// or the home's door isn't on a way.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCitySimulation::PickWork(CArrayTemplate<uint16>* pauiJobs, uint16 uiHome)
{
	SCityLot*	psHome;
	SCityLot*	psWork;
	uint16		uiBest;
	uint16		uiWork;
	int32		iBest;
	int32		iFar;
	int32		i;

	psHome = mpcCity->mcRecords.GetLot(uiHome);
	if (pauiJobs->IsEmpty() || !mcPaths.IsWalkable(psHome->uiDoorX, psHome->uiDoorY))
	{
		return CITY_NONE;
	}
	uiBest = CITY_NONE;
	iBest = 0x7fffffff;
	for (i = 0; i < WORK_TRIES; i++)
	{
		uiWork = *pauiJobs->Get((size)mcRandom.Next(0, (int32)pauiJobs->NumElements() - 1));
		psWork = mpcCity->mcRecords.GetLot(uiWork);
		iFar = abs((int32)psWork->uiDoorX - psHome->uiDoorX) + abs((int32)psWork->uiDoorY - psHome->uiDoorY);
		if (iFar < iBest)
		{
			uiBest = uiWork;
			iBest = iFar;
		}
	}
	return uiBest;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCitySimulation::SetDoing(SCityPerson* psPerson, EPersonDoing eDoing)
{
	auiDoing[psPerson->uiDoing]--;
	auiDoing[eDoing]++;
	psPerson->uiDoing = (uint8)eDoing;
}


//////////////////////////////////////////////////////////////////////////
//
// Someone where they'd be at the time it begins, a day being like the one
// before.  Only those who may still be on their way have it looked for.
//
//////////////////////////////////////////////////////////////////////////
void CCitySimulation::StartDay(SCityPerson* psPerson)
{
	SCityLot*		psHome;
	SCityLot*		psWork;
	EPersonDoing	eTo;
	int32			iTicks;
	int32			iFar;

	if ((psPerson->uiWork == CITY_NONE) || (miMinute <= psPerson->uiLeaves))
	{
		return;
	}
	psHome = mpcCity->mcRecords.GetLot(psPerson->uiHome);
	psWork = mpcCity->mcRecords.GetLot(psPerson->uiWork);
	eTo = (miMinute > psPerson->uiReturns) ? PD_ToHome : PD_ToWork;
	iTicks = (miMinute - ((eTo == PD_ToHome) ? psPerson->uiReturns : psPerson->uiLeaves)) * SIMULATION_TICKS_IN_MINUTE;
	iFar = abs((int32)psWork->uiDoorX - psHome->uiDoorX) + abs((int32)psWork->uiDoorY - psHome->uiDoorY);
	if (iTicks * psPerson->uiPace > iFar * 2 * PATTERN_SIZE * WALK_UNITS)
	{
		SetDoing(psPerson, (eTo == PD_ToHome) ? PD_AtHome : PD_AtWork);
	}
	else
	{
		SetDoing(psPerson, (eTo == PD_ToHome) ? PD_AtWork : PD_AtHome);
		if (SetOff(psPerson, eTo))
		{
			Walk(psPerson, iTicks * psPerson->uiPace);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Out of one door and on the way to the other.  Someone who can't get
// there stays where they are, and has no work from then on.
//
//////////////////////////////////////////////////////////////////////////
bool CCitySimulation::SetOff(SCityPerson* psPerson, EPersonDoing eDoing)
{
	SCityLot*	psFrom;
	SCityLot*	psTo;
	SInt32Vec2	sFrom;
	SInt32Vec2	sTo;

	psFrom = mpcCity->mcRecords.GetLot((eDoing == PD_ToWork) ? psPerson->uiHome : psPerson->uiWork);
	psTo = mpcCity->mcRecords.GetLot((eDoing == PD_ToWork) ? psPerson->uiWork : psPerson->uiHome);
	sFrom.Init(psFrom->uiDoorX, psFrom->uiDoorY);
	sTo.Init(psTo->uiDoorX, psTo->uiDoorY);
	if (!mcPaths.FindWay(&psPerson->asWay, sFrom, sTo))
	{
		psPerson->uiWork = CITY_NONE;
		SetDoing(psPerson, PD_AtHome);
		return false;
	}
	SetDoing(psPerson, eDoing);
	psPerson->uiStep = 0;
	psPerson->uiWalked = 0;
	psPerson->sPlace = mcPaths.GetSpot(sFrom, psPerson->sKeep);
	psPerson->sNext = psPerson->sPlace;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The next game cell of someone's way, or in at the door at its end.
//
//////////////////////////////////////////////////////////////////////////
void CCitySimulation::TakeStep(SCityPerson* psPerson)
{
	int32	iX;
	int32	iY;

	psPerson->uiStep++;
	if (psPerson->uiStep >= psPerson->asWay.NumElements())
	{
		psPerson->asWay.Kill();
		psPerson->asWay.Init();
		SetDoing(psPerson, (psPerson->uiDoing == PD_ToWork) ? PD_AtWork : PD_AtHome);
		return;
	}
	psPerson->sNext = mcPaths.GetSpot(*psPerson->asWay.Get(psPerson->uiStep), psPerson->sKeep);
	iX = psPerson->sNext.x - psPerson->sPlace.x;
	iY = psPerson->sNext.y - psPerson->sPlace.y;
	if (abs(iX) >= abs(iY))
	{
		psPerson->uiFacing = (iX >= 0) ? CS_East : CS_West;
	}
	else
	{
		psPerson->uiFacing = (iY >= 0) ? CS_South : CS_North;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether they're at a kerb and can't cross the road yet.
//
//////////////////////////////////////////////////////////////////////////
bool CCitySimulation::MustWait(SCityPerson* psPerson)
{
	return ((size)psPerson->uiStep + 1 < psPerson->asWay.NumElements()) && !mcTraffic.CanCross(*psPerson->asWay.Get(psPerson->uiStep), *psPerson->asWay.Get(psPerson->uiStep + 1));
}


//////////////////////////////////////////////////////////////////////////
//
// Who's on the crossings, and who has just been let onto one.
//
//////////////////////////////////////////////////////////////////////////
void CCitySimulation::TellTraffic(void)
{
	SCityPerson*	psPerson;
	SInt32Vec2		sCell;
	SInt32Vec2		sGoing;
	size			ui;

	mcTraffic.ClearPeople();
	for (ui = 0; ui < masPeople.NumElements(); ui++)
	{
		psPerson = masPeople.Get(ui);
		if (!psPerson->asWay.IsEmpty())
		{
			//The next they're in, which is after the one they're stepping into if they're already there.
			sCell.Init(psPerson->sPlace.x / TRAFFIC_CELL, psPerson->sPlace.y / TRAFFIC_CELL);
			sGoing.Init(psPerson->sNext.x / TRAFFIC_CELL, psPerson->sNext.y / TRAFFIC_CELL);
			if ((sCell.x == sGoing.x) && (sCell.y == sGoing.y) && (mcTraffic.IsOnCrossing(sCell)) && ((size)psPerson->uiStep + 1 < psPerson->asWay.NumElements()))
			{
				sGoing = *psPerson->asWay.Get(psPerson->uiStep + 1);
			}
			mcTraffic.AddPerson(sCell, sGoing);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Along the way by as much as iPace.  A step to one side is made with the
// step on, so a distance is the longer of the two ways.
//
//////////////////////////////////////////////////////////////////////////
void CCitySimulation::Walk(SCityPerson* psPerson, int32 iPace)
{
	SInt32Vec3	sLeft;
	int32		iFar;

	while ((iPace > 0) && !psPerson->asWay.IsEmpty())
	{
		sLeft.Init(psPerson->sNext.x - psPerson->sPlace.x, psPerson->sNext.y - psPerson->sPlace.y, psPerson->sNext.z - psPerson->sPlace.z);
		iFar = Greater(abs(sLeft.x), abs(sLeft.y));
		if (iFar <= iPace)
		{
			psPerson->sPlace = psPerson->sNext;
			psPerson->uiWalked += (uint32)iFar;
			iPace -= iFar;
			if (MustWait(psPerson))
			{
				return;
			}
			TakeStep(psPerson);
		}
		else
		{
			psPerson->sPlace.Init(psPerson->sPlace.x + sLeft.x * iPace / iFar, psPerson->sPlace.y + sLeft.y * iPace / iFar, psPerson->sPlace.z + sLeft.z * iPace / iFar);
			psPerson->uiWalked += (uint32)iPace;
			iPace = 0;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A twentieth of a second of walking and driving.
//
//////////////////////////////////////////////////////////////////////////
void CCitySimulation::Tick(void)
{
	SCityPerson*	psPerson;
	size			ui;
	int32			iPaths;

	iPaths = 0;
	for (ui = 0; ui < masPeople.NumElements(); ui++)
	{
		psPerson = masPeople.Get(ui);
		if (!psPerson->asWay.IsEmpty())
		{
			Walk(psPerson, psPerson->uiPace);
		}
		else if ((psPerson->uiWork != CITY_NONE) && (iPaths < SIMULATION_PATHS_EACH_TICK))
		{
			if ((psPerson->uiDoing == PD_AtHome) && (miMinute >= psPerson->uiLeaves) && (miMinute < psPerson->uiReturns))
			{
				SetOff(psPerson, PD_ToWork);
				iPaths++;
			}
			else if ((psPerson->uiDoing == PD_AtWork) && ((miMinute >= psPerson->uiReturns) || (miMinute < psPerson->uiLeaves)))
			{
				SetOff(psPerson, PD_ToHome);
				iPaths++;
			}
		}
	}

	TellTraffic();
	mcTraffic.Tick();
	mcRailway.Tick();

	miTicks++;
	miTick++;
	if (miTick == SIMULATION_TICKS_IN_MINUTE)
	{
		miTick = 0;
		miMinute++;
		if (miMinute == SIMULATION_MINUTES_IN_DAY)
		{
			miMinute = 0;
			miDay++;
		}
	}
}

