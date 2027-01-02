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
#include "CityBehaviour.h"
#include "CityRides.h"
#include "StationStaff.h"
#include "SavedItems.h"


#define STAFF_TICKS		5		//Between looks at them all.
#define STAFF_LEAST		10		//Minutes of their shift that are left when they still go up.


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CStationStaff::Init(void)
{
	mpcPeople = NULL;
	mpcRides = NULL;
	masDuties.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CStationStaff::Kill(void) { masDuties.Kill(); }


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CStationStaff::Write(CFileWriter* pcFile) { return WriteItems(pcFile, &masDuties); }
bool CStationStaff::Read(CFileReader* pcFile) { return ReadAllItems(pcFile, &masDuties); }
size CStationStaff::NumDuties(void) const { return masDuties.NumElements(); }
SStationDuty* CStationStaff::GetDuty(size uiDuty) { return masDuties.Get(uiDuty); }


//////////////////////////////////////////////////////////////////////////
//
// Once everybody has their work.  Which platform each minds is told by where their post is, so there's nothing to save.
//
//////////////////////////////////////////////////////////////////////////
void CStationStaff::Make(CCityBehaviour* pcPeople, CCityRides* pcRides)
{
	SStationDuty	sDuty;
	uint16			ui;

	mpcPeople = pcPeople;
	mpcRides = pcRides;
	masDuties.ReInit();
	for (ui = 0; (mpcRides != NULL) && (ui < mpcPeople->GetWork()->Num()); ui++)
	{
		if (mpcPeople->GetWork()->Get(ui)->uiTask == PTA_MindPlatform)
		{
			sDuty.uiPost = ui;
			sDuty.uiStop = FindPlatform(GetPlaceCell(mpcPeople->GetWork()->Get(ui)->sPlace));
			sDuty.uiUp = BEHAVIOUR_NONE;
			if (sDuty.uiStop != CITY_NONE)
			{
				masDuties.Add(&sDuty);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The one whose stairs that's at the foot of, or CITY_NONE.
//
//////////////////////////////////////////////////////////////////////////
uint16 CStationStaff::FindPlatform(SInt32Vec2 sFoot)
{
	SRideStop*	psStop;
	size		ui;
	int32		i;

	for (ui = 0; ui < mpcRides->GetStops()->NumStops(); ui++)
	{
		psStop = mpcRides->GetStops()->Get(ui);
		for (i = 0; (psStop->uiPlatform != 0) && (i < psStop->uiFeet); i++)
		{
			if ((psStop->asFeet[i].x == sFoot.x) && (psStop->asFeet[i].y == sFoot.y))
			{
				return (uint16)ui;
			}
		}
	}
	return CITY_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// Down come those whose shift's over or who've lost their work, and up go those who've come for theirs.
//
//////////////////////////////////////////////////////////////////////////
void CStationStaff::Tick(void)
{
	SStationDuty*	psDuty;
	uint16			uiWho;
	size			ui;

	if (masDuties.IsEmpty() || (mpcPeople->GetTicks() % STAFF_TICKS != 0))
	{
		return;
	}
	for (ui = 0; ui < masDuties.NumElements(); ui++)
	{
		psDuty = masDuties.Get(ui);
		uiWho = mpcPeople->GetWork()->Get(psDuty->uiPost)->uiWho;
		if ((psDuty->uiUp != BEHAVIOUR_NONE) && !mpcPeople->GetWalkers()->GetRiding()->IsOnDuty(psDuty->uiUp))
		{
			psDuty->uiUp = BEHAVIOUR_NONE;		//Something else has become of them.
		}
		if ((psDuty->uiUp != BEHAVIOUR_NONE) && ((psDuty->uiUp != uiWho) || !mpcPeople->GetWork()->IsDue(uiWho, 0)))
		{
			mpcPeople->GetWalkers()->GetRiding()->ComeDown(psDuty->uiUp);
			psDuty->uiUp = BEHAVIOUR_NONE;
		}
		else if ((psDuty->uiUp == BEHAVIOUR_NONE) && (uiWho != BEHAVIOUR_NONE) && IsReady(uiWho))
		{
			mpcPeople->GetWalkers()->GetRiding()->GoUp(uiWho, psDuty->uiStop, mpcPeople->GetWork()->Get(psDuty->uiPost)->sPlace);
			psDuty->uiUp = uiWho;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether anybody's up on that platform to mind it.
//
//////////////////////////////////////////////////////////////////////////
bool CStationStaff::IsMinded(uint16 uiStop)
{
	size	ui;

	for (ui = 0; ui < masDuties.NumElements(); ui++)
	{
		if ((masDuties.Get(ui)->uiStop == uiStop) && (masDuties.Get(ui)->uiUp != BEHAVIOUR_NONE))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// By their post, and done with whatever comes before it.
//
//////////////////////////////////////////////////////////////////////////
bool CStationStaff::IsReady(uint16 uiWho)
{
	const STaskStep*	psStep;

	if ((mpcPeople->GetTaskOf(uiWho) != PTA_MindPlatform) || mpcPeople->IsGoing(uiWho) || mpcPeople->GetWalkers()->IsWalking(uiWho) || !mpcPeople->GetWork()->IsDue(uiWho, 0) || !mpcPeople->GetWork()->IsDue(uiWho, STAFF_LEAST))
	{
		return false;
	}
	psStep = mpcPeople->GetSteps()->GetStep(uiWho);
	return (psStep != NULL) && (psStep->uiAct == TA_Do);
}

