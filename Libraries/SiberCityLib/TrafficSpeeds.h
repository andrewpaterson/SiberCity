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
#ifndef __TRAFFIC_SPEEDS_H__
#define __TRAFFIC_SPEEDS_H__
#include "BaseLib/HashOf.h"
#include "CityTraffic.h"
#include "CityUnits.h"


#define TRAFFIC_GAP				378		//Between two that are standing still: 1.3 m, for somebody to walk between them,
#define TRAFFIC_GAP_MORE		88		//and up to 30 cm more, as whoever drives keeps.
#define TRAFFIC_STOP_GAP		150		//And in front of a crossing.
#define WEAVE_BACK_BY			(3 * TRAFFIC_CELL)	//How far before where it's going to a scooter waits until it's in the middle of its lane again.
#define WEAVE_STOP_SHORT		80		//And how much more it is before a crossing, as what turns right beside it comes nearer.
#define WEAVE_WAITS_MOST		160		//Ticks that it waits there for a gap, before it drives round.
#define TRAFFIC_MAIN_SPEED		160		//A tick, of 20 a second: 11 m a second, and 8, and 3.5 round a corner.
#define TRAFFIC_TURN_SPEED		52
#define DRIVER_SLOWEST			85		//Of 100, of what its kind goes at: each driver has a pace of their own, and keeps it.
#define DRIVER_FASTEST			115
#define TRAFFIC_MIDDLE_FASTER	118		//Of 100: how fast the lane by the middle is, beside the kerb's.
#define TRAFFIC_MIDDLE_SPEED	(TRAFFIC_MAIN_SPEED * TRAFFIC_MIDDLE_FASTER / 100)
#define LANE_WIDE				(2 * TRAFFIC_CELL)
#define LIGHTS_MAIN				320		//Ticks: green for the larger road, for the other, and for neither after each.
#define LIGHTS_OTHER			160
#define LIGHTS_BOTH				(LIGHTS_MAIN + LIGHTS_OTHER)
#define LIGHTS_CLEAR			50
#define LIGHTS_WALK				60		//Then all vehicles stop, if somebody wants to cross: how long people may start to, and how long they have at most to finish.
#define LIGHTS_WALK_CLEAR		180
#define LIGHTS_ROUND			(LIGHTS_BOTH + 2 * LIGHTS_CLEAR + LIGHTS_WALK + LIGHTS_WALK_CLEAR)
#define SLIP_LANE				(SLIP_LENGTH + SLIP_MERGE)	//Game cells that are driven along,
#define TRAFFIC_FAR_OFF			0x100000	//What's further off than this makes no difference to how fast it goes.


//////////////////////////////////////////////////////////////////////////
//
// How far something goes until it has stopped, how fast it may still go to be down to iSlow in iFar, and what's left between
// two whose middles are iApart when they stand as close as they do.
//
//////////////////////////////////////////////////////////////////////////
inline int32 GetBrakingFar(int32 iSpeed) { return iSpeed * iSpeed / (2 * TRAFFIC_BRAKE); }
inline int32 GetSpeedFor(int32 iSlow, int32 iFar) { return GetSquareRoot(iSlow * iSlow + 2 * TRAFFIC_BRAKE * Lesser(Greater(iFar, 0), TRAFFIC_FAR_OFF)); }
inline int32 GetGap(uint8 uiKind, uint8 uiOther, int32 iApart) { return iApart - (gasVehicleKinds[uiKind].iLength + gasVehicleKinds[uiOther].iLength) / 2 - TRAFFIC_GAP; }
inline int32 GetGapMore(size uiVehicle) { return (int32)(HashMix32((uint32)uiVehicle) % TRAFFIC_GAP_MORE); }


#endif // __TRAFFIC_SPEEDS_H__

