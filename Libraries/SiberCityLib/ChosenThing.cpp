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
#include <string.h>
#include "City.h"
#include "ChosenThing.h"


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void SChosenThing::Init(void)
{
	bAny = false;
	bRoom = false;
	sCell.Init(0, 0);
	memset(&sProp, 0, sizeof(sProp));
	sPlace.Init(0, 0);
}


//////////////////////////////////////////////////////////////////////////
//
// Which storey of its building a picture's on, 0 for the ground's.
//
//////////////////////////////////////////////////////////////////////////
int32 GetStoreyShown(CCityGrid* pcGrid, const SAreaPicture* psShown)
{
	int32	iStorey;
	int32	iLevel;

	iLevel = pcGrid->GetGroundLevel(psShown->uiX, psShown->uiY) + psShown->uiLevel;
	iStorey = 0;
	while (pcGrid->GetStoreyLevel(psShown->uiX, psShown->uiY, iStorey + 1) <= iLevel)
	{
		iStorey++;
	}
	return iStorey;
}


//////////////////////////////////////////////////////////////////////////
//
// What was drawn at a pixel of the area, or the room whose wall or floor it is.  Out of doors the ground's nothing, and so is what's under it.  False for that.
//
//////////////////////////////////////////////////////////////////////////
bool FindThingAt(CCityArea* pcArea, CCityBehaviour* pcPeople, SInt32Vec2 sPoint, SChosenThing* psDest)
{
	SAreaPicture*	psShown;
	SCityProp*		psProp;
	int32			iStorey;

	psDest->Init();
	psShown = pcArea->FindShownAt(sPoint);
	if (psShown == NULL)
	{
		return false;
	}
	psDest->sCell.Init(psShown->uiX, psShown->uiY);
	psProp = pcArea->FindPropOf(psShown);
	if (psProp != NULL)
	{
		psDest->bAny = true;
		psDest->sProp = *psProp;
		return true;
	}
	if (pcArea->IsUnderGround())
	{
		return false;
	}
	iStorey = GetStoreyShown(pcPeople->GetParts()->pcCity->GetGrid(), psShown);
	if (iStorey >= CITY_PLACE_INSIDE)
	{
		return false;
	}
	psDest->sPlace = MakeCellPlace(psDest->sCell, iStorey);
	psDest->bRoom = pcPeople->GetRoomAt(psDest->sPlace) != CITY_NONE;
	psDest->bAny = psDest->bRoom;
	return psDest->bAny;
}
