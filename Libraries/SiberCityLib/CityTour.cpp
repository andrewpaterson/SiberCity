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
#include "City.h"
#include "CityNumbers.h"
#include "CityPlaces.h"
#include "CityTour.h"


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityTour::Init(uint32 uiSeed)
{
	mcRandom.Init(uiSeed);
	miDue = 0;
	mbOn = false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityTour::Kill(void) { mcRandom.Kill(); }


//////////////////////////////////////////////////////////////////////////
//
// It goes somewhere at once, and not only after the first minute.
//
//////////////////////////////////////////////////////////////////////////
void CCityTour::Start(int64 iNow)
{
	miDue = iNow;
	mbOn = true;
}
void CCityTour::Stop(void) { mbOn = false; }
bool CCityTour::IsOn(void) const { return mbOn; }


//////////////////////////////////////////////////////////////////////////
//
// Whether it's time to go somewhere else.  It isn't again until as long after that.
//
//////////////////////////////////////////////////////////////////////////
bool CCityTour::TakeDue(int64 iNow)
{
	if (!mbOn || (iNow < miDue))
	{
		return false;
	}
	miDue = iNow + CITY_TOUR_MILLISECONDS;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Until it is.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityTour::GetWait(int64 iNow) const { return (miDue > iNow) ? (int32)(miDue - iNow) : 0; }


//////////////////////////////////////////////////////////////////////////
//
// Whether this time it's to something that's going on.
//
//////////////////////////////////////////////////////////////////////////
bool CCityTour::PickSight(void) { return mcRandom.Next(1, 100) <= CITY_TOUR_SIGHTS; }


//////////////////////////////////////////////////////////////////////////
//
// Anywhere in the city, and on any storey of the building that's there if there's one.
//
//////////////////////////////////////////////////////////////////////////
SPlace CCityTour::PickPlace(CCity* pcCity)
{
	SLayoutCell*	psCell;
	SInt32Vec2		sCell;
	int32			iStoreys;

	sCell.x = mcRandom.Next(CITY_TOUR_EDGE, pcCity->GetGrid()->GetWidth() - 1 - CITY_TOUR_EDGE);
	sCell.y = mcRandom.Next(CITY_TOUR_EDGE, pcCity->GetGrid()->GetDepth() - 1 - CITY_TOUR_EDGE);
	psCell = pcCity->GetLayout()->GetCell(sCell.x, sCell.y);
	iStoreys = ((psCell != NULL) && (psCell->uiLot != CITY_NONE)) ? pcCity->GetLayout()->GetLots()->Get(psCell->uiLot)->iStoreys : 0;
	return MakeCellPlace(sCell, mcRandom.Next(0, Greater(0, iStoreys - 1)));
}

