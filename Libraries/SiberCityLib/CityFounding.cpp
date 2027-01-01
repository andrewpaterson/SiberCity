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
#include "CityFounding.h"


#define RUN_UP_MINUTES		75	//Of everyone's day before it's first seen.
#define FIRST_DAY			7	//A Monday.  The week's rent is paid on it.


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityFounding::Init(CCityBehaviour* pcPeople)
{
	mpcPeople = pcPeople;
	mcHouseholds.Init(this);
	mcGangs.Init(pcPeople);
	mcWork.Init(this);
	mcServices.Init(this);
	mcVehicles.Init(pcPeople->GetVehicles());
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityFounding::Kill(void)
{
	mcWork.Kill();
	mpcPeople = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Everyone that pcPlan has, on a Monday at uiMinute, each where they'd be.
//
//////////////////////////////////////////////////////////////////////////
void CCityFounding::Make(CPeoplePlan* pcPlan, uint16 uiMinute)
{
	mcHouseholds.AddDwellings();
	mcHouseholds.AddPeople(pcPlan);
	mcGangs.AddGangs();
	mcGangs.AddStreets();
	mcGangs.FillGangs();
	mcGangs.AddGrudges();
	mcWork.AddPosts(pcPlan);
	mpcPeople->GetVisitors()->AddCars();
	mcHouseholds.AddTies(pcPlan);
	mcHouseholds.AddBelongings();
	MeasureEveryWay();
	Begin(uiMinute);
}


//////////////////////////////////////////////////////////////////////////
//
// Once everybody has the post that they begin with, and somewhere to sleep.
//
//////////////////////////////////////////////////////////////////////////
void CCityFounding::MeasureEveryWay(void)
{
	CArrayTemplate<uint16>		auiWho;		//Those who have a post,
	CArrayTemplate<SInt32Vec2>	asHomes;	//and where each lives.
	SInt32Vec2					sHome;
	uint16						uiWho;
	size						ui;

	auiWho.Init();
	asHomes.Init();
	for (uiWho = 0; uiWho < mpcPeople->NumWhos(); uiWho++)
	{
		if (mpcPeople->GetPerson(uiWho)->uiPost != BEHAVIOUR_NONE)
		{
			sHome = mpcPeople->GetHomeCell(uiWho);
			auiWho.Add(&uiWho);
			asHomes.Add(&sHome);
		}
	}
	for (ui = 0; ui < auiWho.NumElements(); ui++)
	{
		mpcPeople->GetParts()->pcPaths->GetMeasures()->Measure(&asHomes, ui);
		mpcPeople->GetWayTimes()->MeasureToWork(*auiWho.Get(ui));
	}
	asHomes.Kill();
	auiWho.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// At work or at school in its hours, or else at home, as well fed and rested as most would be.
//
//////////////////////////////////////////////////////////////////////////
void CCityFounding::PutWhereTheyAre(uint16 uiWho)
{
	SCreature*	psCreature;
	uint16		uiUp;
	uint8		ui;
	int32		iTired;

	psCreature = mpcPeople->GetCreature(uiWho);
	uiUp = (uint16)((mpcPeople->GetMinuteOfDay() + 2 * MINUTES_IN_DAY - 7 * 60 - psCreature->iHours * 15) % MINUTES_IN_DAY);
	iTired = (uiUp < 17 * 60) ? 245 - uiUp / 6 : 75 + (uiUp - 17 * 60) / 2;
	for (ui = 0; ui < CN_Num; ui++)
	{
		psCreature->auiLevels[ui] = (uint8)mpcPeople->Random(110, 250);
	}
	psCreature->auiLevels[CN_Tiredness] = (uint8)Lesser(Greater(iTired + mpcPeople->Random(-15, 15), 20), 255);
	psCreature->auiLevels[CN_Safety] = NEED_MET;
	if (mpcPeople->IsDueAbout(uiWho))
	{
		mpcPeople->SetPlace(uiWho, mpcPeople->GetWork()->GetOf(uiWho)->sPlace);
		mpcPeople->DressFor(uiWho, mpcPeople->GetWork()->GetOf(uiWho)->uiDress);
	}
	else
	{
		mpcPeople->SetPlace(uiWho, psCreature->sHome);
		if (psCreature->uiAge != CAG_Baby)
		{
			mpcPeople->DressFor(uiWho, (uint8)(mpcPeople->IsNight(uiWho) ? PDR_Bed : PDR_Home));
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// With nobody watching.
//
//////////////////////////////////////////////////////////////////////////
void CCityFounding::PassTime(uint16 uiMinutes)
{
	uint16	uiWho;

	for (; uiMinutes > 0; uiMinutes--)
	{
		mpcPeople->NextMinute();
		for (uiWho = 0; uiWho < mpcPeople->NumWhos(); uiWho++)
		{
			mpcPeople->TakeTurn(uiWho);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Everyone where they'd be some time before it, and then that time goes by, so that they're in the middle of things.
//
//////////////////////////////////////////////////////////////////////////
void CCityFounding::Begin(uint16 uiMinute)
{
	uint16	uiWho;
	int32	iFrom;

	iFrom = FIRST_DAY * MINUTES_IN_DAY + uiMinute - 1 - RUN_UP_MINUTES;
	mpcPeople->SetTime((uint16)(iFrom / MINUTES_IN_DAY), (uint16)(iFrom % MINUTES_IN_DAY));
	for (uiWho = 0; uiWho < mpcPeople->NumWhos(); uiWho++)
	{
		//Not everyone who has no work last asked for some at the same time.
		mpcPeople->GetPerson(uiWho)->uiAtPost = (uint16)(mpcPeople->GetNow() - ((mpcPeople->GetPerson(uiWho)->uiPost == BEHAVIOUR_NONE) ? mpcPeople->Random(0, 4 * MINUTES_IN_DAY) : 0));
		if (mpcPeople->HasHome(uiWho))
		{
			PutWhereTheyAre(uiWho);
		}
	}
	mpcPeople->SetRunningUp(true);
	PassTime(RUN_UP_MINUTES);
	mpcPeople->SetRunningUp(false);
	mpcPeople->GetVisitors()->Begin();
	mpcPeople->StartWalks();
	mpcPeople->GetRoomsNow()->Count(mpcPeople->GetTicks() - BLINDS_DOWN);
	mpcPeople->GetRoomAir()->Settle();
}


//////////////////////////////////////////////////////////////////////////
//
// What its parts work with.
//
//////////////////////////////////////////////////////////////////////////
CCityBehaviour* CCityFounding::GetPeople(void) { return mpcPeople; }


//////////////////////////////////////////////////////////////////////////
//
// Its parts.
//
//////////////////////////////////////////////////////////////////////////
CFoundingPeople* CCityFounding::GetHouseholds(void) { return &mcHouseholds; }
CFoundingGangs* CCityFounding::GetGangs(void) { return &mcGangs; }
CFoundingWork* CCityFounding::GetWork(void) { return &mcWork; }
CFoundingServices* CCityFounding::GetServices(void) { return &mcServices; }
CFoundingVehicles* CCityFounding::GetVehicles(void) { return &mcVehicles; }


