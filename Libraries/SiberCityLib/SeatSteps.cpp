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
#include "BaseLib/IntegerHelper.h"
#include "CityNumbers.h"
#include "SeatSteps.h"
#include "CityFormat.h"
#include "SavedItems.h"


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CSeatSteps::Init(void) { masSteps.Init(); }
void CSeatSteps::Kill(void) { masSteps.Kill(); }


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CSeatSteps::Write(CFileWriter* pcFile) { return WriteItems(pcFile, &masSteps); }
bool CSeatSteps::Read(CFileReader* pcFile) { return ReadAllItems(pcFile, &masSteps); }


//////////////////////////////////////////////////////////////////////////
//
// Nobody has been drawn yet.
//
//////////////////////////////////////////////////////////////////////////
void CSeatSteps::Make(size uiPeople)
{
	SSeatStep	sStep;
	size		ui;

	sStep.sPlace.Init(0, 0, 0);
	sStep.iTick = -1;
	sStep.iStorey = 0;
	sStep.uiWalked = 0;
	sStep.uiFacing = 0;
	sStep.bOn = false;
	sStep.bOver = false;
	sStep.uiSpare = 0;
	masSteps.ReInit();
	for (ui = 0; ui < uiPeople; ui++)
	{
		masSteps.Add(&sStep);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether they're still between the floor and what they're to be on or were on, which bOn says.  Then where they're drawn is
// changed to how far they've got.
//
//////////////////////////////////////////////////////////////////////////
bool CSeatSteps::Move(uint16 uiWho, int32 iTick, int32 iStorey, bool bOn, bool bWalks, SInt32Vec3* psPlace, uint8* puiFacing, uint32* puiWalked)
{
	SSeatStep*	psStep;
	SInt32Vec3	sFar;
	int32		iTicks;
	int32		iFar;
	int32		iGoes;
	int32		iMost;

	psStep = masSteps.Get(uiWho);
	iTicks = iTick - psStep->iTick;
	sFar.Init(psPlace->x - psStep->sPlace.x, psPlace->y - psStep->sPlace.y, psPlace->z - psStep->sPlace.z);
	iFar = Greater(Greater(abs(sFar.x), abs(sFar.y)), abs(sFar.z));
	iGoes = iTicks * (bWalks ? SEAT_STEP_CATCH : SEAT_STEP_PACE);
	iMost = (psStep->bOver || psStep->bOn || bOn) ? SEAT_STEP_FAR : (bWalks ? 0 : SEAT_STEP_SHUFFLE);
	if ((psStep->iTick >= 0) && (iTicks >= 0) && (iTicks <= SEAT_STEP_FORGOTTEN) && (psStep->iStorey == iStorey) && (iFar > iGoes) && (iFar <= iMost))
	{
		psStep->sPlace.x += sFar.x * iGoes / iFar;
		psStep->sPlace.y += sFar.y * iGoes / iFar;
		psStep->sPlace.z += sFar.z * iGoes / iFar;
		psStep->uiWalked += iGoes;
		if (abs(sFar.x) >= abs(sFar.y))
		{
			psStep->uiFacing = (uint8)((sFar.x >= 0) ? CS_East : CS_West);
		}
		else
		{
			psStep->uiFacing = (uint8)((sFar.y >= 0) ? CS_South : CS_North);
		}
		psStep->iTick = iTick;
		psStep->bOver = true;
		*psPlace = psStep->sPlace;
		*puiFacing = psStep->uiFacing;
		*puiWalked = psStep->uiWalked;
		return true;
	}
	psStep->sPlace = *psPlace;
	psStep->iTick = iTick;
	psStep->iStorey = iStorey;
	psStep->uiWalked = 0;
	psStep->bOn = bOn;
	psStep->bOver = false;
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// And where they've got to.  False if nobody has drawn them for a while.
//
//////////////////////////////////////////////////////////////////////////
bool CSeatSteps::IsOver(uint16 uiWho, int32 iTick, SInt32Vec3* psPlace)
{
	SSeatStep*	psStep;

	psStep = masSteps.Get(uiWho);
	*psPlace = psStep->sPlace;
	return psStep->bOver && (psStep->iTick >= 0) && (iTick - psStep->iTick <= SEAT_STEP_FORGOTTEN);
}
