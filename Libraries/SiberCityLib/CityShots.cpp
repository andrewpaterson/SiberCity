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
// What a shot goes through, and what it leaves.
//
//////////////////////////////////////////////////////////////////////////
#include <stdlib.h>
#include "BaseLib/FileReader.h"
#include "BaseLib/FileWriter.h"
#include "BaseLib/HashOf.h"
#include "CityBehaviour.h"
#include "City.h"
#include "CityPlaces.h"
#include "CityShots.h"
#include "CitySimulation.h"
#include "FineKind.h"
#include "CityUnits.h"
#include "SavedItems.h"


#define SHOT_FAR			16		//Cells: no gun reaches further.
#define SHOT_BY_THEM		3		//Fine cells from each of them that aren't looked at.
#define CHEST_HIGH			6		//The same, over their feet.
#define SHOT_PAST			96		//The same: how much further a shot goes that hits nobody.
#define SHOTS_SPREAD		3		//The same: how far from each other those of an automatic hit.
#define SHOT_MARK_DAYS		5		//Until they're mended.
#define SHOT_MARKS_MOST		400		//In all of the city: the oldest are mended sooner if there'd be more.


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityShots::Init(CCityBehaviour* pcPeople)
{
	mpcPeople = pcPeople;
	masMarks.Init();
	masFired.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityShots::Kill(void)
{
	masFired.Kill();
	masMarks.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CCityShots::WriteNow(CFileWriter* pcFile) { return WriteItems(pcFile, &masFired); }
bool CCityShots::ReadNow(CFileReader* pcFile) { return ReadItems(pcFile, &masFired, UINT16_MAX); }


//////////////////////////////////////////////////////////////////////////
//
// Only the marks: what was fired is over with.
//
//////////////////////////////////////////////////////////////////////////
bool CCityShots::Write(CFileWriter* pcFile) { return masMarks.Write(pcFile); }
bool CCityShots::Read(CFileReader* pcFile) { return masMarks.Read(pcFile); }


//////////////////////////////////////////////////////////////////////////
//
// Cells in a straight line.  More than any gun reaches if they aren't both on the same storey, or out of doors.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityShots::GetFar(uint16 uiWho, uint16 uiAt) { return mpcPeople->IsWithin(uiWho, uiAt, SHOT_FAR) ? GetCellsApart(GetPlaceCell(mpcPeople->GetPlace(uiWho)), GetPlaceCell(mpcPeople->GetPlace(uiAt))) : INT32_MAX; }


//////////////////////////////////////////////////////////////////////////
//
// Where somebody's chest is, in fine cells.  It goes by their place, which is the same whether anybody watches or not.
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec3 CCityShots::GetChest(uint16 uiWho)
{
	SInt32Vec2	sFine;

	sFine = GetPlaceFine(mpcPeople->GetPlace(uiWho));
	return SInt32Vec3(sFine.x, sFine.y, mpcPeople->GetParts()->pcWays->GetFloorHeight(sFine, GetPlaceStorey(mpcPeople->GetPlace(uiWho))) / WALK_UNITS + CHEST_HIGH);
}


//////////////////////////////////////////////////////////////////////////
//
// The first solid fine cell on the way from one to the other, from so many cells along it to so many, which may be past it.  False if
// there's none.
//
//////////////////////////////////////////////////////////////////////////
bool CCityShots::FollowShot(SInt32Vec3 sFrom, SInt32Vec3 sTo, int32 iFirst, int32 iMost, SInt32Vec3* psHit)
{
	SInt32Vec3	sAt;
	int32		iSteps;
	int32		i;

	iSteps = Greater(abs(sTo.x - sFrom.x), abs(sTo.y - sFrom.y));
	if (iSteps == 0)
	{
		return false;
	}
	for (i = iFirst; i <= iMost; i++)
	{
		sAt.Init(sFrom.x + (sTo.x - sFrom.x) * i / iSteps, sFrom.y + (sTo.y - sFrom.y) * i / iSteps, sFrom.z + (sTo.z - sFrom.z) * i / iSteps);
		if (mpcPeople->GetParts()->pcCity->GetGrid()->HasSolid(sAt.x, sAt.y, sAt.z, 1))
		{
			*psHit = sAt;
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether nothing solid's between them.
//
//////////////////////////////////////////////////////////////////////////
bool CCityShots::IsClear(uint16 uiWho, uint16 uiAt)
{
	SInt32Vec3	sFrom;
	SInt32Vec3	sTo;
	SInt32Vec3	sHit;

	sFrom = GetChest(uiWho);
	sTo = GetChest(uiAt);
	return !FollowShot(sFrom, sTo, SHOT_BY_THEM, Greater(abs(sTo.x - sFrom.x), abs(sTo.y - sFrom.y)) - SHOT_BY_THEM, &sHit);
}


//////////////////////////////////////////////////////////////////////////
//
// On whatever solid's between them, or behind whoever it was meant for.
//
//////////////////////////////////////////////////////////////////////////
void CCityShots::LeaveMarks(uint16 uiWho, uint16 uiAt, uint8 uiShots)
{
	SInt32Vec3	sFrom;
	SInt32Vec3	sTo;
	SInt32Vec3	sHit;
	SShotMark	sMark;
	uint32		uiSpread;
	uint16		uiKind;
	uint8		ui;

	sFrom = GetChest(uiWho);
	for (ui = 0; ui < uiShots; ui++)
	{
		uiSpread = HashMix32(mpcPeople->GetSeed() + (uint32)mpcPeople->GetNow() * 31 + uiWho * 977 + ui);
		sTo = GetChest(uiAt);
		sTo.x += (ui > 0) ? (int32)(uiSpread % (SHOTS_SPREAD * 2 + 1)) - SHOTS_SPREAD : 0;
		sTo.y += (ui > 0) ? (int32)(uiSpread / 64 % (SHOTS_SPREAD * 2 + 1)) - SHOTS_SPREAD : 0;
		if (!FollowShot(sFrom, sTo, SHOT_BY_THEM, Greater(abs(sTo.x - sFrom.x), abs(sTo.y - sFrom.y)) + SHOT_PAST, &sHit))
		{
			continue;
		}
		uiKind = mpcPeople->GetParts()->pcCity->GetGrid()->GetPatternKind(sHit.x, sHit.y, sHit.z);
		sMark.iFineX = sHit.x;
		sMark.iFineY = sHit.y;
		sMark.iFineZ = sHit.z;
		sMark.uiDay = mpcPeople->GetDay();
		sMark.uiGlass = (uint8)((GetFineKind(uiKind)->eClass == FC_Glass) ? 1 : 0);
		if (abs(sTo.x - sFrom.x) >= abs(sTo.y - sFrom.y))
		{
			sMark.uiSide = (uint8)((sTo.x > sFrom.x) ? CS_West : CS_East);
		}
		else
		{
			sMark.uiSide = (uint8)((sTo.y > sFrom.y) ? CS_North : CS_South);
		}
		AddMark(&sMark);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The oldest is mended if there'd be too many.
//
//////////////////////////////////////////////////////////////////////////
void CCityShots::AddMark(SShotMark* psMark)
{
	if (masMarks.NumElements() >= SHOT_MARKS_MOST)
	{
		masMarks.RemoveAt(0);
	}
	masMarks.Add(psMark);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
size CCityShots::NumMarks(void) const { return masMarks.NumElements(); }
SShotMark* CCityShots::GetMark(size ui) { return masMarks.Get(ui); }


//////////////////////////////////////////////////////////////////////////
//
// Whoever owns the wall has it mended.
//
//////////////////////////////////////////////////////////////////////////
void CCityShots::NextMinute(void)
{
	while ((masMarks.NumElements() > 0) && (mpcPeople->GetDaysSince(masMarks.Get(0)->uiDay) >= SHOT_MARK_DAYS))
	{
		masMarks.RemoveAt(0);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// It's remembered for as long as there's something of it to see.
//
//////////////////////////////////////////////////////////////////////////
void CCityShots::Fired(uint16 uiWho, uint16 uiAt, uint8 uiWeapon)
{
	SShotFired	sShot;

	sShot.uiTick = mpcPeople->GetTicks();
	sShot.uiWho = uiWho;
	sShot.uiAt = uiAt;
	sShot.uiWeapon = uiWeapon;
	memset(sShot.auiSpare, 0, sizeof(sShot.auiSpare));
	masFired.Add(&sShot);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityShots::Tick(void)
{
	while ((masFired.NumElements() > 0) && (mpcPeople->GetTicks() - masFired.Get(0)->uiTick > SIMULATION_TICKS_IN_SECOND))
	{
		masFired.RemoveAt(0);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The last by them, or NULL if they haven't fired in this last second.
//
//////////////////////////////////////////////////////////////////////////
SShotFired* CCityShots::FindBy(uint16 uiWho)
{
	size	ui;

	for (ui = masFired.NumElements(); ui > 0; ui--)
	{
		if (masFired.Get(ui - 1)->uiWho == uiWho)
		{
			return masFired.Get(ui - 1);
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
size CCityShots::NumFired(void) const { return masFired.NumElements(); }
SShotFired* CCityShots::GetFired(size ui) { return masFired.Get(ui); }

