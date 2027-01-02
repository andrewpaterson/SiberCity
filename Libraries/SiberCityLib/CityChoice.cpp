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
#include "AreaMovers.h"
#include "CityChoice.h"
#include "CitySights.h"
#include "SubjectCard.h"


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityChoice::Init(CAreaMovers* pcMovers)
{
	mpcMovers = pcMovers;
	muiWho = BEHAVIOUR_NONE;
	muiVehicle = BEHAVIOUR_NONE;
	muiDriver = BEHAVIOUR_NONE;
	msThing.Init();
	muiFollowed = BEHAVIOUR_NONE;
	mszSight.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityChoice::Kill(void)
{
	mszSight.Kill();
	mpcMovers = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Someone, or BEHAVIOUR_NONE for nobody and nothing.
//
//////////////////////////////////////////////////////////////////////////
void CCityChoice::Choose(uint16 uiWho)
{
	muiWho = uiWho;
	muiVehicle = BEHAVIOUR_NONE;
	ChooseDriver(BEHAVIOUR_NONE);
	msThing.Init();
	mpcMovers->GetSeen()->SetMarked(uiWho);
}
void CCityChoice::ChooseVehicle(uint16 uiVehicle)
{
	Choose(BEHAVIOUR_NONE);
	muiVehicle = uiVehicle;
}


//////////////////////////////////////////////////////////////////////////
//
// The outsider who drives a vehicle that nobody in the city does.
//
//////////////////////////////////////////////////////////////////////////
void CCityChoice::ChooseDriver(uint16 uiVehicle)
{
	muiDriver = uiVehicle;
	mpcMovers->GetSeen()->SetMarkedDriver(uiVehicle);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityChoice::ChooseAt(Ptr<CCityArea> pArea, CCityBehaviour* pcPeople, SInt32Vec2 sPoint)
{
	Choose(mpcMovers->GetSeen()->FindWhoAt(pArea, sPoint));
	if (!IsAny())
	{
		ChooseDriver(mpcMovers->GetSeen()->FindDriverAt(pArea, sPoint));
	}
	if (!IsAny())
	{
		muiVehicle = mpcMovers->GetSeen()->FindVehicleAt(pArea, sPoint);
	}
	if (!IsAny())
	{
		FindThingAt(&pArea, pcPeople, sPoint, &msThing);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whom the area stays with, or BEHAVIOUR_NONE.  Whatever sight was gone to isn't what's looked at any more.
//
//////////////////////////////////////////////////////////////////////////
void CCityChoice::Follow(uint16 uiWho)
{
	muiFollowed = uiWho;
	mpcMovers->GetSeen()->SetFollowed(uiWho);
	mszSight.Set("");
}
void CCityChoice::SetSight(const SCitySight* psSight)
{
	mszSight.Set("");
	AppendCitySight(&mszSight, psSight);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CCityChoice::IsAny(void) const { return (muiWho != BEHAVIOUR_NONE) || (muiVehicle != BEHAVIOUR_NONE) || (muiDriver != BEHAVIOUR_NONE) || msThing.bAny; }
uint16 CCityChoice::GetWho(void) const { return muiWho; }
uint16 CCityChoice::GetVehicle(void) const { return muiVehicle; }
uint16 CCityChoice::GetDriver(void) const { return muiDriver; }
bool CCityChoice::IsFollowing(void) const { return muiFollowed != BEHAVIOUR_NONE; }
uint16 CCityChoice::GetFollowed(void) const { return muiFollowed; }
bool CCityChoice::IsAtSight(void) { return !mszSight.Empty(); }
const char* CCityChoice::GetSight(void) { return mszSight.Text(); }


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityChoice::MakeCard(CSubjectCard* pcDest, CCityBehaviour* pcPeople) const
{
	if (muiVehicle != BEHAVIOUR_NONE)
	{
		pcDest->MakeVehicle(pcPeople, muiVehicle);
	}
	else if (muiDriver != BEHAVIOUR_NONE)
	{
		pcDest->MakeOutsider(pcPeople, muiDriver);
	}
	else
	{
		pcDest->MakeThing(pcPeople, &msThing);
	}
}

