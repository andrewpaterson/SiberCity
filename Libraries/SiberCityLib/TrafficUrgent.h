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
#ifndef __TRAFFIC_URGENT_H__
#define __TRAFFIC_URGENT_H__
#include "BaseLib/PrimitiveTypes.h"


class CCityTraffic;
class CTrafficNetwork;
struct SCityVehicle;
struct STrafficLane;


//How a city's vehicles get by each other.  An ambulance or a police car with its lights on goes faster, the lights change for it, and it doesn't
//wait for a green one when nothing's in its way.  Whoever's ahead of it goes to the kerb and stops until it's by.  Nobody else goes into a
//junction that it's nearly at.  One that stops in the road stands by the kerb in its lane, and the others go round it.
class CTrafficUrgent
{
protected:
	CCityTraffic*		mpcTraffic;	//Whose it is.  It has this.
	CTrafficNetwork*	mpcNetwork;

public:
	void	Init(CCityTraffic* pcTraffic);

	int32	GetAsideToMakeWay(STrafficLane* psLane);
	int32	FindWayMade(SCityVehicle* psVehicle);
	int32	GetAsideByStanding(SCityVehicle* psVehicle);
	void	MoveAside(SCityVehicle* psVehicle, int32 iAside);
	int32	GetSpeedMakingWay(SCityVehicle* psVehicle, int32 iAside);
	uint16	GetNextAhead(SCityVehicle* psVehicle);
	void	GetBy(SCityVehicle* psVehicle);
	bool	IsNear(SCityVehicle* psVehicle, int32 iFar);

protected:
	bool	CanMakeWay(SCityVehicle* psVehicle);
	bool	GoesPast(SCityVehicle* psUrgent, SCityVehicle* psOther);
	bool	GoesRound(SCityVehicle* psVehicle, SCityVehicle* psOther);
	bool	IsByStanding(SCityVehicle* psVehicle);
	int32	GetAsideToGetBy(STrafficLane* psLane);
	bool	CanGetBy(SCityVehicle* psVehicle, SCityVehicle* psOther);
	void	SwapWithAhead(SCityVehicle* psVehicle, SCityVehicle* psOther);
};


#endif // __TRAFFIC_URGENT_H__

