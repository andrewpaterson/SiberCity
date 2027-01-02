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
#ifndef __TRAFFIC_OVERTAKING_H__
#define __TRAFFIC_OVERTAKING_H__
#include "BaseLib/ArrayTemplate.h"


class CFileReader;
class CFileWriter;
class CCityTraffic;
class CTrafficNetwork;
struct SCityVehicle;


//Those that change from one lane of a road to the other: to go past someone slower by the lane by the middle, back to the kerb's when
//there's room, and to the one that they turn from.
class CTrafficOvertaking
{
protected:
	CCityTraffic*			mpcTraffic;		//Whose it is.  It has this.
	CTrafficNetwork*		mpcNetwork;
	CArrayTemplate<uint16>	mauiChanging;	//Those that aren't all in their new lane yet.
	int32					miChanges;		//How many there have been.

public:
	void	Init(CCityTraffic* pcTraffic);
	void	Kill(void);
	bool	Write(CFileWriter* pcFile);
	bool	Read(CFileReader* pcFile);

	void	FindAll(void);
	void	ChangeLane(SCityVehicle* psVehicle);
	void	ComeOver(SCityVehicle* psVehicle);
	uint8	GetTurned(SCityVehicle* psVehicle);
	int32	GetRoomTo(SCityVehicle* psVehicle);
	int32	GetRoomIn(uint16 uiLane);
	bool	IsClearOf(SCityVehicle* psVehicle, uint16 uiLane, int32 iAlong);
	bool	IsAny(void);
	bool	IsNear(SCityVehicle* psVehicle);
	int32	NumChanges(void);

protected:
	uint16	GetLaneLeft(SCityVehicle* psVehicle);
	bool	MayChange(SCityVehicle* psVehicle);
	bool	IsWanted(SCityVehicle* psVehicle);
	bool	IsSlowed(SCityVehicle* psVehicle);
	bool	IsKerbFree(SCityVehicle* psVehicle);
	bool	IsClearOfSlips(SCityVehicle* psVehicle, uint16 uiLane);
	bool	IsRoomBeside(SCityVehicle* psVehicle, uint16 uiBeside);
	uint16	GetAheadIn(uint16 uiLane, int32 iAlong);
	void	ChangeWay(SCityVehicle* psVehicle, uint16 uiBeside);
};


#endif // __TRAFFIC_OVERTAKING_H__

