/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela SiberCity

Codaphela SiberCity is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela SiberCity is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela SiberCity.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#ifndef __WINDOW_CLIMBS_H__
#define __WINDOW_CLIMBS_H__
#include "BaseLib/Int32Vec3.h"
#include "City.h"
#include "FireEscapes.h"
#include "IndoorWays.h"


//The way in by a window from the street.
struct SWindowClimb
{
	SInt32Vec2					sStreet;	//The game cell that it's climbed from,
	SPlace						sInside;	//and where they stand once they're in.
	CArrayTemplate<SInt32Vec3>	asLine;		//Where their feet go, in WALK_UNITS: from the ground there to the floor inside.

	void	Init(void);
	void	Kill(void);
};


bool	FindWindowClimb(CCity* pcCity, CIndoorWays* pcWays, CFootPaths* pcPaths, CFireEscapes* pcEscapes, SCityWindow* psWindow, SWindowClimb* psDest);


#endif // __WINDOW_CLIMBS_H__

