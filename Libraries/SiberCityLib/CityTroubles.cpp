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
#include "CityPassing.h"
#include "CityTroubles.h"
#include "SavedItems.h"


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityTroubles::Init(void)
{
	mpcWays = NULL;
	mpcPaths = NULL;
	masTroubles.Init();
	muiNumber = TROUBLE_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityTroubles::Kill(void) { masTroubles.Kill(); }


//////////////////////////////////////////////////////////////////////////
//
// What's marked on the paths is saved with those.
//
//////////////////////////////////////////////////////////////////////////
bool CCityTroubles::Write(CFileWriter* pcFile)
{
	ReturnOnFalse(WriteItem(pcFile, &muiNumber));
	return WriteItems(pcFile, &masTroubles);
}
bool CCityTroubles::Read(CFileReader* pcFile)
{
	ReturnOnFalse(ReadItem(pcFile, &muiNumber));
	return ReadItems(pcFile, &masTroubles, UINT16_MAX);
}


//////////////////////////////////////////////////////////////////////////
//
// With nothing going on, and nothing marked on the paths, whoever walked them before.
//
//////////////////////////////////////////////////////////////////////////
void CCityTroubles::Make(CIndoorWays* pcWays, CFootPaths* pcPaths)
{
	mpcWays = pcWays;
	mpcPaths = pcPaths;
	mpcPaths->UnmarkTroubles();
	masTroubles.ReInit();
}


//////////////////////////////////////////////////////////////////////////
//
// It's going on now, whether or not it was before.  A chase isn't marked, as it's soon somewhere else.
//
//////////////////////////////////////////////////////////////////////////
void CCityTroubles::Tell(uint16 uiWho, uint16 uiOther, uint8 uiKind, SPlace sPlace, SInt32Vec3 sMiddle, uint32 uiTick)
{
	SCityTrouble*	psTrouble;
	size			ui;

	psTrouble = NULL;
	for (ui = 0; ui < Num(); ui++)
	{
		if (((Get(ui)->uiWho == uiWho) && (Get(ui)->uiOther == uiOther)) || ((Get(ui)->uiWho == uiOther) && (Get(ui)->uiOther == uiWho)))
		{
			psTrouble = Get(ui);
		}
	}
	if (psTrouble == NULL)
	{
		muiNumber = (uint16)((muiNumber == UINT16_MAX) ? TROUBLE_NONE + 1 : muiNumber + 1);
		psTrouble = masTroubles.Add();
		psTrouble->uiNumber = muiNumber;
		psTrouble->uiWho = uiWho;
		psTrouble->uiOther = uiOther;
		psTrouble->bMarked = false;
		psTrouble->sMarked.Init(0, 0);
		psTrouble->uiWatching = 0;
		psTrouble->uiSpare = 0;
	}
	psTrouble->uiKind = uiKind;
	psTrouble->sPlace = sPlace;
	psTrouble->sMiddle = sMiddle;
	psTrouble->uiSeen = uiTick;
	if (!psTrouble->bMarked && (uiKind != CTR_Chase) && (GetPlaceStorey(sPlace) == 0) && (mpcWays->GetDoors()->GetDoorOf(sPlace) == CITY_NONE))
	{
		psTrouble->bMarked = true;
		psTrouble->sMarked = GetPlaceCell(sPlace);
		mpcPaths->MarkTrouble(psTrouble->sMarked, true);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What wasn't still going on at that tick is over.
//
//////////////////////////////////////////////////////////////////////////
void CCityTroubles::DropOld(uint32 uiTick)
{
	size	ui;

	for (ui = Num(); ui > 0; ui--)
	{
		if (Get(ui - 1)->uiSeen == uiTick)
		{
			continue;
		}
		if (Get(ui - 1)->bMarked)
		{
			mpcPaths->MarkTrouble(Get(ui - 1)->sMarked, false);
		}
		masTroubles.RemoveAt(ui - 1, false);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
size CCityTroubles::Num(void) const { return masTroubles.NumElements(); }
SCityTrouble* CCityTroubles::Get(size uiTrouble) { return masTroubles.Get(uiTrouble); }


//////////////////////////////////////////////////////////////////////////
//
// NULL once it's over.
//
//////////////////////////////////////////////////////////////////////////
SCityTrouble* CCityTroubles::GetByNumber(uint16 uiNumber)
{
	size	ui;

	for (ui = 0; ui < Num(); ui++)
	{
		if (Get(ui)->uiNumber == uiNumber)
		{
			return Get(ui);
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The nearest that somebody there sees and has no part in, or NULL.
//
//////////////////////////////////////////////////////////////////////////
SCityTrouble* CCityTroubles::FindInSight(uint16 uiWho, SPlace sPlace, SInt32Vec3 sFrom)
{
	SCityTrouble*	psNearest;
	SCityTrouble*	psTrouble;
	size			ui;

	psNearest = NULL;
	for (ui = 0; ui < Num(); ui++)
	{
		psTrouble = Get(ui);
		if ((psTrouble->uiWho == uiWho) || (psTrouble->uiOther == uiWho))
		{
			return NULL;
		}
		if (((psNearest == NULL) || (GetPassFar(sFrom, psTrouble->sMiddle) < GetPassFar(sFrom, psNearest->sMiddle))) && IsInSight(psTrouble, sPlace, sFrom))
		{
			psNearest = psTrouble;
		}
	}
	return psNearest;
}


//////////////////////////////////////////////////////////////////////////
//
// Near enough, and in the same room or both of them out in the street with no building between.
//
//////////////////////////////////////////////////////////////////////////
bool CCityTroubles::IsInSight(SCityTrouble* psTrouble, SPlace sPlace, SInt32Vec3 sFrom)
{
	if ((GetPassFar(sFrom, psTrouble->sMiddle) > TROUBLE_SEEN_FAR) || (GetPlaceStorey(sPlace) != GetPlaceStorey(psTrouble->sPlace)) || (GetPlaceStorey(sPlace) == CITY_PLACE_INSIDE))
	{
		return false;
	}
	if ((mpcWays->GetDoors()->GetDoorOf(sPlace) != mpcWays->GetDoors()->GetDoorOf(psTrouble->sPlace)) || (mpcWays->GetRoomAt(sPlace) != mpcWays->GetRoomAt(psTrouble->sPlace)))
	{
		return false;
	}
	return (mpcWays->GetDoors()->GetDoorOf(sPlace) != CITY_NONE) || mpcPaths->IsInSight(GetPlaceCell(sPlace), GetPlaceCell(psTrouble->sPlace));
}

