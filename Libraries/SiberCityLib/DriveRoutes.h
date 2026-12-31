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
#ifndef __DRIVE_ROUTES_H__
#define __DRIVE_ROUTES_H__
#include "BaseLib/ArrayTemplate.h"


class CDriveWays;


#define DRIVE_LANES_MOST	96		//That a vehicle goes along from one place to another.


//Which lanes to go along from one place to another, and how long it takes.  Where a road goes out of the city it can be left by one side and come back to
//by the other.
class CDriveRoutes
{
protected:
	CDriveWays*				mpcWays;	//Whose it is.  It has this.
	CArrayTemplate<int32>	maiTicks;	//By lane, while a route's found.
	CArrayTemplate<uint16>	mauiBefore;
	CArrayTemplate<uint8>	mauiDone;	//1 for each lane that's settled.

public:
	void	Init(CDriveWays* pcWays);
	void	Kill(void);

	int32	Find(uint16 uiLane, int32 iAlong, uint16 uiTo, uint16* pauiLanes);
	int32	GetTicks(uint16 uiFrom, uint16 uiTo);

protected:
	int32	GetLaneTicks(uint16 uiLane, int32 iFar);
	void	TryLane(uint16 uiBefore, uint16 uiLane, int32 iTicks);
	void	TryLanesAfter(uint16 uiLane, int32 iTicks);
	void	TryLanesBack(uint16 uiLane, int32 iTicks);
};


#endif // __DRIVE_ROUTES_H__

